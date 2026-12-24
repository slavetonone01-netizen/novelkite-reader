#include <gtest/gtest.h>

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <vector>

#include "ExifOrientation.h"

using exifOrientation::quarterTurns;

namespace {
struct Bytes {
  const uint8_t* data;
  size_t size;
};

// fromJpeg over the first `size` bytes of a buffer, as a file of that size.
uint8_t parse(const uint8_t* data, const size_t size, const size_t scratchSize = 1024) {
  Bytes bytes{data, size};
  const auto readAt = [](void* context, const uint32_t pos, uint8_t* buf, const size_t count) {
    const auto& b = *static_cast<Bytes*>(context);
    if (pos >= b.size) return 0;
    const size_t n = std::min(count, b.size - pos);
    std::memcpy(buf, b.data + pos, n);
    return static_cast<int>(n);
  };
  std::vector<uint8_t> scratch(scratchSize);
  return exifOrientation::fromJpeg(readAt, &bytes, scratch.data(), scratch.size());
}

// SOI, an optional APP0, then APP1 "Exif" with a one-entry IFD0 holding the
// orientation tag, then SOS.
std::vector<uint8_t> jpegWithOrientation(const uint16_t value, const bool littleEndian, const bool withApp0 = false) {
  std::vector<uint8_t> out = {0xFF, 0xD8};
  if (withApp0) {
    out.insert(out.end(), {0xFF, 0xE0, 0x00, 0x10, 'J', 'F', 'I', 'F', 0, 1, 1, 0, 0, 1, 0, 1, 0, 0});
  }
  const auto put16 = [&](std::vector<uint8_t>& v, const uint16_t x) {
    if (littleEndian) {
      v.push_back(x & 0xFF);
      v.push_back(x >> 8);
    } else {
      v.push_back(x >> 8);
      v.push_back(x & 0xFF);
    }
  };
  std::vector<uint8_t> tiff = {static_cast<uint8_t>(littleEndian ? 'I' : 'M'),
                               static_cast<uint8_t>(littleEndian ? 'I' : 'M')};
  put16(tiff, 42);
  const auto put32 = [&](std::vector<uint8_t>& v, const uint32_t x) {
    put16(v, littleEndian ? x & 0xFFFF : x >> 16);
    put16(v, littleEndian ? x >> 16 : x & 0xFFFF);
  };
  put32(tiff, 8);       // IFD0 offset
  put16(tiff, 2);       // entries
  put16(tiff, 0x010F);  // Make, ignored
  put16(tiff, 2);
  tiff.insert(tiff.end(), 8, 0);
  put16(tiff, 0x0112);
  put16(tiff, 3);
  put32(tiff, 1);
  put16(tiff, value);
  put16(tiff, 0);
  put32(tiff, 0);  // next IFD

  const size_t length = 2 + 6 + tiff.size();
  out.insert(out.end(), {0xFF, 0xE1, static_cast<uint8_t>(length >> 8), static_cast<uint8_t>(length & 0xFF)});
  out.insert(out.end(), {'E', 'x', 'i', 'f', 0, 0});
  out.insert(out.end(), tiff.begin(), tiff.end());
  out.insert(out.end(), {0xFF, 0xDA, 0x00, 0x02});
  return out;
}
}  // namespace

TEST(ExifOrientation, ReadsBothByteOrders) {
  for (const bool le : {true, false}) {
    for (uint16_t value = 1; value <= 8; ++value) {
      const auto jpeg = jpegWithOrientation(value, le);
      EXPECT_EQ(parse(jpeg.data(), jpeg.size()), value) << "le=" << le;
    }
  }
}

TEST(ExifOrientation, SkipsSegmentsBeforeExif) {
  const auto jpeg = jpegWithOrientation(6, false, true);
  EXPECT_EQ(parse(jpeg.data(), jpeg.size()), 6);
}

TEST(ExifOrientation, SkipsNonExifApp1) {
  // An XMP APP1 before the EXIF one, as photo editors write it.
  auto jpeg = jpegWithOrientation(8, true);
  const std::vector<uint8_t> xmp = {0xFF, 0xE1, 0x00, 0x0A, 'h', 't', 't', 'p', ':', '/', '/', 'x'};
  jpeg.insert(jpeg.begin() + 2, xmp.begin(), xmp.end());
  EXPECT_EQ(parse(jpeg.data(), jpeg.size()), 8);
}

TEST(ExifOrientation, SkipsFillBytes) {
  auto jpeg = jpegWithOrientation(6, true);
  jpeg.insert(jpeg.begin() + 2, {0xFF, 0xFF});
  EXPECT_EQ(parse(jpeg.data(), jpeg.size()), 6);
}

TEST(ExifOrientation, SmallScratchStillFindsAnEarlyTag) {
  // The tag entry ends 40 bytes into the APP1 payload.
  const auto jpeg = jpegWithOrientation(3, false);
  EXPECT_EQ(parse(jpeg.data(), jpeg.size(), 40), 3);
  EXPECT_EQ(parse(jpeg.data(), jpeg.size(), 39), 1);
}

TEST(ExifOrientation, FromApp1) {
  const auto jpeg = jpegWithOrientation(3, false);
  // Payload starts after SOI (2), marker (2) and length (2).
  EXPECT_EQ(exifOrientation::fromApp1(jpeg.data() + 6, jpeg.size() - 6), 3);
  const uint8_t xmp[] = {'h', 't', 't', 'p', ':', '/'};
  EXPECT_EQ(exifOrientation::fromApp1(xmp, sizeof(xmp)), 0);
}

TEST(ExifOrientation, UprightWhenMissingOrDamaged) {
  const std::vector<uint8_t> plain = {0xFF, 0xD8, 0xFF, 0xDA, 0x00, 0x02};
  EXPECT_EQ(parse(plain.data(), plain.size()), 1);

  const std::vector<uint8_t> png = {0x89, 'P', 'N', 'G', 0x0D, 0x0A, 0x1A, 0x0A};
  EXPECT_EQ(parse(png.data(), png.size()), 1);

  const auto bad = jpegWithOrientation(9, true);
  EXPECT_EQ(parse(bad.data(), bad.size()), 1);

  // Cut off inside the IFD: never reads past the buffer.
  const auto jpeg = jpegWithOrientation(6, true);
  for (size_t size = 0; size < jpeg.size() - 4; ++size) {
    const uint8_t value = parse(jpeg.data(), size);
    EXPECT_TRUE(value == 1 || value == 6) << size;
  }
}

TEST(ExifOrientation, QuarterTurns) {
  EXPECT_EQ(quarterTurns(1), 0);
  EXPECT_EQ(quarterTurns(2), 0);
  EXPECT_EQ(quarterTurns(3), 2);
  EXPECT_EQ(quarterTurns(6), 1);
  EXPECT_EQ(quarterTurns(8), 3);
  EXPECT_EQ(quarterTurns(5), 3);
  EXPECT_EQ(quarterTurns(7), 1);
  EXPECT_EQ(quarterTurns(0), 0);
}
