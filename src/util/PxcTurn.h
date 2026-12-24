#pragma once

#include <cstdint>
#include <cstring>

// Turns a 2-bit-per-pixel image (4 pixels a byte, first pixel in the top
// bits, rows padded to whole bytes) by quarter turns clockwise, a band of
// output rows at a time, so the whole image never has to fit in memory. Used
// to save a phone photo stored sideways as an upright sleep cover.
namespace pxc_turn {

constexpr int rowBytes(const int width) { return (width + 3) / 4; }

inline uint8_t get(const uint8_t* row, const int x) { return (row[x >> 2] >> (6 - 2 * (x & 3))) & 0x03; }

inline void set(uint8_t* row, const int x, const uint8_t value) {
  const int shift = 6 - 2 * (x & 3);
  row[x >> 2] = static_cast<uint8_t>((row[x >> 2] & ~(0x03 << shift)) | ((value & 0x03) << shift));
}

// Width and height after the turn.
inline void turnedSize(const int width, const int height, const uint8_t turns, int& outWidth, int& outHeight) {
  const bool sideways = (turns & 1) != 0;
  outWidth = sideways ? height : width;
  outHeight = sideways ? width : height;
}

// readRow(y, buf) fills source row y (rowBytes(width) bytes) and returns
// false on a read error; writeRow(buf) takes each turned row, top to bottom,
// and returns false on a write error. src holds one source row; band holds
// bandRows turned rows. A quarter turn reads the whole source once per band.
template <class ReadRow, class WriteRow>
bool turn(const int width, const int height, const uint8_t turns, uint8_t* src, uint8_t* band, const int bandRows,
          ReadRow&& readRow, WriteRow&& writeRow) {
  int outWidth, outHeight;
  turnedSize(width, height, turns & 3, outWidth, outHeight);
  const int outBytes = rowBytes(outWidth);
  switch (turns & 3) {
    case 0:
      for (int y = 0; y < height; ++y) {
        if (!readRow(y, src) || !writeRow(src)) return false;
      }
      return true;
    case 2:
      for (int y = 0; y < height; ++y) {
        if (!readRow(height - 1 - y, src)) return false;
        std::memset(band, 0, outBytes);
        for (int x = 0; x < width; ++x) set(band, x, get(src, width - 1 - x));
        if (!writeRow(band)) return false;
      }
      return true;
    default:
      break;
  }
  // A quarter turn: output row y is a source column, read top to bottom.
  const bool clockwise = (turns & 3) == 1;
  for (int y0 = 0; y0 < outHeight; y0 += bandRows) {
    const int rows = outHeight - y0 < bandRows ? outHeight - y0 : bandRows;
    std::memset(band, 0, static_cast<size_t>(outBytes) * rows);
    for (int r = 0; r < height; ++r) {
      if (!readRow(r, src)) return false;
      const int x = clockwise ? height - 1 - r : r;
      for (int i = 0; i < rows; ++i) {
        const int column = clockwise ? y0 + i : width - 1 - (y0 + i);
        set(band + static_cast<size_t>(i) * outBytes, x, get(src, column));
      }
    }
    for (int i = 0; i < rows; ++i) {
      if (!writeRow(band + static_cast<size_t>(i) * outBytes)) return false;
    }
  }
  return true;
}

}  // namespace pxc_turn
