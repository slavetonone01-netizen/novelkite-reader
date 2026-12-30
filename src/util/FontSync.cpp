#include "FontSync.h"

#include <Arduino.h>
#include <ArduinoJson.h>
#include <FlashBlobCache.h>
#include <HalStorage.h>
#include <Logging.h>
#include <SdCardFont.h>
#include <SdCardFontRegistry.h>
#include <TrustedTime.h>

#include <algorithm>
#include <cstring>
#include <string>
#include <vector>

#include "CrossPointSettings.h"
#include "CrossPointState.h"
#include "FontSyncPlan.h"
#include "NovelKiteAccount.h"
#include "OpdsServerStore.h"
#include "SleepDeadline.h"
#include "StorageUse.h"
#include "network/HttpDownloader.h"
#include "network/VerifiedDownload.h"

namespace {
using fontsync::RemoteFile;
using fontsync::RemoteFont;

// When the last check and attempt were, failures, and the hyphenation files this reader wrote.
constexpr char STATE_FILE[] = "/.crosspoint/font-sync.json";
// The server's answer, read from the card so it never sits in memory next to the TLS session.
constexpr char INFO_FILE[] = "/.crosspoint/font-info.json";
constexpr char INFO_URL[] = "https://app.novelkite.com/api/reader/fonts";
constexpr char HYPH_URL[] = "https://app.novelkite.com/api/reader/hyphenation/";
constexpr char HYPH_DIR[] = "/hyphenation";
// In each family folder this reader made: {"id", "v"}. Folders without it are never touched.
constexpr char MARKER[] = ".novelkite";
// A family still downloading; the registry skips hidden folders.
constexpr char STAGING[] = ".nk-";
constexpr int64_t REFRESH_AFTER_S = 2 * 60 * 60;
constexpr int64_t MORE_AFTER_S = 10 * 60;
constexpr size_t MAX_INFO_BYTES = 16 * 1024;
constexpr size_t MAX_STATE_BYTES = 2048;
// A hyphenation file this board can't load (SdHyphenation.cpp) is not downloaded.
#ifdef BOARD_HAS_PSRAM
constexpr uint32_t MAX_HYPH_BYTES = 1024 * 1024;
#else
constexpr uint32_t MAX_HYPH_BYTES = FlashBlobCache::MAX_BLOB_BYTES;
#endif
constexpr uint64_t FREE_MARGIN_BYTES = 16ull * 1024 * 1024;
constexpr unsigned long INFO_BUDGET_MS = 20 * 1000;
// Downloads stop after this (or the shared sleep deadline), mid-file; the next sleep carries on.
constexpr unsigned long SYNC_BUDGET_MS = 60 * 1000;
constexpr size_t HASH_CHUNK = 1024;

struct State {
  int64_t at = 0;
  int64_t tried = 0;
  bool more = false;
  std::vector<fontsync::Failure> failures;
  std::string own;                // chosen font ids the card already had in a folder of the customer's own
  std::vector<std::string> hyph;  // "<name>:<sha256 hex>" of each hyphenation file this reader wrote
};

struct Owned {
  std::string root;
  std::string dir;
  std::string id;
  std::string version;
  bool staging = false;
};

std::string hexOf(const uint8_t sha[32]) {
  char hex[65];
  for (int i = 0; i < 32; ++i) snprintf(hex + 2 * i, 3, "%02x", sha[i]);
  return hex;
}

State loadState() {
  State state;
  std::string text;
  JsonDocument doc;
  if (Storage.exists(STATE_FILE) && Storage.readFileToString("FNT", STATE_FILE, MAX_STATE_BYTES, text) &&
      deserializeJson(doc, text) == DeserializationError::Ok) {
    state.at = doc["at"] | static_cast<int64_t>(0);
    state.tried = doc["tried"] | static_cast<int64_t>(0);
    state.more = doc["more"] | false;
    state.own = doc["own"] | "";
    for (const JsonArrayConst f : doc["fails"].as<JsonArrayConst>()) {
      state.failures.push_back({f[0] | "", static_cast<uint8_t>(f[1] | 0)});
    }
    for (const JsonVariantConst h : doc["hyph"].as<JsonArrayConst>()) state.hyph.emplace_back(h | "");
  }
  return state;
}

void saveState(const State& state) {
  JsonDocument doc;
  doc["at"] = state.at;
  doc["tried"] = state.tried;
  doc["more"] = state.more;
  doc["own"] = state.own;
  JsonArray fails = doc["fails"].to<JsonArray>();
  for (const fontsync::Failure& f : state.failures) {
    JsonArray entry = fails.add<JsonArray>();
    entry.add(f.key);
    entry.add(f.count);
  }
  JsonArray hyph = doc["hyph"].to<JsonArray>();
  for (const std::string& h : state.hyph) hyph.add(h);
  String out;
  serializeJson(doc, out);
  Storage.writeFile(STATE_FILE, out);
}

std::string join(const std::string& a, const std::string& b) { return a + "/" + b; }

bool readMarker(const std::string& path, Owned& out) {
  std::string text;
  JsonDocument doc;
  const std::string marker = join(path, MARKER);
  if (!Storage.exists(marker.c_str()) || !Storage.readFileToString("FNT", marker, 256, text) ||
      deserializeJson(doc, text) != DeserializationError::Ok) {
    return false;
  }
  out.id = doc["id"] | "";
  out.version = doc["v"] | "";
  return !out.id.empty();
}

bool writeMarker(const std::string& path, const RemoteFont& font) {
  JsonDocument doc;
  doc["id"] = font.id;
  doc["v"] = font.version;
  String out;
  serializeJson(doc, out);
  return Storage.writeFile(join(path, MARKER).c_str(), out);
}

// The family folders this reader made, finished or not, in both font roots.
std::vector<Owned> findOwned() {
  std::vector<Owned> owned;
  for (const char* root : {SdCardFontRegistry::FONTS_DIR_HIDDEN, SdCardFontRegistry::FONTS_DIR_VISIBLE}) {
    auto dir = Storage.open(root);
    if (!dir || !dir.isDirectory()) continue;
    char name[SdCardFontRegistry::FAMILY_NAME_CAPACITY];
    for (auto entry = dir.openNextFile(); entry; entry = dir.openNextFile()) {
      if (!entry.isDirectory() || entry.getName(name, sizeof(name)) == 0) continue;
      Owned o;
      o.root = root;
      o.dir = name;
      o.staging = strncmp(name, STAGING, strlen(STAGING)) == 0;
      if (readMarker(join(root, name), o)) owned.push_back(std::move(o));
    }
  }
  return owned;
}

// The reader or UI font in use: its files may be open, so it is not removed now.
bool inUse(const std::string& family) {
  return strcasecmp(family.c_str(), SETTINGS.sdFontFamilyName) == 0 ||
         strcasecmp(family.c_str(), SETTINGS.uiFontFamilyName) == 0;
}

// The marker goes last, so a folder only partly removed is still known as ours next time.
void removeFolder(const std::string& path) {
  std::vector<std::string> names;
  {
    auto dir = Storage.open(path.c_str());
    char name[SdCardFontRegistry::FAMILY_NAME_CAPACITY];
    for (auto entry = dir ? dir.openNextFile() : HalFile(); entry; entry = dir.openNextFile()) {
      if (entry.getName(name, sizeof(name)) > 0 && strcmp(name, MARKER) != 0) names.emplace_back(name);
    }
  }
  bool removed = true;
  for (const std::string& name : names) {
    const std::string file = join(path, name);
    removed = (Storage.remove(file.c_str()) || Storage.removeDir(file.c_str())) && removed;
  }
  if (removed) removed = Storage.remove(join(path, MARKER).c_str()) && Storage.rmdir(path.c_str());
  if (!removed) LOG_ERR("FNT", "Could not remove all of %s", path.c_str());
  storage_use::markChanged();
}

bool heapForTls() {
  return ESP.getFreeHeap() >= HttpDownloader::MIN_TLS_FREE_HEAP &&
         ESP.getMaxAllocHeap() >= HttpDownloader::MIN_TLS_MAX_ALLOC;
}

bool fetchInfo(const OpdsServer& server, const std::string& has, fontsync::Answer& answer,
               const SleepDeadline& deadline) {
  const unsigned long started = millis();
  const std::string url = std::string(INFO_URL) + "?b=" + std::to_string(CPFONT_VERSION);
  const auto result = HttpDownloader::downloadToFile(
      url, INFO_FILE, nullptr, nullptr, server.username, server.password,
      {{"X-NovelKite-Reader", novelkite::readerReport() + "; fonts=" + (has.empty() ? "-" : has)}}, false, nullptr,
      MAX_INFO_BYTES, [started, &deadline] { return millis() - started > INFO_BUDGET_MS || deadline.passed(); });
  std::string text;
  const bool read = result == HttpDownloader::OK && Storage.readFileToString("FNT", INFO_FILE, MAX_INFO_BYTES, text);
  Storage.remove(INFO_FILE);
  if (!read) {
    LOG_INF("FNT", "Font check failed (%d)", static_cast<int>(result));
    return false;
  }
  if (!fontsync::parseAnswer(text, answer)) {
    LOG_ERR("FNT", "Font answer not usable");
    return false;
  }
  return true;
}

bool roomFor(const uint64_t bytes) {
  if (APP_STATE.storageTotalBytes == 0) return true;
  const uint64_t used = std::min(APP_STATE.storageUsedBytes, APP_STATE.storageTotalBytes);
  return APP_STATE.storageTotalBytes - used >= bytes + FREE_MARGIN_BYTES;
}

// Whether the file at path has this SHA-256.
bool fileMatches(const std::string& path, const RemoteFile& f) {
  if (verified::fileSize(path) != f.size) return false;
  HalFile file;
  if (!Storage.openFileForRead("FNT", path, file)) return false;
  verified::Sha256 sha;
  sha.begin();
  uint8_t chunk[HASH_CHUNK];
  for (int n = file.read(chunk, sizeof(chunk)); n > 0; n = file.read(chunk, sizeof(chunk))) {
    sha.update(chunk, static_cast<size_t>(n));
  }
  file.close();
  uint8_t digest[32];
  sha.finish(digest);
  return memcmp(digest, f.sha, sizeof(digest)) == 0;
}

std::vector<std::string>::iterator recordFor(State& state, const std::string& name) {
  return std::find_if(state.hyph.begin(), state.hyph.end(),
                      [&name](const std::string& h) { return h.compare(0, name.size() + 1, name + ":") == 0; });
}

// One hyphenation file: written when missing, replaced when this reader wrote it and it changed.
// A file the customer put there is left alone, unless it is the same file (an install whose
// record was lost), which is taken as ours.
verified::Got syncHyphFile(const OpdsServer& server, const RemoteFile& f, State& state,
                           const std::function<bool()>& stop, size_t& got) {
  if (f.size > MAX_HYPH_BYTES) return verified::Got::Done;
  const std::string dest = join(HYPH_DIR, f.name);
  const std::string done = f.name + ":" + hexOf(f.sha);
  auto mine = recordFor(state, f.name);
  const bool exists = Storage.exists(dest.c_str());
  if (mine != state.hyph.end() && *mine == done && verified::fileSize(dest) == f.size) return verified::Got::Done;
  if (exists && mine == state.hyph.end()) {
    if (fileMatches(dest, f)) state.hyph.push_back(done);
    return verified::Got::Done;
  }
  if (stop() || !heapForTls()) return verified::Got::Stopped;
  if (exists) Storage.remove(dest.c_str());
  Storage.ensureDirectoryExists(HYPH_DIR);
  const verified::Got result =
      verified::download(HYPH_URL + f.name, dest, f.size, f.sha, server.username, server.password, stop, got);
  if (result == verified::Got::Done) {
    mine = recordFor(state, f.name);
    if (mine != state.hyph.end()) state.hyph.erase(mine);
    state.hyph.push_back(done);
  }
  return result;
}

// One chosen font: downloaded into its hidden staging folder, then renamed into place.
verified::Got syncFont(const OpdsServer& server, const RemoteFont& font, const std::vector<Owned>& owned,
                       std::string& own, const std::function<bool()>& stop, size_t& got) {
  const Owned* current = nullptr;
  for (const Owned& o : owned) {
    if (!o.staging && o.id == font.id) current = &o;
  }
  if (current && current->version == font.version) return verified::Got::Done;
  // A folder of that name the customer made (or Manage Fonts installed) is theirs; it counts as installed.
  if (!current && SdCardFontRegistry::findFamilyRoot(font.family.c_str())) {
    own += (own.empty() ? "" : ",") + font.id;
    return verified::Got::Done;
  }
  const std::string root = current ? current->root : SdCardFontRegistry::defaultWriteRoot();
  const std::string staging = join(root, STAGING + font.family);
  Storage.ensureDirectoryExists(root.c_str());
  if (!Storage.exists(staging.c_str()) && (!Storage.mkdir(staging.c_str()) || !writeMarker(staging, font))) {
    LOG_ERR("FNT", "Can't write to %s", staging.c_str());
    return verified::Got::Failed;
  }
  uint64_t left = 0;
  for (const RemoteFile& f : font.files) {
    if (verified::fileSize(join(staging, f.name)) != f.size) left += f.size;
  }
  if (!roomFor(left)) {
    LOG_ERR("FNT", "Not enough room on the card for %s (%llu bytes)", font.id.c_str(),
            static_cast<unsigned long long>(left));
    return verified::Got::Failed;
  }
  for (const RemoteFile& f : font.files) {
    if (stop() || !heapForTls()) return verified::Got::Stopped;
    const std::string url = std::string(INFO_URL) + "/" + font.id + "/" + f.name;
    const verified::Got result =
        verified::download(url, join(staging, f.name), f.size, f.sha, server.username, server.password, stop, got);
    if (result != verified::Got::Done) return result;
  }
  if (current) {
    if (inUse(current->dir)) return verified::Got::Done;  // swapped on a later sleep, once another font is in use
    removeFolder(join(current->root, current->dir));
  }
  if (!Storage.rename(staging.c_str(), join(root, font.family).c_str())) {
    LOG_ERR("FNT", "Can't rename %s", staging.c_str());
    return verified::Got::Failed;
  }
  storage_use::markChanged();
  LOG_INF("FNT", "Font %s installed", font.family.c_str());
  return verified::Got::Done;
}
}  // namespace

