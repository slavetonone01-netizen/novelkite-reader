#include "LibraryShelves.h"

#include <Epub.h>
#include <GfxRenderer.h>
#include <HalGPIO.h>
#include <I18n.h>
#include <Logging.h>
#include <ShelfQuery.h>

#include <cmath>
#include <cstdio>

#include "components/UITheme.h"

namespace {

// The index as a shelves::BookSource. Keeps the last record read, since the
// shelf and series passes ask for several fields of the same book in a row.
class IndexBookSource final : public shelves::BookSource {
 public:
  explicit IndexBookSource(library::LibraryIndexFile& index) : index(index) {}

  uint16_t bookCount() override { return index.bookCount(); }
  bool fileSize(const uint16_t ordinal, uint32_t& out) override {
    if (!load(ordinal)) return false;
    out = record.fileSize;
    return true;
  }
  bool fileName(const uint16_t ordinal, std::string& out) override {
    return load(ordinal) && index.readName(record, out);
  }
  bool pathHash(const uint16_t ordinal, uint64_t& out) override {
    return load(ordinal) && index.readPathHash(record, out);
  }
  bool path(const uint16_t ordinal, std::string& out) override { return load(ordinal) && index.readPath(record, out); }

 private:
  bool load(const uint16_t ordinal) {
    if (loaded == ordinal) return true;
    loaded = 0xFFFF;
    if (!index.readRecord(ordinal, record)) return false;
    loaded = ordinal;
    return true;
  }

  library::LibraryIndexFile& index;
  library::ClixRecord record{};
  uint16_t loaded = 0xFFFF;
};

bool readEpubSeries(const std::string& path, std::string& series, float& position, void*) {
  Epub epub(path, "/.crosspoint");
  Epub::SyncMetadata metadata;
  if (!epub.loadSyncMetadata(metadata)) return false;
  series = std::move(metadata.series);
  position = metadata.seriesIndex.has_value() ? *metadata.seriesIndex : NAN;
  return true;
}

bool inputActive() {
  float x = 0.0f;
  float y = 0.0f;
  return gpio.rawInputActive() || (gpio.hasTouch() && gpio.isTouchHeldAt(x, y));
}

struct ScanProgress {
  GfxRenderer* renderer;
  shelves::PressToStop stop;
  Rect popup;
  bool shown;
  int lastPercent;
};

// Shows the popup on the first book that needs parsing; stops on a new press.
bool showScanProgress(const uint16_t ordinal, const uint16_t total, void* context) {
  auto* progress = static_cast<ScanProgress*>(context);
  if (progress->stop.shouldStop(inputActive())) return false;
  const int percent = total > 0 ? ordinal * 100 / total : 0;
  if (!progress->shown) {
    progress->popup = GUI.drawPopup(*progress->renderer, tr(STR_SHELF_SCANNING_SERIES));
    progress->shown = true;
  }
  if (percent >= progress->lastPercent + 5) {
    progress->lastPercent = percent;
    GUI.fillPopupProgress(*progress->renderer, progress->popup, percent);
  }
  return true;
}

shelves::Shelf statusShelf(const int id) {
  switch (id) {
    case LibraryShelves::WANT_TO_READ:
      return shelves::Shelf::WantToRead;
    case LibraryShelves::READING:
      return shelves::Shelf::Reading;
    case LibraryShelves::FINISHED:
      return shelves::Shelf::Finished;
    case LibraryShelves::FAVORITES:
    default:
      return shelves::Shelf::Favorites;
  }
}

}  // namespace

const char* LibraryShelves::label(const int shelf) {
  switch (shelf) {
    case FAVORITES:
      return tr(STR_SHELF_FAVORITES);
    case WANT_TO_READ:
      return tr(STR_SHELF_WANT_TO_READ);
    case READING:
      return tr(STR_SHELF_READING);
    case FINISHED:
      return tr(STR_SHELF_FINISHED);
    case SERIES:
      return tr(STR_SHELF_SERIES);
    default:
      return "";
  }
}

void LibraryShelves::open(const int id, library::LibraryIndexFile& index, GfxRenderer& renderer) {
  close();
  if (id < 0 || id >= COUNT) return;
  shelf = id;
  refresh(index, renderer);
}

void LibraryShelves::refresh(library::LibraryIndexFile& index, GfxRenderer& renderer) {
  rows.reset();
  rowCount = 0;
  series = {};
  buildFailed = false;
  if (shelf < 0 || !index.isOpen()) return;

  IndexBookSource source(index);
  if (shelf == SERIES) {
    ScanProgress progress{&renderer, shelves::PressToStop(inputActive()), Rect{}, false, -5};
    if (!shelves::updateSeriesCache(source, readEpubSeries, showScanProgress, &progress) ||
        !shelves::collectSeries(index.bookCount(), series)) {
      buildFailed = true;
      series = {};
      return;
    }
    rowCount = series.count;
    return;
  }
  buildFailed = !shelves::collectShelf(statusShelf(shelf), source, rows, rowCount);
}

void LibraryShelves::close() {
  shelf = -1;
  buildFailed = false;
  rows.reset();
  rowCount = 0;
  series = {};
}

uint16_t LibraryShelves::ordinalAt(const int entry) const {
  if (entry < 0 || entry >= rowCount) return 0xFFFF;
  if (shelf == SERIES) return series.rows ? series.rows[entry].ordinal : 0xFFFF;
  return rows ? rows[entry] : 0xFFFF;
}

uint16_t LibraryShelves::seriesIdAt(const int entry) const {
  if (shelf != SERIES || entry < 0 || entry >= rowCount || !series.rows) return 0xFFFF;
  return series.rows[entry].seriesId;
}

const char* LibraryShelves::seriesNameAt(const int entry) const { return series.name(seriesIdAt(entry)); }

void LibraryShelves::formatSeriesPosition(const int entry, std::string& out) const {
  out.clear();
  if (shelf != SERIES || entry < 0 || entry >= rowCount || !series.rows) return;
  const float position = series.rows[entry].position;
  if (std::isnan(position)) return;
  char text[16];
  if (position == std::floor(position) && std::fabs(position) < 100000.0f) {
    snprintf(text, sizeof(text), "#%d", static_cast<int>(position));
  } else {
    snprintf(text, sizeof(text), "#%.1f", static_cast<double>(position));
  }
  out = text;
}
