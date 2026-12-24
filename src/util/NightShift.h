#pragma once

#include <cstddef>
#include <cstdint>
#include <cstdio>

// Night Shift: turns Night mode on and off on a daily schedule. Start and end
// are half-hour slots (0..47, slot 42 = 21:00). The schedule only acts at its
// boundaries: APP_STATE.nightShiftBoundary keeps the last start or end time it
// acted on, so a manual Night mode change stays until the next one, even when
// the reader slept through several.
namespace nightShift {

constexpr uint8_t SLOT_COUNT = 48;

// True when minuteOfDay (0..1439) falls in [start, end). A window may cross
// midnight; start == end is an empty window.
constexpr bool inWindow(const uint16_t minuteOfDay, const uint8_t startSlot, const uint8_t endSlot) {
  const uint16_t start = static_cast<uint16_t>(startSlot) * 30;
  const uint16_t end = static_cast<uint16_t>(endSlot) * 30;
  if (start == end) return false;
  if (start < end) return minuteOfDay >= start && minuteOfDay < end;
  return minuteOfDay >= start || minuteOfDay < end;
}

// Days since 1970-01-01 for a calendar date (proleptic Gregorian).
constexpr int32_t dayNumber(int32_t year, const int32_t month, const int32_t day) {
  year -= month <= 2 ? 1 : 0;
  const int32_t era = (year >= 0 ? year : year - 399) / 400;
  const int32_t yearOfEra = year - era * 400;
  const int32_t dayOfYear = (153 * (month + (month > 2 ? -3 : 9)) + 2) / 5 + day - 1;
  const int32_t dayOfEra = yearOfEra * 365 + yearOfEra / 4 - yearOfEra / 100 + dayOfYear;
  return era * 146097 + dayOfEra - 719468;
}

// The most recent start or end time at or before minuteOfDay on local day `day`, as
// day * SLOT_COUNT + slot (always > 0 for dates after 1970). 0 for an empty window.
constexpr uint32_t lastBoundary(const int32_t day, const uint16_t minuteOfDay, const uint8_t startSlot,
                                const uint8_t endSlot) {
  if (startSlot == endSlot) return 0;
  const auto mark = [&](const uint8_t slot) {
    const int32_t onDay = static_cast<uint16_t>(slot) * 30 <= minuteOfDay ? day : day - 1;
    return static_cast<uint32_t>(onDay) * SLOT_COUNT + slot;
  };
  const uint32_t start = mark(startSlot);
  const uint32_t end = mark(endSlot);
  return start > end ? start : end;
}

// Whether the schedule should act on `boundary`, given the last one it acted on.
// Boundaries only grow as local time moves forward. A small step back (the
// repeated hour when daylight saving ends, a clock correction, a time zone to
// the west) must not re-apply an earlier boundary over a manual choice; a step
// back of a day or more is a reset clock, so the schedule starts over.
constexpr bool isNewBoundary(const uint32_t boundary, const uint32_t applied) {
  if (boundary == 0) return false;
  return applied == 0 || boundary > applied || applied - boundary >= SLOT_COUNT;
}

// "21:00" / "07:30", or "9:00 PM" with twelveHour, like the status bar clock.
inline void formatSlot(const uint8_t slot, const bool twelveHour, char* buf, const size_t bufSize) {
  const int hour = (slot % SLOT_COUNT) / 2;
  const int minute = (slot % 2) * 30;
  if (twelveHour) {
    const int hour12 = hour % 12 == 0 ? 12 : hour % 12;
    snprintf(buf, bufSize, "%d:%02d %s", hour12, minute, hour >= 12 ? "PM" : "AM");
  } else {
    snprintf(buf, bufSize, "%02d:%02d", hour, minute);
  }
}

// Applies the schedule when a start or end time has passed since it last acted.
// Returns true when Night mode was flipped (settings are then saved); the
// caller repaints. Does nothing while the clock chip has no valid time, on
// boards without one, or while a slide switch owns Night mode.
bool update();

// Calls update() at most once a minute, or on the next call after
// requestReapply(). For the main loop.
bool poll(uint32_t nowMs);

// Forget the last boundary acted on, so the next poll() applies the schedule.
// Call after Night Shift is turned on or its times change.
void requestReapply();

}  // namespace nightShift
