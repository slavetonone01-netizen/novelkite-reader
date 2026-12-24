#pragma once

#include <cstdint>
#include <string>

// Checks NovelKite's update manifest and installs the firmware it names into the
// inactive OTA slot. The manifest, app.novelkite.com/firmware/<board>/latest.json:
//   {"version":"2.2.0","url":"https://app.novelkite.com/firmware/...bin",
//    "size":123,"sha256":"<64 hex>","rollout":100}
// The manifest "version" is the release's crosspoint.version from
// platformio.ini, compared with CROSSPOINT_VERSION by its first three numbers,
// so the first NovelKite release must be numbered above 2.1.0.
class OtaUpdater {
  bool updateAvailable = false;
  std::string latestVersion;
  std::string otaUrl;
  size_t otaSize = 0;
  uint8_t expectedSha256[32] = {};
  size_t processedSize = 0;
  size_t totalSize = 0;

 public:
  using ProgressCallback = void (*)(void* ctx);

  enum OtaUpdaterError {
    OK = 0,
    NO_UPDATE,
    HTTP_ERROR,
    JSON_PARSE_ERROR,
    UPDATE_OLDER_ERROR,
    INTERNAL_UPDATE_ERROR,
    OOM_ERROR,
    WRONG_DEVICE_ERROR,
    CHECKSUM_ERROR,
  };

  size_t getProcessedSize() const { return processedSize; }

  size_t getTotalSize() const { return totalSize; }

  OtaUpdater() = default;
  bool isUpdateNewer() const;
  const std::string& getLatestVersion() const;
  OtaUpdaterError checkForUpdate();
  OtaUpdaterError installUpdate(ProgressCallback onProgress = nullptr, void* ctx = nullptr);
};
