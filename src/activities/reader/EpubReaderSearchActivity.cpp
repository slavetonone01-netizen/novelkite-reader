#include "EpubReaderSearchActivity.h"

#include <GfxRenderer.h>
#include <HalGPIO.h>
#include <I18n.h>
#include <Logging.h>
#include <Utf8.h>

#include <algorithm>
#include <cstdio>
#include <cstring>

#include "MappedInputManager.h"
#include "components/UITheme.h"
#include "components/UiAppHelpers.h"

namespace fui = freeink::ui;

namespace {

// Repaints of the progress line while searching; each one is a panel refresh.
constexpr unsigned long PROGRESS_PAINT_MS = 1000;
// A long chapter must not starve the idle task (and its watchdog) on the single-core C3.
constexpr unsigned long YIELD_EVERY_MS = 50;

void copyText(char* out, const size_t outSize, const char* text) {
  strncpy(out, text, outSize - 1);
  out[outSize - 1] = '\0';
  out[utf8SafeTruncateBuffer(out, static_cast<int>(strlen(out)))] = '\0';
}

}  // namespace

EpubReaderSearchActivity::EpubReaderSearchActivity(GfxRenderer& renderer, MappedInputManager& mappedInput,
                                                   std::shared_ptr<Epub> epub, std::string query)
    : UiListActivity("EpubReaderSearch", renderer, mappedInput), epub(std::move(epub)), query(std::move(query)) {}

void EpubReaderSearchActivity::onEnter() {
  UiListActivity::onEnter();
  searching = false;
  if (!epub || !searcher.setQuery(query)) {
    finish();
    return;
  }
  searcher.setCallback(&EpubReaderSearchActivity::onHit, this);
  spineCount = epub->getSpineItemsCount();
  if (spineCount <= 0) {
    finish();
    return;
  }
  resultsPath = epub->getCachePath() + "/search.bin";
  if (!Storage.openFileForWrite("ERS", resultsPath, resultsFile)) {
    LOG_ERR("ERS", "Could not create %s", resultsPath.c_str());
    finish();
    return;
  }
  searching = true;
  lastProgressPaint = millis();
  requestUpdate();
}

void EpubReaderSearchActivity::onExit() {
  if (resultsFile) resultsFile.close();
  if (!resultsPath.empty()) Storage.remove(resultsPath.c_str());
  UiListActivity::onExit();
}

void EpubReaderSearchActivity::loop() {
  if (!searching) {
    UiListActivity::loop();
    return;
  }
  if (mappedInput.wasReleased(MappedInputManager::Button::Back)) {
    // Hits from a chapter cut short are still real hits: keep them.
    if (chapterInterrupted) searcher.endChapter();
    stoppedEarly = true;
    finishSearch();
    return;
  }
  // A held button would end every scan at once; wait for it to be let go.
  if (gpio.rawInputActive()) {
    delay(10);
    return;
  }
  searchNextChapter();
}

bool EpubReaderSearchActivity::stopRequested() {
  if (searcher.stopped() || gpio.rawInputActive()) return true;
  if (millis() - lastYield >= YIELD_EVERY_MS) {
    delay(1);
    lastYield = millis();
  }
  return false;
}

bool EpubReaderSearchActivity::onHit(const booksearch::TextSearcher::Hit& hit, void* context) {
  return static_cast<EpubReaderSearchActivity*>(context)->storeHit(hit);
}

bool EpubReaderSearchActivity::storeHit(const booksearch::TextSearcher::Hit& hit) {
  if (resultCount >= MAX_RESULTS) {
    capped = true;
    return false;
  }
  loadChapterTitle(nextSpine);
  record = Record{};
  record.spineIndex = static_cast<uint16_t>(nextSpine);
  record.offset = hit.offset;
  memcpy(record.title, chapterTitle, sizeof(record.title));
  memcpy(record.snippet, hit.snippet, sizeof(record.snippet));
  if (resultsFile.write(&record, sizeof(record)) != sizeof(record)) {
    LOG_ERR("ERS", "Could not write search result %d", resultCount);
    return false;
  }
  resultCount++;
  return true;
}

