#include "AutoFlip.h"

#include <BoardConfig.h>
#include <HalTiltSensor.h>
#include <Logging.h>

#include "CrossPointSettings.h"
#include "CrossPointState.h"
#include "activities/ActivityManager.h"

static_assert(CrossPointSettings::PORTRAIT == 0 && CrossPointSettings::LANDSCAPE_CW == 1 &&
                  CrossPointSettings::INVERTED == 2 && CrossPointSettings::LANDSCAPE_CCW == 3,
              "facingFromGravity() and allowed() use these values");
static_assert(CrossPointSettings::AUTO_FLIP_OFF == 0 && CrossPointSettings::AUTO_FLIP_ALL == 2,
              "allowed() uses these values");

namespace {
autoFlip::Settler settler;
}  // namespace

bool autoFlip::supported() {
  const auto board = BoardConfig::ACTIVE.board;
  return halTiltSensor.isAvailable() &&
         (board == BoardConfig::Board::XteinkX3 || board == BoardConfig::Board::XteinkX3Uc8279);
}

bool autoFlip::wantsGravity() {
  return SETTINGS.autoFlip != CrossPointSettings::AUTO_FLIP_OFF && supported() &&
         activityManager.foregroundFollowsOrientation();
}

void autoFlip::poll() {
  if (!wantsGravity()) {
    // Samples restart when the book is in front again; the IMU sleeps meanwhile.
    settler.reset();
    return;
  }
  float ax, ay;
  if (!halTiltSensor.takeGravity(ax, ay)) return;
  settler.feed(facingFromGravity(ax, ay));
  // APP_STATE keeps the side across books and sleep, so a hand-picked
  // orientation stays until the reader is turned to another side.
  const uint8_t side = settler.settled;
  if (side == NONE || side == APP_STATE.autoFlipSide) return;
  APP_STATE.autoFlipSide = side;
  APP_STATE.saveToFile();
  if (!allowed(SETTINGS.autoFlip, SETTINGS.orientation, side)) return;
  // Hundredths of g as integers: float formatting would pin newlib's conversion buffers mid-heap.
  LOG_INF("FLIP", "Orientation %u -> %u (g x100 %d, %d)", SETTINGS.orientation, side, static_cast<int>(ax * 100),
          static_cast<int>(ay * 100));
  SETTINGS.orientation = side;
  SETTINGS.saveToFile();
}
