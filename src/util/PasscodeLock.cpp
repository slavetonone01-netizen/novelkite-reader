#include "PasscodeLock.h"

#include <Arduino.h>
#include <HalStorage.h>
#include <Logging.h>
#include <Preferences.h>
#include <esp_attr.h>
#include <esp_random.h>
#include <esp_system.h>
#include <mbedtls/sha256.h>
#include <nvs.h>

#include <algorithm>
#include <cstring>

// Set by markUnlocked(); survives ESP.restart() but not sleep or a power cut.
RTC_NOINIT_ATTR static uint32_t unlockedMarker;

namespace passcode {
namespace {
constexpr char NVS_NAMESPACE[] = "nk_lock";
constexpr char KEY_CODE[] = "code";    // Stored (or a 48-byte v1 blob: salt, then hash)
constexpr char KEY_FAILS[] = "fails";  // wrong codes since the last right one
constexpr char KEY_WAIT[] = "wait";    // seconds left of the wait
// Any of these on the card turns the lock off at the next start. The misnamed
// ones are what Windows (hidden extensions) and Mac editors often save.
constexpr const char* RESET_FILES[] = {"/reset-passcode.txt", "/reset-passcode", "/reset-passcode.txt.txt",
                                       "/.crosspoint/reset-passcode.txt"};
constexpr uint32_t UNLOCKED_MAGIC = 0x10C4ED0B;

constexpr uint8_t FREE_TRIES = 5;
constexpr uint16_t FIRST_WAIT_S = 30;
constexpr uint16_t MAX_WAIT_S = 300;
// A power cut loses at most this much of a wait's progress.
constexpr uint16_t WAIT_SAVE_STEP_S = 10;

// Version 1 had no header: salt, then hash (48 bytes).
constexpr uint8_t FORMAT_VERSION = 2;
struct StoredV1 {
  uint8_t salt[16];
  uint8_t hash[32];
};
struct Stored {
  uint8_t version;
  uint8_t digits;
  uint8_t salt[16];
  uint8_t hash[32];
};
static_assert(sizeof(StoredV1) == 48 && sizeof(Stored) == 50, "NVS blob sizes tell the versions apart");

Stored stored{};
bool isEnabled = false;
bool codeIsReadable = false;   // false: enabled, but only a reset from the card opens it
bool restartUnlocked = false;  // captureRestart(): this start is a software restart of an unlocked session
bool unlocked = false;
uint8_t fails = 0;
bool waiting = false;
uint32_t waitEndMs = 0;
uint16_t savedWait = 0;

void hashCode(const uint8_t (&salt)[16], const Code& code, uint8_t (&out)[32]) {
  char digits[DIGITS];
  for (uint8_t i = 0; i < DIGITS; ++i) digits[i] = static_cast<char>('0' + code[i] % 10);
  mbedtls_sha256_context sha;
  mbedtls_sha256_init(&sha);
  mbedtls_sha256_starts(&sha, 0);
  mbedtls_sha256_update(&sha, salt, sizeof(salt));
  mbedtls_sha256_update(&sha, reinterpret_cast<const uint8_t*>(digits), sizeof(digits));
  mbedtls_sha256_finish(&sha, out);
  mbedtls_sha256_free(&sha);
}

void startWait(const uint16_t seconds) {
  waiting = seconds > 0;
  waitEndMs = millis() + static_cast<uint32_t>(seconds) * 1000;
}

uint16_t remaining() {
  if (!waiting) return 0;
  const int32_t leftMs = static_cast<int32_t>(waitEndMs - millis());
  if (leftMs > 0) return static_cast<uint16_t>((leftMs + 999) / 1000);
  waiting = false;
  return 0;
}

bool writeTries(const uint16_t wait) {
  Preferences prefs;
  const bool ok =
      prefs.begin(NVS_NAMESPACE, false) && prefs.putUChar(KEY_FAILS, fails) && prefs.putUShort(KEY_WAIT, wait);
  prefs.end();
  if (!ok) {
    LOG_ERR("LOCK", "Could not save the wrong tries");
    return false;
  }
  savedWait = wait;
  return true;
}

// Reads the code blob into `stored`; false for an unreadable or unknown one.
bool readCode(const nvs_handle_t handle, size_t size) {
  if (size == sizeof(StoredV1)) {
    StoredV1 v1{};
    if (nvs_get_blob(handle, KEY_CODE, &v1, &size) != ESP_OK) return false;
    stored.version = FORMAT_VERSION;
    stored.digits = DIGITS;
    memcpy(stored.salt, v1.salt, sizeof(stored.salt));
    memcpy(stored.hash, v1.hash, sizeof(stored.hash));
    return true;
  }
  if (size != sizeof(Stored) || nvs_get_blob(handle, KEY_CODE, &stored, &size) != ESP_OK) return false;
  return stored.version == FORMAT_VERSION && stored.digits == DIGITS;
}
}  // namespace

void captureRestart() {
  restartUnlocked = unlockedMarker == UNLOCKED_MAGIC && esp_reset_reason() == ESP_RST_SW;
  unlockedMarker = 0;
}

void forgetSession() { unlockedMarker = 0; }

bool codeReadable() { return codeIsReadable; }

void load() {
  unlocked = restartUnlocked;
  if (unlocked) unlockedMarker = UNLOCKED_MAGIC;  // later silent restarts of this session stay unlocked

  nvs_handle_t handle;
  esp_err_t err = nvs_open(NVS_NAMESPACE, NVS_READONLY, &handle);
  if (err == ESP_ERR_NVS_NOT_FOUND) return;  // never set
  if (err == ESP_ERR_NVS_NOT_INITIALIZED || err == ESP_ERR_NVS_PART_NOT_FOUND) {
    // No usable NVS at all: no code can have been saved either, so don't lock a
    // reader whose owner never set one.
    LOG_ERR("LOCK", "NVS unavailable (%d): no passcode", err);
    return;
  }
  if (err != ESP_OK) {
    // Off only when NVS says so: a read error must not open the reader.
    LOG_ERR("LOCK", "Could not read the passcode (%d): locked", err);
    isEnabled = true;
    return;
  }
  size_t size = 0;
  err = nvs_get_blob(handle, KEY_CODE, nullptr, &size);
  if (err != ESP_ERR_NVS_NOT_FOUND) {
    isEnabled = true;
    codeIsReadable = err == ESP_OK && readCode(handle, size);
    if (!codeIsReadable) LOG_ERR("LOCK", "Unknown or unreadable passcode (%d, %u bytes): locked", err, size);
    uint8_t savedFails = 0;
    uint16_t wait = 0;
    err = nvs_get_u8(handle, KEY_FAILS, &savedFails);
    if (err != ESP_OK && err != ESP_ERR_NVS_NOT_FOUND) LOG_ERR("LOCK", "Could not read the wrong tries (%d)", err);
    err = nvs_get_u16(handle, KEY_WAIT, &wait);
    if (err != ESP_OK && err != ESP_ERR_NVS_NOT_FOUND) LOG_ERR("LOCK", "Could not read the wait (%d)", err);
    fails = savedFails;
    savedWait = std::min(wait, MAX_WAIT_S);
    startWait(savedWait);
  }
  nvs_close(handle);
}

void applyReset(const bool setupJustRan) {
  bool reset = setupJustRan;
  for (const char* path : RESET_FILES) {
    if (!Storage.exists(path)) continue;
    reset = true;
    // A read-only card keeps the file; the lock still goes off.
    if (!Storage.remove(path)) LOG_ERR("LOCK", "Could not remove %s", path);
  }
  if (!reset || !isEnabled) return;
  LOG_INF("LOCK", "Passcode reset from the SD card");
  // NVS refused: open this start anyway; the lock comes back at the next one.
  if (!clear()) unlocked = true;
}

bool resetFilePresent() {
  return std::any_of(std::begin(RESET_FILES), std::end(RESET_FILES),
                     [](const char* path) { return Storage.exists(path); });
}

bool enabled() { return isEnabled; }

bool locked() { return isEnabled && !unlocked; }

void markUnlocked() {
  unlocked = true;
  unlockedMarker = UNLOCKED_MAGIC;
}

uint16_t waitSeconds() {
  const uint16_t left = remaining();
  if (left != savedWait && (left == 0 || savedWait >= left + WAIT_SAVE_STEP_S)) writeTries(left);
  return left;
}

void saveWait() {
  const uint16_t left = remaining();
  if (left != savedWait) writeTries(left);
}

bool check(const Code& code) {
  if (!isEnabled) return true;
  if (!codeIsReadable || waitSeconds() > 0) return false;
  uint8_t digest[32];
  hashCode(stored.salt, code, digest);
  uint8_t diff = 0;
  for (size_t i = 0; i < sizeof(digest); ++i) diff |= digest[i] ^ stored.hash[i];
  if (diff == 0) {
    if (fails != 0) {
      fails = 0;
      writeTries(0);
    }
    return true;
  }
  if (fails < UINT8_MAX) ++fails;
  uint16_t wait = 0;
  if (fails >= FREE_TRIES) {
    const uint8_t doublings = std::min<uint8_t>(fails - FREE_TRIES, 4);
    wait = std::min<uint16_t>(FIRST_WAIT_S << doublings, MAX_WAIT_S);
  }
  startWait(wait);
  writeTries(wait);
  return false;
}

bool set(const Code& code) {
  Stored next{};
  next.version = FORMAT_VERSION;
  next.digits = DIGITS;
  esp_fill_random(next.salt, sizeof(next.salt));
  hashCode(next.salt, code, next.hash);
  Preferences prefs;
  // The code goes last, so a failed write leaves the old code (or none) in
  // NVS, as the screen reports. The tries are already 0 here: a new lock, or
  // just after the right current code.
  const bool ok = prefs.begin(NVS_NAMESPACE, false) && prefs.putUChar(KEY_FAILS, 0) && prefs.putUShort(KEY_WAIT, 0) &&
                  prefs.putBytes(KEY_CODE, &next, sizeof(next)) == sizeof(next);
  prefs.end();
  if (!ok) {
    LOG_ERR("LOCK", "Could not save the passcode");
    return false;
  }
  stored = next;
  isEnabled = true;
  codeIsReadable = true;
  fails = 0;
  waiting = false;
  savedWait = 0;
  markUnlocked();  // whoever set it is already in
  return true;
}

bool clear() {
  Preferences prefs;
  // Read-write open creates the namespace; clearing an empty one is harmless.
  const bool ok = prefs.begin(NVS_NAMESPACE, false) && prefs.clear();
  prefs.end();
  if (!ok) {
    LOG_ERR("LOCK", "Could not clear the passcode");
    return false;
  }
  stored = {};
  isEnabled = false;
  codeIsReadable = false;
  fails = 0;
  waiting = false;
  savedWait = 0;
  unlockedMarker = 0;
  return true;
}

}  // namespace passcode
