#pragma once

#include <atomic>
#include <cstdint>
#include <cstdio>
#include <string>

// SD card sizes for people: the About screen's rows and the Library's storage bar.
namespace storage_use {

// "14.5 GB" / "35 MB": GiB with one decimal, MiB below 1 GiB.
inline std::string formatBytes(const uint64_t bytes) {
  char buf[24];
  constexpr uint64_t MIB = 1024ull * 1024ull;
  constexpr uint64_t GIB = 1024ull * MIB;
  if (bytes >= GIB) {
    const uint64_t tenths = (bytes * 10 + GIB / 2) / GIB;
    snprintf(buf, sizeof(buf), "%u.%u GB", static_cast<unsigned>(tenths / 10), static_cast<unsigned>(tenths % 10));
  } else {
    snprintf(buf, sizeof(buf), "%u MB", static_cast<unsigned>((bytes + MIB / 2) / MIB));
  }
  return buf;
}

// Whole percent of the card in use, 0..100, rounded; a card short of full
// stays at 99%. 0 with some use means under half a percent ("Under 1% full").
inline int percentUsed(const uint64_t used, const uint64_t total) {
  if (total == 0 || used == 0) return 0;
  if (used >= total) return 100;
  const uint64_t percent = (used * 100 + total / 2) / total;
  return percent > 99 ? 99 : static_cast<int>(percent);
}

// Set when books or files were added or deleted since boot, so the next sleep
// measures the card again instead of waiting for its hourly turn.
inline std::atomic<bool> changedSinceBoot{false};
inline void markChanged() { changedSinceBoot.store(true, std::memory_order_relaxed); }

}  // namespace storage_use
