#pragma once

#include <LibraryIndexFile.h>
#include <SeriesCache.h>

#include <cstdint>
#include <memory>
#include <string>

class GfxRenderer;

// State of the Library's Shelves tab: the list of shelves, or the books of the
// open one. Rows are record ordinals of the Library index (title order), so the
// Library draws and opens them like its other rows.
//
// Memory while a shelf is open: 2 bytes per listed book (8 for Series) plus the
// Series names; nothing while the shelf list is shown.
class LibraryShelves {
 public:
  enum Id : int8_t { FAVORITES, WANT_TO_READ, READING, FINISHED, SERIES, COUNT };

  static const char* label(int shelf);

  // -1 while the shelf list is shown.
  int active() const { return shelf; }
  bool isOpen() const { return shelf >= 0; }
  bool isSeries() const { return shelf == SERIES; }
  bool failed() const { return buildFailed; }

  // Lists the books of `id`. The Series shelf first brings its cache up to
  // date, which parses new books under a progress popup; any button stops it.
  void open(int id, library::LibraryIndexFile& index, GfxRenderer& renderer);
  // Rebuilds the open shelf after a status change or an index rebuild.
  void refresh(library::LibraryIndexFile& index, GfxRenderer& renderer);
  void close();

  uint16_t count() const { return rowCount; }
  // 0xFFFF when out of range.
  uint16_t ordinalAt(int entry) const;
  // Series rows only: the series name, and "#3" style position text.
  const char* seriesNameAt(int entry) const;
  uint16_t seriesIdAt(int entry) const;
  void formatSeriesPosition(int entry, std::string& out) const;

 private:
  int shelf = -1;
  bool buildFailed = false;
  std::unique_ptr<uint16_t[]> rows;
  uint16_t rowCount = 0;
  shelves::SeriesList series;
};
