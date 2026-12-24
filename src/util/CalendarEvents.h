#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

// The calendar answer from NovelKite's server (/api/calendar), as kept in
// /.crosspoint/calendar.json: {"date":"YYYY-MM-DD","events":[{d,s,e,a,t}]},
// d 0 = that date, 1 = the day after; s/e minutes from midnight; a all-day.
namespace calendar {

struct Event {
  uint8_t day = 0;  // 0 today, 1 tomorrow (relative to the `today` asked for)
  uint16_t start = 0;
  uint16_t end = 0;
  bool allDay = false;
  std::string title;
};

// The saved events as seen on local date `today` (YYYYMMDD): an answer saved
// yesterday still gives its "tomorrow" events as today's. False when the text
// is not an answer or is too old to say anything about today.
bool parse(const char* json, size_t len, uint32_t today, std::vector<Event>& out);

// "3:00 PM" (twelveHour) or "15:00".
void formatTime(char* out, size_t size, uint16_t minutes, bool twelveHour);

// Cuts off a UTF-8 character left incomplete at the end, as snprintf can leave it.
void trimPartialUtf8(char* text);

// Words for homeLine, from the translations.
struct Words {
  const char* next;      // "Next:"
  const char* now;       // "Now:"
  const char* tomorrow;  // "Tomorrow"
};

// The Home line for the first timed event still to come or going on at
// `nowMinutes`: "Next: 3:00 PM Dentist", "Now: Meeting", or the first timed
// event tomorrow, "Tomorrow 9:00 AM Standup". All-day events are left to the
// Today screen. False when there is nothing to show.
bool homeLine(const std::vector<Event>& events, uint16_t nowMinutes, bool twelveHour, const Words& words, char* out,
              size_t size);

}  // namespace calendar
