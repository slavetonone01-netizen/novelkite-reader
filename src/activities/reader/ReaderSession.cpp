#include "ReaderSession.h"

#include <algorithm>

namespace {
constexpr uint32_t MIN_DWELL_SECONDS = 2;
constexpr uint32_t MAX_DWELL_SECONDS = 1800;
// Reading Stats count at most this long per page turn: longer means the reader was put
// down. util/ReadingStats.cpp builds daily totals and streaks from these seconds.
constexpr uint32_t MAX_STATS_SECONDS_PER_PAGE = 180;
// Words per minute counts only pages read at a steady pace: a page left sooner was skimmed or
// skipped, and one left at the cap above was probably put down.
constexpr uint32_t MIN_WORD_SECONDS_PER_PAGE = 5;
}  // namespace

uint16_t ReaderSession::clampProgress(const int progressBp) {
  return static_cast<uint16_t>(std::clamp(progressBp, 0, 10000));
}

void ReaderSession::noteTurn(const bool forward, const bool succeeded, const uint16_t turns, const bool countsWords) {
  if (succeeded) turnedSinceRender = true;
  if (!(forward && succeeded)) {
    pendingForward = false;
    pendingTurns = 0;
    pendingWords = false;
    return;
  }
  // Turns noted before the next render add up rather than replace each other.
  pendingWords = (pendingForward ? pendingWords : true) && countsWords;
  pendingForward = true;
  pendingTurns = static_cast<uint16_t>(std::min<uint32_t>(UINT16_MAX, pendingTurns + turns));
}

void ReaderSession::onRenderComplete(const uint32_t monotonicMs, const int64_t sessionEpoch, const bool epochFromChip,
                                     const int progressBp, const uint16_t pageWords) {
  const uint16_t progress = clampProgress(progressBp);
  if (pendingForward && hasAnchor) {
    const uint32_t pageSeconds = (monotonicMs - anchorMs) / 1000;
    statsSecs += std::min(pageSeconds, MAX_STATS_SECONDS_PER_PAGE);
    // Only the page that was on screen was read, even when queued taps turned several.
    if (pendingWords && anchorWords > 0 && pageSeconds >= MIN_WORD_SECONDS_PER_PAGE &&
        pageSeconds < MAX_STATS_SECONDS_PER_PAGE) {
      wordsRead += anchorWords;
      wordSecs += pageSeconds;
    }
    pagesForward = static_cast<uint16_t>(std::min<uint32_t>(UINT16_MAX, pagesForward + pendingTurns));
    if (progress > anchorProgress) gainBp = static_cast<uint16_t>(std::min(10000, gainBp + progress - anchorProgress));
    maxProgress = std::max(maxProgress, progress);
  }
  if (pendingForward && hasAnchor && anchorEpoch > 0) {
    const uint32_t elapsedSeconds = (monotonicMs - anchorMs) / 1000;
    if (elapsedSeconds >= MIN_DWELL_SECONDS) {
      const uint32_t contribution = std::min(elapsedSeconds, MAX_DWELL_SECONDS);
      if (duration == 0) {
        startEpoch = anchorEpoch;
        startChip = anchorChip;
        startProgress = anchorProgress;
        endProgress = anchorProgress;
      }
      duration += contribution;
      endProgress = std::max(endProgress, progress);
    }
  }

  anchorMs = monotonicMs;
  anchorEpoch = sessionEpoch;
  anchorChip = epochFromChip;
  anchorProgress = progress;
  anchorWords = turnedSinceRender ? pageWords : 0;
  hasAnchor = true;
  pendingForward = false;
  pendingWords = false;
  turnedSinceRender = false;
  pendingTurns = 0;
}

void ReaderSession::reset() {
  anchorMs = 0;
  anchorEpoch = 0;
  startEpoch = 0;
  anchorChip = false;
  startChip = false;
  duration = 0;
  anchorProgress = 0;
  startProgress = 0;
  endProgress = 0;
  statsSecs = 0;
  wordsRead = 0;
  wordSecs = 0;
  anchorWords = 0;
  pagesForward = 0;
  gainBp = 0;
  maxProgress = 0;
  pendingTurns = 0;
  hasAnchor = false;
  pendingForward = false;
  pendingWords = false;
  turnedSinceRender = false;
}
