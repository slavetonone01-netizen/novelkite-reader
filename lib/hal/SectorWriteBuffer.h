#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <memory>
#include <new>

// Collects small sequential writes and passes them on in blocks that end on a
// 512-byte file offset, so SdFat writes whole sectors directly instead of
// rewriting its one shared sector cache for every few bytes. A failed block
// write is latched: later writes return 0 and flush() returns false.
class SectorWriteBuffer {
 public:
  static constexpr size_t SECTOR_SIZE = 512;

  // False (and inactive) if the allocation fails or capacity is under two sectors.
  bool allocate(const size_t capacity) {
    release();
    if (capacity < 2 * SECTOR_SIZE) return false;
    buf_.reset(new (std::nothrow) uint8_t[capacity]);  // lib/hal cannot see lib/Memory
    if (!buf_) return false;
    cap_ = capacity;
    return true;
  }
  void release() {
    buf_.reset();
    cap_ = 0;
    fill_ = 0;
    failed_ = false;
  }
  bool active() const { return cap_ != 0; }
  size_t pending() const { return fill_; }

  // filePosition(): the file's position, which excludes pending bytes.
  // sink(data, len): writes to the file and returns the bytes written.
  template <typename Position, typename Sink>
  size_t write(const uint8_t* src, const size_t count, Position&& filePosition, Sink&& sink) {
    for (size_t done = 0; done < count && !failed_;) {
      if (fill_ == 0) limit_ = cap_ - static_cast<size_t>(filePosition() % SECTOR_SIZE);
      const size_t n = std::min(count - done, limit_ - fill_);
      uint8_t* const data = buf_.get();
      memcpy(data + fill_, src + done, n);
      fill_ += n;
      done += n;
      if (fill_ == limit_) flush(sink);
    }
    return failed_ ? 0 : count;
  }

  template <typename Sink>
  bool flush(Sink&& sink) {
    if (fill_ > 0 && sink(buf_.get(), fill_) != fill_) failed_ = true;
    fill_ = 0;
    return !failed_;
  }

 private:
  std::unique_ptr<uint8_t[]> buf_;
  size_t cap_ = 0;
  size_t limit_ = 0;
  size_t fill_ = 0;
  bool failed_ = false;
};
