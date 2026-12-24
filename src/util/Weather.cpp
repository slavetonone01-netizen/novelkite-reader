#include "Weather.h"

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
#include "UtcOffset.h"
#include "WeatherForecast.h"
#include "network/HttpDownloader.h"
#include "util/PluginHttp.h"

namespace {
constexpr char WEATHER_FILE[] = "/.crosspoint/weather.json";
constexpr char WEATHER_URL[] = "https://app.novelkite.com/api/weather";
constexpr int64_t REFRESH_AFTER_S = 3 * 60 * 60;
// A server answer is about 200 bytes; the saved file adds the place and times.
constexpr size_t MAX_BODY_BYTES = 1024;
constexpr size_t MAX_SAVED_BYTES = 2048;
// The server's answers for a place it cannot use: malformed, or not found.
constexpr int HTTP_BAD_PLACE = 400;
constexpr int HTTP_PLACE_NOT_FOUND = 422;

const char* unitsCode() { return SETTINGS.weatherUnits == CrossPointSettings::WEATHER_CELSIUS ? "c" : "f"; }

bool loadSaved(std::string& text, JsonDocument& doc) {
  return Storage.exists(WEATHER_FILE) && Storage.readFileToString("WTH", WEATHER_FILE, MAX_SAVED_BYTES, text) &&
         deserializeJson(doc, text) == DeserializationError::Ok;
}

bool forCurrentSettings(const JsonDocument& saved) {
  return std::strcmp(saved["q"] | "", SETTINGS.weatherPlace) == 0 && std::strcmp(saved["u"] | "", unitsCode()) == 0;
}

void save(const JsonDocument& doc) {
  std::string out;
  serializeJson(doc, out);
  if (!Storage.writeFile(WEATHER_FILE, String(out.c_str()))) LOG_ERR("WTH", "Could not save the weather");
}

const char* conditionName(const weather::Condition condition) {
  switch (condition) {
    case weather::Condition::Partly:
      return tr(STR_WEATHER_PARTLY);
    case weather::Condition::Cloudy:
      return tr(STR_WEATHER_CLOUDY);
    case weather::Condition::Fog:
      return tr(STR_WEATHER_FOG);
    case weather::Condition::Rain:
      return tr(STR_WEATHER_RAIN);
    case weather::Condition::Sleet:
      return tr(STR_WEATHER_SLEET);
    case weather::Condition::Snow:
      return tr(STR_WEATHER_SNOW);
    case weather::Condition::Thunder:
      return tr(STR_WEATHER_THUNDER);
    case weather::Condition::Clear:
    default:
      return tr(STR_WEATHER_CLEAR);
  }
}
}  // namespace

bool weather::refreshDue() {
  if (SETTINGS.weatherPlace[0] == '\0') return false;
  const int64_t now = trustedtime::trustedNow();
  if (now <= 0) return false;
  std::string text;
  JsonDocument saved;
  if (!loadSaved(text, saved) || !forCurrentSettings(saved)) return true;
  if (saved["notFound"] | false) return false;
  const int64_t fetchedAt = saved["at"] | static_cast<int64_t>(0);
  const int64_t triedAt = saved["tried"] | static_cast<int64_t>(0);
  const int64_t last = fetchedAt > triedAt ? fetchedAt : triedAt;
  // A time past now only comes from a cleared clock floor: refresh.
  return last > now || now - last >= REFRESH_AFTER_S;
}

void weather::noteAttempt() {
  const int64_t now = trustedtime::trustedNow();
  if (now <= 0) return;
  std::string text;
  JsonDocument saved;
  // A forecast for another place or units is of no use any more.
  if (!loadSaved(text, saved) || !forCurrentSettings(saved)) saved.clear();
  saved["q"] = SETTINGS.weatherPlace;
  saved["u"] = unitsCode();
  saved["tried"] = now;
  save(saved);
}

void weather::refresh() {
  int offset;
  const int64_t now = trustedtime::trustedNow();
  if (now <= 0 || !clocktz::utcOffsetMinutes(offset)) return;
  char tz[8];
  snprintf(tz, sizeof(tz), "%d", offset);
  const std::string url = std::string(WEATHER_URL) + "?place=" + pluginhttp::urlEncodeQuery(SETTINGS.weatherPlace) +
                          "&units=" + unitsCode() + "&tz=" + tz;

  std::string body;
  int status = 0;
  HttpDownloader::FetchOptions options;
  options.statusOut = &status;
  const bool ok = HttpDownloader::fetchUrl(
      url,
      [&body](const uint8_t* data, const size_t len) {
        if (body.size() + len > MAX_BODY_BYTES) return false;
        body.append(reinterpret_cast<const char*>(data), len);
        return true;
      },
      options);
  JsonDocument doc;
  Forecast check;
  // Asking again for a place the server cannot use only costs battery.
  if (status == HTTP_BAD_PLACE || status == HTTP_PLACE_NOT_FOUND) {
    std::string text;
    if (!loadSaved(text, doc) || !forCurrentSettings(doc)) return;
    doc["notFound"] = true;
    save(doc);
    LOG_INF("WTH", "Weather place %s not found", SETTINGS.weatherPlace);
    return;
  }
  if (!ok || status != 200 || deserializeJson(doc, body) != DeserializationError::Ok ||
      !parse(body.data(), body.size(), check)) {
    // The old forecast stays; noteAttempt() spaces out the next try.
    LOG_INF("WTH", "Weather fetch failed (HTTP %d)", status);
    return;
  }
  doc["q"] = SETTINGS.weatherPlace;
  doc["u"] = unitsCode();
  doc["at"] = now;
  save(doc);
  LOG_INF("WTH", "Weather for %s saved", SETTINGS.weatherPlace);
}

bool weather::homeStatus(char* full, const size_t fullSize, char* compact, const size_t compactSize) {
  if (SETTINGS.weatherPlace[0] == '\0') return false;
  struct tm local;
  const int64_t now = trustedtime::trustedNow();
  if (now <= 0 || !halClock.localTime(local)) return false;
  std::string text;
  JsonDocument saved;
  if (!loadSaved(text, saved) || !forCurrentSettings(saved)) return false;
  // Say so instead of showing nothing, so a mistyped place gets fixed.
  if (saved["notFound"] | false) {
    snprintf(full, fullSize, "%s", tr(STR_WEATHER_NOT_FOUND));
    snprintf(compact, compactSize, "%s", tr(STR_WEATHER_NOT_FOUND));
    return true;
  }
  Forecast forecast;
  if (!parse(text.data(), text.size(), forecast)) return false;
  const int64_t fetchedAt = saved["at"] | static_cast<int64_t>(0);
  const bool fresh = fetchedAt <= now && now - fetchedAt < REFRESH_AFTER_S;
  const uint32_t today =
      static_cast<uint32_t>((local.tm_year + 1900) * 10000 + (local.tm_mon + 1) * 100 + local.tm_mday);
  return formatStatus(full, fullSize, forecast, today, fresh, conditionName) &&
         formatStatus(compact, compactSize, forecast, today, fresh, nullptr);
}
