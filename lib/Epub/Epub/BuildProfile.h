#pragma once

// Chapter build timing, compiled in only with -DCHAPTER_BUILD_PROFILE.
// Time is charged exclusively: entering a scope pauses the enclosing one, so the
// buckets of one page add up to its wall time. Single task only (the build task).
#ifdef CHAPTER_BUILD_PROFILE
#include <esp_timer.h>

#include <cstdint>

namespace buildprofile {
enum Bucket : uint8_t {
  Outside,
  Step,
  Read,
  Parse,
  Css,
  Words,
  Layout,
  Measure,
  Breaks,
  Hyphenate,
  AddLine,
  Serialize,
  Log,
  COUNT
};

struct State {
  uint32_t us[COUNT] = {};
  uint32_t reads = 0;
  uint32_t readBytes = 0;
  Bucket current = Outside;
  int64_t mark = 0;
};
inline State state;

inline void switchTo(const Bucket next) {
  const int64_t t = esp_timer_get_time();
  if (state.mark != 0) state.us[state.current] += static_cast<uint32_t>(t - state.mark);
  state.mark = t;
  state.current = next;
}

class Scope {
 public:
  explicit Scope(const Bucket bucket) : previous_(state.current) { switchTo(bucket); }
  ~Scope() { switchTo(previous_); }
  Scope(const Scope&) = delete;
  Scope& operator=(const Scope&) = delete;

 private:
  Bucket previous_;
};
}  // namespace buildprofile

#define BUILD_PROFILE_CONCAT2(a, b) a##b
#define BUILD_PROFILE_CONCAT(a, b) BUILD_PROFILE_CONCAT2(a, b)
#define BUILD_PROFILE_SCOPE(bucket) \
  const buildprofile::Scope BUILD_PROFILE_CONCAT(buildProfileScope_, __LINE__)(buildprofile::bucket)
#else
#define BUILD_PROFILE_SCOPE(bucket) static_cast<void>(0)
#endif
