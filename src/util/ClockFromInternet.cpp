#include "ClockFromInternet.h"

#include <Arduino.h>
#include <HalClock.h>
#include <Logging.h>
#include <TrustedTime.h>

#include <ctime>

#include "CrossPointSettings.h"
#include "CrossPointState.h"

namespace {
constexpr int64_t RESYNC_AFTER_S = 24 * 60 * 60;
constexpr int64_t RETRY_AFTER_FAILURE_S = 6 * 60 * 60;
// Survives deep sleep, not a restart; a new start may try again at once.
RTC_DATA_ATTR int64_t failedAt = 0;
}  // namespace

bool clock_from_internet::setNow() {
  if (!halClock.isAvailable()) return false;
  if (!halClock.syncFromNTP()) {
    LOG_INF("CLK", "Clock sync from the internet failed");
    return false;
  }
  if (!SETTINGS.clockHasBeenSynced) {
    SETTINGS.clockHasBeenSynced = 1;
    SETTINGS.saveToFile();
  }
  trustedtime::note();
  APP_STATE.clockSetAt = static_cast<int64_t>(time(nullptr));
  APP_STATE.saveToFile();
  LOG_INF("CLK", "Clock set from the internet");
  return true;
}

bool clock_from_internet::setIfDue() {
  if (!halClock.isAvailable()) return false;
  if (SETTINGS.clockHasBeenSynced) {
    // The clock as it reads now, the same clock clockSetAt came from. A clock
    // reading before the last set has gone wrong, so it is set again.
    const int64_t now = static_cast<int64_t>(time(nullptr));
    const int64_t last = APP_STATE.clockSetAt;
    if (last > 0 && now >= last && now - last < RESYNC_AFTER_S) return false;
    // Before the first set, main.cpp's sleep-time retries own the timing.
    if (failedAt > 0 && now >= failedAt && now - failedAt < RETRY_AFTER_FAILURE_S) return false;
  }
  if (setNow()) {
    failedAt = 0;
    return true;
  }
  failedAt = static_cast<int64_t>(time(nullptr));
  return false;
}