void EpubReaderSearchActivity::searchNextChapter() {
  if (chapterInterrupted) {
    // The chapter is scanned again from its start: drop the hits its cut-short scan stored.
    chapterInterrupted = false;
    resultCount = chapterFirstResult;
    resultsFile.seek(static_cast<size_t>(resultCount) * sizeof(Record));
  }
  chapterFirstResult = resultCount;
  searcher.beginChapter();
  const ChapterScanStatus status = scanChapterText(*epub, nextSpine, *this);

  if (status == ChapterScanStatus::Stopped && !searcher.stopped()) {
    // A button was pressed mid-chapter. Back keeps what was found; anything else scans the chapter again.
    chapterInterrupted = true;
    return;
  }
  if (status != ChapterScanStatus::Stopped) searcher.endChapter();
  if (status == ChapterScanStatus::Failed) skippedChapters++;

  nextSpine++;
  if (searcher.stopped() || nextSpine >= spineCount) {
    finishSearch();
    return;
  }
  if (millis() - lastProgressPaint >= PROGRESS_PAINT_MS) {
    lastProgressPaint = millis();
    requestUpdate();
  }
}

void EpubReaderSearchActivity::finishSearch() {
  resultsFile.close();
  if (resultCount == 0 && stoppedEarly) {
    closeCancelled();
    return;
  }

  char count[48];
  if (capped) {
    snprintf(count, sizeof(count), tr(STR_SEARCH_FIRST_RESULTS), MAX_RESULTS);
  } else {
    snprintf(count, sizeof(count), tr(STR_SEARCH_RESULT_COUNT), resultCount);
  }
  RenderLock lock;
  summary = "\"" + query + "\" \xC2\xB7 " + count;
  if (stoppedEarly) summary += std::string(" \xC2\xB7 ") + tr(STR_SEARCH_STOPPED);
  if (skippedChapters > 0) summary += std::string(" \xC2\xB7 ") + tr(STR_SEARCH_SKIPPED);
  searching = false;
  windowStart = -1;
  nav.reset();
  requestUpdate();
}

void EpubReaderSearchActivity::loadChapterTitle(const int spineIndex) {
  if (titleSpine == spineIndex) return;
  titleSpine = spineIndex;
  const int tocIndex = epub->getTocIndexForSpineIndex(spineIndex);
  const std::string title = tocIndex >= 0 ? epub->getTocItem(tocIndex).title : std::string();
  copyText(chapterTitle, sizeof(chapterTitle), title.empty() ? tr(STR_UNNAMED) : title.c_str());
}

void EpubReaderSearchActivity::refreshRowWindow(const int start) {
  int clamped = std::max(0, start);
  if (clamped > resultCount - ROW_WINDOW) clamped = std::max(0, resultCount - ROW_WINDOW);
  if (clamped == windowStart) return;

  windowCount = std::min(ROW_WINDOW, resultCount - clamped);
  HalFile file;
  const bool opened =
      Storage.openFileForRead("ERS", resultsPath, file) && file.seek(static_cast<size_t>(clamped) * sizeof(Record));
  for (int slot = 0; slot < windowCount; ++slot) {
    Record& row = rows[slot];
    if (!opened || file.read(&row, sizeof(row)) != static_cast<int>(sizeof(row))) {
      LOG_ERR("ERS", "Could not read search result %d", clamped + slot);
      row = Record{};
    }
    // The file is ours, but a short or damaged read must not run past the buffers.
    row.title[sizeof(row.title) - 1] = '\0';
    row.snippet[sizeof(row.snippet) - 1] = '\0';

    fui::ListItem item;
    item.label = row.title;
    item.subtitle = row.snippet;
    item.actionValue = static_cast<int16_t>(clamped + slot);
    rowItems[slot] = item;
  }
  if (file) file.close();
  windowStart = clamped;
}

