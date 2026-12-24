#include "WeatherForecast.h"

#include <ArduinoJson.h>

#include <cstdio>
#include <cstring>

namespace {
constexpr struct {
  const char* name;
  weather::Condition condition;
} CONDITIONS[] = {
    {"clear", weather::Condition::Clear},   {"partly", weather::Condition::Partly},
    {"cloudy", weather::Condition::Cloudy}, {"fog", weather::Condition::Fog},
    {"rain", weather::Condition::Rain},     {"sleet", weather::Condition::Sleet},
    {"snow", weather::Condition::Snow},     {"thunder", weather::Condition::Thunder},
};

// Unknown names read as clear, so a condition the server adds later still shows temperatures.
weather::Condition conditionFrom(const char* name) {
  if (name) {
    for (const auto& entry : CONDITIONS) {
      if (std::strcmp(entry.name, name) == 0) return entry.condition;
    }
  }
  return weather::Condition::Clear;
}

// "2026-12-21" -> 20261221, or 0.
uint32_t dateFrom(const char* text) {
  if (!text || std::strlen(text) != 10 || text[4] != '-' || text[7] != '-') return 0;
  uint32_t digits = 0;
  for (int i = 0; i < 10; ++i) {
    if (i == 4 || i == 7) continue;
    if (text[i] < '0' || text[i] > '9') return 0;
    digits = digits * 10 + static_cast<uint32_t>(text[i] - '0');
  }
  const uint32_t month = digits / 100 % 100;
  const uint32_t day = digits % 100;
  return month >= 1 && month <= 12 && day >= 1 && day <= 31 ? digits : 0;
}
}  // namespace

bool weather::parse(const char* json, const size_t length, Forecast& out) {
  JsonDocument doc;
  if (deserializeJson(doc, json, length) != DeserializationError::Ok) return false;
  out = Forecast{};
  const JsonVariantConst now = doc["now"];
  if (now["t"].is<int>()) {
    out.hasNow = true;
    out.nowTemp = static_cast<int16_t>(now["t"].as<int>());
    out.nowCondition = conditionFrom(now["c"] | "");
  }
  for (const JsonVariantConst entry : doc["days"].as<JsonArrayConst>()) {
    if (out.dayCount == Forecast::MAX_DAYS) break;
    const uint32_t date = dateFrom(entry["d"] | "");
    if (date == 0 || !entry["hi"].is<int>() || !entry["lo"].is<int>()) continue;
    Day& day = out.days[out.dayCount++];
    day.date = date;
    day.condition = conditionFrom(entry["c"] | "");
    day.high = static_cast<int16_t>(entry["hi"].as<int>());
    day.low = static_cast<int16_t>(entry["lo"].as<int>());
  }
  return out.hasNow || out.dayCount > 0;
}

bool weather::formatStatus(char* buf, const size_t size, const Forecast& forecast, const uint32_t today,
                           const bool fresh, const char* (*conditionName)(Condition)) {
  const Day* day = nullptr;
  for (uint8_t i = 0; i < forecast.dayCount; ++i) {
    if (forecast.days[i].date == today) day = &forecast.days[i];
  }
  if (!day || size == 0) return false;
  int written;
  if (fresh && forecast.hasNow && conditionName) {
    written = std::snprintf(buf, size, "%d\xC2\xB0 %s \xC2\xB7 %d\xC2\xB0/%d\xC2\xB0", forecast.nowTemp,
                            conditionName(forecast.nowCondition), day->high, day->low);
  } else if (fresh && forecast.hasNow) {
    written =
        std::snprintf(buf, size, "%d\xC2\xB0 \xC2\xB7 %d\xC2\xB0/%d\xC2\xB0", forecast.nowTemp, day->high, day->low);
  } else if (conditionName) {
    written = std::snprintf(buf, size, "%s \xC2\xB7 %d\xC2\xB0/%d\xC2\xB0", conditionName(day->condition), day->high,
                            day->low);
  } else {
    written = std::snprintf(buf, size, "%d\xC2\xB0/%d\xC2\xB0", day->high, day->low);
  }
  return written > 0 && static_cast<size_t>(written) < size;
}