bool fontsync::refreshDue() {
  if (!novelkite::account()) return false;
  const int64_t now = trustedtime::trustedNow();
  if (now <= 0) return false;
  const State state = loadState();
  const int64_t last = state.at > state.tried ? state.at : state.tried;
  if (last > now) return true;  // only after a cleared clock floor
  return now - last >= (state.more ? MORE_AFTER_S : REFRESH_AFTER_S);
}

void fontsync::noteAttempt() {
  const int64_t now = trustedtime::trustedNow();
  if (now <= 0) return;
  State state = loadState();
  state.tried = now;
  state.more = false;  // a failing network waits the full two hours
  saveState(state);
}

void fontsync::refresh(const SleepDeadline& deadline) {
  const OpdsServer* server = novelkite::account();
  const int64_t now = trustedtime::trustedNow();
  if (!server || now <= 0 || deadline.passed()) return;
  if (!heapForTls()) {
    LOG_ERR("FNT", "Low heap for the font check (%u free, %u max block)", ESP.getFreeHeap(), ESP.getMaxAllocHeap());
    return;
  }
  const std::vector<Owned> owned = findOwned();
  State state = loadState();
  std::string has = state.own;
  for (const Owned& o : owned) {
    if (!o.staging) has += (has.empty() ? "" : ",") + o.id;
  }
  Answer answer;
  if (!fetchInfo(*server, has, answer, deadline)) return;
  state.at = now;
  state.more = false;
  const auto chosen = [&answer](const std::string& id) -> const RemoteFont* {
    for (const RemoteFont& f : answer.fonts) {
      if (f.id == id) return &f;
    }
    return nullptr;
  };

  // A finished older version stays until the new one is complete; half-done or unchosen ones go now.
  for (const Owned& o : owned) {
    const RemoteFont* want = chosen(o.id);
    const std::string path = join(o.root, o.dir);
    if (o.staging) {
      if (!want || want->version != o.version || o.dir != STAGING + want->family) removeFolder(path);
    } else if (!want) {
      if (inUse(o.dir)) {
        LOG_INF("FNT", "Keeping %s while it is in use", o.dir.c_str());
      } else {
        removeFolder(path);
        LOG_INF("FNT", "Removed font %s", o.dir.c_str());
      }
    }
  }

  const unsigned long started = millis();
  const std::function<bool()> stop = [started, &deadline] {
    return millis() - started > SYNC_BUDGET_MS || deadline.passed();
  };
  size_t got = 0;
  std::string own;
  Hooks hooks;
  hooks.stop = stop;
  hooks.hyph = [&](const RemoteFile& f) { return syncHyphFile(*server, f, state, stop, got); };
  hooks.font = [&](const RemoteFont& f) { return syncFont(*server, f, owned, own, stop, got); };
  const verified::Got outcome = runAll(answer, state.failures, hooks);
  if (outcome == verified::Got::Done) {
    state.own = own;
  } else {
    // Fonts not reached this time keep their entry.
    for (size_t at = 0; at < own.size();) {
      const size_t end = std::min(own.find(',', at), own.size());
      const std::string id = own.substr(at, end - at);
      if (("," + state.own + ",").find("," + id + ",") == std::string::npos) {
        state.own += (state.own.empty() ? "" : ",") + id;
      }
      at = end + 1;
    }
  }
  // Sooner only while downloads are getting through; a failure waits the normal two hours.
  state.more = outcome == verified::Got::Stopped && got > 0;
  saveState(state);
  LOG_INF("FNT", "Fonts: %u bytes this time%s", static_cast<unsigned>(got), state.more ? ", more next time" : "");
}
