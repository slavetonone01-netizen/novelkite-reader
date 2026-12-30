#include "PhotoSync.h"

#include <Arduino.h>
#include <ArduinoJson.h>
#include <HalStorage.h>
#include <Logging.h>
#include <TrustedTime.h>

#include <cstring>
#include <map>
#include <string>
#include <vector>

#include "CrossPointSettings.h"
#include "NovelKiteAccount.h"
#include "OpdsServerStore.h"
#include "PhotoSyncPlan.h"
#include "SleepDeadline.h"
#include "network/HttpDownloader.h"
#include "util/BookCacheUtils.h"

namespace {
// The photos this reader saved (id -> path); only these files are ever moved or deleted.
constexpr char OWNED_FILE[] = "/.crosspoint/photos.json";
// When the last check and attempt were, kept apart so recording an attempt never rewrites the list above.
constexpr char STATE_FILE[] = "/.crosspoint/photos-sync.json";
// The server's list, downloaded to the card so it never sits in memory next to the TLS session.
constexpr char LIST_FILE[] = "/.crosspoint/photos-list.json";
constexpr char LIST_URL[] = "https://app.novelkite.com/api/reader/photos";
constexpr int64_t REFRESH_AFTER_S = 2 * 60 * 60;
// Sooner when the time limit left photos to download.
constexpr int64_t MORE_AFTER_S = 10 * 60;
// The server keeps at most 100 photos with names of at most 40 bytes: about 9 KB of list, 8 KB saved.
constexpr size_t MAX_LIST_BYTES = 16 * 1024;
constexpr size_t MAX_OWNED_BYTES = 16 * 1024;
// Downloads stop after this, mid-download while data arrives; a stalled connection
// still waits out the downloader's own timeout.
constexpr unsigned long SYNC_BUDGET_MS = 60 * 1000;
constexpr int MAX_NAME_TRIES = 20;

struct State {
  int64_t at = 0;         // last check
  int64_t tried = 0;      // last attempt
  bool more = false;      // the time limit left photos to download
  bool switched = false;  // the sleep screen was set to Custom for the first sleep photo
};

State loadState() {
  State state;
  std::string text;
  JsonDocument doc;
  if (Storage.exists(STATE_FILE) && Storage.readFileToString("PHO", STATE_FILE, 512, text) &&
      deserializeJson(doc, text) == DeserializationError::Ok) {
    state.at = doc["at"] | static_cast<int64_t>(0);
    state.tried = doc["tried"] | static_cast<int64_t>(0);
    state.more = doc["more"] | false;
    state.switched = doc["switched"] | false;
  }
  return state;
}

void saveState(const State& state) {
  JsonDocument doc;
  doc["at"] = state.at;
  doc["tried"] = state.tried;
  doc["more"] = state.more;
  doc["switched"] = state.switched;
  String out;
  serializeJson(doc, out);
  Storage.writeFile(STATE_FILE, out);
}

// False when the saved list exists but can't be read; then nothing may be
// changed, or the reader would forget files it saved and download copies.
bool loadOwned(std::map<std::string, std::string>& owned) {
  owned.clear();
  if (!Storage.exists(OWNED_FILE)) return true;
  std::string text;
  JsonDocument doc;
  if (!Storage.readFileToString("PHO", OWNED_FILE, MAX_OWNED_BYTES, text) ||
      deserializeJson(doc, text) != DeserializationError::Ok) {
    return false;
  }
  for (const JsonPairConst item : doc["files"].as<JsonObjectConst>()) {
    if (item.value().is<const char*>()) owned[item.key().c_str()] = item.value().as<const char*>();
  }
  return true;
}

// Saved after every change, so a reset mid-sync leaves no file the reader doesn't know it owns.
void saveOwned(const std::map<std::string, std::string>& owned) {
  JsonDocument doc;
  const JsonObject files = doc["files"].to<JsonObject>();
  for (const auto& [id, path] : owned) files[id] = path;
  String out;
  serializeJson(doc, out);
  if (!Storage.writeFile(OWNED_FILE, out)) LOG_ERR("PHO", "Could not save the photo list");
}

// "/Photos/Beach.bmp", then "/Photos/Beach (2).bmp" and so on.
std::string candidate(const std::string& path, const int n) {
  if (n == 1) return path;
  return path.substr(0, path.size() - 4) + " (" + std::to_string(n) + ").bmp";
}

// A free name for the photo at `to`, or `current` when it already has one of
// those names (the card ignores case); empty when none is free.
std::string placeFor(const std::string& to, const std::string& current) {
  for (int n = 1; n <= MAX_NAME_TRIES; ++n) {
    const std::string path = candidate(to, n);
    if (!current.empty() && strcasecmp(path.c_str(), current.c_str()) == 0) return current;
    if (!Storage.exists(path.c_str())) return path;
  }
  return {};
}

bool heapForTls() {
  return ESP.getFreeHeap() >= HttpDownloader::MIN_TLS_FREE_HEAP &&
         ESP.getMaxAllocHeap() >= HttpDownloader::MIN_TLS_MAX_ALLOC;
}

bool fetchList(const OpdsServer& server, const HttpDownloader::ProgressCallback& watch, const bool* cancel,
               std::vector<photosync::Remote>& out) {
  if (!heapForTls()) {
    LOG_ERR("PHO", "Low heap for the photo list (%u free, %u max block)", ESP.getFreeHeap(), ESP.getMaxAllocHeap());
    return false;
  }
  const auto result =
      HttpDownloader::downloadToFile(LIST_URL, LIST_FILE, watch, cancel, server.username, server.password,
                                     {{"X-NovelKite-Reader", novelkite::readerReport()}});
  std::string text;
  const bool read = result == HttpDownloader::OK && Storage.readFileToString("PHO", LIST_FILE, MAX_LIST_BYTES, text);
  Storage.remove(LIST_FILE);
  JsonDocument doc;
  if (!read || deserializeJson(doc, text) != DeserializationError::Ok) {
    LOG_INF("PHO", "Photo list failed (%d)", static_cast<int>(result));
    return false;
  }
  std::string().swap(text);
  const JsonArrayConst photos = doc["photos"].as<JsonArrayConst>();
  out.reserve(photos.size());
  for (const JsonObjectConst p : photos) {
    const char* id = p["id"] | "";
    const char* name = p["n"] | "";
    // The server sends names safe for the card; this guards the folder structure anyway.
    if (!*id || !*name || std::strchr(name, '/') || std::strchr(name, '\\')) continue;
    out.push_back({id, name, (p["s"] | 0) != 0});
  }
  return true;
}

bool inSleepFolder(const std::string& path) { return path.rfind("/sleep/", 0) == 0; }
}  // namespace

