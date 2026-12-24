#include "ReadingStats.h"

#include <Fnv1a.h>
#include <HalStorage.h>
#include <Logging.h>
#include <Memory.h>

#include <algorithm>
#include <cstddef>
#include <cstring>
#include <ctime>

namespace readingstats {
namespace {

// Layout and version rule: docs/file-formats.md#reading-stats.
constexpr char STATS_PATH[] = "/.crosspoint/stats.bin";
constexpr char STATS_BACKUP_PATH[] = "/.crosspoint/stats.bin.bak";  // left by replaceFile on a power cut
constexpr char STATS_TMP_PATH[] = "/.crosspoint/stats.tmp";
constexpr char STATS_BAD_PATH[] = "/.crosspoint/stats.bad";
constexpr char MAGIC[4] = {'N', 'K', 'S', 'T'};
constexpr uint16_t VERSION = 2;      // v1 lacked the word totals at the end; it is read and upgraded
constexpr int DAY_SLOTS = 400;       // a little over a year of daily totals
constexpr int BOOK_SLOTS = 48;       // most recently read books
constexpr int FINISHED_SLOTS = 256;  // books ever finished, so each counts once
// A day with at least this much reading keeps a streak going. Reading time itself is the
// gap between forward page turns, at most 180 s each (ReaderSession.cpp).
constexpr uint32_t STREAK_MIN_SECONDS = 60;
constexpr uint16_t FINISHED_BP = 9900;
constexpr uint16_t MIN_GAIN_FOR_ESTIMATE_BP = 100;          // 1% read before guessing the time left
constexpr uint32_t MIN_SECONDS_FOR_WORDS_PER_MINUTE = 300;  // 5 minutes of steady reading

struct DayRecord {
  uint16_t day;  // days since 1970-01-01 in local time; 0 = empty slot
  uint16_t pages;
  uint32_t seconds;
};
static_assert(sizeof(DayRecord) == 8, "stats.bin layout");
static_assert(offsetof(DayRecord, seconds) == 4, "stats.bin layout");

struct BookRecord {
  uint32_t pathHash;  // 0 = empty slot
  uint32_t seconds;
  uint32_t pages;
  uint32_t lastUse;  // StatsFile::useCounter when last read, to replace the oldest
  uint16_t progressBp;
  uint16_t gainBp;  // progress read in counted sessions, for the time-left estimate
  uint32_t reserved;
};
static_assert(sizeof(BookRecord) == 24, "stats.bin layout");
static_assert(offsetof(BookRecord, progressBp) == 16, "stats.bin layout");

struct StatsFile {
  char magic[4];
  uint16_t version;
  uint16_t bestStreak;  // kept here so a streak older than the day ring is not forgotten
  uint32_t totalSeconds;
  uint32_t totalPages;
  uint32_t booksFinished;
  uint32_t useCounter;
  uint16_t finishedNext;  // next finishedHashes slot to fill (a ring once all are used)
  uint16_t reserved;
  DayRecord days[DAY_SLOTS];
  BookRecord books[BOOK_SLOTS];
  uint32_t finishedHashes[FINISHED_SLOTS];  // never evicted by the book table; 0 = empty
  // v2: words on steadily read pages and the seconds spent on them, for words per minute.
  // Kept apart from totalSeconds, which also counts skimming and reading before v2.
  uint32_t totalWords;
  uint32_t wordSeconds;
};
static_assert(offsetof(StatsFile, totalSeconds) == 8, "stats.bin layout");
static_assert(offsetof(StatsFile, days) == 28, "stats.bin layout");
static_assert(offsetof(StatsFile, books) == 3228, "stats.bin layout");
static_assert(offsetof(StatsFile, finishedHashes) == 4380, "stats.bin layout");
static_assert(offsetof(StatsFile, totalWords) == 5404, "stats.bin layout");
static_assert(sizeof(StatsFile) == 5412, "stats.bin layout");
constexpr size_t V1_SIZE = offsetof(StatsFile, totalWords);

enum class LoadResult : uint8_t { Ok, Missing, ReadError };

uint32_t hashPath(const std::string& path) {
  const uint32_t hash = fnv1a::hash(path.data(), path.size());
  return hash == 0 ? 1 : hash;  // 0 marks an empty slot
}

// Days since 1970-01-01 for a civil date (Howard Hinnant's days_from_civil).
int32_t daysFromCivil(int y, const unsigned m, const unsigned d) {
  y -= m <= 2;
  const int era = (y >= 0 ? y : y - 399) / 400;
  const unsigned yoe = static_cast<unsigned>(y - era * 400);
  const unsigned doy = (153 * (m > 2 ? m - 3 : m + 9) + 2) / 5 + d - 1;
  const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return era * 146097 + static_cast<int32_t>(doe) - 719468;
}

// Day of the month (1..31) of a day count from daysFromCivil (Howard Hinnant's civil_from_days).
uint8_t dayOfMonth(const int32_t days) {
  const int32_t z = days + 719468;
  const int32_t era = (z >= 0 ? z : z - 146096) / 146097;
  const unsigned doe = static_cast<unsigned>(z - era * 146097);
  const unsigned yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
  const unsigned doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
  const unsigned mp = (5 * doy + 2) / 153;
  return static_cast<uint8_t>(doy - (153 * mp + 2) / 5 + 1);
}

// Local calendar day of epoch (the reader's time zone), or 0 when the time is unknown.
uint16_t localDay(const int64_t epoch) {
  if (epoch <= 0) return 0;
  const time_t at = static_cast<time_t>(epoch);
  struct tm local;
  localtime_r(&at, &local);
  const int32_t day = daysFromCivil(local.tm_year + 1900, local.tm_mon + 1, local.tm_mday);
  return day > 0 && day < UINT16_MAX ? static_cast<uint16_t>(day) : 0;
}

void startFresh(StatsFile& stats) {
  memset(&stats, 0, sizeof(stats));
  memcpy(stats.magic, MAGIC, sizeof(MAGIC));
  stats.version = VERSION;
}

enum class ReadResult : uint8_t { Ok, ReadError, Bad };

ReadResult readFile(const char* path, StatsFile& stats) {
  HalFile file;
  if (!Storage.openFileForRead("STATS", path, file)) return ReadResult::ReadError;
  const size_t size = file.fileSize();
  if (size != sizeof(stats) && size != V1_SIZE) {
    file.close();
    return ReadResult::Bad;
  }
  memset(&stats, 0, sizeof(stats));
  const int got = file.read(&stats, size);
  file.close();
  if (got != static_cast<int>(size)) return ReadResult::ReadError;
  if (memcmp(stats.magic, MAGIC, sizeof(MAGIC)) != 0) return ReadResult::Bad;
  if (stats.version != (size == V1_SIZE ? 1 : VERSION)) return ReadResult::Bad;
  stats.version = VERSION;  // a v1 file starts its word totals at zero and is saved as v2
  return ReadResult::Ok;
}

// A file of the wrong size, magic or version is kept aside as stats.bad and stats start again.
// Only the first bad file is kept: while stats.bad exists, a second one stops the update instead.
bool setAside(const char* path) {
  if (Storage.exists(STATS_BAD_PATH)) {
    LOG_ERR("STATS", "%s is not a readable stats file and %s already exists", path, STATS_BAD_PATH);
    return false;
  }
  LOG_ERR("STATS", "%s is not a readable stats file; moving it to %s", path, STATS_BAD_PATH);
  return Storage.rename(path, STATS_BAD_PATH);
}

// Ok and Missing leave stats ready to update. ReadError means the stats can't be trusted
// right now (the card misbehaved, or a bad file could not be set aside): the caller must not
// save, so one bad read never replaces the history. readOnly callers never move files.
LoadResult load(StatsFile& stats, const bool readOnly) {
  const bool haveMain = Storage.exists(STATS_PATH);
  const bool haveBackup = Storage.exists(STATS_BACKUP_PATH);
  if (!haveMain && !haveBackup) {
    // exists() can miss a file the card does hold; only a failed open means there is none.
    if (readFile(STATS_PATH, stats) == ReadResult::Ok) return LoadResult::Ok;
    startFresh(stats);
    return LoadResult::Missing;
  }
  for (const char* path : {STATS_PATH, STATS_BACKUP_PATH}) {
    if (path == STATS_PATH ? !haveMain : !haveBackup) continue;
    switch (readFile(path, stats)) {
      case ReadResult::Ok:
        return LoadResult::Ok;
      case ReadResult::ReadError:
        LOG_ERR("STATS", "Could not read %s", path);
        return LoadResult::ReadError;
      case ReadResult::Bad:
        if (readOnly || !setAside(path)) return LoadResult::ReadError;
        break;
    }
  }
  startFresh(stats);
  return LoadResult::Missing;
}

// Writes a temp file and moves it into place, so a power cut never leaves half a file.
bool save(const StatsFile& stats) {
  Storage.mkdir("/.crosspoint");
  HalFile file;
  if (!Storage.openFileForWrite("STATS", STATS_TMP_PATH, file)) return false;
  const size_t written = file.write(&stats, sizeof(stats));
  const bool closed = file.close();
  if (written != sizeof(stats) || !closed) {
    LOG_ERR("STATS", "Failed to write %s", STATS_TMP_PATH);
    Storage.remove(STATS_TMP_PATH);
    return false;
  }
  if (!Storage.replaceFile(STATS_TMP_PATH, STATS_PATH)) {
    LOG_ERR("STATS", "Failed to replace %s", STATS_PATH);
    Storage.remove(STATS_TMP_PATH);
    return false;
  }
  return true;
}

const DayRecord* findDay(const StatsFile& stats, const uint16_t day) {
  const DayRecord& slot = stats.days[day % DAY_SLOTS];
  return day != 0 && slot.day == day ? &slot : nullptr;
}

bool readOn(const StatsFile& stats, const uint16_t day) {
  const DayRecord* rec = findDay(stats, day);
  return rec && rec->seconds >= STREAK_MIN_SECONDS;
}

// Days in a row with reading, ending today (or yesterday, so the streak survives until bedtime).
uint16_t currentStreak(const StatsFile& stats, const uint16_t today) {
  uint16_t day = readOn(stats, today) ? today : static_cast<uint16_t>(today - 1);
  uint16_t streak = 0;
  while (day > 0 && streak < DAY_SLOTS && readOn(stats, day)) {
    streak++;
    day--;
  }
  return streak;
}

BookRecord* findBook(StatsFile& stats, const uint32_t hash) {
  for (BookRecord& book : stats.books) {
    if (book.pathHash == hash) return &book;
  }
  return nullptr;
}

uint32_t* findFinished(StatsFile& stats, const uint32_t hash) {
  for (uint32_t& entry : stats.finishedHashes) {
    if (entry == hash) return &entry;
  }
  return nullptr;
}

}  // namespace

void record(const std::string& bookPath, const int64_t epochNow, const uint32_t seconds, const uint16_t pages,
            const uint16_t progressBp, const uint16_t maxProgressBp, const uint16_t gainBp, const uint32_t words,
            const uint32_t wordSeconds) {
  if (seconds == 0 && pages == 0) return;
  // ~5.3 KB for the whole file: small next to a book's buffers, freed on return.
  auto stats = makeUniqueNoThrow<StatsFile>();
  if (!stats) {
    LOG_ERR("STATS", "OOM: reading stats");
    return;
  }
  if (load(*stats, false) == LoadResult::ReadError) {
    LOG_ERR("STATS", "Dropping this session's stats rather than risk the saved ones");
    return;
  }
  stats->totalSeconds += seconds;
  stats->totalPages += pages;
  stats->totalWords += words;
  stats->wordSeconds += wordSeconds;
  stats->useCounter++;

  // A session counts toward the day it ends.
  const uint16_t today = localDay(epochNow);
  if (today != 0) {
    DayRecord& slot = stats->days[today % DAY_SLOTS];
    if (slot.day != today) slot = DayRecord{today, 0, 0};  // replaces the day 400 days ago
    slot.seconds += seconds;
    slot.pages = static_cast<uint16_t>(std::min<uint32_t>(UINT16_MAX, slot.pages + pages));
    stats->bestStreak = std::max(stats->bestStreak, currentStreak(*stats, today));
  }

  const uint32_t hash = hashPath(bookPath);
  BookRecord* book = findBook(*stats, hash);
  if (!book) {
    book = std::min_element(std::begin(stats->books), std::end(stats->books),
                            [](const BookRecord& a, const BookRecord& b) { return a.lastUse < b.lastUse; });
    *book = BookRecord{};
    book->pathHash = hash;
  }
  book->seconds += seconds;
  book->pages += pages;
  book->lastUse = stats->useCounter;
  book->progressBp = progressBp;
  book->gainBp = static_cast<uint16_t>(std::min<uint32_t>(10000, book->gainBp + gainBp));
  if (std::max(progressBp, maxProgressBp) >= FINISHED_BP && !findFinished(*stats, hash)) {
    stats->finishedHashes[stats->finishedNext] = hash;
    stats->finishedNext = static_cast<uint16_t>((stats->finishedNext + 1) % FINISHED_SLOTS);
    stats->booksFinished++;
  }
  save(*stats);
}

void moveBook(const std::string& from, const std::string& to) {
  if (from == to) return;
  auto stats = makeUniqueNoThrow<StatsFile>();
  if (!stats) {
    LOG_ERR("STATS", "OOM: reading stats");
    return;
  }
  if (load(*stats, false) != LoadResult::Ok) return;  // no stats yet, or none to trust
  const uint32_t fromHash = hashPath(from);
  const uint32_t toHash = hashPath(to);
  BookRecord* book = findBook(*stats, fromHash);
  uint32_t* finished = findFinished(*stats, fromHash);
  if (!book && !finished) return;
  if (book) {
    if (BookRecord* stale = findBook(*stats, toHash)) *stale = BookRecord{};
    book->pathHash = toHash;
  }
  if (finished && !findFinished(*stats, toHash)) *finished = toHash;
  save(*stats);
}

void summarize(const std::string& bookPath, const int64_t epochNow, Summary& summary) {
  summary = Summary{};
  auto stats = makeUniqueNoThrow<StatsFile>();
  if (!stats) {
    LOG_ERR("STATS", "OOM: reading stats");
    return;
  }
  // Read-only: the screen never renames or removes files, and shows zeros on an error.
  if (load(*stats, true) == LoadResult::ReadError) {
    summary = Summary{};
    return;
  }
  summary.totalSeconds = stats->totalSeconds;
  summary.totalPages = stats->totalPages;
  summary.booksFinished = stats->booksFinished;
  summary.bestStreak = stats->bestStreak;
  if (stats->wordSeconds >= MIN_SECONDS_FOR_WORDS_PER_MINUTE) {
    summary.wordsPerMinute = static_cast<uint32_t>(
        (static_cast<uint64_t>(stats->totalWords) * 60 + stats->wordSeconds / 2) / stats->wordSeconds);
  }

  const uint16_t today = localDay(epochNow);
  summary.timeKnown = today != 0;
  if (summary.timeKnown) {
    for (int i = 0; i < 7; i++) summary.recentDayOfMonth[i] = dayOfMonth(today - (6 - i));
    for (uint16_t back = 0; back < 30 && back < today; back++) {
      const DayRecord* rec = findDay(*stats, static_cast<uint16_t>(today - back));
      if (!rec) continue;
      if (back < 7) summary.recentDaySeconds[6 - back] = rec->seconds;
      if (back == 0) {
        summary.todaySeconds = rec->seconds;
        summary.todayPages = rec->pages;
      }
      if (back < 7) {
        summary.weekSeconds += rec->seconds;
        summary.weekPages += rec->pages;
      }
      summary.monthSeconds += rec->seconds;
      summary.monthPages += rec->pages;
    }
    summary.currentStreak = currentStreak(*stats, today);
    summary.bestStreak = std::max(summary.bestStreak, summary.currentStreak);
  }

  if (bookPath.empty()) return;
  const uint32_t hash = hashPath(bookPath);
  const BookRecord* book = findBook(*stats, hash);
  if (!book) return;
  summary.bookFound = true;
  summary.bookSeconds = book->seconds;
  summary.bookProgressBp = book->progressBp;
  summary.bookFinished = findFinished(*stats, hash) != nullptr;
  // The reader's own pace in this book: seconds per basis point read, times what is left.
  if (book->gainBp >= MIN_GAIN_FOR_ESTIMATE_BP && book->progressBp < 10000) {
    summary.bookSecondsLeft =
        static_cast<uint32_t>(static_cast<uint64_t>(book->seconds) * (10000 - book->progressBp) / book->gainBp);
  }
}

}  // namespace readingstats
