#include "ShelfQuery.h"

#include <Fnv1a.h>
#include <Logging.h>
#include <Memory.h>

#include <algorithm>

#include "ShelfStore.h"

namespace shelves {
namespace {

// Relinks written per listing; the rest follow the next time the shelf opens.
constexpr size_t MAX_RELINKS = 16;
constexpr uint16_t NO_ORDINAL = 0xFFFF;

struct Member {
  uint64_t pathHash;
  uint32_t size;
  uint32_t nameHash;   // basename, for finding a moved copy
  uint32_t line;       // entry number in the store; the last line of a path wins
  uint32_t foundSize;  // size of the index record found by path
  uint16_t matched;    // index ordinal found by path, or NO_ORDINAL
  uint16_t moved;      // index ordinal with the same name and size elsewhere
  bool flagged;        // stored as missing: left out of the path-only search
  bool dropped;        // a later line for the path takes the book off the shelf
};

bool onShelf(const ShelfEntry& entry, const Shelf shelf) {
  switch (shelf) {
    case Shelf::Favorites:
      return entry.favorite;
    case Shelf::WantToRead:
      return entry.status == ReadStatus::WantToRead;
    case Shelf::Reading:
      return entry.status == ReadStatus::Reading;
    case Shelf::Finished:
      return entry.status == ReadStatus::Finished;
  }
  return false;
}

uint32_t nameHashOf(const std::string& path) {
  const size_t slash = path.find_last_of('/');
  const size_t start = slash == std::string::npos ? 0 : slash + 1;
  return fnv1a::hash(path.data() + start, path.size() - start);
}

uint64_t pathHashOf(const std::string& path) { return fnv1a::hash64(path.data(), path.size()); }

bool byHash(const Member& a, const Member& b) { return a.pathHash < b.pathHash; }
bool bySize(const Member& a, const Member& b) { return a.size < b.size; }

struct CollectContext {
  Shelf shelf;
  Member* members;  // null while counting
  uint16_t count;
  uint32_t line;
  bool overflow;
};

bool collectMember(const ShelfEntry& entry, void* context) {
  auto* collect = static_cast<CollectContext*>(context);
  const uint32_t line = collect->line++;
  if (!onShelf(entry, collect->shelf)) return true;
  if (collect->count == UINT16_MAX) {
    collect->overflow = true;
    return false;
  }
  if (collect->members) {
    collect->members[collect->count] = {
        pathHashOf(entry.path), entry.size, nameHashOf(entry.path), line, 0, NO_ORDINAL, NO_ORDINAL,
        entry.missing,          false};
  }
  collect->count++;
  return true;
}

struct LatestContext {
  Shelf shelf;
  Member* members;  // sorted by path hash
  uint16_t count;
  uint32_t line;
};

// Applies lines that come after a member's own line: the last line per path
// decides whether the book is on the shelf.
bool applyLaterLines(const ShelfEntry& entry, void* context) {
  auto* latest = static_cast<LatestContext*>(context);
  const uint32_t line = latest->line++;
  Member key{};
  key.pathHash = pathHashOf(entry.path);
  Member* end = latest->members + latest->count;
  Member* m = std::lower_bound(latest->members, end, key, byHash);
  if (m == end || m->pathHash != key.pathHash || line <= m->line) return true;
  m->line = line;
  m->dropped = !onShelf(entry, latest->shelf);
  if (!m->dropped) {
    m->size = entry.size;
    m->nameHash = nameHashOf(entry.path);
    m->flagged = entry.missing;
  }
  return true;
}

}  // namespace

bool collectShelf(const Shelf shelf, BookSource& source, std::unique_ptr<uint16_t[]>& rows, uint16_t& count) {
  rows.reset();
  count = 0;

  // Count, then fill one exact allocation.
  CollectContext context{shelf, nullptr, 0, 0, false};
  if (!forEachEntry(collectMember, &context)) return false;
  if (context.overflow) return false;
  const uint16_t memberCount = context.count;
  if (memberCount == 0) return true;

  auto members = makeUniqueNoThrow<Member[]>(memberCount);
  auto result = makeUniqueNoThrow<uint16_t[]>(memberCount);
  if (!members || !result) {
    LOG_ERR("SHELF", "Cannot allocate %u bytes for a shelf",
            static_cast<unsigned>(memberCount * (sizeof(Member) + sizeof(uint16_t))));
    return false;
  }
  context = CollectContext{shelf, members.get(), 0, 0, false};
  if (!forEachEntry(collectMember, &context)) return false;
  uint16_t filled = std::min(context.count, memberCount);

  // One member per path, decided by the path's last line in the store.
  std::sort(members.get(), members.get() + filled, [](const Member& a, const Member& b) {
    return a.pathHash != b.pathHash ? a.pathHash < b.pathHash : a.line > b.line;
  });
  filled =
      static_cast<uint16_t>(std::unique(members.get(), members.get() + filled,
                                        [](const Member& a, const Member& b) { return a.pathHash == b.pathHash; }) -
                            members.get());
  LatestContext latest{shelf, members.get(), filled, 0};
  if (!forEachEntry(applyLaterLines, &latest)) return false;
  filled = static_cast<uint16_t>(
      std::remove_if(members.get(), members.get() + filled, [](const Member& m) { return m.dropped; }) - members.get());
  if (filled == 0) return true;
  std::sort(members.get(), members.get() + filled, bySize);

  // Pass 1 over the index. The size check needs only the record; the path
  // hash and name are read for the few books whose size is on the shelf.
  Member* const begin = members.get();
  Member* const end = begin + filled;
  std::string name;
  const uint16_t books = source.bookCount();
  for (uint16_t ordinal = 0; ordinal < books; ordinal++) {
    uint32_t size = 0;
    if (!source.fileSize(ordinal, size)) continue;
    Member key{};
    key.size = size;
    Member* first = std::lower_bound(begin, end, key, bySize);
    if (first == end || first->size != size) continue;
    uint64_t hash = 0;
    if (!source.pathHash(ordinal, hash)) continue;
    bool hit = false;
    for (Member* m = first; m != end && m->size == size; m++) {
      if (m->pathHash == hash) {
        m->matched = ordinal;
        m->foundSize = size;
        hit = true;
      }
    }
    if (hit) continue;
    bool nameRead = false;
    uint32_t nameHash = 0;
    for (Member* m = first; m != end && m->size == size; m++) {
      if (m->moved != NO_ORDINAL) continue;
      if (!nameRead) {
        if (!source.fileName(ordinal, name)) break;
        nameHash = fnv1a::hash(name.data(), name.size());
        nameRead = true;
      }
      if (m->nameHash == nameHash) {
        m->moved = ordinal;
        break;
      }
    }
  }

  // Pass 2 looks for the books still missing by path alone: a file may have
  // changed size at the same path (a re-sent book). It reads each record's
  // path hash, so it stops once nothing is missing, and books it did not find
  // are stored as missing and left out until they are found again (pass 1 still
  // checks them by size) or marked again.
  auto searching = [](const Member& m) { return m.matched == NO_ORDINAL && !m.flagged; };
  uint16_t stillMissing = static_cast<uint16_t>(std::count_if(begin, end, searching));
  const bool fullSearch = stillMissing > 0;
  if (fullSearch) {
    std::sort(begin, end, byHash);
    for (uint16_t ordinal = 0; ordinal < books && stillMissing > 0; ordinal++) {
      uint32_t size = 0;
      uint64_t hash = 0;
      if (!source.fileSize(ordinal, size) || !source.pathHash(ordinal, hash)) continue;
      Member key{};
      key.pathHash = hash;
      Member* m = std::lower_bound(begin, end, key, byHash);
      if (m != end && m->pathHash == hash && searching(*m)) {
        m->matched = ordinal;
        m->foundSize = size;
        stillMissing--;
      }
    }
  }

  Relink relinks[MAX_RELINKS];
  size_t relinkCount = 0;
  auto fixups = makeUniqueNoThrow<Fixup[]>(filled);
  size_t fixupCount = 0;
  uint16_t resultCount = 0;
  for (Member* m = begin; m != end; m++) {
    if (m->matched != NO_ORDINAL) {
      result[resultCount++] = m->matched;
      // Store the new size so pass 1 finds it next time, and clear the flag.
      if (fixups && (m->flagged || m->foundSize != m->size)) fixups[fixupCount++] = {m->pathHash, m->foundSize, false};
    } else if (m->moved != NO_ORDINAL) {
      result[resultCount++] = m->moved;
      if (relinkCount < MAX_RELINKS && source.path(m->moved, relinks[relinkCount].newPath)) {
        relinks[relinkCount++].oldPathHash = m->pathHash;
      }
    } else if (fixups && fullSearch && !m->flagged && stillMissing > 0) {
      fixups[fixupCount++] = {m->pathHash, 0, true};
    }
  }
  std::sort(result.get(), result.get() + resultCount);
  resultCount = static_cast<uint16_t>(std::unique(result.get(), result.get() + resultCount) - result.get());
  if (relinkCount > 0 && !relink(relinks, relinkCount)) LOG_ERR("SHELF", "Cannot relink moved books");
  if (fixupCount > 0 && !applyFixups(fixups.get(), fixupCount)) LOG_ERR("SHELF", "Cannot store shelf fixups");

  rows = std::move(result);
  count = resultCount;
  return true;
}

}  // namespace shelves
