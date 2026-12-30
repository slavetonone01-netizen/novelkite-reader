#pragma once

#include <cstddef>
#include <memory>

// While installed, ParsedText remembers the widths of short ASCII words measured in
// built-in fonts, so words that repeat across a chapter's paragraphs are measured once.
// Held for one chapter build. Only one cache is installed at a time, and it is not locked:
// only the task running the chapter build may lay out text while it is installed.
constexpr size_t WORD_WIDTH_CACHE_BYTES = 3072;
struct WordWidthCache;
struct WordWidthCacheDeleter {
  void operator()(WordWidthCache* cache) const;
};
using WordWidthCachePtr = std::unique_ptr<WordWidthCache, WordWidthCacheDeleter>;

// Null (and nothing cached) if the allocation fails or a cache is already installed.
WordWidthCachePtr installWordWidthCache();
