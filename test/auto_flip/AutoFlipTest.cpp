#include <gtest/gtest.h>

#include "AutoFlip.h"

using autoFlip::allowed;
using autoFlip::facingFromGravity;
using autoFlip::NONE;
using autoFlip::SETTLE_SAMPLES;
using autoFlip::Settler;

namespace {
constexpr uint8_t PORTRAIT = 0, LANDSCAPE_CW = 1, INVERTED = 2, LANDSCAPE_CCW = 3;
constexpr uint8_t OFF = 0, UPSIDE_DOWN = 1, ALL = 2;

void feedTimes(Settler& settler, uint8_t facing, int times) {
  for (int i = 0; i < times; ++i) settler.feed(facing);
}
}  // namespace

TEST(AutoFlipFacing, UprightSidesMapToOrientations) {
  EXPECT_EQ(facingFromGravity(-1.0f, 0.0f), PORTRAIT);
  EXPECT_EQ(facingFromGravity(1.0f, 0.0f), INVERTED);
  EXPECT_EQ(facingFromGravity(0.0f, -1.0f), LANDSCAPE_CCW);
  EXPECT_EQ(facingFromGravity(0.0f, 1.0f), LANDSCAPE_CW);
}

TEST(AutoFlipFacing, DiagonalAndFlatAreUndecided) {
  // 45°: neither side is clearly down.
  EXPECT_EQ(facingFromGravity(-0.7f, -0.7f), NONE);
  // Lying nearly flat: little gravity in the screen plane.
  EXPECT_EQ(facingFromGravity(-0.45f, 0.1f), NONE);
  EXPECT_EQ(facingFromGravity(0.0f, 0.0f), NONE);
}

TEST(AutoFlipFacing, TiltedTowardTheReaderStillCounts) {
  // Held at about 50° from flat, still upright.
  EXPECT_EQ(facingFromGravity(-0.77f, 0.05f), PORTRAIT);
}

TEST(AutoFlipSettler, SettlesAfterEnoughSamples) {
  Settler settler;
  feedTimes(settler, INVERTED, SETTLE_SAMPLES - 1);
  EXPECT_EQ(settler.settled, NONE);
  settler.feed(INVERTED);
  EXPECT_EQ(settler.settled, INVERTED);
}

TEST(AutoFlipSettler, InterruptionRestartsTheCount) {
  Settler settler;
  feedTimes(settler, INVERTED, SETTLE_SAMPLES - 1);
  settler.feed(NONE);
  feedTimes(settler, INVERTED, SETTLE_SAMPLES - 1);
  EXPECT_EQ(settler.settled, NONE);
  settler.feed(INVERTED);
  EXPECT_EQ(settler.settled, INVERTED);
}

TEST(AutoFlipSettler, FlatKeepsTheLastSide) {
  Settler settler;
  feedTimes(settler, PORTRAIT, SETTLE_SAMPLES);
  feedTimes(settler, NONE, 100);
  EXPECT_EQ(settler.settled, PORTRAIT);
  feedTimes(settler, INVERTED, SETTLE_SAMPLES);
  EXPECT_EQ(settler.settled, INVERTED);
}

TEST(AutoFlipSettler, ResetForgetsTheSide) {
  Settler settler;
  feedTimes(settler, PORTRAIT, SETTLE_SAMPLES);
  settler.reset();
  EXPECT_EQ(settler.settled, NONE);
}

TEST(AutoFlipAllowed, ModesLimitTheTurn) {
  EXPECT_FALSE(allowed(OFF, PORTRAIT, INVERTED));
  EXPECT_FALSE(allowed(ALL, PORTRAIT, PORTRAIT));

  EXPECT_TRUE(allowed(UPSIDE_DOWN, PORTRAIT, INVERTED));
  EXPECT_TRUE(allowed(UPSIDE_DOWN, INVERTED, PORTRAIT));
  EXPECT_TRUE(allowed(UPSIDE_DOWN, LANDSCAPE_CW, LANDSCAPE_CCW));
  EXPECT_TRUE(allowed(UPSIDE_DOWN, LANDSCAPE_CCW, LANDSCAPE_CW));
  EXPECT_FALSE(allowed(UPSIDE_DOWN, PORTRAIT, LANDSCAPE_CW));
  EXPECT_FALSE(allowed(UPSIDE_DOWN, INVERTED, LANDSCAPE_CCW));

  EXPECT_TRUE(allowed(ALL, PORTRAIT, LANDSCAPE_CW));
  EXPECT_TRUE(allowed(ALL, LANDSCAPE_CCW, INVERTED));
}
