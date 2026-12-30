#pragma once

#include <BookTextSearch.h>
#include <Epub.h>
#include <Epub/parsers/ChapterTextScanner.h>
#include <HalStorage.h>

#include <array>
#include <memory>
#include <string>

#include "activities/UiListActivity.h"

// "Search in Book": scans the book chapter by chapter for a phrase, then lists the
// hits (chapter title + snippet). Picking one returns a ProgressChangeResult with
// the hit's visible-text offset, as a clipping's "Go to Passage" does.
//
// Hits go to a small file in the book's cache as they are found, and the list
// reads them back a window at a time, so RAM use stays the same for 1 hit or
// MAX_RESULTS. One chapter is scanned per loop pass; any button contact ends
// that pass early and the chapter is scanned again afterwards.
class EpubReaderSearchActivity final : public UiListActivity, private ChapterTextSink {
 public:
  static constexpr int MAX_RESULTS = 100;

  EpubReaderSearchActivity(GfxRenderer& renderer, MappedInputManager& mappedInput, std::shared_ptr<Epub> epub,
                           std::string query);

  void onEnter() override;
  void onExit() override;
  void loop() override;
  bool skipLoopDelay() override { return searching; }
  bool preventAutoSleep() override { return searching; }

 private:
  static constexpr size_t TITLE_BYTES = 56;
  // One hit as stored in the results file: fixed size, so row i is at i * sizeof(Record).
  struct Record {
    uint16_t spineIndex;
    uint16_t reserved;
    uint32_t offset;
    char title[TITLE_BYTES];
    char snippet[booksearch::TextSearcher::SNIPPET_BYTES];
  };

  // ChapterTextSink
  void text(const char* utf8, int len) override { searcher.text(utf8, static_cast<size_t>(len)); }
  void blockBreak() override { searcher.blockBreak(); }
  bool stopRequested() override;

  static bool onHit(const booksearch::TextSearcher::Hit& hit, void* context);
  bool storeHit(const booksearch::TextSearcher::Hit& hit);
  void searchNextChapter();
  void finishSearch();
  void closeCancelled();
  void loadChapterTitle(int spineIndex);
  void refreshRowWindow(int start);

  int listCount() const override { return searching ? 0 : resultCount; }
  void buildScreen(UiScreen& screen) override;
  void activateIndex(int index) override;
  bool handleButtons() override;
  const char* headerTitle() const override;
  void drawFooter() override;

  std::shared_ptr<Epub> epub;
  std::string query;
  std::string resultsPath;
  booksearch::TextSearcher searcher;
  HalFile resultsFile;

  bool searching = true;
  bool capped = false;
  bool stoppedEarly = false;
  int skippedChapters = 0;
  int spineCount = 0;
  int nextSpine = 0;
  int resultCount = 0;
  int chapterFirstResult = 0;       // results stored before the chapter being scanned
  bool chapterInterrupted = false;  // input cut that chapter's scan short
  unsigned long lastProgressPaint = 0;
  unsigned long lastYield = 0;

  int titleSpine = -1;
  char chapterTitle[TITLE_BYTES] = {};
  Record record{};  // write scratch, kept off the stack

  static constexpr int ROW_WINDOW = 8;
  std::array<Record, ROW_WINDOW> rows{};
  std::array<freeink::ui::ListItem, ROW_WINDOW> rowItems;
  int windowStart = -1;
  int windowCount = 0;
  std::string summary;
};