void EpubReaderSearchActivity::activateIndex(const int index) {
  if (searching || index < 0 || index >= resultCount) return;
  app.clearTapFlash();
  // Read the hit into the scratch record: the row window belongs to the render task.
  HalFile file;
  const bool read = Storage.openFileForRead("ERS", resultsPath, file) &&
                    file.seek(static_cast<size_t>(index) * sizeof(Record)) &&
                    file.read(&record, sizeof(record)) == static_cast<int>(sizeof(record));
  if (file) file.close();
  if (!read || record.spineIndex >= spineCount) {
    LOG_ERR("ERS", "Could not read search result %d", index);
    return;
  }
  ProgressChangeResult result;
  result.spineIndex = record.spineIndex;
  result.hasVisibleTextOffset = true;
  result.visibleTextOffset = record.offset;
  setResult(std::move(result));
  finish();
}

void EpubReaderSearchActivity::closeCancelled() {
  ActivityResult result;
  result.isCancelled = true;
  setResult(std::move(result));
  finish();
}

bool EpubReaderSearchActivity::handleButtons() {
  if (mappedInput.wasReleased(MappedInputManager::Button::Back)) {
    closeCancelled();
    return true;
  }
  return UiListActivity::handleButtons();
}

const char* EpubReaderSearchActivity::headerTitle() const { return tr(STR_SEARCH_IN_BOOK); }

void EpubReaderSearchActivity::drawFooter() {
  if (!searching) {
    UiListActivity::drawFooter();
    return;
  }
  const auto labels = mappedInput.mapLabels(tr(STR_STOP), "", "", "");
  GUI.drawButtonHints(renderer, labels.btn1, labels.btn2, labels.btn3, labels.btn4);
}

void EpubReaderSearchActivity::buildScreen(UiScreen& screen) {
  const auto& metrics = UITheme::getInstance().getMetrics();
  screen.setContentMarginFromScreen(safeAreaContentMargin(renderer));

  // The query and what was found so far, in a band under the header.
  std::string line;
  if (searching) {
    line = "\"" + query + "\"";
    if (resultCount > 0) {
      char count[48];
      snprintf(count, sizeof(count), tr(STR_SEARCH_RESULT_COUNT), resultCount);
      line += std::string(" \xC2\xB7 ") + count;
    }
  }
  const fui::Rect band = screen.takeTop(static_cast<int16_t>(metrics.tabBarHeight));
  const int16_t pad = screen.theme().headerSidePadding;
  screen.target().text(band.inset(fui::Insets{0, pad, 0, pad}), searching ? line.c_str() : summary.c_str(),
                       screen.theme().smallText);
  screen.spacer(static_cast<int16_t>(metrics.verticalSpacing));

  if (searching) {
    char progress[64];
    snprintf(progress, sizeof(progress), tr(STR_SEARCHING_CHAPTER), std::min(nextSpine + 1, spineCount), spineCount);
    screen.centeredText(progress, screen.theme().bodyText);
    return;
  }
  if (resultCount == 0) {
    screen.centeredText(tr(STR_SEARCH_NO_MATCHES), screen.theme().bodyText);
    return;
  }

  fui::ListProps props = makeListProps();
  props.count = static_cast<uint16_t>(resultCount);
  props.action = ACTION_ROW;
  // Two lines give the snippet room for the text on both sides of the match.
  props.subtitleText = screen.theme().smallText;
  props.subtitleText.maxLines = 2;
  syncListViewport(screen, props);
  refreshRowWindow(nav.top);
  props.items = rowItems.data();
  props.itemsWindowFirst = static_cast<uint16_t>(windowStart);
  props.itemsWindowCount = static_cast<uint16_t>(windowCount);
  screen.list(props);
}
