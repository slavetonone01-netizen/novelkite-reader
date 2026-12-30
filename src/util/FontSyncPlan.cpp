#include "FontSyncPlan.h"

#include <ArduinoJson.h>

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <strings.h>

namespace {
bool endsWith(const std::string& s, const char* tail) {
  const size_t n = strlen(tail);
  return s.size() >= n && s.compare(s.size() - n, n, tail) == 0;
}

// Same rule as FontInstaller::isValidFamilyName, and short enough for the font setting.
bool validFamily(const std::string& name) {
  if (name.empty() || name.size() >= 32) return false;
  return std::all_of(name.begin(), name.end(), [](const char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '-' || c == '_';
  });
}

bool parseFiles(const JsonArrayConst files, const size_t maxFiles, std::vector<fontsync::RemoteFile>& out) {
  if (files.isNull() || files.size() == 0 || files.size() > maxFiles) return false;
  out.reserve(files.size());
  for (const JsonObjectConst f : files) {
    fontsync::RemoteFile file;
    file.name = f["n"] | "";
    const uint64_t size = f["s"] | static_cast<uint64_t>(0);
    file.size = static_cast<uint32_t>(size);
    // Names go into the download address (no spaces) and must not clash with the staging files.
    if (!verified::validName(file.name) || file.name.find(' ') != std::string::npos || endsWith(file.name, ".part") ||
        endsWith(file.name, ".nkp") || size == 0 || size > fontsync::MAX_FILE_BYTES ||
        !verified::parseSha256(f["h"] | "", file.sha)) {
      return false;
    }
    for (const fontsync::RemoteFile& other : out) {
      if (strcasecmp(other.name.c_str(), file.name.c_str()) == 0) return false;
    }
    out.push_back(std::move(file));
  }
  return true;
}

std::string hyphKey(const fontsync::RemoteFile& f) {
  char prefix[17];
  for (int i = 0; i < 8; ++i) snprintf(prefix + 2 * i, 3, "%02x", f.sha[i]);
  return "h:" + f.name + ":" + prefix;
}

std::string fontKey(const fontsync::RemoteFont& f) { return "f:" + f.id + ":" + f.version; }

fontsync::Failure* findFailure(std::vector<fontsync::Failure>& failures, const std::string& key) {
  for (fontsync::Failure& f : failures) {
    if (f.key == key) return &f;
  }
  return nullptr;
}

bool blocked(std::vector<fontsync::Failure>& failures, const std::string& key) {
  const fontsync::Failure* f = findFailure(failures, key);
  return f && f->count >= fontsync::MAX_FAILURES;
}

void noteBad(std::vector<fontsync::Failure>& failures, const std::string& key) {
  if (fontsync::Failure* f = findFailure(failures, key)) {
    if (f->count < UINT8_MAX) f->count++;
  } else {
    failures.push_back({key, 1});
  }
}
}  // namespace

bool fontsync::parseAnswer(const std::string& json, Answer& out) {
  JsonDocument doc;
  if (deserializeJson(doc, json) != DeserializationError::Ok || !doc["fonts"].is<JsonArrayConst>()) return false;
  const JsonArrayConst list = doc["fonts"].as<JsonArrayConst>();
  if (list.size() > MAX_FONTS) return false;
  out.fonts.reserve(list.size());
  for (const JsonObjectConst f : list) {
    RemoteFont font;
    font.id = f["id"] | "";
    font.family = f["f"] | "";
    font.version = f["v"] | "";
    if (!verified::validId(font.id) || !validFamily(font.family) || font.version.empty() || font.version.size() > 40 ||
        !parseFiles(f["files"].as<JsonArrayConst>(), MAX_FILES, font.files)) {
      return false;
    }
    for (const RemoteFont& other : out.fonts) {
      if (other.id == font.id || strcasecmp(other.family.c_str(), font.family.c_str()) == 0) return false;
    }
    out.fonts.push_back(std::move(font));
  }
  const JsonArrayConst hyph = doc["hyph"].as<JsonArrayConst>();
  return hyph.isNull() || hyph.size() == 0 || parseFiles(hyph, MAX_HYPH, out.hyph);
}

verified::Got fontsync::runAll(const Answer& answer, std::vector<Failure>& failures, const Hooks& hooks) {
  std::vector<std::string> offered;
  offered.reserve(answer.hyph.size() + answer.fonts.size());
  for (const RemoteFile& f : answer.hyph) offered.push_back(hyphKey(f));
  for (const RemoteFont& f : answer.fonts) offered.push_back(fontKey(f));
  failures.erase(std::remove_if(failures.begin(), failures.end(),
                                [&offered](const Failure& f) {
                                  return std::find(offered.begin(), offered.end(), f.key) == offered.end();
                                }),
                 failures.end());

  const auto step = [&](const std::string& key, const std::function<verified::Got()>& run) {
    if (blocked(failures, key)) return verified::Got::Done;  // waits for a new version
    if (hooks.stop()) return verified::Got::Stopped;
    const verified::Got got = run();
    if (got == verified::Got::Bad) noteBad(failures, key);
    return got;
  };
  for (const RemoteFile& f : answer.hyph) {
    if (step(hyphKey(f), [&] { return hooks.hyph(f); }) == verified::Got::Stopped) return verified::Got::Stopped;
  }
  for (const RemoteFont& f : answer.fonts) {
    if (step(fontKey(f), [&] { return hooks.font(f); }) == verified::Got::Stopped) return verified::Got::Stopped;
  }
  return verified::Got::Done;
}
