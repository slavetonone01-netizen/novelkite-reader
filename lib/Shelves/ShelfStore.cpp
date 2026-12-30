#include "ShelfStore.h"

#include <Fnv1a.h>
#include <HalStorage.h>
#include <Logging.h>
#include <Memory.h>

#include <algorithm>
#include <cstring>

namespace shelves {
namespace {

constexpr char STORE_DIR[] = "/.crosspoint";
constexpr char STORE_PATH[] = "/.crosspoint/shelves.jsonl";
constexpr char STORE_BACKUP_PATH[] = "/.crosspoint/shelves.jsonl.bak";  // left by replaceFile on a power cut
constexpr char STORE_TMP_PATH[] = "/.crosspoint/shelves.tmp";

// Reads a file one line at a time through a small fixed buffer.
class LineReader {
 public:
  explicit LineReader(HalFile& file) : file(file) {}

  // False at the end of the file or on a read error (see failed()). A line
  // longer than SHELF_MAX_LINE comes back empty with `tooLong` set.
  bool next(std::string& line, bool& tooLong) {
    line.clear();
    tooLong = false;
    bool any = false;
    while (true) {
      if (pos == len) {
        const int got = file.read(buffer, sizeof(buffer));
        if (got < 0) {
          readError = true;
          return false;
        }
        if (got == 0) return any;
        pos = 0;
        len = static_cast<size_t>(got);
      }
      any = true;
      const char* start = buffer + pos;
      const auto* newline = static_cast<const char*>(memchr(start, '\n', len - pos));
      const size_t take = newline ? static_cast<size_t>(newline - start) : len - pos;
      if (!tooLong) {
        if (line.size() + take > SHELF_MAX_LINE) {
          tooLong = true;
          line.clear();
        } else {
          line.append(start, take);
        }
      }
      pos += take;
      if (newline) {
        pos++;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        return true;
      }
    }
  }

  bool failed() const { return readError; }

