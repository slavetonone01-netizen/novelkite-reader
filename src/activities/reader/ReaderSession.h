#pragma once

#include <cstdint>

// Fixed-scalar active-reading summary. The owner reports turn outcomes before
// render and completed pages after render; no allocation or I/O occurs here.
class ReaderSession {
 public:
  // turns: pages actually turned, more than one when queued taps are applied in one pass.
  // countsWords: false for automatic page turns, which read at the timer's pace, not the reader's.
  void noteTurn(bool forward, bool succeeded, uint16_t turns = 1, bool countsWords = true);
  // epochFromChip: sessionEpoch came from the clock chip rather than the trusted clock.
  // pageWords: words on the page just drawn, counted toward words per minute once it is
  // turned forward (0 when the reader can't count them). Only a page reached by a turn
  // counts: a redraw of the same page (after waking, a message, a menu) restarts the
  // page's clock partway through reading it.
  void onRenderComplete(uint32_t monotonicMs, int64_t sessionEpoch, bool epochFromChip, int progressBp,
                        uint16_t pageWords = 0);
  void reset();

  bool isEmitWorthy() const { return startEpoch > 0 && duration >= 10 && endTime() > startEpoch; }
  int64_t startTime() const { return startEpoch; }
  bool startFromChip() const { return startChip; }
  int64_t endTime() const { return startEpoch > 0 ? startEpoch + duration : 0; }
  uint32_t durationSeconds() const { return duration; }
  uint16_t startProgressBp() const { return startProgress; }
  uint16_t endProgressBp() const { return endProgress; }

  // Reading Stats counters. Unlike the session above they need no clock: a forward
  // page turn counts its pages and the time since the previous page, capped so a
  // reader left open doesn't count as reading (see util/ReadingStats.cpp).
  uint32_t statsSeconds() const { return statsSecs; }
  uint16_t statsPages() const { return pagesForward; }
  uint16_t lastProgressBp() const { return anchorProgress; }
  // Furthest point reached by forward page turns this session (not TOC or link jumps),
  // so going back before closing still counts a finish.
  uint16_t maxProgressBp() const { return maxProgress; }
  // Progress gained by those page turns, to estimate the time left in the book.
  uint16_t statsGainBp() const { return gainBp; }
  // Words on pages turned forward after a steady read (not skimmed, not left open), and the
  // time spent on those pages, for words per minute.
  uint32_t statsWords() const { return wordsRead; }
  uint32_t statsWordSeconds() const { return wordSecs; }

 private:
  static uint16_t clampProgress(int progressBp);

  // Ordered widest first so the object stays at 64 bytes (ReaderSessionTest).
  int64_t anchorEpoch = 0;
  int64_t startEpoch = 0;
  uint32_t anchorMs = 0;
  uint32_t duration = 0;
  uint32_t statsSecs = 0;
  uint32_t wordsRead = 0;
  uint32_t wordSecs = 0;
  uint16_t anchorProgress = 0;
  uint16_t startProgress = 0;
  uint16_t endProgress = 0;
  uint16_t pagesForward = 0;
  uint16_t gainBp = 0;
  uint16_t maxProgress = 0;
  uint16_t pendingTurns = 0;
  uint16_t anchorWords = 0;
  bool anchorChip = false;
  bool startChip = false;
  bool hasAnchor = false;
  bool pendingForward = false;
  bool pendingWords = false;       // every turn pending since the last render counts words
  bool turnedSinceRender = false;  // the next render shows a page reached by a turn
};
