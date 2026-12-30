#include "DictionarySync.h"

#include <Arduino.h>
#include <ArduinoJson.h>
#include <HalStorage.h>
#include <Logging.h>
#include <TrustedTime.h>

#include <algorithm>
#include <cstring>
#include <string>
#include <vector>

#include "CrossPointSettings.h"
#include "CrossPointState.h"
#include "DictionaryRegistry.h"
#include "NovelKiteAccount.h"
#include "OpdsServerStore.h"
#include "SleepDeadline.h"
#include "StorageUse.h"
#include "network/HttpDownloader.h"
#include "network/VerifiedDownload.h"

namespace {
// When the last check and attempt were, and the folder this reader last turned on.
constexpr char STATE_FILE[] = "/.crosspoint/dictionary-sync.json";
// The server's answer, read from the card so it never sits in memory next to the TLS session.
constexpr char INFO_FILE[] = "/.crosspoint/dictionary-info.json";
constexpr char INFO_URL[] = "https://app.novelkite.com/api/reader/dictionary";
constexpr char ROOT[] = "/dictionaries";
// The registry also reads this hidden root; a folder name used there is not free either.
constexpr char HIDDEN_ROOT[] = "/.dictionaries";
// In each folder this reader made: {"id", "v", "done"}. Folders without it are never touched.
constexpr char MARKER[] = ".novelkite";
constexpr int64_t REFRESH_AFTER_S = 2 * 60 * 60;
constexpr int64_t MORE_AFTER_S = 10 * 60;
constexpr size_t MAX_INFO_BYTES = 4096;
constexpr size_t MAX_FILES = 8;
constexpr uint32_t MAX_FILE_BYTES = 0x7fffffff;
// Downloads stop after this, mid-file; the next sleep carries on from the last checkpoint.
constexpr unsigned long SYNC_BUDGET_MS = 60 * 1000;
// Room left on the card after the download.
constexpr uint64_t FREE_MARGIN_BYTES = 16ull * 1024 * 1024;
// The info request gets less, so the downloads keep most of the minute.
constexpr unsigned long INFO_BUDGET_MS = 20 * 1000;
// After this many files of one version fail their size or checksum check, stop until the version changes.
constexpr uint8_t MAX_FAILURES = 4;  // one torn checkpoint or bad sector is forgiven

struct State {
  int64_t at = 0;        // last check
  int64_t tried = 0;     // last attempt
  bool more = false;     // the time limit stopped a download that was getting through
  bool busy = false;     // a chosen dictionary is not complete yet
  std::string turnedOn;  // folder this reader selected in Settings
  std::string failedV;   // version the failures below are for
  uint8_t failures = 0;
};

struct RemoteFile {
  std::string name;
  uint32_t size = 0;
  uint8_t sha[32] = {};
};

struct Remote {
  std::string id;  // empty: none chosen
  std::string folder;
  std::string version;
  std::vector<RemoteFile> files;
};

struct Owned {
  std::string folder;
  std::string id;
  std::string version;
  bool done = false;
};

State loadState() {
  State state;
  std::string text;
  JsonDocument doc;
  if (Storage.exists(STATE_FILE) && Storage.readFileToString("DIC", STATE_FILE, 512, text) &&
      deserializeJson(doc, text) == DeserializationError::Ok) {
    state.at = doc["at"] | static_cast<int64_t>(0);
    state.tried = doc["tried"] | static_cast<int64_t>(0);
    state.more = doc["more"] | false;
    state.busy = doc["busy"] | false;
    state.turnedOn = doc["on"] | "";
    state.failedV = doc["fv"] | "";
    state.failures = doc["fails"] | 0;
  }
  return state;
}

void saveState(const State& state) {
  JsonDocument doc;
  doc["at"] = state.at;
  doc["tried"] = state.tried;
  doc["more"] = state.more;
  doc["busy"] = state.busy;
  doc["on"] = state.turnedOn;
  doc["fv"] = state.failedV;
  doc["fails"] = state.failures;
  String out;
  serializeJson(doc, out);
  Storage.writeFile(STATE_FILE, out);
}

std::string folderPath(const std::string& folder) { return std::string(ROOT) + "/" + folder; }

bool readMarker(const std::string& folder, Owned& out) {
  const std::string path = folderPath(folder) + "/" + MARKER;
  std::string text;
  JsonDocument doc;
  if (!Storage.exists(path.c_str()) || !Storage.readFileToString("DIC", path, 256, text) ||
      deserializeJson(doc, text) != DeserializationError::Ok) {
    return false;
  }
  out.folder = folder;
  out.id = doc["id"] | "";
  out.version = doc["v"] | "";
  out.done = doc["done"] | false;
  return true;
}

bool writeMarker(const std::string& folder, const Remote& remote, const bool done) {
  JsonDocument doc;
  doc["id"] = remote.id;
  doc["v"] = remote.version;
  doc["done"] = done;
  String out;
  serializeJson(doc, out);
  return Storage.writeFile((folderPath(folder) + "/" + MARKER).c_str(), out);
}

// The folders under /dictionaries this reader made.
std::vector<Owned> findOwned() {
  std::vector<Owned> owned;
  auto root = Storage.open(ROOT);
  if (!root || !root.isDirectory()) return owned;
  char name[DictionaryRegistry::MAX_NAME_BYTES];
  for (auto entry = root.openNextFile(); entry; entry = root.openNextFile()) {
    if (!entry.isDirectory() || entry.getName(name, sizeof(name)) == 0 || name[0] == '.') continue;
    Owned o;
    if (readMarker(name, o)) owned.push_back(std::move(o));
  }
  return owned;
}

bool heapForTls() {
  return ESP.getFreeHeap() >= HttpDownloader::MIN_TLS_FREE_HEAP &&
         ESP.getMaxAllocHeap() >= HttpDownloader::MIN_TLS_MAX_ALLOC;
}

bool endsWith(const std::string& s, const char* tail) {
  const size_t n = strlen(tail);
  return s.size() >= n && s.compare(s.size() - n, n, tail) == 0;
}

bool fetchInfo(const OpdsServer& server, const std::string& has, const SleepDeadline& deadline, Remote& out) {
  const unsigned long started = millis();
  const auto result = HttpDownloader::downloadToFile(
      INFO_URL, INFO_FILE, nullptr, nullptr, server.username, server.password,
      {{"X-NovelKite-Reader", novelkite::readerReport() + "; dict=" + (has.empty() ? "-" : has)}}, false, nullptr,
      MAX_INFO_BYTES, [started, &deadline] { return millis() - started > INFO_BUDGET_MS || deadline.passed(); });
  std::string text;
  const bool read = result == HttpDownloader::OK && Storage.readFileToString("DIC", INFO_FILE, MAX_INFO_BYTES, text);
  Storage.remove(INFO_FILE);
  JsonDocument doc;
  if (!read || deserializeJson(doc, text) != DeserializationError::Ok) {
    LOG_INF("DIC", "Dictionary check failed (%d)", static_cast<int>(result));
    return false;
  }
  // Only an explicit "" means None: a body without "id" (an error page, {}) must not delete anything.
  if (!doc["id"].is<const char*>()) {
    LOG_INF("DIC", "Dictionary check: no id in the answer");
    return false;
  }
  out.id = doc["id"].as<const char*>();
  if (out.id.empty()) return true;
  out.folder = doc["f"] | "";
  out.version = doc["v"] | "";
  const JsonArrayConst files = doc["files"].as<JsonArrayConst>();
  bool ok = verified::validId(out.id) && verified::validName(out.folder) && !out.version.empty() &&
            out.version.size() <= 40 && !files.isNull() && files.size() > 0 && files.size() <= MAX_FILES;
  for (const JsonObjectConst f : files) {
    if (!ok) break;
    RemoteFile file;
    file.name = f["n"] | "";
    const uint64_t size = f["s"] | static_cast<uint64_t>(0);
    file.size = static_cast<uint32_t>(size);
    // Names go into the download address (no spaces) and must not clash with the staging files.
    ok = verified::validName(file.name) && file.name.find(' ') == std::string::npos && !endsWith(file.name, ".part") &&
         !endsWith(file.name, ".nkp") && size > 0 && size <= MAX_FILE_BYTES &&
         verified::parseSha256(f["h"] | "", file.sha);
    for (const RemoteFile& other : out.files) ok = ok && strcasecmp(other.name.c_str(), file.name.c_str()) != 0;
    out.files.push_back(std::move(file));
  }
  // The index last: the folder only shows up in Settings once everything else is in place.
  std::stable_partition(out.files.begin(), out.files.end(),
                        [](const RemoteFile& f) { return !endsWith(f.name, ".idx"); });
  if (!ok) LOG_ERR("DIC", "Dictionary answer not usable");
  return ok;
}

// One file into <folder>/<name>, resuming where it stopped (see VerifiedDownload.h).
verified::Got downloadFile(const OpdsServer& server, const Remote& remote, const RemoteFile& want,
                           const std::string& folder, const unsigned long started, const SleepDeadline& sleepDeadline,
                           bool& cancel, size_t& got) {
  // Asked while waiting too, so a stalled server can't hold the sleep past the budget.
  const auto deadline = [&cancel, started, &sleepDeadline] {
    cancel = cancel || millis() - started > SYNC_BUDGET_MS || sleepDeadline.passed();
    return cancel;
  };
  const std::string url = std::string(INFO_URL) + "/" + remote.id + "/" + want.name;
  return verified::download(url, folderPath(folder) + "/" + want.name, want.size, want.sha, server.username,
                            server.password, deadline, got);
}

// Selects the finished dictionary unless the reader uses another one that still exists.
void turnOn(const std::string& folder, State& state) {
  std::string base;
  const char* current = SETTINGS.dictionaryName;
  const bool mayChange =
      current[0] == '\0' || state.turnedOn == current || !DictionaryRegistry::resolveBasePath(current, base);
  state.turnedOn = folder;
  if (!mayChange || folder == current) return;
  strncpy(SETTINGS.dictionaryName, folder.c_str(), sizeof(SETTINGS.dictionaryName) - 1);
  SETTINGS.dictionaryName[sizeof(SETTINGS.dictionaryName) - 1] = '\0';
  SETTINGS.saveToFile();
  LOG_INF("DIC", "Dictionary %s turned on", folder.c_str());
}

void removeOwned(const Owned& o) {
  if (strcmp(SETTINGS.dictionaryName, o.folder.c_str()) == 0) {
    SETTINGS.dictionaryName[0] = '\0';
    SETTINGS.saveToFile();
  }
  // The marker goes last, so a folder only partly removed is still known as ours next time.
  const std::string path = folderPath(o.folder);
  std::vector<std::string> names;
  {
    auto dir = Storage.open(path.c_str());
    char name[DictionaryRegistry::MAX_NAME_BYTES];
    for (auto entry = dir ? dir.openNextFile() : HalFile(); entry; entry = dir.openNextFile()) {
      if (entry.getName(name, sizeof(name)) > 0 && strcmp(name, MARKER) != 0) names.emplace_back(name);
    }
  }
  bool removed = true;
  for (const std::string& name : names) {
    const std::string file = path + "/" + name;
    removed = (Storage.remove(file.c_str()) || Storage.removeDir(file.c_str())) && removed;
  }
  if (removed) removed = Storage.remove((path + "/" + MARKER).c_str()) && Storage.rmdir(path.c_str());
  storage_use::markChanged();
  LOG_INF("DIC", "Removed dictionary %s%s", o.folder.c_str(), removed ? "" : " (not all of it)");
}
}  // namespace

