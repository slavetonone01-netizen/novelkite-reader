#pragma once

#include <cstddef>
#include <cstdint>
#include <string>

// The parts of a verified download (VerifiedDownload.h) that need no network or
// card, kept apart so the host tests can check them.
namespace verified {

// SHA-256 whose whole state is plain bytes, so a file's hash can be saved to
// the card next to its partial download and carried on after a deep sleep.
struct Sha256 {
  uint32_t h[8];
  uint64_t bytes;  // bytes hashed so far
  uint8_t block[64];

  void begin();
  void update(const uint8_t* data, size_t len);
  void finish(uint8_t out[32]);
};

// A catalog id from the server (a dictionary or font): lowercase letters, digits and dashes.
bool validId(const std::string& id);

// A folder or file name the server may ask for: one plain name, no path, no
// leading dot (hidden or "..") and nothing the card can't store.
bool validName(const std::string& name);

// 64 hex digits -> 32 bytes.
bool parseSha256(const char* hex, uint8_t out[32]);

// Where to continue a partial file: the checkpoint is the byte count its saved
// hash covers. Bytes written after the last checkpoint are cut off; a part
// shorter than its checkpoint, or one without a checkpoint, starts over.
size_t resumeOffset(size_t partSize, bool haveCheckpoint, uint64_t checkpointBytes);

}  // namespace verified
