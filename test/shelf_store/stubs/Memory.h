#pragma once

#include <cstddef>
#include <memory>
#include <type_traits>

namespace fake {
inline int failAlloc = -1;  // fail the n-th allocation from now (0 = next)
}

template <typename T>
  requires std::is_unbounded_array_v<T>
std::unique_ptr<T> makeUniqueNoThrow(size_t count) {
  if (fake::failAlloc == 0) {
    fake::failAlloc = -1;
    return nullptr;
  }
  if (fake::failAlloc > 0) --fake::failAlloc;
  return std::make_unique<T>(count);
}
