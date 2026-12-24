#include "OtaBootGuard.h"

#include <Logging.h>
#include <Preferences.h>
#include <esp_ota_ops.h>
#include <esp_system.h>

#include <cstring>

#include "OtaBootSwitch.h"

namespace otaguard {
namespace {
constexpr char NVS_NAMESPACE[] = "nk_ota";
constexpr char KEY_PENDING[] = "pending";
constexpr char KEY_TRIES[] = "tries";
constexpr char KEY_TARGET[] = "target";      // flash address of the updated slot
constexpr char KEY_PREVIOUS[] = "previous";  // flash address of the slot to go back to
constexpr char KEY_VERSION[] = "version";    // version being tried
// The last version that had to be rolled back, matched by version string: the
// daily check never offers it again, so every fixed build must get a new
// version number. A rollback that can't switch slots (no usable previous
// image) leaves only an SD-card or USB reflash to recover the reader.
constexpr char KEY_REJECTED[] = "rejected";
constexpr uint8_t MAX_TRIES = 3;
bool healthyMarked = false;

const esp_partition_t* appPartitionAt(const uint32_t address) {
  esp_partition_iterator_t it = esp_partition_find(ESP_PARTITION_TYPE_APP, ESP_PARTITION_SUBTYPE_ANY, nullptr);
  const esp_partition_t* found = nullptr;
  for (; it != nullptr && !found; it = esp_partition_next(it)) {
    const esp_partition_t* p = esp_partition_get(it);
    if (p->address == address) found = p;
  }
  esp_partition_iterator_release(it);
  return found;
}

void clearPending(Preferences& prefs) {
  prefs.remove(KEY_PENDING);
  prefs.remove(KEY_TRIES);
  prefs.remove(KEY_TARGET);
  prefs.remove(KEY_PREVIOUS);
  prefs.remove(KEY_VERSION);
}
}  // namespace

bool armAfterInstall(const esp_partition_t* target, const char* version) {
  const esp_partition_t* running = esp_ota_get_running_partition();
  Preferences prefs;
  if (!target || !running || !prefs.begin(NVS_NAMESPACE, false)) {
    LOG_ERR("OTA", "Boot guard not armed: NVS unavailable");
    return false;
  }
  const bool ok = prefs.putUInt(KEY_TARGET, target->address) && prefs.putUInt(KEY_PREVIOUS, running->address) &&
                  prefs.putString(KEY_VERSION, version) == strlen(version) && prefs.putUChar(KEY_TRIES, 0) &&
                  prefs.putBool(KEY_PENDING, true);
  if (!ok) {
    clearPending(prefs);
    LOG_ERR("OTA", "Boot guard not armed: NVS write failed");
  }
  prefs.end();
  return ok;
}

void onBoot() {
  Preferences prefs;
  if (!prefs.begin(NVS_NAMESPACE, false)) return;
  if (!prefs.getBool(KEY_PENDING, false)) {
    prefs.end();
    return;
  }
  // The armed update isn't what's running (the switch failed, or the
  // bootloader already went back): nothing left to watch.
  const esp_partition_t* running = esp_ota_get_running_partition();
  if (!running || running->address != prefs.getUInt(KEY_TARGET, 0)) {
    clearPending(prefs);
    prefs.end();
    return;
  }
  const uint8_t tries = prefs.getUChar(KEY_TRIES, 0) + 1;
  if (tries <= MAX_TRIES) {
    prefs.putUChar(KEY_TRIES, tries);
    prefs.end();
    LOG_INF("OTA", "New firmware start %u of %u before it counts as healthy", tries, MAX_TRIES);
    return;
  }
  // Disarm first, so a failed switch can't loop here on every start, and
  // remember the version so the daily check doesn't offer it again.
  const esp_partition_t* previous = appPartitionAt(prefs.getUInt(KEY_PREVIOUS, 0));
  prefs.putString(KEY_REJECTED, prefs.getString(KEY_VERSION, ""));
  clearPending(prefs);
  prefs.end();
  // The otadata writer, not esp_ota_set_boot_partition: the previous image may
  // have come from the SD/web flasher, which esp_image_verify rejects (OtaBootSwitch.h).
  if (previous && previous != running && ota_boot::switchTo(previous)) {
    LOG_ERR("OTA", "New firmware failed to start %u times; going back to the previous version", MAX_TRIES);
    esp_restart();
  }
  LOG_ERR("OTA", "New firmware keeps failing, but the previous version can't be selected");
}

void uncount() {
  Preferences prefs;
  if (!prefs.begin(NVS_NAMESPACE, false)) return;
  if (prefs.getBool(KEY_PENDING, false)) {
    const uint8_t tries = prefs.getUChar(KEY_TRIES, 0);
    if (tries > 0) prefs.putUChar(KEY_TRIES, tries - 1);
  }
  prefs.end();
}

void markHealthy() {
  if (healthyMarked) return;
  healthyMarked = true;
  // Bootloaders that do support rollback hold a new image as "pending verify";
  // confirming it is harmless otherwise.
  esp_ota_mark_app_valid_cancel_rollback();
  Preferences prefs;
  if (!prefs.begin(NVS_NAMESPACE, false)) return;
  if (prefs.getBool(KEY_PENDING, false)) {
    clearPending(prefs);
    LOG_INF("OTA", "New firmware marked healthy");
  }
  prefs.end();
}

bool isRejected(const char* version) {
  Preferences prefs;
  if (!prefs.begin(NVS_NAMESPACE, true)) return false;
  const bool rejected = prefs.isKey(KEY_REJECTED) && prefs.getString(KEY_REJECTED, "") == version;
  prefs.end();
  return rejected;
}

void reset() {
  Preferences prefs;
  if (!prefs.begin(NVS_NAMESPACE, false)) return;
  prefs.clear();
  prefs.end();
}

}  // namespace otaguard
