#include "SleepHighlight.h"

#include <HalStorage.h>
#include <Logging.h>
#include <Serialization.h>
#include <Utf8.h>

#include <algorithm>
#include <cstring>

#include "ClippingStore.h"

namespace sleepHighlight {
namespace {
constexpr char CLIPPINGS_DIR[] = "/.crosspoint/clippings";

// The store layout written by ClippingStore::writeToFile and read by
// ClippingStore::readFromFile; test/sleep_highlight checks the two agree.
constexpr uint8_t LEGACY_VERSION = 1;
constexpr uint8_t LAYOUT_VERSION = 3;
constexpr uint8_t VERSION = 4;
constexpr size_t HEADER_STRING_MAX = CLIPPING_TEXT_MAX;
// Eight uint16_t fields come before the timestamp.
constexpr size_t TIMESTAMP_AT = 8 * sizeof(uint16_t);
constexpr size_t BASE_RECORD = TIMESTAMP_AT + sizeof(uint32_t);
constexpr size_t LAYOUT_FIELDS = sizeof(uint32_t);
constexpr size_t SYNC_FIELDS = 2 * sizeof(uint32_t) + sizeof(uint64_t) + sizeof(bool) + sizeof(Clipping::id);
constexpr size_t MAX_FIXED_RECORD = BASE_RECORD + LAYOUT_FIELDS + SYNC_FIELDS + sizeof(Clipping::chapterTitle);

size_t fixedRecordBytes(const uint8_t version) {
  return BASE_RECORD + (version >= LAYOUT_VERSION ? LAYOUT_FIELDS : 0) + (version >= VERSION ? SYNC_FIELDS : 0) +
         sizeof(Clipping::chapterTitle);
}

bool isStoreName(const char* name) {
  const size_t length = strlen(name);
  return length > 9 && strncmp(name, "epub_", 5) == 0 && strcmp(name + length - 4, ".bin") == 0;
}

bool skipString(HalFile& f) {
  uint32_t length = 0;
  return serialization::tryReadPod(f, length) && length <= HEADER_STRING_MAX && f.available() >= 0 &&
         length <= static_cast<uint32_t>(f.available()) && (length == 0 || f.seekCur(length));
}

bool readCount(HalFile& f, uint8_t& version, uint16_t& count) {
  return serialization::tryReadPod(f, version) && version >= LEGACY_VERSION && version <= VERSION &&
         serialization::tryReadPod(f, count) && count <= CLIPPING_MAX_PER_BOOK;
}

// Leaves `f` at the first record.
bool readHeader(HalFile& f, uint8_t& version, uint16_t& count) {
  return readCount(f, version, count) && skipString(f) && skipString(f) && skipString(f);
}

struct Record {
  uint32_t timestamp = 0;
  uint32_t textOffset = 0;
  uint16_t textLength = 0;
};

// Leaves `f` at the next record.
bool readRecord(HalFile& f, const uint8_t version, Record& record) {
  uint8_t fixed[MAX_FIXED_RECORD];
  const size_t fixedBytes = fixedRecordBytes(version);
  if (f.read(fixed, fixedBytes) != static_cast<int>(fixedBytes)) return false;
  memcpy(&record.timestamp, fixed + TIMESTAMP_AT, sizeof(record.timestamp));
  uint32_t length = 0;
  if (version == LEGACY_VERSION) {
    if (!serialization::tryReadPod(f, length)) return false;
  } else {
    uint16_t shortLength = 0;
    if (!serialization::tryReadPod(f, shortLength) || shortLength > CLIPPING_TEXT_MAX) return false;
    length = shortLength;
  }
  record.textOffset = static_cast<uint32_t>(f.position());
  record.textLength = static_cast<uint16_t>(std::min<uint32_t>(length, CLIPPING_TEXT_MAX));
  return f.available() >= 0 && length <= static_cast<uint32_t>(f.available()) && (length == 0 || f.seekCur(length));
}

struct Choice {
  std::string path;
  uint32_t textOffset = 0;
  uint16_t textLength = 0;
};

// Calls visit(path) for each clipping store; stops early when it returns false.
template <typename Visit>
void forEachStore(Visit&& visit) {
  HalFile dir = Storage.open(CLIPPINGS_DIR);
  if (!dir || !dir.isDirectory()) return;
  char name[64];
  for (HalFile entry = dir.openNextFile(); entry; entry = dir.openNextFile()) {
    const size_t length = entry.getName(name, sizeof(name));
    const bool store = !entry.isDirectory() && length > 0 && length < sizeof(name) && isStoreName(name);
    entry.close();
    if (store && !visit(std::string(CLIPPINGS_DIR) + "/" + name)) return;
  }
}

bool pickLatest(Choice& choice) {
  bool found = false;
  uint32_t bestTime = 0;
  uint32_t bestMtime = 0;
  uint16_t bestIndex = 0;
  forEachStore([&](const std::string& path) {
    HalFile f;
    if (!Storage.openFileForRead("SLH", path, f)) return true;
    const uint32_t mtime = f.modificationTime();
    uint8_t version = 0;
    uint16_t count = 0;
    if (!readHeader(f, version, count)) return true;
    for (uint16_t i = 0; i < count; ++i) {
      Record record;
      if (!readRecord(f, version, record)) break;
      if (record.textLength == 0) continue;
      const bool newer =
          !found || record.timestamp > bestTime ||
          (record.timestamp == bestTime && (mtime > bestMtime || (mtime == bestMtime && i >= bestIndex)));
      if (!newer) continue;
      found = true;
      bestTime = record.timestamp;
      bestMtime = mtime;
      bestIndex = i;
      choice = {path, record.textOffset, record.textLength};
    }
    return true;
  });
  return found;
}

bool pickRandom(const uint32_t randomValue, Choice& choice) {
  uint32_t total = 0;
  forEachStore([&](const std::string& path) {
    HalFile f;
    uint8_t version = 0;
    uint16_t count = 0;
    if (Storage.openFileForRead("SLH", path, f) && readCount(f, version, count)) total += count;
    return true;
  });
  if (total == 0) return false;

  // The clipping at `target`, or the next one with text in the same store.
  uint32_t target = randomValue % total;
  bool found = false;
  forEachStore([&](const std::string& path) {
    HalFile f;
    uint8_t version = 0;
    uint16_t count = 0;
    if (!Storage.openFileForRead("SLH", path, f) || !readCount(f, version, count)) return true;
    if (target >= count) {
      target -= count;
      return true;
    }
    f.seekSet(0);
    if (!readHeader(f, version, count)) return false;
    Choice first;
    for (uint16_t i = 0; i < count; ++i) {
      Record record;
      if (!readRecord(f, version, record)) break;
      if (record.textLength == 0) continue;
      if (first.path.empty()) first = {path, record.textOffset, record.textLength};
      if (i >= target) {
        choice = {path, record.textOffset, record.textLength};
        found = true;
        return false;
      }
    }
    // Nothing with text after the target: wrap to the store's first one.
    if (!first.path.empty()) {
      choice = std::move(first);
      found = true;
    }
    return false;
  });
  return found;
}

// Reads a header string, keeping at most `limit` bytes cut at a character boundary.
bool readName(HalFile& f, std::string& out, const size_t limit) {
  uint32_t length = 0;
  if (!serialization::tryReadPod(f, length) || length > HEADER_STRING_MAX || f.available() < 0 ||
      length > static_cast<uint32_t>(f.available())) {
    return false;
  }
  const size_t kept = std::min<size_t>(length, limit);
  out.resize(kept);
  if (kept > 0 && f.read(&out[0], kept) != static_cast<int>(kept)) return false;
  out.resize(utf8SafeTruncateBuffer(out.data(), static_cast<int>(kept)));
  return length == kept || f.seekCur(length - kept);
}

// "Title.epub" from "/Books/Title.epub", without the extension.
std::string fileTitle(const std::string& path) {
  const size_t slash = path.find_last_of('/');
  std::string name = slash == std::string::npos ? path : path.substr(slash + 1);
  const size_t dot = name.find_last_of('.');
  if (dot != std::string::npos && dot > 0) name.resize(dot);
  return name;
}

// Folds whitespace runs to one space and trims both ends.
void foldWhitespace(std::string& text) {
  size_t out = 0;
  bool pendingSpace = false;
  for (const char c : text) {
    if (c == ' ' || c == '\n' || c == '\r' || c == '\t') {
      pendingSpace = out > 0;
      continue;
    }
    if (pendingSpace) text[out++] = ' ';
    pendingSpace = false;
    text[out++] = c;
  }
  text.resize(out);
}

bool readChoice(const Choice& choice, Highlight& out) {
  HalFile f;
  if (!Storage.openFileForRead("SLH", choice.path, f)) return false;
  uint8_t version = 0;
  uint16_t count = 0;
  std::string path;
  if (!readCount(f, version, count) || !readName(f, out.title, TITLE_MAX) || !readName(f, out.author, TITLE_MAX) ||
      !readName(f, path, 2 * TITLE_MAX)) {
    return false;
  }
  if (out.title.empty()) out.title = fileTitle(path);

  const size_t kept = std::min<size_t>(choice.textLength, TEXT_MAX);
  out.text.resize(kept);
  if (!f.seek(choice.textOffset) || f.read(&out.text[0], kept) != static_cast<int>(kept)) return false;
  out.text.resize(utf8SafeTruncateBuffer(out.text.data(), static_cast<int>(kept)));
  foldWhitespace(out.text);
  if (out.text.empty()) return false;
  if (kept < choice.textLength) out.text += "\xe2\x80\xa6";
  return true;
}
}  // namespace

bool pick(const Order order, const uint32_t randomValue, Highlight& out) {
  out = {};
  Choice choice;
  // A random pick that lands in a damaged store falls back to the latest clipping.
  const bool found = (order == Order::Random && pickRandom(randomValue, choice)) || pickLatest(choice);
  if (!found) return false;
  if (readChoice(choice, out)) return true;
  LOG_ERR("SLH", "Could not read highlight from %s", choice.path.c_str());
  out = {};
  return false;
}
}  // namespace sleepHighlight
