#include <gtest/gtest.h>

#include "StorageUse.h"

using storage_use::formatBytes;
using storage_use::percentUsed;

namespace {
constexpr uint64_t MIB = 1024ull * 1024ull;
constexpr uint64_t GIB = 1024ull * MIB;
}  // namespace

TEST(StorageUse, PercentRounds) {
  EXPECT_EQ(percentUsed(GIB * 2, GIB * 14), 14);
  EXPECT_EQ(percentUsed(GIB, GIB * 2), 50);
}

TEST(StorageUse, PercentEndsShowChange) {
  EXPECT_EQ(percentUsed(0, GIB), 0);
  EXPECT_EQ(percentUsed(MIB, GIB * 16), 0);  // shown as "Under 1% full"
  EXPECT_EQ(percentUsed(GIB / 4, GIB * 16), 2);
  EXPECT_EQ(percentUsed(GIB * 16 - MIB, GIB * 16), 99);
  EXPECT_EQ(percentUsed(GIB * 16, GIB * 16), 100);
  EXPECT_EQ(percentUsed(GIB * 17, GIB * 16), 100);
  EXPECT_EQ(percentUsed(5, 0), 0);
}

TEST(StorageUse, FormatsBytes) {
  EXPECT_EQ(formatBytes(GIB * 29 / 2), "14.5 GB");
  EXPECT_EQ(formatBytes(MIB * 35), "35 MB");
  EXPECT_EQ(formatBytes(0), "0 MB");
}
