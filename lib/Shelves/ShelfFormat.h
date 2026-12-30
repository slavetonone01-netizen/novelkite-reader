#pragma once

// Text format of the shelf store (/.crosspoint/shelves.jsonl): one JSON object
// per line, so the device can stream it a line at a time and a sync client can
// read it with any JSON parser. Layout and rules: docs/file-formats.md#shelves.
//
// Pure functions with no hardware access, host-tested in test/shelf_store.

#include <cstdint>
#include <string>
#include <string_view>

namespace shelves {

inline constexpr char SHELF_FORMAT_NAME[] = "novelkite-shelves";
// A file with a higher version is read but never rewritten, so an older
// firmware cannot drop fields it does not know.
inline constexpr int SHELF_FORMAT_VERSION = 1;
// Longer lines are not valid entries; FAT paths stay far below this.
inline constexpr size_t SHELF_MAX_LINE = 2048;

enum class ReadStatus : uint8_t { None, WantToRead, Reading, Finished };

struct ShelfEntry {
  std::string path;   // the key on this device
  uint32_t size = 0;  // file size when last seen; helps find a moved copy
  // Cross-device book id: the KOReader partial MD5 the reading sync uses.
  // Empty until known.
  std::string doc;
  // File size when `doc` was last computed, even if that failed; 0 = never.
  // The id is computed again only when the file size differs.
  uint32_t docSize = 0;
  ReadStatus status = ReadStatus::None;
  bool favorite = false;
  // Unix seconds of the last change to each field, so a sync can merge them
  // separately; 0 when the clock was not set.
  int64_t statusUpdated = 0;
  int64_t favoriteUpdated = 0;
  // The Library found no file for the entry in its last full search. Shelf
  // listings stop searching for it until it is seen again or changed.
  bool missing = false;
};

// An entry with no status and no favorite is kept as a tombstone, so a sync
// can tell "cleared" from "never marked".
inline bool isCleared(const ShelfEntry& entry) { return entry.status == ReadStatus::None && !entry.favorite; }

const char* statusName(ReadStatus status);
bool statusFromName(std::string_view name, ReadStatus& out);

void formatHeader(std::string& out);
// True when the line is a shelf header; `version` gets its version.
bool parseHeader(std::string_view line, int& version);

// Appends one entry line, without the newline.
void formatEntry(const ShelfEntry& entry, std::string& out);
// Unknown keys are ignored. Fails on malformed JSON or a missing path.
bool parseEntry(std::string_view line, ShelfEntry& out);

// Combines two entries for one book field by field: each of status and
// favorite comes from the entry that changed it last (`primary` on a tie).
// Path, size and doc come from `primary`, falling back to `other` when unset.
// The result is not marked missing: the book has just been found.
ShelfEntry mergeEntries(const ShelfEntry& primary, const ShelfEntry& other);

// Whether `path` is `prefix` itself or lies inside the folder `prefix`.
bool pathHasPrefix(std::string_view path, std::string_view prefix);

}  // namespace shelves
