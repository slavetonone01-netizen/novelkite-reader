#include "Calendar.h"

#include <ArduinoJson.h>
#include <HalClock.h>
#include <HalStorage.h>
#include <I18n.h>
#include <Logging.h>
#include <TrustedTime.h>

#include <cstdio>
#include <cstring>
#include <ctime>
#include <string>

#include "CrossPointSettings.h"
#include "NovelKiteAccount.h"
#include "OpdsServerStore.h"
#include "UtcOffset.h"
#include "network/HttpDownloader.h"

namespace {
constexpr char CALENDAR_FILE[] = "/.crosspoint/calendar.json";
constexpr char CALENDAR_URL[] = "https://app.novelkite.com/api/calendar";
constexpr int64_t REFRESH_AFTER_S = 2 * 60 * 60;
// Without a linked calendar, ask again with the weather, so one linked later shows up soon.
constexpr int64_t UNLINKED_REFRESH_AFTER_S = 3 * 60 * 60;
// The server sends at most 40 events with titles up to 60 characters.
constexpr size_t MAX_BODY_BYTES = 8192;
constexpr size_t MAX_SAVED_BYTES = MAX_BODY_BYTES + 256;

bool localToday(uint32_t& ymd, uint16_t& minutes) {
  struct tm local;
  if (trustedtime::trustedNow() <= 0 || !halClock.localTime(local)) return false;
  ymd = static_cast<uint32_t>((local.tm_year + 1900) * 10000 + (local.tm_mon + 1) * 100 + local.tm_mday);
  minutes = static_cast<uint16_t>(local.tm_hour * 60 + local.tm_min);
  return true;
}

// "YYYY-MM-DD" for a date as YYYYMMDD.
void dateText(const uint32_t ymd, char (&out)[11]) {
  snprintf(out, sizeof(out), "%04u-%02u-%02u", static_cast<unsigned>(ymd / 10000),
           static_cast<unsigned>(ymd / 100 % 100), static_cast<unsigned>(ymd % 100));
}

bool loadSaved(std::string& text) {
  return Storage.exists(CALENDAR_FILE) && Storage.readFileToString("CAL", CALENDAR_FILE, MAX_SAVED_BYTES, text);
}
}  // namespace

bool calendar::refreshDue() {
  if (!novelkite::account()) return false;
  const int64_t now = trustedtime::trustedNow();
  uint32_t today;
  uint16_t minutes;
  if (now <= 0 || !localToday(today, minutes)) return false;
  std::string text;
  JsonDocument saved;
  if (!loadSaved(text) || deserializeJson(saved, text) != DeserializationError::Ok) return true;
  const int64_t fetchedAt = saved["at"] | static_cast<int64_t>(0);
  const int64_t triedAt = saved["tried"] | static_cast<int64_t>(0);
  const int64_t last = fetchedAt > triedAt ? fetchedAt : triedAt;
  if (last > now) return true;  // only after a cleared clock floor
  const bool linked = saved["linked"] | false;
  char date[11];
  dateText(today, date);
  // A new day needs its own events, but a failing fetch still waits. Compared with the day
  // we asked on, so a server answering for another date doesn't make us ask all day.
  const char* asked = saved["asked"] | (saved["date"] | "");
  if (linked && std::strcmp(asked, date) != 0 && now - last >= 15 * 60) return true;
  return now - last >= (linked ? REFRESH_AFTER_S : UNLINKED_REFRESH_AFTER_S);
}

void calendar::noteAttempt() {
  const int64_t now = trustedtime::trustedNow();
  if (now <= 0) return;
  std::string text;
  JsonDocument saved;
  if (!loadSaved(text) || deserializeJson(saved, text) != DeserializationError::Ok) saved.clear();
  saved["tried"] = now;
  String out;
  serializeJson(saved, out);
  Storage.writeFile(CALENDAR_FILE, out);
}

void calendar::refresh() {
  const OpdsServer* server = novelkite::account();
  int offset;
  const int64_t now = trustedtime::trustedNow();
  uint32_t today;
  uint16_t minutes;
  if (!server || now <= 0 || !clocktz::utcOffsetMinutes(offset) || !localToday(today, minutes)) return;
  char url[sizeof(CALENDAR_URL) + 16];
  snprintf(url, sizeof(url), "%s?tz=%d", CALENDAR_URL, offset);

  std::string body;
  body.reserve(1024);
  int status = 0;
  HttpDownloader::FetchOptions options;
  options.username = server->username;
  options.password = server->password;
  options.statusOut = &status;
  options.headers.emplace_back("X-NovelKite-Reader", novelkite::readerReport());
  const bool ok = HttpDownloader::fetchUrl(
      url,
      [&body](const uint8_t* data, const size_t len) {
        if (body.size() + len > MAX_BODY_BYTES) return false;
        body.append(reinterpret_cast<const char*>(data), len);
        return true;
      },
      options);
  JsonDocument doc;
  const bool parsed = ok && status == 200 && deserializeJson(doc, body) == DeserializationError::Ok;
  std::string().swap(body);  // the document holds its own copy
  if (!parsed) {
    LOG_INF("CAL", "Calendar fetch failed (HTTP %d)", status);
    return;  // the saved events stay; noteAttempt() spaces out the next try
  }
  char asked[11];
  dateText(today, asked);
  doc["at"] = now;
  doc["asked"] = asked;
  String out;
  serializeJson(doc, out);
  if (!Storage.writeFile(CALENDAR_FILE, out)) LOG_ERR("CAL", "Could not save the calendar");
  LOG_INF("CAL", "Calendar saved (%s)", (doc["linked"] | false) ? "linked" : "no calendar linked");
}

bool calendar::load(std::vector<Event>& out) {
  uint32_t today;
  uint16_t minutes;
  std::string text;
  if (!novelkite::account() || !localToday(today, minutes) || !loadSaved(text)) return false;
  return parse(text.data(), text.size(), today, out) && !out.empty();
}

bool calendar::homeLine(char* out, const size_t size) {
  uint32_t today;
  uint16_t minutes;
  std::vector<Event> events;
  if (!localToday(today, minutes) || !load(events)) return false;
  const Words words{tr(STR_CALENDAR_NEXT), tr(STR_CALENDAR_NOW), tr(STR_CALENDAR_TOMORROW)};
  return calendar::homeLine(events, minutes, SETTINGS.clockFormat == 1, words, out, size);
}
