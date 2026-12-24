#include <gtest/gtest.h>

#include <cstring>
#include <string>
#include <vector>

#include "CalendarEvents.h"

using calendar::Event;

namespace {
const calendar::Words WORDS{"Next:", "Now:", "Tomorrow"};

const char* const SAVED = R"({"linked":true,"date":"2026-12-21","events":[
  {"d":0,"s":0,"e":1440,"a":1,"t":"Holiday"},
  {"d":0,"s":540,"e":570,"t":"Standup"},
  {"d":0,"s":900,"e":960,"t":"Dentist"},
  {"d":1,"s":0,"e":1440,"a":1,"t":"Holiday"},
  {"d":1,"s":600,"e":660,"t":"Lunch with Sam"}]})";

std::vector<Event> parsed(const uint32_t today) {
  std::vector<Event> events;
  EXPECT_TRUE(calendar::parse(SAVED, std::strlen(SAVED), today, events));
  return events;
}

std::string line(const std::vector<Event>& events, const uint16_t now, const bool twelveHour = true) {
  char out[96];
  return calendar::homeLine(events, now, twelveHour, WORDS, out, sizeof(out)) ? out : "";
}
}  // namespace

TEST(CalendarEvents, ParsesTodayAndTomorrow) {
  const auto events = parsed(20261221);
  ASSERT_EQ(events.size(), 5u);
  EXPECT_TRUE(events[0].allDay);
  EXPECT_EQ(events[2].title, "Dentist");
  EXPECT_EQ(events[2].start, 900);
  EXPECT_EQ(events[4].day, 1);
}

TEST(CalendarEvents, AnswerFromYesterdayGivesTomorrowAsToday) {
  const auto events = parsed(20261222);
  ASSERT_EQ(events.size(), 2u);
  EXPECT_EQ(events[1].day, 0);
  EXPECT_EQ(events[1].title, "Lunch with Sam");
}

TEST(CalendarEvents, OlderAnswerSaysNothing) {
  std::vector<Event> events;
  EXPECT_FALSE(calendar::parse(SAVED, std::strlen(SAVED), 20261223, events));
  EXPECT_FALSE(calendar::parse(SAVED, std::strlen(SAVED), 20261220, events));  // clock behind the answer
  EXPECT_FALSE(calendar::parse("{\"linked\":false}", 16, 20261221, events));
}

TEST(CalendarEvents, HomeLineNextNowTomorrow) {
  const auto events = parsed(20261221);
  EXPECT_EQ(line(events, 480), "Next: 9:00 AM Standup");
  EXPECT_EQ(line(events, 550), "Now: Standup");
  EXPECT_EQ(line(events, 600), "Next: 3:00 PM Dentist");
  EXPECT_EQ(line(events, 600, false), "Next: 15:00 Dentist");
  EXPECT_EQ(line(events, 1000), "Tomorrow 10:00 AM Lunch with Sam");
}

TEST(CalendarEvents, OnlyAllDayShowsNothing) {
  const char* json = R"({"date":"2026-12-21","events":[{"d":0,"s":0,"e":1440,"a":1,"t":"Holiday"}]})";
  std::vector<Event> events;
  ASSERT_TRUE(calendar::parse(json, std::strlen(json), 20261221, events));
  EXPECT_EQ(line(events, 600), "");
}

TEST(CalendarEvents, FormatsMidnightAndNoon) {
  char out[16];
  calendar::formatTime(out, sizeof(out), 0, true);
  EXPECT_STREQ(out, "12:00 AM");
  calendar::formatTime(out, sizeof(out), 720, true);
  EXPECT_STREQ(out, "12:00 PM");
  calendar::formatTime(out, sizeof(out), 65, false);
  EXPECT_STREQ(out, "1:05");
}

TEST(CalendarEvents, TrimsACharacterCutInHalf) {
  char cut[] = "Next: \xD0\x92\xD1";  // "Next: В" and half of the next Cyrillic letter
  calendar::trimPartialUtf8(cut);
  EXPECT_STREQ(cut, "Next: \xD0\x92");
  char whole[] = "Next: \xE6\x97\xA5";  // a whole CJK character stays
  calendar::trimPartialUtf8(whole);
  EXPECT_STREQ(whole, "Next: \xE6\x97\xA5");
  char ascii[] = "Next: Dentist";
  calendar::trimPartialUtf8(ascii);
  EXPECT_STREQ(ascii, "Next: Dentist");
}
