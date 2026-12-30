#include <SectorWriteBuffer.h>
#include <gtest/gtest.h>

#include <cstdint>
#include <vector>

namespace {

// A file as SdFat sees it: bytes appended at `position`, one entry per write call.
struct FakeFile {
  std::vector<uint8_t> bytes;
  std::vector<size_t> calls;
  size_t failAfterCalls = SIZE_MAX;

  size_t position() const { return bytes.size(); }
  size_t write(const uint8_t* data, const size_t len) {
    if (calls.size() >= failAfterCalls) return 0;
    calls.push_back(len);
    bytes.insert(bytes.end(), data, data + len);
    return len;
  }
};

size_t bufferedWrite(SectorWriteBuffer& buffer, FakeFile& file, const std::vector<uint8_t>& data) {
  return buffer.write(
      data.data(), data.size(), [&] { return file.position(); },
      [&](const uint8_t* d, const size_t n) { return file.write(d, n); });
}

bool flush(SectorWriteBuffer& buffer, FakeFile& file) {
  return buffer.flush([&](const uint8_t* d, const size_t n) { return file.write(d, n); });
}

std::vector<uint8_t> pattern(const size_t len, const uint8_t seed) {
  std::vector<uint8_t> data(len);
  for (size_t i = 0; i < len; ++i) data[i] = static_cast<uint8_t>(seed + i * 7);
  return data;
}

}  // namespace

TEST(SectorWriteBuffer, RejectsCapacityBelowTwoSectors) {
  SectorWriteBuffer buffer;
  EXPECT_FALSE(buffer.allocate(1023));
  EXPECT_FALSE(buffer.active());
  EXPECT_TRUE(buffer.allocate(1024));
  EXPECT_TRUE(buffer.active());
}

TEST(SectorWriteBuffer, KeepsBytesAndEndsBlocksOnSectorBoundaries) {
  FakeFile file;
  file.bytes = pattern(41, 1);  // an unaligned header written before buffering starts
  std::vector<uint8_t> expected = file.bytes;
  SectorWriteBuffer buffer;
  ASSERT_TRUE(buffer.allocate(2048));
  for (int i = 0; i < 3000; ++i) {
    const auto data = pattern(1 + i % 13, static_cast<uint8_t>(i));
    expected.insert(expected.end(), data.begin(), data.end());
    ASSERT_EQ(bufferedWrite(buffer, file, data), data.size());
    EXPECT_EQ(file.position() + buffer.pending(), expected.size());
  }
  ASSERT_TRUE(flush(buffer, file));
  EXPECT_EQ(file.bytes, expected);
  ASSERT_GE(file.calls.size(), 3u);
  size_t offset = 41;
  for (size_t i = 0; i + 1 < file.calls.size(); ++i) {  // the final flush may end anywhere
    offset += file.calls[i];
    EXPECT_EQ(offset % SectorWriteBuffer::SECTOR_SIZE, 0u) << "call " << i;
    EXPECT_LE(file.calls[i], 2048u);
  }
}

TEST(SectorWriteBuffer, WriteLargerThanCapacityIsSplit) {
  FakeFile file;
  SectorWriteBuffer buffer;
  ASSERT_TRUE(buffer.allocate(1024));
  const auto data = pattern(5000, 3);
  ASSERT_EQ(bufferedWrite(buffer, file, data), data.size());
  ASSERT_TRUE(flush(buffer, file));
  EXPECT_EQ(file.bytes, data);
  EXPECT_EQ(file.calls, (std::vector<size_t>{1024, 1024, 1024, 1024, 904}));
}

TEST(SectorWriteBuffer, FailedBlockWriteIsLatched) {
  FakeFile file;
  file.failAfterCalls = 0;
  SectorWriteBuffer buffer;
  ASSERT_TRUE(buffer.allocate(1024));
  EXPECT_EQ(bufferedWrite(buffer, file, pattern(100, 0)), 100u);  // still pending
  EXPECT_EQ(bufferedWrite(buffer, file, pattern(2000, 0)), 0u);   // its flush failed
  EXPECT_EQ(bufferedWrite(buffer, file, pattern(10, 0)), 0u);
  EXPECT_FALSE(flush(buffer, file));
  buffer.release();
  EXPECT_FALSE(buffer.active());
}
