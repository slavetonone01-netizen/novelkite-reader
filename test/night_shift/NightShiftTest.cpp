#include <gtest/gtest.h>

#include <string>

#include "NightShift.h"

using nightShift::dayNumber;
using nightShift::formatSlot;
using nightShift::inWindow;
using nightShift::isNewBoundary;
using nightShift::lastBoundary;

namespace {
constexpr uint16_t at(int hour, int minute) { return static_cast<uint16_t>(hour * 60 + minute); }

std::string label(uint8_t slot, bool twelveHour) {
  char buf[12];
  formatSlot(slot, twelveHour, buf, sizeof(buf));
  return buf;
}
}  // namespace

TEST(NightShiftWindow, SameDayWindowIsHalfOpen) {
  // 09:00 .. 17:00
  EXPECT_FALSE(inWindow(at(8, 59), 18, 34));
  EXPECT_TRUE(inWindow(at(9, 0), 18, 34));
  EXPECT_TRUE(inWindow(at(16, 59), 18, 34));
  EXPECT_FALSE(inWindow(at(17, 0), 18, 34));
}

TEST(NightShiftWindow, WindowCrossingMidnight) {
  // Defaults: 21:00 .. 07:00
  EXPECT_FALSE(inWindow(at(20, 59), 42, 14));
  EXPECT_TRUE(inWindow(at(21, 0), 42, 14));
  EXPECT_TRUE(inWindow(at(23, 59), 42, 14));
  EXPECT_TRUE(inWindow(at(0, 0), 42, 14));
  EXPECT_TRUE(inWindow(at(6, 59), 42, 14));
  EXPECT_FALSE(inWindow(at(7, 0), 42, 14));
  EXPECT_FALSE(inWindow(at(12, 0), 42, 14));
}

TEST(NightShiftWindow, EqualStartAndEndIsNeverNight) {
  for (uint16_t m = 0; m < 24 * 60; ++m) EXPECT_FALSE(inWindow(m, 14, 14));
}

TEST(NightShiftWindow, MidnightBoundaries) {
  // 00:00 .. 06:30
  EXPECT_TRUE(inWindow(at(0, 0), 0, 13));
  EXPECT_FALSE(inWindow(at(6, 30), 0, 13));
  EXPECT_FALSE(inWindow(at(23, 59), 0, 13));
  // 23:30 .. 00:00
  EXPECT_TRUE(inWindow(at(23, 30), 47, 0));
  EXPECT_FALSE(inWindow(at(0, 0), 47, 0));
}

TEST(NightShiftBoundary, DayNumber) {
  EXPECT_EQ(dayNumber(1970, 1, 1), 0);
  EXPECT_EQ(dayNumber(2000, 3, 1), 11017);
  EXPECT_EQ(dayNumber(2026, 12, 19), 20806);
  EXPECT_EQ(dayNumber(2027, 1, 1) - dayNumber(2026, 12, 31), 1);
  EXPECT_EQ(dayNumber(2028, 3, 1) - dayNumber(2028, 2, 28), 2);  // leap day
}

TEST(NightShiftBoundary, MostRecentStartOrEnd) {
  constexpr int32_t day = 20806;
  // Defaults 21:00 .. 07:00
  EXPECT_EQ(lastBoundary(day, at(14, 0), 42, 14), day * 48u + 14);        // this morning's end
  EXPECT_EQ(lastBoundary(day, at(21, 0), 42, 14), day * 48u + 42);        // tonight's start
  EXPECT_EQ(lastBoundary(day, at(3, 0), 42, 14), (day - 1) * 48u + 42);   // last night's start
  EXPECT_EQ(lastBoundary(day, at(6, 59), 42, 14), (day - 1) * 48u + 42);  // end not reached yet
  EXPECT_EQ(lastBoundary(day, at(7, 0), 42, 14), day * 48u + 14);
  EXPECT_EQ(lastBoundary(day, at(12, 0), 14, 14), 0u);  // empty window
}

// A manual change at 14:00 followed by sleep until 10:00 the next day: both
// 21:00 and 07:00 passed, so the boundary differs and the schedule acts again.
TEST(NightShiftBoundary, SleepingThroughBothBoundariesStillActs) {
  constexpr int32_t day = 20806;
  const uint32_t before = lastBoundary(day, at(14, 0), 42, 14);
  const uint32_t after = lastBoundary(day + 1, at(10, 0), 42, 14);
  EXPECT_NE(before, after);
  EXPECT_FALSE(inWindow(at(10, 0), 42, 14));
  // Within the same stretch nothing passes, so a manual change sticks.
  EXPECT_EQ(lastBoundary(day, at(14, 0), 42, 14), lastBoundary(day, at(20, 59), 42, 14));
}

// Daylight saving ends: 21:00 .. 01:30, and 01:00-02:00 happens twice. The
// 01:30 end acted on in the first pass must not be undone by the repeat.
TEST(NightShiftBoundary, RepeatedHourDoesNotActTwice) {
  constexpr int32_t day = 20806;
  const uint32_t applied = lastBoundary(day, at(1, 30), 42, 3);  // first 01:30
  const uint32_t repeat = lastBoundary(day, at(1, 0), 42, 3);    // clock falls back to 01:00
  EXPECT_FALSE(isNewBoundary(repeat, applied));
  EXPECT_FALSE(isNewBoundary(lastBoundary(day, at(1, 30), 42, 3), applied));  // second 01:30
  EXPECT_TRUE(isNewBoundary(lastBoundary(day, at(21, 0), 42, 3), applied));   // tonight's start
}

TEST(NightShiftBoundary, NewBoundaryRules) {
  EXPECT_FALSE(isNewBoundary(0, 0));             // empty window
  EXPECT_TRUE(isNewBoundary(1000, 0));           // never acted
  EXPECT_FALSE(isNewBoundary(1000, 1000));       // same one
  EXPECT_TRUE(isNewBoundary(1001, 1000));        // later
  EXPECT_FALSE(isNewBoundary(1000 - 47, 1000));  // less than a day back
  EXPECT_TRUE(isNewBoundary(1000 - 48, 1000));   // a day or more back: clock was reset
}

TEST(NightShiftLabels, TwentyFourHour) {
  EXPECT_EQ(label(0, false), "00:00");
  EXPECT_EQ(label(14, false), "07:00");
  EXPECT_EQ(label(42, false), "21:00");
  EXPECT_EQ(label(47, false), "23:30");
}

TEST(NightShiftLabels, TwelveHour) {
  EXPECT_EQ(label(0, true), "12:00 AM");
  EXPECT_EQ(label(1, true), "12:30 AM");
  EXPECT_EQ(label(14, true), "7:00 AM");
  EXPECT_EQ(label(24, true), "12:00 PM");
  EXPECT_EQ(label(42, true), "9:00 PM");
  EXPECT_EQ(label(47, true), "11:30 PM");
}
