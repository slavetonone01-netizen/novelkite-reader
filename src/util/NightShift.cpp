#include "NightShift.h"

#include <HalClock.h>
#include <Logging.h>

#include <ctime>

#include "CrossPointSettings.h"
#include "CrossPointState.h"
#include "util/SlideSwitch.h"

namespace {
constexpr uint32_t POLL_INTERVAL_MS = 60 * 1000;
bool reapplyPending = false;
uint32_t lastPollMs = 0;
}  // namespace

bool nightShift::update() {
  if (!SETTINGS.nightShiftEnabled || slideSwitchOwns(CrossPointSettings::SLIDE_SWITCH_NIGHT_MODE)) return false;
  // The clock chip's own time, as the status bar shows it; a chip without a
  // plausible date (2000..2099) means the time is unknown.
  struct tm local;
  if (!halClock.localTime(local) || local.tm_year < 100 || local.tm_year > 199) return false;
  const uint16_t minute = static_cast<uint16_t>(local.tm_hour * 60 + local.tm_min);
  const uint32_t boundary = lastBoundary(dayNumber(local.tm_year + 1900, local.tm_mon + 1, local.tm_mday), minute,
                                         SETTINGS.nightShiftStart, SETTINGS.nightShiftEnd);
  if (!isNewBoundary(boundary, APP_STATE.nightShiftBoundary)) return false;

  const bool night = inWindow(minute, SETTINGS.nightShiftStart, SETTINGS.nightShiftEnd);
  APP_STATE.nightShiftBoundary = boundary;
  APP_STATE.saveToFile();
  LOG_INF("NSHIFT", "Schedule %s at %02d:%02d", night ? "night" : "day", local.tm_hour, local.tm_min);
  if ((SETTINGS.screenInverted != 0) == night) return false;
  SETTINGS.screenInverted = night ? 1 : 0;
  SETTINGS.saveToFile();
  return true;
}

bool nightShift::poll(const uint32_t nowMs) {
  if (!reapplyPending && nowMs - lastPollMs < POLL_INTERVAL_MS) return false;
  reapplyPending = false;
  lastPollMs = nowMs;
  return update();
}

void nightShift::requestReapply() {
  APP_STATE.nightShiftBoundary = 0;
  reapplyPending = true;
}
