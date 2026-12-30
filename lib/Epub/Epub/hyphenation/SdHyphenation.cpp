#include "SdHyphenation.h"

#include "LanguageHyphenator.h"

#ifndef ARDUINO

// Host builds read no card.
const LanguageHyphenator* sdHyphenatorFor(const std::string&) { return nullptr; }

#else

#include <FlashBlobCache.h>
#include <Fnv1a.h>
#include <HalStorage.h>
#include <Logging.h>

#include <cstring>
#include <memory>
#include <new>
#include <optional>

#include "HyphenationCommon.h"

#ifdef BOARD_HAS_PSRAM
#include <esp_heap_caps.h>
#endif

namespace {

#ifdef BOARD_HAS_PSRAM
constexpr size_t MAX_FILE_BYTES = 1024 * 1024;
#else
constexpr size_t MAX_FILE_BYTES = FlashBlobCache::MAX_BLOB_BYTES;
#endif
constexpr size_t HASH_CHUNK = 1024;

std::string loadedTag;  // also remembers a tag without a usable file, so a chapter build does not retry it
const uint8_t* blob = nullptr;
SerializedHyphenationPatterns patterns{};
std::optional<LanguageHyphenator> hyphenator;

bool readChunk(void* ctx, const uint32_t offset, uint8_t* buf, const uint32_t length) {
  auto* file = static_cast<HalFile*>(ctx);
  return file->seekSet(offset) && file->read(buf, length) == static_cast<int>(length);
}

void unload() {
  hyphenator.reset();
  if (blob != nullptr) {
#ifdef BOARD_HAS_PSRAM
    heap_caps_free(const_cast<uint8_t*>(blob));
#else
    FlashBlobCache::release(const_cast<uint8_t*>(blob));
#endif
    blob = nullptr;
  }
}

bool validTag(const std::string& tag) {
  if (tag.size() < 2 || tag.size() > 3) return false;
  for (const char c : tag) {
    if (c < 'a' || c > 'z') return false;
  }
  return true;
}

const uint8_t* loadBlob(HalFile& file, const uint32_t size) {
#ifdef BOARD_HAS_PSRAM
  auto* data = static_cast<uint8_t*>(heap_caps_malloc(size, MALLOC_CAP_SPIRAM));
  if (data == nullptr) return nullptr;
  if (!readChunk(&file, 0, data, size)) {
    heap_caps_free(data);
    return nullptr;
  }
  return data;
#else
  // FlashBlobCache keys a blob by its content hash.
  uint8_t chunk[HASH_CHUNK];
  uint32_t hash = fnv1a::OFFSET_BASIS;
  for (uint32_t done = 0; done < size;) {
    const uint32_t n = size - done < HASH_CHUNK ? size - done : HASH_CHUNK;
    if (!readChunk(&file, done, chunk, n)) return nullptr;
    hash = fnv1a::hash(chunk, n, hash);
    done += n;
  }
  return FlashBlobCache::acquire(hash | 1u, size, readChunk, &file);
#endif
}

}  // namespace

const LanguageHyphenator* sdHyphenatorFor(const std::string& primaryTag) {
  if (primaryTag == loadedTag) return hyphenator ? &*hyphenator : nullptr;
  unload();
  loadedTag = primaryTag;
  if (!validTag(primaryTag)) return nullptr;

  const std::string path = "/hyphenation/" + primaryTag + ".bin";
  if (!Storage.exists(path.c_str())) return nullptr;
  HalFile file;
  if (!Storage.openFileForRead("HYPH", path, file)) return nullptr;
  const size_t size = file.fileSize();
  uint8_t head[4];
  // A hypher trie starts with its big-endian root address.
  if (size < 8 || size > MAX_FILE_BYTES || !readChunk(&file, 0, head, sizeof(head))) {
    LOG_ERR("HYPH", "%s: %u bytes, not usable here", path.c_str(), static_cast<unsigned>(size));
    return nullptr;
  }
  const uint32_t root = (uint32_t{head[0]} << 24) | (uint32_t{head[1]} << 16) | (uint32_t{head[2]} << 8) | head[3];
  if (root < 4 || root >= size) {
    LOG_ERR("HYPH", "%s is not a hyphenation trie", path.c_str());
    return nullptr;
  }
  blob = loadBlob(file, static_cast<uint32_t>(size));
  if (blob == nullptr) {
    LOG_ERR("HYPH", "Could not load %s", path.c_str());
    return nullptr;
  }
  // Same layout as the generated headers: the root address is dropped and offsets move by 4.
  patterns = SerializedHyphenationPatterns{root - 4, blob + 4, size - 4};
  const bool cyrillic = primaryTag == "bg" || primaryTag == "be" || primaryTag == "mk" || primaryTag == "sr" ||
                        primaryTag == "mn" || primaryTag == "kk";
  // Czech and Slovak typesetting keeps three letters after a break.
  const size_t minSuffix = primaryTag == "cs" || primaryTag == "sk" ? 3 : LiangWordConfig::kDefaultMinSuffix;
  hyphenator.emplace(patterns, cyrillic ? isCyrillicLetter : isLatinLetter, LiangWordConfig::kDefaultMinPrefix,
                     minSuffix);
  LOG_INF("HYPH", "Hyphenation for %s from the SD card (%u bytes)", primaryTag.c_str(), static_cast<unsigned>(size));
  return &*hyphenator;
}

#endif
