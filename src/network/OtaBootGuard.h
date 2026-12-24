#pragma once

#include <esp_partition.h>

// Falls back to the previous firmware when a freshly installed update keeps
// failing to start. Xteink's stock bootloaders may not support app rollback, so
// the firmware counts its own start attempts in NVS after an update.
namespace otaguard {

// After an update is written and verified, BEFORE it is set as the boot target:
// remembers the slot it goes to, the slot running now and its version. False
// when NVS can't store that, which the caller treats as a failed install.
bool armAfterInstall(const esp_partition_t* target, const char* version);

// Early in setup(): counts this start, and after too many starts without the
// new firmware proving healthy, switches back to the slot that was running
// when the update was armed and restarts.
void onBoot();

// Refunds onBoot()'s count when the start turns out to be a short power tap or
// a USB-power cold boot that goes straight back to sleep.
void uncount();

// Once the running firmware has proved healthy: ends the counting and confirms
// the image to bootloaders that support rollback. Once per boot.
void markHealthy();

// True when `version` was installed before and had to be rolled back.
bool isRejected(const char* version);

// A firmware written another way (USB, web or SD card) starts fresh.
void reset();

}  // namespace otaguard
