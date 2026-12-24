#pragma once

#include <cstddef>
#include <cstdint>

// The forecast NovelKite's server sends for the Home screen (/api/weather):
// {"place":"Irvine","now":{"t":61,"c":"partly"},"days":[{"d":"2026-12-21","c":"rain","hi":65,"lo":48}, ...]}
// Temperatures are whole degrees in the units asked for.
namespace weather {

enum class Condition : uint8_t { Clear, Partly, Cloudy, Fog, Rain, Sleet, Snow, Thunder };

struct Day {
  uint32_t date = 0;  // local date as yyyymmdd
  Condition condition = Condition::Clear;
  int16_t high = 0;
  int16_t low = 0;
};

struct Forecast {
  static constexpr size_t MAX_DAYS = 2;
  bool hasNow = false;
  int16_t nowTemp = 0;
  Condition nowCondition = Condition::Clear;
  Day days[MAX_DAYS];
  uint8_t dayCount = 0;
};

// Parses a server answer; false when it is not one.
bool parse(const char* json, size_t length, Forecast& out);

// The Home status text, e.g. "62° Partly cloudy · 63°/48°", or without the
// condition word ("62° · 63°/48°") when conditionName is null. `now` is shown
// only when the forecast is fresh; the rest needs the entry for `today`.
// Returns false (and writes nothing useful) when there is nothing to show.
bool formatStatus(char* buf, size_t size, const Forecast& forecast, uint32_t today, bool fresh,
                  const char* (*conditionName)(Condition));

}  // namespace weather
