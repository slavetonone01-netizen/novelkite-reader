#include "OtaUpdater.h"

// clang-format off
// HttpDownloader.h pulls Arduino/SdFat, whose macros collide with lwip's
// ip4_addr.h unless seen first. Pin this order; clang-format would otherwise sort
// the local header last and break the build.
#include "HttpDownloader.h"
#include <ArduinoJson.h>
#include <Logging.h>
#include <esp_mac.h>
#include <esp_ota_ops.h>
#include <mbedtls/sha256.h>
// clang-format on

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstring>
#include <string>

#include "FirmwareBoardTag.h"
#include "FirmwareFlasher.h"
#include "OtaBootGuard.h"

namespace {
constexpr char manifestUrlPrefix[] = "https://app.novelkite.com/firmware/";
// Firmware may only come from our own server, over verified HTTPS.
constexpr char allowedFirmwarePrefix[] = "https://app.novelkite.com/";
// The manifest is a few hundred bytes; anything bigger is not ours.
constexpr size_t MAX_MANIFEST_BYTES = 2048;

int hexNibble(const char c) {
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  if (c >= 'A' && c <= 'F') return c - 'A' + 10;
  return -1;
}

bool parseSha256Hex(const char* hex, uint8_t out[32]) {
  if (!hex || strlen(hex) != 64) return false;
  for (size_t i = 0; i < 32; i++) {
    const int hi = hexNibble(hex[i * 2]);
    const int lo = hexNibble(hex[i * 2 + 1]);
    if (hi < 0 || lo < 0) return false;
    out[i] = static_cast<uint8_t>(hi << 4 | lo);
  }
  return true;
}

// A release version like "2.2.0" or "2.2.0-rc1": short, plain characters, and
// three leading numbers that isUpdateNewer() can compare.
bool validVersion(const char* version) {
  const size_t len = strlen(version);
  if (len == 0 || len > 24) return false;
  for (size_t i = 0; i < len; i++) {
    const char c = version[i];
    if (!isalnum(static_cast<unsigned char>(c)) && c != '.' && c != '-') return false;
  }
  int major = 0, minor = 0, patch = 0;
  return sscanf(version, "%d.%d.%d", &major, &minor, &patch) == 3;
}

// Staged rollout: each reader gets a fixed bucket 0–99 from its MAC, and takes
// an update once the manifest's rollout percentage passes that bucket.
uint8_t rolloutBucket() {
  uint8_t mac[6] = {};
  esp_read_mac(mac, ESP_MAC_WIFI_STA);
  uint32_t hash = 2166136261u;  // FNV-1a
  for (const uint8_t b : mac) hash = (hash ^ b) * 16777619u;
  return static_cast<uint8_t>(hash % 100);
}
}  // namespace

OtaUpdater::OtaUpdaterError OtaUpdater::checkForUpdate() {
  LOG_DBG("OTA", "Checking for update (current: %s)", CROSSPOINT_VERSION);

  // Each board has its own manifest folder. The combined C3 image is x3-x4;
  // other folders match their firmware board tag.
  const bool isX4 = board_tag::boardNameLen() == 2 && memcmp(board_tag::boardName(), "x4", 2) == 0;
  std::string url = manifestUrlPrefix;
  if (isX4) {
    url += "x3-x4";
  } else {
    url.append(board_tag::boardName(), board_tag::boardNameLen());
  }
  url += "/latest.json";

  std::string body;
  body.reserve(MAX_MANIFEST_BYTES);
  bool tooBig = false;
  int status = 0;
  HttpDownloader::FetchOptions options;
  options.statusOut = &status;
  const bool ok = HttpDownloader::fetchUrl(
      url,
      [&](const uint8_t* data, size_t len) {
        if (body.size() + len > MAX_MANIFEST_BYTES) {
          tooBig = true;
          return false;
        }
        body.append(reinterpret_cast<const char*>(data), len);
        return true;
      },
      options);
  // No manifest yet (404) means nothing has been published for this board.
  if (status == 404) {
    LOG_INF("OTA", "No update published for this board");
    return NO_UPDATE;
  }
  if (!ok || tooBig) {
    LOG_ERR("OTA", "Manifest fetch failed (status %d%s)", status, tooBig ? ", too big" : "");
    return HTTP_ERROR;
  }
  if (body.empty()) return NO_UPDATE;

  JsonDocument doc;
  if (deserializeJson(doc, body) != DeserializationError::Ok) {
    LOG_ERR("OTA", "Manifest is not valid JSON");
    return JSON_PARSE_ERROR;
  }
  const char* version = doc["version"] | "";
  const char* firmwareUrl = doc["url"] | "";
  const char* sha256 = doc["sha256"] | "";
  const uint32_t size = doc["size"].is<uint32_t>() ? doc["size"].as<uint32_t>() : 0;
  // rollout is optional, but when present it must be a whole percentage: a
  // typo like "50" or 50.5 must not silently become 100%.
  int rollout = 100;
  const JsonVariantConst rolloutField = doc["rollout"];
  if (!rolloutField.isNull()) {
    if (!rolloutField.is<int>() || rolloutField.as<int>() < 0 || rolloutField.as<int>() > 100) {
      LOG_ERR("OTA", "Manifest rollout is not a whole number from 0 to 100");
      return JSON_PARSE_ERROR;
    }
    rollout = rolloutField.as<int>();
  }
  if (!validVersion(version) || size == 0 ||
      strncmp(firmwareUrl, allowedFirmwarePrefix, sizeof(allowedFirmwarePrefix) - 1) != 0 ||
      !parseSha256Hex(sha256, expectedSha256)) {
    LOG_ERR("OTA", "Manifest needs a version, a size, a NovelKite URL and a SHA-256");
    return JSON_PARSE_ERROR;
  }
  // A version that already failed to start on this reader stays rolled back.
  if (otaguard::isRejected(version)) {
    LOG_INF("OTA", "Update %s was rolled back on this reader; not offering it again", version);
    return NO_UPDATE;
  }
  const uint8_t bucket = rolloutBucket();
  if (bucket >= rollout) {
    LOG_INF("OTA", "Update %s not yet rolled out to this reader (bucket %u, rollout %d%%)", version, bucket, rollout);
    return NO_UPDATE;
  }

  latestVersion = version;
  otaUrl = firmwareUrl;
  otaSize = size;
  totalSize = otaSize;
  updateAvailable = true;

  LOG_DBG("OTA", "Found update: version=%s size=%zu", latestVersion.c_str(), otaSize);
  LOG_DBG("OTA", "Firmware URL: %s", otaUrl.c_str());
  return OK;
}

