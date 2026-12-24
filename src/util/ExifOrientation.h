#pragma once

#include <cstddef>
#include <cstdint>

// EXIF orientation of a JPEG. Phone cameras store most photos as the sensor
// saw them and record in an EXIF tag (0x0112) how to turn them for viewing.
namespace exifOrientation {

// Reads up to `size` bytes at `pos` of the file into `buf`; returns the
// count read, or a negative value on error.
using ReadAt = int (*)(void* context, uint32_t pos, uint8_t* buf, size_t size);

// Segments looked at before giving up: editors may put XMP or ICC segments
// before EXIF.
constexpr int MAX_SEGMENTS = 16;

// The orientation tag (1..8) of a JPEG file, or 1 (upright) when there is
// none. Walks the segments before the image data and reads at most
// `scratchSize` bytes of each APP1 into `scratch`; the tag sits in the first
// IFD entries, so about 1 KB is enough.
uint8_t fromJpeg(ReadAt read, void* context, uint8_t* scratch, size_t scratchSize);

// The orientation tag (1..8, 1 when absent) from an APP1 segment's payload
// (the bytes after its length), or 0 when the segment is not EXIF.
uint8_t fromApp1(const uint8_t* payload, size_t size);

// Quarter turns clockwise (0..3) that show an image with this tag upright.
// Mirrored tags (2, 4, 5, 7) get their turn without the mirror.
constexpr uint8_t quarterTurns(const uint8_t orientation) {
  switch (orientation) {
    case 3:
    case 4:
      return 2;
    case 6:
    case 7:
      return 1;
    case 5:
    case 8:
      return 3;
    default:
      return 0;
  }
}

}  // namespace exifOrientation
