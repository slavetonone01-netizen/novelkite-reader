#include <gtest/gtest.h>

#include <string>
#include <vector>

#include "FontSyncPlan.h"

using fontsync::Answer;
using fontsync::Failure;
using fontsync::Hooks;
using fontsync::RemoteFile;
using fontsync::RemoteFont;
using verified::Got;

namespace {
const std::string H64(64, 'a');

std::string file(const char* name, const std::string& hex = H64) {
  return std::string("{\"n\":\"") + name + "\",\"s\":10,\"h\":\"" + hex + "\"}";
}

Answer parsed(const std::string& json) {
  Answer a;
  EXPECT_TRUE(fontsync::parseAnswer(json, a)) << json;
  return a;
}

Answer sample() {
  return parsed("{\"fonts\":[{\"id\":\"lato\",\"f\":\"Lato\",\"v\":\"v1\",\"files\":[" + file("Lato_8.cpfont") +
                "]}],\"hyph\":[" + file("nl.bin") + "," + file("cs.bin", std::string(64, 'b')) + "]}");
}
}  // namespace

TEST(FontSyncPlan, AnAnswerWithoutAFontsListIsAFailedCheck) {
  Answer a;
  EXPECT_FALSE(fontsync::parseAnswer("{}", a));
  EXPECT_FALSE(fontsync::parseAnswer("{\"hyph\":[]}", a));
  EXPECT_FALSE(fontsync::parseAnswer("{\"fonts\":null}", a));
  EXPECT_FALSE(fontsync::parseAnswer("not json", a));
  // None chosen is an explicit empty list.
  EXPECT_TRUE(fontsync::parseAnswer("{\"fonts\":[],\"hyph\":[]}", a));
  EXPECT_TRUE(a.fonts.empty());
}

TEST(FontSyncPlan, RefusesNamesAndFamiliesOutsideTheFolder) {
  Answer a;
  const std::string font = "{\"fonts\":[{\"id\":\"lato\",\"f\":\"%F\",\"v\":\"v1\",\"files\":[%N]}]}";
  const auto with = [&](const std::string& family, const std::string& files) {
    std::string s = font;
    s.replace(s.find("%F"), 2, family);
    s.replace(s.find("%N"), 2, files);
    return s;
  };
  EXPECT_TRUE(fontsync::parseAnswer(with("Lato", file("Lato_8.cpfont")), a));
  Answer b;
  EXPECT_FALSE(fontsync::parseAnswer(with("../x", file("Lato_8.cpfont")), b));
  EXPECT_FALSE(fontsync::parseAnswer(with("Lato", file("../x.cpfont")), b));
  EXPECT_FALSE(fontsync::parseAnswer(with("Lato", file("x.part")), b));
  EXPECT_FALSE(fontsync::parseAnswer(with("Lato", file("x.cpfont", "zz")), b));
  EXPECT_FALSE(fontsync::parseAnswer(with("Lato", file("a.cpfont") + "," + file("A.cpfont")), b));
}

TEST(FontSyncPlan, AFailingHyphenationFileDoesNotStopAPendingFont) {
  const Answer a = sample();
  std::vector<Failure> failures;
  std::vector<std::string> calls;
  Hooks hooks;
  hooks.stop = [] { return false; };
  hooks.hyph = [&](const RemoteFile& f) {
    calls.push_back(f.name);
    return f.name == "nl.bin" ? Got::Bad : Got::Failed;
  };
  hooks.font = [&](const RemoteFont& f) {
    calls.push_back(f.id);
    return Got::Done;
  };
  EXPECT_EQ(fontsync::runAll(a, failures, hooks), Got::Done);
  EXPECT_EQ(calls, (std::vector<std::string>{"nl.bin", "cs.bin", "lato"}));

  // A Bad file is retried until MAX_FAILURES, then left until it changes; the others carry on.
  for (int i = 1; i < fontsync::MAX_FAILURES; ++i) fontsync::runAll(a, failures, hooks);
  calls.clear();
  fontsync::runAll(a, failures, hooks);
  EXPECT_EQ(calls, (std::vector<std::string>{"cs.bin", "lato"}));
}

TEST(FontSyncPlan, OnlyTheDeadlineEndsTheRun) {
  const Answer a = sample();
  std::vector<Failure> failures;
  int fontCalls = 0;
  Hooks hooks;
  hooks.stop = [] { return false; };
  hooks.hyph = [](const RemoteFile&) { return Got::Stopped; };
  hooks.font = [&](const RemoteFont&) { return ++fontCalls, Got::Done; };
  EXPECT_EQ(fontsync::runAll(a, failures, hooks), Got::Stopped);
  EXPECT_EQ(fontCalls, 0);
  hooks.hyph = [](const RemoteFile&) { return Got::Done; };
  hooks.stop = [] { return true; };
  EXPECT_EQ(fontsync::runAll(a, failures, hooks), Got::Stopped);
  EXPECT_EQ(fontCalls, 0);
}

TEST(FontSyncPlan, TwoBadFontsKeepTheirOwnCounts) {
  const Answer a =
      parsed("{\"fonts\":[{\"id\":\"lato\",\"f\":\"Lato\",\"v\":\"v1\",\"files\":[" + file("Lato_8.cpfont") +
             "]},{\"id\":\"lora\",\"f\":\"Lora\",\"v\":\"v1\",\"files\":[" + file("Lora_8.cpfont") + "]}]}");
  std::vector<Failure> failures;
  int calls = 0;
  Hooks hooks;
  hooks.stop = [] { return false; };
  hooks.hyph = [](const RemoteFile&) { return Got::Done; };
  hooks.font = [&](const RemoteFont&) { return ++calls, Got::Bad; };
  for (int i = 0; i < fontsync::MAX_FAILURES; ++i) fontsync::runAll(a, failures, hooks);
  EXPECT_EQ(calls, 2 * fontsync::MAX_FAILURES);
  calls = 0;
  fontsync::runAll(a, failures, hooks);
  EXPECT_EQ(calls, 0);

  // A new version starts over; counts for versions no longer offered are dropped.
  const Answer next = parsed("{\"fonts\":[{\"id\":\"lato\",\"f\":\"Lato\",\"v\":\"v2\",\"files\":[" +
                             file("Lato_8.cpfont") + "]}]}");
  fontsync::runAll(next, failures, hooks);
  EXPECT_EQ(calls, 1);
  ASSERT_EQ(failures.size(), 1u);
  EXPECT_EQ(failures[0].key, "f:lato:v2");
}
