#include "SetupCheck.h"

#include <ArduinoJson.h>
#include <HalStorage.h>
#include <Logging.h>

#include <cstring>
#include <string>

namespace {
constexpr char CHECK_FILE[] = "/.crosspoint/setup-check.json";
constexpr size_t MAX_CHECK_BYTES = 1024;
bool foundIncomplete = false;
}  // namespace

bool setup_check::verify() {
  if (!Storage.exists(CHECK_FILE)) return false;
  std::string text;
  JsonDocument doc;
  if (!Storage.readFileToString("SETUP", CHECK_FILE, MAX_CHECK_BYTES, text) || deserializeJson(doc, text) ||
      !doc["files"].is<JsonObjectConst>()) {
    foundIncomplete = true;  // the check file itself was cut short
  } else {
    for (const JsonPairConst entry : doc["files"].as<JsonObjectConst>()) {
      // Only the setup page's own files are listed; anything else is ignored.
      const char* path = entry.key().c_str();
      if (strncmp(path, "/.crosspoint/", 13) != 0 || strstr(path, "..")) continue;
      HalFile file;
      const size_t expected = entry.value().as<size_t>();
      size_t actual = 0;
      const bool opened = Storage.openFileForRead("SETUP", path, file);
      if (opened) {
        actual = file.fileSize();
        file.close();
      }
      if (!opened || actual != expected) {
        LOG_ERR("SETUP", "%s: %u bytes, setup wrote %u", path, static_cast<unsigned>(actual),
                static_cast<unsigned>(expected));
        foundIncomplete = true;
      }
    }
  }
  if (!foundIncomplete) LOG_INF("SETUP", "Setup files complete");
  Storage.remove(CHECK_FILE);
  return true;
}

bool setup_check::incomplete() { return foundIncomplete; }
