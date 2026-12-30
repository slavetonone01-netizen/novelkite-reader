#pragma once

// Series name and position for every indexed book, read from the EPUB package
// (calibre:series or an EPUB 3 belongs-to-collection of type series) and kept
// in /.crosspoint/series.bin so the Series shelf opens without reparsing.
//
// The cache holds one record per Library index record, in the same order. It
// is a derived file: deleting it only costs a rescan. Layout:
// docs/file-formats.md#series-cache.

#include <cstdint>
#include <memory>
#include <string>

#include "ShelfQuery.h"

namespace shelves {

// Reads one book's series. `position` is NaN when the book gives none.
// False when the book cannot be read; it is then cached as having no series.
using SeriesReader = bool (*)(const std::string& path, std::string& series, float& position, void* context);
// Called before each book that has to be parsed. Return false to stop; the
// rest stay unscanned and the next update continues with them.
using SeriesProgress = bool (*)(uint16_t ordinal, uint16_t total, void* context);

// Brings the cache in line with `source`. Unchanged books are copied, new or
// changed EPUBs are parsed. Leaves the file alone when nothing changed.
bool updateSeriesCache(BookSource& source, SeriesReader read, SeriesProgress progress, void* context);

struct SeriesRow {
  uint16_t ordinal;
  uint16_t seriesId;  // index into SeriesList::names
  float position;     // NaN when unknown
};

struct SeriesList {
  // Sorted by series name, then position (unknown last), then title.
  std::unique_ptr<SeriesRow[]> rows;
  uint16_t count = 0;
  // Distinct names, NUL-terminated and back to back; nameStart[id] is where each begins.
  std::unique_ptr<char[]> nameText;
  std::unique_ptr<uint32_t[]> nameStart;
  uint16_t nameCount = 0;

  const char* name(const uint16_t id) const { return id < nameCount ? nameText.get() + nameStart[id] : ""; }
};

// Stops a scan on a new press. Input already held when the scan starts (the
// long-press that opened the shelf) has to be released first.
class PressToStop {
 public:
  explicit PressToStop(const bool heldAtStart) : waitingForRelease(heldAtStart) {}
  bool shouldStop(const bool inputActive) {
    if (waitingForRelease) {
      waitingForRelease = inputActive;
      return false;
    }
    return inputActive;
  }

 private:
  bool waitingForRelease;
};

// Reads the cache written for an index of `bookCount` books.
bool collectSeries(uint16_t bookCount, SeriesList& out);

}  // namespace shelves