bool OtaUpdater::isUpdateNewer() const {
  if (!updateAvailable || latestVersion.empty() || latestVersion == CROSSPOINT_VERSION) {
    return false;
  }

  int currentMajor = 0, currentMinor = 0, currentPatch = 0;
  int latestMajor = 0, latestMinor = 0, latestPatch = 0;

  const auto currentVersion = CROSSPOINT_VERSION;

  // semantic version check (only match on 3 segments)
  if (sscanf(latestVersion.c_str(), "%d.%d.%d", &latestMajor, &latestMinor, &latestPatch) != 3 ||
      sscanf(currentVersion, "%d.%d.%d", &currentMajor, &currentMinor, &currentPatch) != 3) {
    return false;
  }

  /*
   * Compare major versions.
   * If they differ, return true if latest major version greater than current major version
   * otherwise return false.
   */
  if (latestMajor != currentMajor) return latestMajor > currentMajor;

  /*
   * Compare minor versions.
   * If they differ, return true if latest minor version greater than current minor version
   * otherwise return false.
   */
  if (latestMinor != currentMinor) return latestMinor > currentMinor;

  /*
   * Check patch versions.
   */
  if (latestPatch != currentPatch) return latestPatch > currentPatch;

  // If we reach here, it means all segments are equal.
  // One final check, if we're on an RC build (contains "-rc"), we should consider the latest version as newer even if
  // the segments are equal, since RC builds are pre-release versions.
  if (strstr(currentVersion, "-rc") != nullptr) {
    return true;
  }

  return false;
}

const std::string& OtaUpdater::getLatestVersion() const { return latestVersion; }

