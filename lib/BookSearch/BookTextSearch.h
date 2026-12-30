#pragma once

// Phrase search over a chapter's visible text, fed in order as it streams out of
// the parser. Nothing is buffered beyond a short ring of recent text, so a chapter
// of any size is searched in a fixed ~2 KB.
//
// Matching ignores case, accents and how the whitespace runs: "eneide" finds
// "L'Énéide", "white whale" finds "WHITE\n   Whale", and a phrase may cross inline
// markup ("<i>Hel</i>lo") or a paragraph break. Offsets are counted exactly like
// ChapterHtmlSlimParser::visibleTextOffset (one per codepoint of counted text), so
// a hit's offset resolves to a page with Section::getPageForVisibleTextOffset().
//
// Pure, no hardware and no allocation, so the whole unit is host-testable
// (test/book_text_search).

#include <cstddef>
#include <cstdint>
#include <string_view>

namespace booksearch {

// Fold one codepoint for matching: lowercase, accents stripped, every kind of
// space turned into ' ', invisible marks (soft hyphen, zero-width, combining)
// dropped. Writes 0-2 codepoints to `out` and returns how many.
size_t foldCodepoint(uint32_t cp, uint32_t out[2]);

class TextSearcher {
 public:
  static constexpr size_t MAX_QUERY_CODEPOINTS = 64;
  // Text kept on each side of a match for its snippet.
  static constexpr size_t CONTEXT_CODEPOINTS = 40;
  static constexpr size_t SNIPPET_BYTES = 200;

  struct Hit {
    uint32_t offset = 0;  // visible-text offset of the match's first codepoint
    char snippet[SNIPPET_BYTES] = {};
  };
  // Return false to end the search (the caller has all the hits it wants).
  using HitCallback = bool (*)(const Hit& hit, void* context);

  // False when the query holds nothing to match once folded (empty, or only spaces).
  bool setQuery(std::string_view query);
  void setCallback(HitCallback callback, void* context) {
    onHit = callback;
    onHitContext = context;
  }

  // Each chapter is searched on its own: offsets restart and no match spans two chapters.
  void beginChapter();
  // Text that counts toward the visible-text offset, in document order. Whole UTF-8
  // sequences only, as expat delivers them.
  void text(const char* utf8, size_t len);
  // A block boundary (paragraph, line break, cell): reads as a space, takes no offset.
  void blockBreak();
  // Reports a match still collecting its trailing context.
  void endChapter();

  bool stopped() const { return stop; }

 private:
  void feedCodepoint(uint32_t cp);
  void feedFolded(uint32_t folded, uint32_t displayIndex);
  void pushDisplay(uint32_t cp);
  void onMatch(uint32_t source, uint32_t display);
  void emitPending(bool moreFollows);

  // Query, folded, with the KMP failure table.
  uint32_t needle[MAX_QUERY_CODEPOINTS] = {};
  uint8_t failure[MAX_QUERY_CODEPOINTS] = {};
  uint8_t needleLength = 0;
  uint8_t matched = 0;

  // Where each of the last MAX_QUERY_CODEPOINTS folded codepoints came from.
  struct Origin {
    uint32_t source;
    uint32_t display;
  };
  Origin recent[MAX_QUERY_CODEPOINTS] = {};
  uint32_t foldedCount = 0;
  bool lastFoldedSpace = true;

  // Recent display text (spaces collapsed) for snippets, indexed by displayCount.
  static constexpr size_t RING_SIZE = 256;
  uint32_t ring[RING_SIZE] = {};
  uint32_t displayCount = 0;
  bool lastDisplaySpace = true;

  uint32_t sourceOffset = 0;

  // A match waits here until CONTEXT_CODEPOINTS of text after it have arrived.
  bool pending = false;
  uint32_t pendingOffset = 0;
  uint32_t pendingFrom = 0;
  uint32_t pendingUntil = 0;

  bool stop = false;
  HitCallback onHit = nullptr;
  void* onHitContext = nullptr;
  Hit hit;
};

}  // namespace booksearch