bool photosync::refreshDue() {
  if (!novelkite::account()) return false;
  const int64_t now = trustedtime::trustedNow();
  if (now <= 0) return false;
  const State state = loadState();
  const int64_t last = state.at > state.tried ? state.at : state.tried;
  if (last > now) return true;  // only after a cleared clock floor
  return now - last >= (state.more ? MORE_AFTER_S : REFRESH_AFTER_S);
}

void photosync::noteAttempt() {
  const int64_t now = trustedtime::trustedNow();
  if (now <= 0) return;
  State state = loadState();
  state.tried = now;
  state.more = false;  // a failing network waits the full two hours
  saveState(state);
}

void photosync::refresh(const SleepDeadline& deadline) {
  const OpdsServer* server = novelkite::account();
  const int64_t now = trustedtime::trustedNow();
  if (!server || now <= 0 || deadline.passed()) return;
  std::map<std::string, std::string> owned;
  if (!loadOwned(owned)) {
    LOG_ERR("PHO", "Photo list on the card can't be read; not syncing");
    return;
  }

  const unsigned long started = millis();
  bool cancel = false;
  const auto watch = [&cancel, started, &deadline](size_t, size_t) {
    cancel = millis() - started > SYNC_BUDGET_MS || deadline.passed();
  };
  std::vector<Remote> remote;
  if (!fetchList(*server, watch, &cancel, remote)) return;

  State state = loadState();
  state.more = false;
  bool placedSleepPhoto = false;
  bool stopped = false;  // later downloads wait for the next sleep
  int downloaded = 0;
  for (const Step& step : plan(remote, owned)) {
    if (step.kind == Step::Remove) {
      if (Storage.exists(step.from.c_str())) Storage.remove(step.from.c_str());
      sleepImageChanged(step.from.c_str());
      owned.erase(step.id);
      saveOwned(owned);
      continue;
    }
    // A file deleted on the card is downloaded again.
    const bool have = step.kind == Step::Move && Storage.exists(step.from.c_str());
    if (!have && (stopped || millis() - started > SYNC_BUDGET_MS || deadline.passed() || !heapForTls())) {
      stopped = true;
      // Sooner only when downloads are getting through; otherwise the normal two hours.
      state.more = downloaded > 0;
      continue;
    }
    const std::string folder = step.to.substr(0, step.to.rfind('/'));
    Storage.ensureDirectoryExists(folder.c_str());
    const std::string place = placeFor(step.to, have ? step.from : std::string());
    if (place.empty()) continue;
    if (have) {
      if (place != step.from && Storage.rename(step.from.c_str(), place.c_str())) {
        sleepImageChanged(step.from.c_str());
        owned[step.id] = place;
        saveOwned(owned);
        placedSleepPhoto |= inSleepFolder(place);
      }
      continue;
    }
    const std::string url = std::string(LIST_URL) + "/" + step.id;
    const auto result = HttpDownloader::downloadToFile(url, place, watch, &cancel, server->username, server->password);
    if (result == HttpDownloader::OK) {
      owned[step.id] = place;
      saveOwned(owned);
      placedSleepPhoto |= inSleepFolder(place);
      ++downloaded;
    } else if (cancel) {
      stopped = true;
      state.more = downloaded > 0;
    } else {
      // A failing photo or a full card waits the normal two hours, not every sleep.
      LOG_ERR("PHO", "Photo %s not downloaded (%d)", step.id.c_str(), static_cast<int>(result));
    }
  }
  // Photos whose files were deleted on the card come back at the next check.
  bool forgot = false;
  for (auto it = owned.begin(); it != owned.end();) {
    if (!Storage.exists(it->second.c_str())) {
      it = owned.erase(it);
      forgot = true;
    } else {
      ++it;
    }
  }
  if (forgot) saveOwned(owned);

  // Ticking "Sleep screen" on the account page should show the photo, so the
  // first one switches the default NovelKite sleep screen to Custom, once.
  if (placedSleepPhoto && !state.switched) {
    state.switched = true;
    if (SETTINGS.sleepScreen == CrossPointSettings::NOVELKITE) {
      SETTINGS.sleepScreen = CrossPointSettings::CUSTOM;
      SETTINGS.saveToFile();
    }
  }
  state.at = now;
  saveState(state);
  LOG_INF("PHO", "Photos: %u on the account, %d downloaded%s", static_cast<unsigned>(remote.size()), downloaded,
          state.more ? ", more next time" : "");
}