bool dictsync::refreshDue() {
  if (!novelkite::account()) return false;
  const int64_t now = trustedtime::trustedNow();
  if (now <= 0) return false;
  const State state = loadState();
  const int64_t last = state.at > state.tried ? state.at : state.tried;
  if (last > now) return true;  // only after a cleared clock floor
  return now - last >= (state.more ? MORE_AFTER_S : REFRESH_AFTER_S);
}

void dictsync::noteAttempt() {
  const int64_t now = trustedtime::trustedNow();
  if (now <= 0) return;
  State state = loadState();
  state.tried = now;
  state.more = false;  // a failing network waits the full two hours
  saveState(state);
}

bool dictsync::downloading() { return novelkite::account() && loadState().busy; }

void dictsync::refresh(const SleepDeadline& deadline) {
  const OpdsServer* server = novelkite::account();
  const int64_t now = trustedtime::trustedNow();
  if (!server || now <= 0) return;
  if (!heapForTls()) {
    LOG_ERR("DIC", "Low heap for the dictionary check (%u free, %u max block)", ESP.getFreeHeap(),
            ESP.getMaxAllocHeap());
    return;
  }
  const unsigned long started = millis();
  std::vector<Owned> owned = findOwned();
  std::string has;
  for (const Owned& o : owned) {
    if (o.done) has = o.id;
  }
  Remote remote;
  if (!fetchInfo(*server, has, deadline, remote)) return;

  State state = loadState();
  state.at = now;
  state.more = false;
  // A finished older dictionary stays usable until the new one is complete; half-done ones go now.
  const Owned* kept = nullptr;
  std::vector<const Owned*> replaced;
  for (const Owned& o : owned) {
    if (!remote.id.empty() && o.id == remote.id && o.version == remote.version && !kept) {
      kept = &o;
    } else if (!remote.id.empty() && o.done) {
      replaced.push_back(&o);
    } else {
      removeOwned(o);
    }
  }
  const auto finish = [&] {
    for (const Owned* o : replaced) removeOwned(*o);
    state.busy = false;
    saveState(state);
  };
  if (remote.id.empty()) {
    finish();
    LOG_INF("DIC", "No dictionary chosen");
    return;
  }
  if (kept && kept->done) {
    // A reset right after the marker was written can leave it finished but never selected.
    if (state.turnedOn != kept->folder) turnOn(kept->folder, state);
    finish();
    return;
  }
  if (state.failedV != remote.version) {
    state.failedV = remote.version;
    state.failures = 0;
  }
  if (state.failures >= MAX_FAILURES) {
    LOG_ERR("DIC", "Dictionary %s failed %u times; waiting for a new version", remote.id.c_str(), state.failures);
    state.busy = false;
    saveState(state);
    return;
  }

  // A name in use (the customer's own folder, in either root, or an older one of ours) is left alone.
  std::string folder = kept ? kept->folder : std::string();
  for (int n = 0; folder.empty() && n < 3; ++n) {
    const std::string name = n == 0 ? remote.folder : remote.folder + (n == 1 ? " NovelKite" : " NovelKite 2");
    if (!Storage.exists(folderPath(name).c_str()) && !Storage.exists((std::string(HIDDEN_ROOT) + "/" + name).c_str())) {
      folder = name;
    }
  }
  if (folder.empty()) {
    LOG_ERR("DIC", "Folders for %s are taken; not downloading", remote.id.c_str());
    state.busy = false;
    saveState(state);
    return;
  }
  Storage.ensureDirectoryExists(ROOT);
  Storage.ensureDirectoryExists(folderPath(folder).c_str());
  if (!kept && !writeMarker(folder, remote, false)) {
    LOG_ERR("DIC", "Can't write to %s", folder.c_str());
    saveState(state);
    return;
  }

  uint64_t left = 0;
  for (const RemoteFile& f : remote.files) {
    const size_t have = verified::fileSize(folderPath(folder) + "/" + f.name);
    if (have != f.size) left += f.size;
  }
  if (APP_STATE.storageTotalBytes > 0 &&
      APP_STATE.storageTotalBytes - std::min(APP_STATE.storageUsedBytes, APP_STATE.storageTotalBytes) <
          left + FREE_MARGIN_BYTES) {
    // Tried again every two hours, in case room is made.
    LOG_ERR("DIC", "Not enough room on the card for %s (%llu bytes)", remote.id.c_str(),
            static_cast<unsigned long long>(left));
    state.busy = false;
    saveState(state);
    return;
  }

  bool cancel = false;
  size_t got = 0;
  verified::Got outcome = verified::Got::Done;
  for (const RemoteFile& f : remote.files) {
    if (millis() - started > SYNC_BUDGET_MS || deadline.passed() || !heapForTls()) {
      outcome = verified::Got::Stopped;
      break;
    }
    outcome = downloadFile(*server, remote, f, folder, started, deadline, cancel, got);
    if (outcome != verified::Got::Done) break;
  }
  if (outcome == verified::Got::Done) {
    writeMarker(folder, remote, true);
    turnOn(folder, state);
    state.failures = 0;
    finish();
  } else {
    state.busy = true;
    if (outcome == verified::Got::Bad && state.failures < UINT8_MAX) state.failures++;
    // Sooner only while downloads are getting through; a failure waits the normal two hours.
    state.more = outcome == verified::Got::Stopped && got > 0;
    saveState(state);
  }
  LOG_INF("DIC", "Dictionary %s: %u bytes this time%s", remote.id.c_str(), static_cast<unsigned>(got),
          outcome == verified::Got::Done ? ", complete"
          : state.more                   ? ", more next time"
                                         : "");
}
