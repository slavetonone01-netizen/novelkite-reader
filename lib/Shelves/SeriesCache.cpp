#include "SeriesCache.h"

#include <Fnv1a.h>
#include <HalStorage.h>
#include <LibraryText.h>
#include <Logging.h>
#include <Memory.h>

#if defined(ARDUINO_ARCH_ESP32)
#include <sdkconfig.h>
#endif

#include <algorithm>
#include <cmath>
#include <cstring>

namespace shelves {
namespace {

constexpr char CACHE_DIR[] = "/.crosspoint";
constexpr char CACHE_PATH[] = "/.crosspoint/series.bin";
constexpr char CACHE_TMP_PATH[] = "/.crosspoint/series.tmp";
constexpr char MAGIC[4] = {'N', 'K', 'S', 'E'};
constexpr uint16_t VERSION = 1;
constexpr size_t HEADER_SIZE = 16;       // magic, u16 version, u16 reserved, u32 count, u32 reserved
constexpr size_t RECORD_HEAD_SIZE = 13;  // u64 path hash, u32 file size, u8 state
constexpr size_t MAX_NAME = 255;
// Distinct series names kept in memory for one listing; books of further
// series are not listed.
#if defined(CONFIG_IDF_TARGET_ESP32S3) && CONFIG_IDF_TARGET_ESP32S3
constexpr size_t MAX_SERIES_NAMES = 1024;
#else
constexpr size_t MAX_SERIES_NAMES = 256;
#endif

enum State : uint8_t { STATE_NONE = 0, STATE_SERIES = 1, STATE_UNSCANNED = 2 };

struct RecordHead {
  uint64_t pathHash;
  uint32_t fileSize;
  uint8_t state;
};

struct Record {
  RecordHead head;
  float position;
  std::string name;
};

bool hasEpubExtension(const std::string& name) {
  if (name.size() < 5) return false;
  const char* ext = name.c_str() + name.size() - 5;
  return ext[0] == '.' && (ext[1] | 0x20) == 'e' && (ext[2] | 0x20) == 'p' && (ext[3] | 0x20) == 'u' &&
         (ext[4] | 0x20) == 'b';
}

bool readExact(HalFile& file, void* out, const size_t len) {
  return len == 0 || file.read(out, len) == static_cast<int>(len);
}

bool readHeader(HalFile& file, uint32_t& count) {
  uint8_t header[HEADER_SIZE];
  if (!readExact(file, header, sizeof(header)) || memcmp(header, MAGIC, sizeof(MAGIC)) != 0) return false;
  uint16_t version = 0;
  memcpy(&version, header + 4, sizeof(version));
  if (version != VERSION) return false;
  memcpy(&count, header + 8, sizeof(count));
  return true;
}

bool readHead(HalFile& file, RecordHead& head) {
  uint8_t bytes[RECORD_HEAD_SIZE];
  if (!readExact(file, bytes, sizeof(bytes))) return false;
  memcpy(&head.pathHash, bytes, sizeof(head.pathHash));
  memcpy(&head.fileSize, bytes + 8, sizeof(head.fileSize));
  head.state = bytes[12];
  return head.state <= STATE_UNSCANNED;
}

// The series part after a STATE_SERIES head.
bool readSeriesBody(HalFile& file, float& position, std::string* name) {
  uint8_t bytes[5];
  if (!readExact(file, bytes, sizeof(bytes))) return false;
  memcpy(&position, bytes, sizeof(position));
  const uint8_t len = bytes[4];
  if (!name) return file.seekCur(len);
  name->resize(len);
  return readExact(file, name->data(), len);
}

bool readRecord(HalFile& file, Record& record) {
  if (!readHead(file, record.head)) return false;
  record.position = NAN;
  record.name.clear();
  return record.head.state != STATE_SERIES || readSeriesBody(file, record.position, &record.name);
}

bool writeRecord(HalFile& file, const Record& record) {
  uint8_t bytes[RECORD_HEAD_SIZE + 5];
  memcpy(bytes, &record.head.pathHash, sizeof(record.head.pathHash));
  memcpy(bytes + 8, &record.head.fileSize, sizeof(record.head.fileSize));
  bytes[12] = record.head.state;
  size_t len = RECORD_HEAD_SIZE;
  if (record.head.state == STATE_SERIES) {
    memcpy(bytes + len, &record.position, sizeof(record.position));
    bytes[len + 4] = static_cast<uint8_t>(std::min(record.name.size(), MAX_NAME));
    len += 5;
  }
  if (file.write(bytes, len) != len) return false;
  if (record.head.state != STATE_SERIES) return true;
  const size_t nameLen = std::min(record.name.size(), MAX_NAME);
  return nameLen == 0 || file.write(reinterpret_cast<const uint8_t*>(record.name.data()), nameLen) == nameLen;
}

// True when the cache already describes exactly the books of `source`.
bool cacheMatches(BookSource& source) {
  HalFile file;
  if (!Storage.exists(CACHE_PATH) || !Storage.openFileForRead("SERIES", CACHE_PATH, file)) return false;
  uint32_t count = 0;
  bool same = readHeader(file, count) && count == source.bookCount();
  RecordHead head{};
  float position = 0;
  for (uint16_t ordinal = 0; same && ordinal < count; ordinal++) {
    uint32_t size = 0;
    uint64_t hash = 0;
    same = readHead(file, head) && head.state != STATE_UNSCANNED && source.fileSize(ordinal, size) &&
           size == head.fileSize && source.pathHash(ordinal, hash) && hash == head.pathHash &&
           (head.state != STATE_SERIES || readSeriesBody(file, position, nullptr));
  }
  file.close();
  return same;
}

struct KeyedOffset {
  uint32_t key;
  uint32_t offset;
};

uint32_t keyOf(const uint64_t pathHash, const uint32_t fileSize) {
  return static_cast<uint32_t>(pathHash ^ (pathHash >> 32)) ^ (fileSize * 0x9E3779B1u);
}

// Offsets of the old cache's records, sorted by key. The key is only a
// shortcut: a hit is confirmed against the full record before use.
bool loadOldOffsets(HalFile& old, std::unique_ptr<KeyedOffset[]>& table, uint32_t& count) {
  count = 0;
  uint32_t stored = 0;
  if (!readHeader(old, stored) || stored == 0) return true;
  if (stored > 0xFFFF) return true;
  table = makeUniqueNoThrow<KeyedOffset[]>(stored);
  if (!table) {
    LOG_ERR("SERIES", "Cannot allocate %u bytes for the series lookup",
            static_cast<unsigned>(stored * sizeof(KeyedOffset)));
    return false;
  }
  RecordHead head{};
  float position = 0;
  for (uint32_t i = 0; i < stored; i++) {
    const auto offset = static_cast<uint32_t>(old.position());
    if (!readHead(old, head)) break;
    if (head.state == STATE_SERIES && !readSeriesBody(old, position, nullptr)) break;
    table[count++] = {keyOf(head.pathHash, head.fileSize), offset};
  }
  std::sort(table.get(), table.get() + count, [](const KeyedOffset& a, const KeyedOffset& b) { return a.key < b.key; });
  return true;
}

bool findOld(HalFile& old, const KeyedOffset* table, const uint32_t count, const uint64_t hash, const uint32_t size,
             Record& out) {
  const uint32_t key = keyOf(hash, size);
  const KeyedOffset* it = std::lower_bound(table, table + count, key,
                                           [](const KeyedOffset& entry, const uint32_t k) { return entry.key < k; });
  for (; it != table + count && it->key == key; it++) {
    if (!old.seekSet(it->offset) || !readRecord(old, out)) continue;
    if (out.head.pathHash == hash && out.head.fileSize == size && out.head.state != STATE_UNSCANNED) return true;
  }
  return false;
}

}  // namespace

bool updateSeriesCache(BookSource& source, SeriesReader read, SeriesProgress progress, void* context) {
  if (cacheMatches(source)) return true;

  Storage.mkdir(CACHE_DIR);
  HalFile old;
  const bool haveOld = Storage.exists(CACHE_PATH) && Storage.openFileForRead("SERIES", CACHE_PATH, old);
  std::unique_ptr<KeyedOffset[]> table;
  uint32_t oldCount = 0;
  if (haveOld && !loadOldOffsets(old, table, oldCount)) {
    old.close();
    return false;
  }

  HalFile out;
  if (!Storage.openFileForWrite("SERIES", CACHE_TMP_PATH, out)) {
    LOG_ERR("SERIES", "Cannot create %s", CACHE_TMP_PATH);
    if (haveOld) old.close();
    return false;
  }
  const uint16_t total = source.bookCount();
  uint8_t header[HEADER_SIZE] = {};
  memcpy(header, MAGIC, sizeof(MAGIC));
  memcpy(header + 4, &VERSION, sizeof(VERSION));
  const uint32_t count32 = total;
  memcpy(header + 8, &count32, sizeof(count32));
  bool ok = out.write(header, sizeof(header)) == sizeof(header);

  bool stopped = false;
  [[maybe_unused]] uint16_t parsed = 0;  // logged only
  Record record;
  std::string name;
  std::string path;
  for (uint16_t ordinal = 0; ok && ordinal < total; ordinal++) {
    uint32_t size = 0;
    uint64_t hash = 0;
    if (!source.fileSize(ordinal, size) || !source.pathHash(ordinal, hash)) {
      ok = false;
      break;
    }
    if (haveOld && oldCount > 0 && findOld(old, table.get(), oldCount, hash, size, record)) {
      ok = writeRecord(out, record);
      continue;
    }
    record.head = {hash, size, STATE_NONE};
    record.position = NAN;
    record.name.clear();
    if (source.fileName(ordinal, name) && hasEpubExtension(name)) {
      if (stopped || (progress && !progress(ordinal, total, context))) {
        stopped = true;
        record.head.state = STATE_UNSCANNED;
      } else if (source.path(ordinal, path)) {
        parsed++;
        float position = NAN;
        if (read(path, record.name, position, context) && !record.name.empty()) {
          record.head.state = STATE_SERIES;
          record.position = position;
        } else {
          record.name.clear();
        }
      }
    }
    ok = writeRecord(out, record);
  }
  if (haveOld) old.close();
  const bool closed = out.close();
  if (!ok || !closed) {
    LOG_ERR("SERIES", "Cannot write %s", CACHE_TMP_PATH);
    Storage.remove(CACHE_TMP_PATH);
    return false;
  }
  if (!Storage.replaceFile(CACHE_TMP_PATH, CACHE_PATH)) {
    LOG_ERR("SERIES", "Cannot replace %s", CACHE_PATH);
    Storage.remove(CACHE_TMP_PATH);
    return false;
  }
  LOG_INF("SERIES", "Series cache: %u books, %u parsed%s", static_cast<unsigned>(total), static_cast<unsigned>(parsed),
          stopped ? ", stopped" : "");
  return true;
}

bool collectSeries(const uint16_t bookCount, SeriesList& out) {
  out = SeriesList{};

  HalFile file;
  if (!Storage.exists(CACHE_PATH) || !Storage.openFileForRead("SERIES", CACHE_PATH, file)) return false;
  uint32_t count = 0;
  if (!readHeader(file, count) || count != bookCount) {
    file.close();
    return false;
  }
  const uint32_t dataStart = static_cast<uint32_t>(file.position());

  // Pass 1 counts the books in a series, so each allocation below is exact.
  uint16_t inSeries = 0;
  RecordHead head{};
  float position = 0;
  bool ok = true;
  for (uint32_t i = 0; ok && i < count; i++) {
    ok = readHead(file, head);
    if (ok && head.state == STATE_SERIES) {
      inSeries++;
      ok = readSeriesBody(file, position, nullptr);
    }
  }
  if (!ok || inSeries == 0) {
    file.close();
    if (!ok) LOG_ERR("SERIES", "Cannot read %s", CACHE_PATH);
    return ok;
  }

  // Pass 2 fills the rows. A distinct name is identified by its 64-bit hash
  // and remembered by where it sits in the file; pass 3 reads it once.
  const size_t maxNames = std::min<size_t>(inSeries, MAX_SERIES_NAMES);
  auto rows = makeUniqueNoThrow<SeriesRow[]>(inSeries);
  auto nameHashes = makeUniqueNoThrow<uint64_t[]>(maxNames);
  auto nameOffsets = makeUniqueNoThrow<uint32_t[]>(maxNames);
  if (!rows || !nameHashes || !nameOffsets) {
    file.close();
    LOG_ERR("SERIES", "Cannot allocate %u bytes for the series list",
            static_cast<unsigned>(inSeries * sizeof(SeriesRow) + maxNames * 12));
    return false;
  }
  ok = file.seekSet(dataStart);
  uint16_t filled = 0;
  uint16_t nameCount = 0;
  size_t nameBytes = 0;
  std::string name;
  for (uint32_t i = 0; ok && i < count && filled < inSeries; i++) {
    ok = readHead(file, head);
    if (!ok || head.state != STATE_SERIES) continue;
    const auto nameOffset = static_cast<uint32_t>(file.position()) + 5;  // past position and length
    ok = readSeriesBody(file, position, &name);
    if (!ok) break;
    const uint64_t hash = fnv1a::hash64(name.data(), name.size());
    uint16_t id = 0;
    while (id < nameCount && nameHashes[id] != hash) id++;
    if (id == nameCount) {
      if (nameCount == maxNames) continue;  // over the cap: the book is not listed
      nameHashes[id] = hash;
      nameOffsets[id] = nameOffset;
      nameBytes += name.size() + 1;
      nameCount++;
    }
    rows[filled++] = {static_cast<uint16_t>(i), id, position};
  }

  auto nameText = ok ? makeUniqueNoThrow<char[]>(nameBytes) : nullptr;
  auto nameStart = ok ? makeUniqueNoThrow<uint32_t[]>(nameCount) : nullptr;
  if (ok && (!nameText || !nameStart)) {
    file.close();
    LOG_ERR("SERIES", "Cannot allocate %u bytes for series names", static_cast<unsigned>(nameBytes));
    return false;
  }
  size_t at = 0;
  for (uint16_t id = 0; ok && id < nameCount; id++) {
    uint8_t len = 0;
    ok = file.seekSet(nameOffsets[id] - 1) && readExact(file, &len, 1) && readExact(file, nameText.get() + at, len);
    nameStart[id] = static_cast<uint32_t>(at);
    at += len;
    if (ok) nameText[at++] = '\0';
  }
  file.close();
  if (!ok) {
    LOG_ERR("SERIES", "Cannot read %s", CACHE_PATH);
    return false;
  }
  nameHashes.reset();
  nameOffsets.reset();

  // Rank the names by their folded form, then order the rows by rank. The
  // rank array is reused for the sort order first.
  auto ranks = makeUniqueNoThrow<uint16_t[]>(nameCount);
  auto order = makeUniqueNoThrow<uint16_t[]>(nameCount);
  if (!ranks || !order) {
    LOG_ERR("SERIES", "Cannot allocate the series order");
    return false;
  }
  const char* text = nameText.get();
  const uint32_t* starts = nameStart.get();
  for (uint16_t i = 0; i < nameCount; i++) order[i] = i;
  std::sort(order.get(), order.get() + nameCount, [text, starts](const uint16_t a, const uint16_t b) {
    const char* nameA = text + starts[a];
    const char* nameB = text + starts[b];
    const std::string foldA = library::fold(nameA);
    const std::string foldB = library::fold(nameB);
    return foldA != foldB ? foldA < foldB : strcmp(nameA, nameB) < 0;
  });
  for (uint16_t r = 0; r < nameCount; r++) ranks[order[r]] = r;

  std::sort(rows.get(), rows.get() + filled, [&ranks](const SeriesRow& a, const SeriesRow& b) {
    if (a.seriesId != b.seriesId) return ranks[a.seriesId] < ranks[b.seriesId];
    const bool aKnown = !std::isnan(a.position);
    const bool bKnown = !std::isnan(b.position);
    if (aKnown != bKnown) return aKnown;
    if (aKnown && a.position != b.position) return a.position < b.position;
    return a.ordinal < b.ordinal;
  });

  out.rows = std::move(rows);
  out.count = filled;
  out.nameText = std::move(nameText);
  out.nameStart = std::move(nameStart);
  out.nameCount = nameCount;
  return true;
}

}  // namespace shelves