OtaUpdater::OtaUpdaterError OtaUpdater::installUpdate(ProgressCallback onProgress, void* ctx) {
  if (!isUpdateNewer()) {
    return UPDATE_OLDER_ERROR;
  }

  // esp_https_ota is hardwired to esp-tls/mbedTLS, whose precompiled build on this
  // package can't negotiate TLS 1.3 (see SecureClient.h). Drive the OTA partition
  // ourselves and stream the firmware through HttpDownloader, which runs over
  // wolfSSL when FREEINK_NET_WOLFSSL is set.
  // On a single-slot board the "next" partition falls back to the running one.
  const esp_partition_t* updatePartition = esp_ota_get_next_update_partition(nullptr);
  if (!updatePartition || updatePartition == esp_ota_get_running_partition()) {
    LOG_ERR("OTA", "No OTA partition available");
    return INTERNAL_UPDATE_ERROR;
  }

  esp_ota_handle_t otaHandle = 0;
  if (otaSize == 0 || otaSize > updatePartition->size) {
    LOG_ERR("OTA", "Firmware size %zu does not fit the update slot (%u)", otaSize,
            static_cast<unsigned>(updatePartition->size));
    return INTERNAL_UPDATE_ERROR;
  }
  esp_err_t esp_err = esp_ota_begin(updatePartition, otaSize, &otaHandle);
  if (esp_err != ESP_OK) {
    LOG_ERR("OTA", "esp_ota_begin failed: %s", esp_err_to_name(esp_err));
    return INTERNAL_UPDATE_ERROR;
  }

  processedSize = 0;
  int lastReportedPct = -1;
  bool flashOk = true;
  // The image streams in chunks; only the first bytes carry the header. Buffer
  // the first 14 bytes so we can read chip_id (esp_image_header_t offset 12)
  // and reject a wrong-MCU image before it overwrites the OTA partition.
  uint8_t hdr[14];
  size_t hdrLen = 0;
  bool wrongChip = false;
  // All S3 boards share a chip_id, so also scan the stream for the embedded
  // board tag (FirmwareBoardTag.h). An untagged image passes; a tag naming a
  // different board aborts the download. The wrong image may partially land in
  // the inactive OTA slot, but esp_ota_abort() below means it never becomes
  // the boot target.
  board_tag::Scanner tagScanner;
  // The manifest's SHA-256 proves the download is the exact file we published.
  mbedtls_sha256_context sha;
  mbedtls_sha256_init(&sha);
  mbedtls_sha256_starts(&sha, 0);
  const bool fetchOk = HttpDownloader::fetchUrl(otaUrl, [&](const uint8_t* data, size_t len) {
    if (hdrLen < sizeof(hdr)) {
      const size_t take = std::min(len, sizeof(hdr) - hdrLen);
      std::memcpy(hdr + hdrLen, data, take);
      hdrLen += take;
      if (hdrLen == sizeof(hdr)) {
        uint16_t imageChip;
        std::memcpy(&imageChip, hdr + 12, sizeof(imageChip));
        const uint16_t deviceChip = firmware_flash::runningPartitionChipId();
        if (deviceChip != 0xFFFF && imageChip != deviceChip) {
          LOG_ERR("OTA", "wrong chip: image=0x%04X device=0x%04X", imageChip, deviceChip);
          wrongChip = true;
          return false;  // abort the transfer
        }
      }
    }
    tagScanner.feed(data, len);
    if (tagScanner.mismatch()) {
      LOG_ERR("OTA", "wrong board: image=%s device=%.*s", tagScanner.foundName(),
              static_cast<int>(board_tag::boardNameLen()), board_tag::boardName());
      return false;  // abort the transfer
    }
    mbedtls_sha256_update(&sha, data, len);
    if (esp_ota_write(otaHandle, data, len) != ESP_OK) {
      flashOk = false;
      return false;  // abort the transfer
    }
    processedSize += len;
    // Fire the callback only on whole-percent change. Per-chunk updates wake the
    // render task, whose framebuffer work contends with TLS on the internal arena,
    // and e-ink can't repaint faster than a percent tick anyway.
    if (onProgress && totalSize > 0) {
      const int pct = static_cast<int>(static_cast<uint64_t>(processedSize) * 100 / totalSize);
      if (pct != lastReportedPct) {
        lastReportedPct = pct;
        onProgress(ctx);
      }
    }
    return true;
  });

  uint8_t digest[32];
  mbedtls_sha256_finish(&sha, digest);
  mbedtls_sha256_free(&sha);

  if (wrongChip || tagScanner.mismatch()) {
    LOG_ERR("OTA", "Firmware install aborted: wrong device");
    esp_ota_abort(otaHandle);
    return WRONG_DEVICE_ERROR;
  }

  if (!fetchOk || !flashOk) {
    LOG_ERR("OTA", "Firmware install failed (%s)", flashOk ? "download" : "flash write");
    esp_ota_abort(otaHandle);
    return flashOk ? HTTP_ERROR : INTERNAL_UPDATE_ERROR;
  }

  if (memcmp(digest, expectedSha256, sizeof(digest)) != 0 || processedSize != otaSize) {
    LOG_ERR("OTA", "Firmware does not match the manifest (size %zu of %zu)", processedSize, otaSize);
    esp_ota_abort(otaHandle);
    return CHECKSUM_ERROR;
  }

  esp_err = esp_ota_end(otaHandle);  // verifies the written image
  if (esp_err != ESP_OK) {
    LOG_ERR("OTA", "esp_ota_end failed: %s", esp_err_to_name(esp_err));
    return INTERNAL_UPDATE_ERROR;
  }

  // Arm the start counter before the switch: an update the guard can't watch
  // isn't installed at all.
  if (!otaguard::armAfterInstall(updatePartition, latestVersion.c_str())) {
    return INTERNAL_UPDATE_ERROR;
  }

  // Upstream's switch stays for the new slot: esp_ota_end() above already ran
  // esp_image_verify on this image, and its bogus eFuse-revision failure is
  // linked out (src/platform/skip_efuse_blk_check.c). The guard's rollback uses
  // the raw otadata writer, since the previous image may be any flashed build.
  esp_err = esp_ota_set_boot_partition(updatePartition);
  if (esp_err != ESP_OK) {
    LOG_ERR("OTA", "esp_ota_set_boot_partition failed: %s", esp_err_to_name(esp_err));
    return INTERNAL_UPDATE_ERROR;
  }

  LOG_INF("OTA", "Update completed");
  return OK;
}