 private:
  HalFile& file;
  char buffer[256];
  size_t pos = 0;
  size_t len = 0;
  bool readError = false;
};

bool openStoreForRead(HalFile& file) {
  if (Storage.exists(STORE_PATH)) return Storage.openFileForRead("SHELF", STORE_PATH, file);
  if (Storage.exists(STORE_BACKUP_PATH)) return Storage.openFileForRead("SHELF", STORE_BACKUP_PATH, file);
  return false;
}

// What a rewrite does with one existing line.
enum class LineAction : uint8_t { Keep, Drop, Replace };
// `entry` is null for a line that is not a valid entry. On Replace, the
// callback writes the new line into `replacement`.
using LineEditor = LineAction (*)(const ShelfEntry* entry, std::string& replacement, void* context);
// Runs after the last line; may append lines to `tail`.
using TailWriter = void (*)(std::string& tail, void* context);

bool writeAll(HalFile& file, const std::string& text) {
  return text.empty() || file.write(reinterpret_cast<const uint8_t*>(text.data()), text.size()) == text.size();
}

// Copies the store through `edit` into a temporary file, appends `tail`, and
// moves the result into place. Any read or write error leaves the store as it was.
bool rewriteStore(LineEditor edit, TailWriter tail, void* context) {
  Storage.mkdir(STORE_DIR);
  HalFile source;
  const bool haveSource = openStoreForRead(source);

  HalFile out;
  if (!Storage.openFileForWrite("SHELF", STORE_TMP_PATH, out)) {
    LOG_ERR("SHELF", "Cannot create %s", STORE_TMP_PATH);
    if (haveSource) source.close();
    return false;
  }

  std::string line;
  std::string replacement;
  formatHeader(line);
  line.push_back('\n');
  bool ok = writeAll(out, line);

  if (haveSource) {
    LineReader reader(source);
    bool tooLong = false;
    bool first = true;
    ShelfEntry entry;
    while (ok && reader.next(line, tooLong)) {
      if (first) {
        first = false;
        int version = 0;
        if (!tooLong && parseHeader(line, version)) {
          if (version > SHELF_FORMAT_VERSION) {
            LOG_ERR("SHELF", "Store version %d is newer than %d; not changing it", version, SHELF_FORMAT_VERSION);
            ok = false;
          }
          continue;
        }
      }
      if (tooLong) {
        LOG_ERR("SHELF", "Dropping a store line over %u bytes", static_cast<unsigned>(SHELF_MAX_LINE));
        continue;
      }
      if (line.empty()) continue;
      const bool parsed = parseEntry(line, entry);
      replacement.clear();
      switch (edit(parsed ? &entry : nullptr, replacement, context)) {
        case LineAction::Keep:
          // Kept byte for byte, so fields from a newer version survive.
          line.push_back('\n');
          ok = writeAll(out, line);
          break;
        case LineAction::Replace:
          replacement.push_back('\n');
          ok = writeAll(out, replacement);
          break;
        case LineAction::Drop:
          break;
      }
    }
    if (reader.failed()) {
      LOG_ERR("SHELF", "Cannot read the shelf store");
      ok = false;
    }
    source.close();
  }

  if (ok && tail) {
    line.clear();
    tail(line, context);
    ok = writeAll(out, line);
  }
  const bool closed = out.close();
  if (!ok || !closed) {
    if (ok) LOG_ERR("SHELF", "Cannot write %s", STORE_TMP_PATH);
    Storage.remove(STORE_TMP_PATH);
    return false;
  }
  if (!Storage.replaceFile(STORE_TMP_PATH, STORE_PATH)) {
    LOG_ERR("SHELF", "Cannot replace %s", STORE_PATH);
    Storage.remove(STORE_TMP_PATH);
    return false;
  }
  return true;
}

// --- one book's entry -------------------------------------------------------

using EntryChange = void (*)(ShelfEntry& entry, const void* value, int64_t now);

struct UpdateContext {
  const std::string* path;
  uint32_t size;
  const DocId* doc;
  int64_t now;
  EntryChange change;
  const void* value;
  ShelfEntry current;
  bool found;
};

// Every line of the book is dropped and one merged line is appended, so the
// file stays in the order books were last changed.
LineAction dropBookLines(const ShelfEntry* entry, std::string&, void* context) {
  auto* update = static_cast<UpdateContext*>(context);
  if (!entry || entry->path != *update->path) return LineAction::Keep;
  update->current = update->found ? mergeEntries(*entry, update->current) : *entry;
  update->found = true;
  return LineAction::Drop;
}

void appendUpdatedEntry(std::string& tail, void* context) {
  auto* update = static_cast<UpdateContext*>(context);
  ShelfEntry& entry = update->current;
  if (!update->found) entry.path = *update->path;
  // 0 means "not known now": keep what is stored.
  if (update->size != 0) entry.size = update->size;
  if (update->doc->atSize != 0) {
    entry.doc = update->doc->id;
    entry.docSize = update->doc->atSize;
  }
  entry.missing = false;
  if (update->change) update->change(entry, update->value, update->now);
  formatEntry(entry, tail);
  tail.push_back('\n');
}

bool updateEntry(const std::string& path, const uint32_t size, const DocId& doc, const int64_t now, EntryChange change,
                 const void* value) {
  if (path.empty()) return false;
  UpdateContext context{&path, size, &doc, now, change, value, ShelfEntry{}, false};
  return rewriteStore(dropBookLines, appendUpdatedEntry, &context);
}

void applyStatus(ShelfEntry& entry, const void* value, const int64_t now) {
  entry.status = *static_cast<const ReadStatus*>(value);
  entry.statusUpdated = now;
}

void applyFavorite(ShelfEntry& entry, const void* value, const int64_t now) {
  entry.favorite = *static_cast<const bool*>(value);
  entry.favoriteUpdated = now;
}

// --- moves ------------------------------------------------------------------

struct MoveContext {
  const std::string* from;
  const std::string* to;
};

// Device moves refuse an existing target, so a line already at the target
// describes a file that is gone; it is dropped rather than left as a second
// line for the moved book.
LineAction movePaths(const ShelfEntry* entry, std::string& replacement, void* context) {
  const auto* move = static_cast<MoveContext*>(context);
  if (!entry) return LineAction::Keep;
  if (!pathHasPrefix(entry->path, *move->from)) {
    return pathHasPrefix(entry->path, *move->to) ? LineAction::Drop : LineAction::Keep;
  }
  ShelfEntry moved = *entry;
  moved.path = *move->to + entry->path.substr(move->from->size());
  formatEntry(moved, replacement);
  return LineAction::Replace;
}

// Relinked entries and any entry already at their new path are taken out and
// written back merged, one line per book.
struct RelinkContext {
  const Relink* links;
  size_t count;
  ShelfEntry* moved;     // per link: the entry found at the old path
  ShelfEntry* existing;  // per link: an entry already at the new path
};

LineAction relinkPaths(const ShelfEntry* entry, std::string&, void* context) {
  auto* relinks = static_cast<RelinkContext*>(context);
  if (!entry) return LineAction::Keep;
  const uint64_t hash = fnv1a::hash64(entry->path.data(), entry->path.size());
  for (size_t i = 0; i < relinks->count; i++) {
    const Relink& link = relinks->links[i];
    ShelfEntry* slot = nullptr;
    if (link.oldPathHash == hash) slot = &relinks->moved[i];
    if (entry->path == link.newPath) slot = &relinks->existing[i];
    if (!slot) continue;
    *slot = slot->path.empty() ? *entry : mergeEntries(*entry, *slot);
    return LineAction::Drop;
  }
  return LineAction::Keep;
}

void appendRelinked(std::string& tail, void* context) {
  const auto* relinks = static_cast<RelinkContext*>(context);
  for (size_t i = 0; i < relinks->count; i++) {
    const ShelfEntry& moved = relinks->moved[i];
    const ShelfEntry& existing = relinks->existing[i];
    if (moved.path.empty() && existing.path.empty()) continue;
    ShelfEntry merged = moved.path.empty() ? existing : existing.path.empty() ? moved : mergeEntries(moved, existing);
    merged.path = relinks->links[i].newPath;
    formatEntry(merged, tail);
    tail.push_back('\n');
  }
}

// --- listing fixups --------------------------------------------------------

struct FixupContext {
  const Fixup* fixups;  // sorted by path hash
  size_t count;
};

LineAction fixupPaths(const ShelfEntry* entry, std::string& replacement, void* context) {
  const auto* fix = static_cast<FixupContext*>(context);
  if (!entry) return LineAction::Keep;
  const uint64_t hash = fnv1a::hash64(entry->path.data(), entry->path.size());
  const Fixup* end = fix->fixups + fix->count;
  const Fixup* it =
      std::lower_bound(fix->fixups, end, hash, [](const Fixup& f, const uint64_t h) { return f.pathHash < h; });
  if (it == end || it->pathHash != hash) return LineAction::Keep;
  ShelfEntry fixed = *entry;
  if (it->size != 0) fixed.size = it->size;
  fixed.missing = it->missing;
  if (fixed.size == entry->size && fixed.missing == entry->missing) return LineAction::Keep;
  formatEntry(fixed, replacement);
  return LineAction::Replace;
}

struct FindContext {
  const std::string* path;
  ShelfEntry* out;
  bool found;
};

bool keepLatest(const ShelfEntry& entry, void* context) {
  auto* find = static_cast<FindContext*>(context);
  if (entry.path == *find->path) {
    *find->out = entry;
    find->found = true;
  }
  return true;
}

}  // namespace

const char* shelfStorePath() { return STORE_PATH; }

bool forEachEntry(EntryVisitor visit, void* context) {
  if (!Storage.exists(STORE_PATH) && !Storage.exists(STORE_BACKUP_PATH)) return true;
  HalFile file;
  if (!openStoreForRead(file)) {
    LOG_ERR("SHELF", "Cannot open the shelf store");
    return false;
  }
  LineReader reader(file);
  std::string line;
  bool tooLong = false;
  bool first = true;
  ShelfEntry entry;
  while (reader.next(line, tooLong)) {
    if (tooLong || line.empty()) continue;
    if (first) {
      first = false;
      int version = 0;
      if (parseHeader(line, version)) continue;
    }
    if (parseEntry(line, entry) && !visit(entry, context)) break;
  }
  file.close();
  if (reader.failed()) {
    LOG_ERR("SHELF", "Cannot read the shelf store");
    return false;
  }
  return true;
}

bool findEntry(const std::string& path, ShelfEntry& out) {
  FindContext context{&path, &out, false};
  return forEachEntry(keepLatest, &context) && context.found;
}

bool setStatus(const std::string& path, const uint32_t size, const DocId& doc, const ReadStatus status,
               const int64_t now) {
  return updateEntry(path, size, doc, now, applyStatus, &status);
}

bool setFavorite(const std::string& path, const uint32_t size, const DocId& doc, const bool favorite,
                 const int64_t now) {
  return updateEntry(path, size, doc, now, applyFavorite, &favorite);
}

bool moveBook(const std::string& from, const std::string& to) {
  if (from.empty() || to.empty() || from == to) return false;
  // Most moves touch neither a marked book nor a marked target; skip the rewrite then.
  struct Probe {
    const std::string* from;
    const std::string* to;
    bool hit;
  } probe{&from, &to, false};
  if (!forEachEntry(
          [](const ShelfEntry& entry, void* context) {
            auto* p = static_cast<Probe*>(context);
            p->hit = pathHasPrefix(entry.path, *p->from) || pathHasPrefix(entry.path, *p->to);
            return !p->hit;
          },
          &probe) ||
      !probe.hit) {
    return false;
  }
  MoveContext context{&from, &to};
  return rewriteStore(movePaths, nullptr, &context);
}

bool relink(const Relink* links, const size_t count) {
  if (!links || count == 0) return false;
  auto moved = makeUniqueNoThrow<ShelfEntry[]>(count);
  auto existing = makeUniqueNoThrow<ShelfEntry[]>(count);
  if (!moved || !existing) {
    LOG_ERR("SHELF", "Cannot allocate %u relinks", static_cast<unsigned>(count));
    return false;
  }
  RelinkContext context{links, count, moved.get(), existing.get()};
  return rewriteStore(relinkPaths, appendRelinked, &context);
}

bool applyFixups(Fixup* fixups, const size_t count) {
  if (!fixups || count == 0) return false;
  std::sort(fixups, fixups + count, [](const Fixup& a, const Fixup& b) { return a.pathHash < b.pathHash; });
  FixupContext context{fixups, count};
  return rewriteStore(fixupPaths, nullptr, &context);
}

bool noteSession(const std::string& path, const uint32_t size, DocReader readDoc, const uint16_t pagesRead,
                 const uint16_t maxProgressBp, const int64_t now) {
  // A session that turned no page (opening a book to look at it) changes nothing.
  if (pagesRead == 0) return false;
  ShelfEntry entry;
  const bool known = findEntry(path, entry);
  DocId doc;
  if (readDoc && needsDoc(known ? &entry : nullptr, size)) doc = {readDoc(path), size};
  const ReadStatus current = known ? entry.status : ReadStatus::None;
  ReadStatus next = current;
  if (maxProgressBp >= FINISHED_PROGRESS_BP) {
    next = ReadStatus::Finished;
  } else if (current == ReadStatus::None || current == ReadStatus::WantToRead) {
    next = ReadStatus::Reading;
  }
  if (next != current) return setStatus(path, size, doc, next, now);
  // Otherwise write only to record a new size or a doc attempt.
  const bool fresher = known && ((size != 0 && size != entry.size) || doc.atSize != 0);
  return fresher && updateEntry(path, size, doc, now, nullptr, nullptr);
}

}  // namespace shelves
