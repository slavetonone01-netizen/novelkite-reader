#include <gtest/gtest.h>

#include <vector>

#include "PxcTurn.h"

namespace {
// A width x height image whose pixel (x, y) is (x + 2y) % 4, turned and read back.
std::vector<std::vector<uint8_t>> turned(const int width, const int height, const uint8_t turns, const int band) {
  const int bytes = pxc_turn::rowBytes(width);
  std::vector<std::vector<uint8_t>> source(height, std::vector<uint8_t>(bytes, 0));
  for (int y = 0; y < height; ++y)
    for (int x = 0; x < width; ++x) pxc_turn::set(source[y].data(), x, static_cast<uint8_t>((x + 2 * y) % 4));
  int outW, outH;
  pxc_turn::turnedSize(width, height, turns, outW, outH);
  std::vector<uint8_t> src(bytes), bandBuf(static_cast<size_t>(pxc_turn::rowBytes(outW)) * band);
  std::vector<std::vector<uint8_t>> out;
  EXPECT_TRUE(pxc_turn::turn(
      width, height, turns, src.data(), bandBuf.data(), band,
      [&](int y, uint8_t* buf) {
        std::copy(source[y].begin(), source[y].end(), buf);
        return true;
      },
      [&](const uint8_t* row) {
        std::vector<uint8_t> pixels(outW);
        for (int x = 0; x < outW; ++x) pixels[x] = pxc_turn::get(row, x);
        out.push_back(pixels);
        return true;
      }));
  EXPECT_EQ(static_cast<int>(out.size()), outH);
  return out;
}
uint8_t value(const int x, const int y) { return static_cast<uint8_t>((x + 2 * y) % 4); }
}  // namespace

TEST(PxcTurn, NoTurnCopies) {
  const auto out = turned(7, 5, 0, 4);
  for (int y = 0; y < 5; ++y)
    for (int x = 0; x < 7; ++x) EXPECT_EQ(out[y][x], value(x, y));
}

TEST(PxcTurn, Clockwise) {
  // Turned 90° clockwise: output (x, y) is source (y, h - 1 - x).
  const int w = 7, h = 5;
  const auto out = turned(w, h, 1, 3);
  ASSERT_EQ(static_cast<int>(out[0].size()), h);
  for (int y = 0; y < w; ++y)
    for (int x = 0; x < h; ++x) EXPECT_EQ(out[y][x], value(y, h - 1 - x)) << x << "," << y;
}

TEST(PxcTurn, CounterClockwise) {
  const int w = 7, h = 5;
  const auto out = turned(w, h, 3, 2);
  for (int y = 0; y < w; ++y)
    for (int x = 0; x < h; ++x) EXPECT_EQ(out[y][x], value(w - 1 - y, x)) << x << "," << y;
}

TEST(PxcTurn, HalfTurn) {
  const int w = 7, h = 5;
  const auto out = turned(w, h, 2, 1);
  for (int y = 0; y < h; ++y)
    for (int x = 0; x < w; ++x) EXPECT_EQ(out[y][x], value(w - 1 - x, h - 1 - y));
}
