#include "CalendarEvents.h"

#include <ArduinoJson.h>

#include <algorithm>
#include <cstdio>
#include <cstring>

namespace {
// Days since 1970-01-01 for a civil date (Howard Hinnant's days_from_civil).
int64_t daysFromCivil(int year, const unsigned month, const unsigned day) {
  year -= month <= 2;
  const int era = (year >= 0 ? year : year - 399) / 400;
  const unsigned yoe = static_cast<unsigned>(year - era * 400);
  const unsigned doy = (153 * (month + (month > 2 ? -3 : 9)) + 2) / 5 + day - 1;
  const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return static_cast<int64_t>(era) * 146097 + static_cast<int64_t>(doe) - 719468;
}

int64_t daysOf(const uint32_t ymd) { return daysFromCivil(static_cast<int>(ymd / 10000), ymd / 100 % 100, ymd % 100); }

// "YYYY-MM-DD" -> YYYYMMDD, or 0.
uint32_t dateFrom(const char* text) {
  unsigned y, m, d;
  char tail;
  if (!text || std::sscanf(text, "%4u-%2u-%2u%c", &y, &m, &d, &tail) != 3) return 0;
  if (y < 2000 || y > 2199 || m < 1 || m > 12 || d < 1 || d > 31) return 0;
  return y * 10000 + m * 100 + d;
}
}  // namespace

bool calendar::parse(const char* json, const size_t len, const uint32_t today, std::vector<Event>& out) {
  out.clear();
  JsonDocument doc;
  if (deserializeJson(doc, json, len) != DeserializationError::Ok) return false;
  const uint32_t saved = dateFrom(doc["date"] | "");
  if (!saved || !doc["events"].is<JsonArrayConst>()) return false;
  const int64_t shift = daysOf(today) - daysOf(saved);  // 0 same day, 1 saved yesterday
  if (shift < 0 || shift > 1) return false;
  out.reserve(doc["events"].size());
  for (const JsonObjectConst e : doc["events"].as<JsonArrayConst>()) {
    const int day = (e["d"] | -1) - static_cast<int>(shift);
    if (day < 0 || day > 1) continue;
    Event event;
    event.day = static_cast<uint8_t>(day);
    event.allDay = (e["a"] | 0) != 0;
    event.start = static_cast<uint16_t>(std::min(1440, std::max(0, e["s"] | 0)));
    event.end = static_cast<uint16_t>(std::min(1440, std::max(static_cast<int>(event.start), e["e"] | 0)));
    event.title = e["t"] | "";
    out.push_back(std::move(event));
  }
  return true;
}

void calendar::formatTime(char* out, const size_t size, const uint16_t minutes, const bool twelveHour) {
  const unsigned hour = minutes / 60 % 24, minute = minutes % 60;
  if (!twelveHour) {
    std::snprintf(out, size, "%u:%02u", hour, minute);
    return;
  }
  std::snprintf(out, size, "%u:%02u %s", hour % 12 == 0 ? 12 : hour % 12, minute, hour < 12 ? "AM" : "PM");
}

void calendar::trimPartialUtf8(char* text) {
  size_t len = std::strlen(text);
  size_t lead = len;
  while (lead > 0 && (static_cast<unsigned char>(text[lead - 1]) & 0xC0) == 0x80) --lead;
  if (lead == 0) return;
  const auto first = static_cast<unsigned char>(text[lead - 1]);
  const size_t need = first >= 0xF0 ? 4 : first >= 0xE0 ? 3 : first >= 0xC0 ? 2 : 1;
  if (len - (lead - 1) < need) text[lead - 1] = '\0';
}

bool calendar::homeLine(const std::vector<Event>& events, const uint16_t nowMinutes, const bool twelveHour,
                        const Words& words, char* out, const size_t size) {
  const Event* pick = nullptr;
  for (const Event& e : events) {  // sorted by the server: day, all-day first, start
    if (e.allDay) continue;
    if (e.day == 0 && e.end > nowMinutes) {
      pick = &e;
      break;
    }
    if (e.day == 1 && !pick) {
      pick = &e;
      break;
    }
  }
  if (!pick) return false;
  char time[16];
  formatTime(time, sizeof(time), pick->start, twelveHour);
  if (pick->day == 1) {
    std::snprintf(out, size, "%s %s %s", words.tomorrow, time, pick->title.c_str());
  } else if (pick->start <= nowMinutes) {
    std::snprintf(out, size, "%s %s", words.now, pick->title.c_str());
  } else {
    std::snprintf(out, size, "%s %s %s", words.next, time, pick->title.c_str());
  }
  trimPartialUtf8(out);
  return true;
}
