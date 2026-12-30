#pragma once

// Favorite and read status per book, kept in /.crosspoint/shelves.jsonl.
//
// Nothing is held in memory: every call streams the file a line at a time, and
// a change copies it once into a temporary file that replaces the old one, so
// a power cut leaves either the old or the new file. Entries are keyed by the
// book's full path; rename and move flows call moveBook(), and the Library
// relinks a book moved on a computer by its file name and size.

#include <cstdint>
#include <string>

#include "ShelfFormat.h"

namespace shelves {

const char* shelfStorePath();

// Called for each entry in file order. A path can appear more than once (a
// sync client may append); the last line wins. Return false to stop.
// A missing store is empty, not an error.
using EntryVisitor = bool (*)(const ShelfEntry& entry, void* context);
bool forEachEntry(EntryVisitor visit, void* context);

// Latest entry for `path`; false when the book has none or the file cannot be read.
bool findEntry(const std::string& path, ShelfEntry& out);

// The result of computing a book's doc id. `atSize` is the file size it was
// computed at, 0 when no attempt was made; an empty `id` with a nonzero
// `atSize` records a failed attempt, so it is not retried at that size.
struct DocId {
  std::string id;
  uint32_t atSize = 0;
};

// Whether a doc id should be computed for a book of `size` (entry may be null).
inline bool needsDoc(const ShelfEntry* entry, const uint32_t size) {
  return size != 0 && (!entry || entry->docSize != size);
}

// `size` 0 keeps the stored size; a DocId with atSize 0 keeps the stored id.
bool setStatus(const std::string& path, uint32_t size, const DocId& doc, ReadStatus status, int64_t now);
bool setFavorite(const std::string& path, uint32_t size, const DocId& doc, bool favorite, int64_t now);

// Re-keys the book at `from`, or every book inside the folder `from`. A line
// already at the destination is dropped, also when the source has none:
// either the target was a file since gone, or it has just been overwritten.
bool moveBook(const std::string& from, const std::string& to);

// Points the entry whose path hashes to oldPathHash (library::clixPathHash) at
// newPath, merged with any entry already there.
struct Relink {
  uint64_t oldPathHash;
  std::string newPath;
};
bool relink(const Relink* links, size_t count);

// Size and missing-flag updates from a shelf listing, by path hash.
struct Fixup {
  uint64_t pathHash;
  uint32_t size;  // 0 keeps the stored size
  bool missing;
};
// Sorts `fixups` by path hash and applies them in one rewrite.
bool applyFixups(Fixup* fixups, size_t count);

// Status from a finished reading session: a book being read becomes Reading,
// and one read to the end becomes Finished. A Finished book stays Finished.
// Also records a changed size or a new doc id for a marked book. Reads the
// store once; `readDoc` runs only when needsDoc() says so.
inline constexpr uint16_t FINISHED_PROGRESS_BP = 9900;
using DocReader = std::string (*)(const std::string& path);
bool noteSession(const std::string& path, uint32_t size, DocReader readDoc, uint16_t pagesRead, uint16_t maxProgressBp,
                 int64_t now);

}  // namespace shelves
