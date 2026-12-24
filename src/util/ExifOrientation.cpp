#include "ExifOrientation.h"

#include <cstring>

namespace {
constexpr uint8_t UPRIGHT = 1;
constexpr uint16_t ORIENTATION_TAG = 0x0112;
constexpr uint16_t SHORT_TYPE = 3;

uint16_t read16(const uint8_t* p, const bool littleEndian) {
  return littleEndian ? static_cast<uint16_t>(p[0] | p[1] << 8) : static_cast<uint16_t>(p[0] << 8 | p[1]);
}

uint32_t read32(const uint8_t* p, const bool littleEndian) {
  return littleEndian ? static_cast<uint32_t>(read16(p, true) | read16(p + 2, true) << 16)
                      : static_cast<uint32_t>(read16(p, false) << 16 | read16(p + 2, false));
}

// The orientation entry of IFD0 in a TIFF header (the EXIF payload).
uint8_t fromTiff(const uint8_t* tiff, const size_t size) {
  if (size < 8) return UPRIGHT;
  bool littleEndian;
  if (tiff[0] == 'I' && tiff[1] == 'I') {
    littleEndian = true;
  } else if (tiff[0] == 'M' && tiff[1] == 'M') {
    littleEndian = false;
  } else {
    return UPRIGHT;
  }
  if (read16(tiff + 2, littleEndian) != 42) return UPRIGHT;
  const uint32_t ifd = read32(tiff + 4, littleEndian);
  if (ifd > size - 2) return UPRIGHT;
  const uint16_t count = read16(tiff + ifd, littleEndian);
  for (uint32_t i = 0; i < count; ++i) {
    const size_t entry = ifd + 2 + static_cast<size_t>(i) * 12;
    if (entry + 12 > size) break;
    if (read16(tiff + entry, littleEndian) != ORIENTATION_TAG) continue;
    if (read16(tiff + entry + 2, littleEndian) != SHORT_TYPE) return UPRIGHT;
    const uint16_t value = read16(tiff + entry + 8, littleEndian);
    return value >= 1 && value <= 8 ? static_cast<uint8_t>(value) : UPRIGHT;
  }
  return UPRIGHT;
}
}  // namespace

uint8_t exifOrientation::fromApp1(const uint8_t* payload, const size_t size) {
  if (size < 6 || std::memcmp(payload, "Exif\0\0", 6) != 0) return 0;
  return fromTiff(payload + 6, size - 6);
}

uint8_t exifOrientation::fromJpeg(const ReadAt read, void* context, uint8_t* scratch, const size_t scratchSize) {
  uint8_t header[4];
  if (read(context, 0, header, 2) != 2 || header[0] != 0xFF || header[1] != 0xD8) return UPRIGHT;
  uint32_t pos = 2;
  for (int segment = 0; segment < MAX_SEGMENTS; ++segment) {
    if (read(context, pos, header, 4) != 4 || header[0] != 0xFF) return UPRIGHT;
    if (header[1] == 0xFF) {  // fill byte
      ++pos;
      continue;
    }
    // EXIF comes before the image data.
    if (header[1] == 0xDA || header[1] == 0xD9) return UPRIGHT;
    const uint16_t length = read16(header + 2, false);
    if (length < 2) return UPRIGHT;
    if (header[1] == 0xE1) {
      const size_t want = length - 2u < scratchSize ? length - 2u : scratchSize;
      const int got = read(context, pos + 4, scratch, want);
      const uint8_t orientation = got > 0 ? fromApp1(scratch, static_cast<size_t>(got)) : 0;
      if (orientation != 0) return orientation;
    }
    pos += 2u + length;
  }
  return UPRIGHT;
}
