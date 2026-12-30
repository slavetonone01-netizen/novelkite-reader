#include "BookTextSearch.h"

#include <Utf8.h>

#include <cstring>

namespace booksearch {

namespace {

bool isSpace(const uint32_t cp) {
  return cp == ' ' || cp == '\t' || cp == '\n' || cp == '\r' || cp == '\f' || cp == 0x00A0 || cp == 0x1680 ||
         (cp >= 0x2000 && cp <= 0x200A) || cp == 0x2028 || cp == 0x2029 || cp == 0x202F || cp == 0x205F || cp == 0x3000;
}

// Drawn as nothing: soft hyphen, zero-width characters, word joiner, BOM.
bool isInvisible(const uint32_t cp) {
  return cp == 0x00AD || (cp >= 0x200B && cp <= 0x200D) || cp == 0x2060 || cp == 0xFEFF;
}

bool isMark(const uint32_t cp) { return utf8IsCombiningMark(cp) || isHebrewMark(cp) || isArabicVowelMark(cp); }

// Letters with no canonical decomposition (same set as the Library fold), and
// the curly quotes, which a keyboard cannot type.
struct CharMap {
  uint16_t cp;
  char replacement[3];
};
constexpr CharMap EXPLICIT_MAP[] = {
    {0x00F8, "o"},  {0x00E6, "ae"}, {0x0153, "oe"}, {0x00DF, "ss"}, {0x0142, "l"}, {0x00F0, "d"},
    {0x0111, "d"},  {0x00FE, "th"}, {0x0131, "i"},  {0x0130, "i"},  {0x2019, "'"}, {0x2018, "'"},
    {0x201C, "\""}, {0x201D, "\""}, {0x00AB, "\""}, {0x00BB, "\""}, {0x03C2, "σ"},
};

// Greek vowels with tonos or dialytika, and Cyrillic yo, to their base letter.
uint32_t stripNonLatinAccent(const uint32_t cp) {
  switch (cp) {
    case 0x03AC:
      return 0x03B1;
    case 0x03AD:
      return 0x03B5;
    case 0x03AE:
      return 0x03B7;
    case 0x03AF:
    case 0x03CA:
    case 0x0390:
      return 0x03B9;
    case 0x03CC:
      return 0x03BF;
    case 0x03CD:
    case 0x03CB:
    case 0x03B0:
      return 0x03C5;
    case 0x03CE:
      return 0x03C9;
    case 0x0451:
      return 0x0435;
    default:
      return cp;
  }
}

// Only Latin letters have entries in the compose table, so other scripts skip its linear scan.
bool mayDecompose(const uint32_t cp) { return (cp >= 0x00C0 && cp <= 0x024F) || (cp >= 0x1E00 && cp <= 0x1EFF); }

}  // namespace

size_t foldCodepoint(uint32_t cp, uint32_t out[2]) {
  if (isSpace(cp)) {
    out[0] = ' ';
    return 1;
  }
  if (isInvisible(cp) || isMark(cp)) return 0;
  cp = utf8ToLower(cp);
  for (const auto& entry : EXPLICIT_MAP) {
    if (entry.cp != cp) continue;
    const auto* p = reinterpret_cast<const unsigned char*>(entry.replacement);
    size_t count = 0;
    while (*p && count < 2) out[count++] = utf8NextCodepoint(&p);
    return count;
  }
  if (mayDecompose(cp)) {
    // Fully decompose: the rare doubly accented forms take two steps (ế -> ê -> e).
    for (int guard = 0; guard < 4; guard++) {
      const uint32_t base = utf8DecomposedBase(cp);
      if (base == 0) break;
      cp = base;
    }
    cp = utf8ToLower(cp);
  } else {
    cp = stripNonLatinAccent(cp);
  }
  out[0] = cp;
  return 1;
}

bool TextSearcher::setQuery(const std::string_view query) {
  needleLength = 0;
  stop = false;
  bool lastSpace = true;  // drops leading spaces
  const auto* p = reinterpret_cast<const unsigned char*>(query.data());
  const auto* const end = p + query.size();
  while (p < end && needleLength < MAX_QUERY_CODEPOINTS) {
    uint32_t folded[2];
    const size_t count = foldCodepoint(utf8NextCodepoint(&p), folded);
    for (size_t i = 0; i < count && needleLength < MAX_QUERY_CODEPOINTS; i++) {
      const bool space = folded[i] == ' ';
      if (space && lastSpace) continue;
      lastSpace = space;
      needle[needleLength++] = folded[i];
    }
  }
  while (needleLength > 0 && needle[needleLength - 1] == ' ') needleLength--;

  // KMP failure table: failure[i] is the longest proper prefix of needle[0..i] that is also its suffix.
  if (needleLength > 0) failure[0] = 0;
  uint8_t k = 0;
  for (uint8_t i = 1; i < needleLength; i++) {
    while (k > 0 && needle[i] != needle[k]) k = failure[k - 1];
    if (needle[i] == needle[k]) k++;
    failure[i] = k;
  }
  return needleLength > 0;
}

void TextSearcher::beginChapter() {
  matched = 0;
  foldedCount = 0;
  lastFoldedSpace = true;
  displayCount = 0;
  lastDisplaySpace = true;
  sourceOffset = 0;
  pending = false;
}

void TextSearcher::text(const char* utf8, const size_t len) {
  const auto* p = reinterpret_cast<const unsigned char*>(utf8);
  const auto* const end = p + len;
  while (p < end && !stop) {
    // Every codepoint advances the offset, as ChapterHtmlSlimParser counts it.
    feedCodepoint(utf8NextCodepoint(&p));
    sourceOffset++;
  }
}

void TextSearcher::blockBreak() {
  if (stop) return;
  const uint32_t display = displayCount;
  pushDisplay(' ');
  feedFolded(' ', display);
}

void TextSearcher::endChapter() {
  if (pending) emitPending(false);
}

void TextSearcher::feedCodepoint(const uint32_t cp) {
  const uint32_t display = displayCount;
  pushDisplay(cp);
  uint32_t folded[2];
  const size_t count = foldCodepoint(cp, folded);
  for (size_t i = 0; i < count && !stop; i++) feedFolded(folded[i], display);
}

void TextSearcher::feedFolded(const uint32_t folded, const uint32_t displayIndex) {
  if (needleLength == 0) return;
  const bool space = folded == ' ';
  if (space && lastFoldedSpace) return;
  lastFoldedSpace = space;

  recent[foldedCount % MAX_QUERY_CODEPOINTS] = {sourceOffset, displayIndex};
  foldedCount++;

  while (matched > 0 && needle[matched] != folded) matched = failure[matched - 1];
  if (needle[matched] == folded) matched++;
  if (matched < needleLength) return;
  matched = 0;  // hits do not overlap
  const Origin& first = recent[(foldedCount - needleLength) % MAX_QUERY_CODEPOINTS];
  onMatch(first.source, first.display);
}

void TextSearcher::pushDisplay(const uint32_t cp) {
  if (isInvisible(cp)) return;
  const bool space = isSpace(cp);
  if (space && lastDisplaySpace) return;
  lastDisplaySpace = space;
  ring[displayCount % RING_SIZE] = space ? ' ' : cp;
  displayCount++;
  // The ring must still hold the pending snippet's first codepoint when it is written out.
  if (pending && (displayCount >= pendingUntil || displayCount - pendingFrom >= RING_SIZE - 1)) emitPending(true);
}

void TextSearcher::onMatch(const uint32_t source, const uint32_t display) {
  if (pending) emitPending(false);
  if (stop) return;
  pending = true;
  pendingOffset = source;
  pendingFrom = display > CONTEXT_CODEPOINTS ? display - CONTEXT_CODEPOINTS : 0;
  if (displayCount - pendingFrom >= RING_SIZE) pendingFrom = displayCount - (RING_SIZE - 1);
  pendingUntil = displayCount + CONTEXT_CODEPOINTS;
}

void TextSearcher::emitPending(const bool moreFollows) {
  pending = false;
  static constexpr char ELLIPSIS[] = "\xE2\x80\xA6";  // …
  static constexpr size_t ELLIPSIS_BYTES = sizeof(ELLIPSIS) - 1;

  uint32_t from = pendingFrom;
  uint32_t until = displayCount;
  while (from < until && ring[from % RING_SIZE] == ' ') from++;
  while (until > from && ring[(until - 1) % RING_SIZE] == ' ') until--;

  size_t length = 0;
  char* const out = hit.snippet;
  if (pendingFrom > 0) {
    memcpy(out, ELLIPSIS, ELLIPSIS_BYTES);
    length = ELLIPSIS_BYTES;
  }
  // Room for a trailing ellipsis and the terminator.
  const size_t limit = SNIPPET_BYTES - ELLIPSIS_BYTES - 1;
  bool cut = moreFollows;
  for (uint32_t i = from; i < until; i++) {
    char encoded[4];
    const char* const encodedEnd = utf8AppendCodepoint(encoded, ring[i % RING_SIZE]);
    const auto bytes = static_cast<size_t>(encodedEnd - encoded);
    if (length + bytes > limit) {
      cut = true;
      break;
    }
    memcpy(out + length, encoded, bytes);
    length += bytes;
  }
  if (cut) {
    memcpy(out + length, ELLIPSIS, ELLIPSIS_BYTES);
    length += ELLIPSIS_BYTES;
  }
  out[length] = '\0';
  // The fonts carry precomposed letters only, so NFD text is composed for display.
  utf8ComposeNfcInPlace(out);

  hit.offset = pendingOffset;
  if (onHit && !onHit(hit, onHitContext)) stop = true;
}

}  // namespace booksearch
