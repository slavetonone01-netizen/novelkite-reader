#include <gtest/gtest.h>

#include <cstring>
#include <string>

#include "WeatherForecast.h"

using weather::Condition;
using weather::Forecast;
using weather::formatStatus;
using weather::parse;

namespace {
const char* name(const Condition condition) {
  switch (condition) {
    case Condition::Partly:
      return "Partly cloudy";
    case Condition::Rain:
      return "Rain";
    case Condition::Snow:
      return "Snow";
    default:
      return "Clear";
  }
}

Forecast parsed(const std::string& json) {
  Forecast forecast;
  EXPECT_TRUE(parse(json.data(), json.size(), forecast)) << json;
  return forecast;
}

constexpr char SAMPLE[] =
    R"({"place":"Irvine","now":{"t":61,"c":"partly"},"days":[{"d":"2026-12-21","c":"rain","hi":65,"lo":48},)"
    R"({"d":"2026-12-22","c":"snow","hi":-3,"lo":-12}],"q":"92618","u":"f","at":1797800000})";
}  // namespace

TEST(WeatherForecast, ParsesServerAnswer) {
  const Forecast f = parsed(SAMPLE);
  EXPECT_TRUE(f.hasNow);
  EXPECT_EQ(f.nowTemp, 61);
  EXPECT_EQ(f.nowCondition, Condition::Partly);
  ASSERT_EQ(f.dayCount, 2);
  EXPECT_EQ(f.days[0].date, 20261221u);
  EXPECT_EQ(f.days[0].condition, Condition::Rain);
  EXPECT_EQ(f.days[0].high, 65);
  EXPECT_EQ(f.days[0].low, 48);
  EXPECT_EQ(f.days[1].condition, Condition::Snow);
  EXPECT_EQ(f.days[1].low, -12);
}

TEST(WeatherForecast, SkipsBadDaysAndUnknownConditions) {
  const Forecast f = parsed(
      R"({"days":[{"d":"21-12-2026","c":"rain","hi":1,"lo":0},{"d":"2026-12-22","c":"hail","hi":5,"lo":2},)"
      R"({"d":"2026-12-23","hi":5},{"d":"2026-12-24","c":"fog","hi":3,"lo":1},{"d":"2026-12-25","c":"fog","hi":3,"lo":1}]})");
  EXPECT_FALSE(f.hasNow);
  ASSERT_EQ(f.dayCount, 2);  // the first bad date and the day without lo are skipped, then capped at two
  EXPECT_EQ(f.days[0].date, 20261222u);
  EXPECT_EQ(f.days[0].condition, Condition::Clear);
  EXPECT_EQ(f.days[1].condition, Condition::Fog);
}

TEST(WeatherForecast, RejectsNonForecasts) {
  Forecast f;
  const std::string error = R"({"error":"not found"})";
  EXPECT_FALSE(parse(error.data(), error.size(), f));
  const std::string broken = R"({"now":{"t":)";
  EXPECT_FALSE(parse(broken.data(), broken.size(), f));
}

TEST(WeatherForecast, FormatsFreshAndStale) {
  const Forecast f = parsed(SAMPLE);
  char buf[64];
  ASSERT_TRUE(formatStatus(buf, sizeof(buf), f, 20261221, true, name));
  EXPECT_STREQ(buf, "61\xC2\xB0 Partly cloudy \xC2\xB7 65\xC2\xB0/48\xC2\xB0");
  ASSERT_TRUE(formatStatus(buf, sizeof(buf), f, 20261221, false, name));
  EXPECT_STREQ(buf, "Rain \xC2\xB7 65\xC2\xB0/48\xC2\xB0");
  ASSERT_TRUE(formatStatus(buf, sizeof(buf), f, 20261222, false, name));
  EXPECT_STREQ(buf, "Snow \xC2\xB7 -3\xC2\xB0/-12\xC2\xB0");
}

TEST(WeatherForecast, CompactLeavesOutTheCondition) {
  const Forecast f = parsed(SAMPLE);
  char buf[64];
  ASSERT_TRUE(formatStatus(buf, sizeof(buf), f, 20261221, true, nullptr));
  EXPECT_STREQ(buf, "61\xC2\xB0 \xC2\xB7 65\xC2\xB0/48\xC2\xB0");
  ASSERT_TRUE(formatStatus(buf, sizeof(buf), f, 20261221, false, nullptr));
  EXPECT_STREQ(buf, "65\xC2\xB0/48\xC2\xB0");
}

TEST(WeatherForecast, NothingForAnotherDayOrSmallBuffer) {
  const Forecast f = parsed(SAMPLE);
  char buf[64];
  EXPECT_FALSE(formatStatus(buf, sizeof(buf), f, 20261223, true, name));
  char tiny[8];
  EXPECT_FALSE(formatStatus(tiny, sizeof(tiny), f, 20261221, true, name));
}
