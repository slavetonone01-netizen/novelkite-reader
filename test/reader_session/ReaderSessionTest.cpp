#include <gtest/gtest.h>

#include "ReaderSession.h"

namespace {

TEST(ReaderSession, UsesOnlyBoundedScalarState) { EXPECT_LE(sizeof(ReaderSession), 64u); }

void anchor(ReaderSession& session, uint32_t ms, int64_t epoch, int progress, bool fromChip = false) {
  session.onRenderComplete(ms, epoch, fromChip, progress);
}

void turnAndRender(ReaderSession& session, bool forward, bool succeeded, uint32_t ms, int64_t epoch, int progress) {
  session.noteTurn(forward, succeeded);
  session.onRenderComplete(ms, epoch, false, progress);
}

TEST(ReaderSession, IgnoresDwellsUnderTwoSeconds) {
  ReaderSession session;
  anchor(session, 1000, 100, 1000);
  turnAndRender(session, true, true, 2999, 102, 1100);

  EXPECT_EQ(session.durationSeconds(), 0u);
  EXPECT_FALSE(session.isEmitWorthy());
}

TEST(ReaderSession, AccumulatesSuccessfulForwardDwellsAndCompactsEndTime) {
  ReaderSession session;
  anchor(session, 1000, 100, 1000);
  turnAndRender(session, true, true, 6000, 105, 1100);
  turnAndRender(session, true, true, 13000, 112, 1200);

  EXPECT_EQ(session.startTime(), 100);
  EXPECT_EQ(session.durationSeconds(), 12u);
  EXPECT_EQ(session.endTime(), 112);
  EXPECT_EQ(session.endTime(), session.startTime() + session.durationSeconds());
  EXPECT_EQ(session.startProgressBp(), 1000);
  EXPECT_EQ(session.endProgressBp(), 1200);
  EXPECT_TRUE(session.isEmitWorthy());
}

TEST(ReaderSession, ExcludesBackwardSkipAndFailedTurns) {
  ReaderSession session;
  anchor(session, 1000, 100, 1000);
  turnAndRender(session, false, true, 11000, 110, 900);
  turnAndRender(session, true, false, 21000, 120, 1100);
  session.noteTurn(false, false);  // owner uses this signal for skips
  session.onRenderComplete(31000, 130, false, 2000);

  EXPECT_EQ(session.durationSeconds(), 0u);
}

TEST(ReaderSession, CapsOneDwellAtThirtyMinutes) {
  ReaderSession session;
  anchor(session, 1000, 100, 1000);
  turnAndRender(session, true, true, 3601000, 3700, 2000);

  EXPECT_EQ(session.durationSeconds(), 1800u);
  EXPECT_EQ(session.endTime(), 1900);
}

TEST(ReaderSession, KeepsFirstEpochAndProgressAcrossContributions) {
  ReaderSession session;
  anchor(session, 1000, 1000, 3000);
  turnAndRender(session, true, true, 5000, 1004, 3100);
  turnAndRender(session, true, true, 11000, 1010, 3300);

  EXPECT_EQ(session.startTime(), 1000);
  EXPECT_EQ(session.startProgressBp(), 3000);
  EXPECT_EQ(session.endProgressBp(), 3300);
  EXPECT_EQ(session.durationSeconds(), 10u);
}

TEST(ReaderSession, KeepsTheClockSourceOfTheStart) {
  ReaderSession session;
  anchor(session, 1000, 1000, 3000, true);
  turnAndRender(session, true, true, 5000, 1004, 3100);
  turnAndRender(session, true, true, 11000, 1010, 3300);
  EXPECT_EQ(session.startTime(), 1000);
  EXPECT_TRUE(session.startFromChip());

  session.reset();
  EXPECT_FALSE(session.startFromChip());
  anchor(session, 1000, 1000, 3000);
  turnAndRender(session, true, true, 5000, 1004, 3100);
  EXPECT_FALSE(session.startFromChip());
}

TEST(ReaderSession, ClampsProgressRangeAndMonotonicEnd) {
  ReaderSession session;
  anchor(session, 1000, 100, -50);
  turnAndRender(session, true, true, 7000, 106, 12000);
  turnAndRender(session, true, true, 13000, 112, 5000);

  EXPECT_EQ(session.startProgressBp(), 0);
  EXPECT_EQ(session.endProgressBp(), 10000);
}

TEST(ReaderSession, RequiresTenSecondsAndTrustedStart) {
  ReaderSession session;
  anchor(session, 1000, 0, 1000);
  turnAndRender(session, true, true, 11000, 10, 1100);
  EXPECT_EQ(session.durationSeconds(), 0u);

  turnAndRender(session, true, true, 20000, 19, 1200);
  EXPECT_EQ(session.durationSeconds(), 9u);
  EXPECT_FALSE(session.isEmitWorthy());

  turnAndRender(session, true, true, 22000, 21, 1300);
  EXPECT_EQ(session.durationSeconds(), 11u);
  EXPECT_TRUE(session.isEmitWorthy());
  EXPECT_GT(session.endTime(), session.startTime());
}

TEST(ReaderSession, ResetClearsSummaryAnchorAndPendingTurn) {
  ReaderSession session;
  anchor(session, 1000, 100, 1000);
  session.noteTurn(true, true);
  session.reset();
  session.onRenderComplete(12000, 111, false, 2000);

  EXPECT_EQ(session.startTime(), 0);
  EXPECT_EQ(session.durationSeconds(), 0u);
  EXPECT_EQ(session.startProgressBp(), 0);
  EXPECT_EQ(session.endProgressBp(), 0);
  EXPECT_FALSE(session.isEmitWorthy());
}

TEST(ReaderSession, MonotonicElapsedHandlesMillisWrap) {
  ReaderSession session;
  anchor(session, 0xfffffc18u, 100, 1000);
  turnAndRender(session, true, true, 4000u, 105, 1100);

  EXPECT_EQ(session.durationSeconds(), 5u);
}

TEST(ReaderSession, StatsCountEveryPageOfAQueuedTurn) {
  ReaderSession session;
  anchor(session, 1000, 0, 1000);  // no clock: stats still count
  session.noteTurn(true, true, 3);
  session.onRenderComplete(31000, 0, false, 1300);

  EXPECT_EQ(session.statsPages(), 3u);
  EXPECT_EQ(session.statsSeconds(), 30u);
  EXPECT_EQ(session.statsGainBp(), 300u);
}

TEST(ReaderSession, StatsAddTurnsNotedBeforeOneRender) {
  ReaderSession session;
  anchor(session, 1000, 100, 1000);
  session.noteTurn(true, true, 2);
  session.noteTurn(true, true);
  session.onRenderComplete(5000, 104, false, 1300);
  EXPECT_EQ(session.statsPages(), 3u);

  // A backward or failed turn clears what was pending.
  session.noteTurn(true, true, 4);
  session.noteTurn(false, true);
  session.onRenderComplete(9000, 108, false, 1200);
  EXPECT_EQ(session.statsPages(), 3u);
}

TEST(ReaderSession, StatsCapEachPageAtThreeMinutes) {
  ReaderSession session;
  anchor(session, 1000, 100, 1000);
  turnAndRender(session, true, true, 1000 + 600000, 700, 1100);

  EXPECT_EQ(session.statsSeconds(), 180u);
}

TEST(ReaderSession, MaxProgressFollowsForwardTurnsOnly) {
  ReaderSession session;
  anchor(session, 1000, 100, 9500);  // opening the book is not reading to that point
  EXPECT_EQ(session.maxProgressBp(), 0u);

  turnAndRender(session, true, true, 5000, 104, 9950);
  EXPECT_EQ(session.maxProgressBp(), 9950u);

  // Going back (or jumping through the TOC) keeps the furthest point.
  anchor(session, 9000, 108, 2000);
  EXPECT_EQ(session.maxProgressBp(), 9950u);
  EXPECT_EQ(session.lastProgressBp(), 2000u);

  session.reset();
  EXPECT_EQ(session.maxProgressBp(), 0u);
}

TEST(ReaderSession, WordsCountThePageThatWasReadAtASteadyPace) {
  ReaderSession session;
  session.onRenderComplete(1000, 100, false, 1000, 120);
  session.noteTurn(true, true);
  session.onRenderComplete(4000, 103, false, 1000, 250);  // the opening page is never counted
  EXPECT_EQ(session.statsWords(), 0u);
  session.noteTurn(true, true);
  session.onRenderComplete(64000, 163, false, 1100, 300);  // 250 words in 60 s
  EXPECT_EQ(session.statsWords(), 250u);
  EXPECT_EQ(session.statsWordSeconds(), 60u);

  // Skimmed (under 5 s): time and pages count, words per minute does not.
  session.noteTurn(true, true);
  session.onRenderComplete(67000, 166, false, 1200, 280);
  EXPECT_EQ(session.statsWords(), 250u);
  EXPECT_EQ(session.statsPages(), 3u);

  // Left open past the per-page cap: not a steady read either.
  session.noteTurn(true, true);
  session.onRenderComplete(67000 + 200000, 366, false, 1300, 260);
  EXPECT_EQ(session.statsWords(), 250u);
  EXPECT_EQ(session.statsWordSeconds(), 60u);

  // Queued taps count only the page that was on screen; going back counts nothing.
  session.noteTurn(true, true, 3);
  session.onRenderComplete(267000 + 30000, 396, false, 1600, 100);
  EXPECT_EQ(session.statsWords(), 510u);
  session.noteTurn(false, true);
  session.onRenderComplete(297000 + 30000, 426, false, 1500, 120);
  EXPECT_EQ(session.statsWords(), 510u);
  EXPECT_EQ(session.statsWordSeconds(), 90u);

  session.reset();
  EXPECT_EQ(session.statsWords(), 0u);
  EXPECT_EQ(session.statsWordSeconds(), 0u);
}

TEST(ReaderSession, ARedrawOfTheSamePageAddsNoWords) {
  ReaderSession session;
  session.onRenderComplete(1000, 100, false, 1000, 120);
  session.noteTurn(true, true);
  session.onRenderComplete(2000, 101, false, 1100, 250);
  // Woken from sleep or a message cleared: the same page is drawn again mid-read.
  session.onRenderComplete(40000, 140, false, 1100, 250);
  session.noteTurn(true, true);
  session.onRenderComplete(60000, 160, false, 1200, 250);
  EXPECT_EQ(session.statsWords(), 0u);
  EXPECT_EQ(session.statsWordSeconds(), 0u);

  // The page reached by that turn counts again.
  session.noteTurn(true, true);
  session.onRenderComplete(120000, 220, false, 1300, 250);
  EXPECT_EQ(session.statsWords(), 250u);
}

TEST(ReaderSession, AutomaticTurnsAddNoWords) {
  ReaderSession session;
  session.onRenderComplete(1000, 100, false, 1000, 120);
  session.noteTurn(true, true);
  session.onRenderComplete(2000, 101, false, 1100, 250);
  session.noteTurn(true, true, 1, false);
  session.onRenderComplete(32000, 131, false, 1200, 250);
  EXPECT_EQ(session.statsWords(), 0u);
  EXPECT_EQ(session.statsPages(), 2u);
  EXPECT_EQ(session.statsSeconds(), 31u);

  // A manual turn queued with an automatic one doesn't make it count.
  session.noteTurn(true, true);
  session.noteTurn(true, true, 1, false);
  session.onRenderComplete(62000, 161, false, 1400, 250);
  EXPECT_EQ(session.statsWords(), 0u);
}

TEST(ReaderSession, PagesWithoutAWordCountAddNoWords) {
  ReaderSession session;
  anchor(session, 1000, 100, 1000);
  turnAndRender(session, true, true, 31000, 130, 1100);
  EXPECT_EQ(session.statsWords(), 0u);
  EXPECT_EQ(session.statsWordSeconds(), 0u);
  EXPECT_EQ(session.statsSeconds(), 30u);
}

}  // namespace
