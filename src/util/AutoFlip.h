#pragma once

#include <cstdint>

// Auto Flip: turns the reading orientation to match how the reader is held,
// read from the accelerometer's gravity vector. It acts when the way the
// reader is held changes, so a Reading Orientation picked by hand stays until
// the reader is turned again, even after the book is closed.
namespace autoFlip {

constexpr uint8_t NONE = 0xFF;
// Gravity (g) along one in-plane axis needed to call a side "down": about 41°
// from that axis. Below FLAT_G in the screen plane the reader lies too flat.
constexpr float DOWN_G = 0.75f;
constexpr float FLAT_G = 0.5f;
// Samples (taken every 50 ms) the same side must stay down: about 0.8 s.
constexpr uint8_t SETTLE_SAMPLES = 16;

// Reading orientation (CrossPointSettings::ORIENTATION) for a gravity sample
// in the X3's IMU axes, or NONE when no side is clearly down.
constexpr uint8_t facingFromGravity(const float ax, const float ay) {
  const float absX = ax < 0 ? -ax : ax;
  const float absY = ay < 0 ? -ay : ay;
  if (absX * absX + absY * absY < FLAT_G * FLAT_G) return NONE;
  if (absX >= DOWN_G) return ax < 0 ? 0 : 2;  // PORTRAIT : INVERTED
  if (absY >= DOWN_G) return ay < 0 ? 3 : 1;  // LANDSCAPE_CCW : LANDSCAPE_CW
  return NONE;
}

// Whether a mode (CrossPointSettings::AUTO_FLIP) may turn from one reading
// orientation to another. "Upside down only" keeps the axis: 0<->2, 1<->3.
constexpr bool allowed(const uint8_t mode, const uint8_t from, const uint8_t to) {
  if (mode == 0 || from == to) return false;
  return mode == 2 || ((from + 2) & 3) == to;
}

// Keeps the side that last stayed down for SETTLE_SAMPLES samples in a row.
struct Settler {
  uint8_t candidate = NONE;
  uint8_t count = 0;
  uint8_t settled = NONE;

  void feed(const uint8_t facing) {
    if (facing != candidate) {
      candidate = facing;
      count = 0;
    }
    if (facing == NONE || facing == settled) return;
    if (++count >= SETTLE_SAMPLES) settled = facing;
  }
  void reset() { *this = Settler{}; }
};

// The X3 only: the axis signs above are measured on its IMU mounting.
bool supported();

// Whether the IMU should sample for Auto Flip now: on, supported, and a book in front.
bool wantsGravity();

// Feeds the newest IMU sample and turns SETTINGS.orientation when the reader
// was turned. The EPUB reader reflows on its next loop.
void poll();

}  // namespace autoFlip
