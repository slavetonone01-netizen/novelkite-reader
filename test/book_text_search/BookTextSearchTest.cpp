#include <gtest/gtest.h>

#include <string>
#include <vector>

#include "BookTextSearch.h"

using booksearch::TextSearcher;

namespace {

struct Found {
  uint32_t offset;
  std::string snippet;
};

struct Collector {
  std::vector<Found> hits;
  size_t limit = 1000;
};

bool collect(const TextSearcher::Hit& hit, void* context) {
  auto& c = *static_cast<Collector*>(context);
  c.hits.push_back({hit.offset, hit.snippet});
  return c.hits.size() < c.limit;
}

std::vector<Found> search(const std::string& query, const std::vector<std::string>& parts, size_t limit = 1000) {
  TextSearcher searcher;
  Collector collector;
  collector.limit = limit;
  EXPECT_TRUE(searcher.setQuery(query));
  searcher.setCallback(collect, &collector);
  searcher.beginChapter();
  for (const auto& part : parts) {
    if (part == "|") {
      searcher.blockBreak();
    } else {
      searcher.text(part.data(), part.size());
    }
  }
  searcher.endChapter();
  return collector.hits;
}

}  // namespace

TEST(BookTextSearch, EmptyQueryIsRejected) {
  TextSearcher searcher;
  EXPECT_FALSE(searcher.setQuery(""));
  EXPECT_FALSE(searcher.setQuery("   \n"));
}

TEST(BookTextSearch, FindsPlainPhraseWithOffset) {
  const auto hits = search("whale", {"Call me Ishmael. The whale."});
  ASSERT_EQ(hits.size(), 1u);
  EXPECT_EQ(hits[0].offset, 21u);
  EXPECT_EQ(hits[0].snippet, "Call me Ishmael. The whale.");
}

TEST(BookTextSearch, IgnoresCaseAndAccents) {
  const auto hits = search("eneide", {"Lisez L'\xC3\x89n\xC3\xA9ide ce soir"});  // L'Énéide
  ASSERT_EQ(hits.size(), 1u);
  EXPECT_EQ(hits[0].offset, 8u);
}

TEST(BookTextSearch, AccentedQueryFindsPlainText) { EXPECT_EQ(search("caf\xC3\xA9", {"un CAFE noir"}).size(), 1u); }

TEST(BookTextSearch, DecomposedTextMatchesAndCountsEveryCodepoint) {
  // "Café x cafe": the combining mark is its own codepoint in the offset.
  const auto hits = search("cafe", {"Cafe\xCC\x81 x cafe"});
  ASSERT_EQ(hits.size(), 2u);
  EXPECT_EQ(hits[0].offset, 0u);
  EXPECT_EQ(hits[1].offset, 8u);
  // The snippet is composed for the fonts.
  EXPECT_EQ(hits[0].snippet, "Caf\xC3\xA9 x cafe");
}

TEST(BookTextSearch, CyrillicAndGreekFold) {
  EXPECT_EQ(search("\xD0\xB5\xD0\xBB\xD0\xBA\xD0\xB0", {"\xD0\x81\xD0\x9B\xD0\x9A\xD0\x90"}).size(),
            1u);  // елка / ЁЛКА
  EXPECT_EQ(search("\xCE\xBF\xCE\xB4\xCE\xBF\xCF\x82", {"\xCE\x8C\xCE\x94\xCE\x9F\xCE\xA3"}).size(),
            1u);  // οδος / ΌΔΟΣ
}

TEST(BookTextSearch, ExpandsLettersWithoutDecomposition) {
  EXPECT_EQ(search("strasse", {"Die Stra\xC3\x9F"
                               "e"})
                .size(),
            1u);
  EXPECT_EQ(search("soren", {"S\xC3\xB8ren"}).size(), 1u);
}

TEST(BookTextSearch, PhraseCrossesMarkupAndWhitespace) {
  const auto hits = search("white whale", {"the ", "WHI", "TE\n   ", "Whale"});
  ASSERT_EQ(hits.size(), 1u);
  EXPECT_EQ(hits[0].offset, 4u);
}

TEST(BookTextSearch, BlockBreakReadsAsSpace) {
  EXPECT_EQ(search("end start", {"the end", "|", "start here"}).size(), 1u);
  EXPECT_EQ(search("endstart", {"the end", "|", "start here"}).size(), 0u);
}

TEST(BookTextSearch, CurlyApostropheMatchesStraight) {
  EXPECT_EQ(search("don't", {"I don\xE2\x80\x99t know"}).size(), 1u);
}

TEST(BookTextSearch, SoftHyphenIsInvisible) {
  const auto hits = search("together", {"to\xC2\xADgether"});
  ASSERT_EQ(hits.size(), 1u);
  EXPECT_EQ(hits[0].snippet, "together");
}

TEST(BookTextSearch, HitsDoNotOverlapAndRepeatedPrefixWorks) {
  EXPECT_EQ(search("aa", {"aaaa"}).size(), 2u);
  const auto hits = search("abab", {"xxabababx"});
  ASSERT_EQ(hits.size(), 1u);
  EXPECT_EQ(hits[0].offset, 2u);
}

TEST(BookTextSearch, SnippetKeepsFortyCodepointsEachSide) {
  const std::string before(100, 'a');
  const std::string after(100, 'b');
  const auto hits = search("needle", {before + " needle " + after});
  ASSERT_EQ(hits.size(), 1u);
  const std::string ellipsis = "\xE2\x80\xA6";
  EXPECT_EQ(hits[0].snippet, ellipsis + std::string(39, 'a') + " needle " + std::string(39, 'b') + ellipsis);
}

TEST(BookTextSearch, CallbackCanStopTheSearch) {
  const auto hits = search("x", {"x x x x x"}, 2);
  EXPECT_EQ(hits.size(), 2u);
}

TEST(BookTextSearch, SnippetStaysWithinBufferForWideText) {
  std::string text;
  for (int i = 0; i < 120; i++) text += "\xE6\x96\x87";  // 文, 3 bytes
  const auto hits = search("\xE6\x96\x87", {text}, 1);
  ASSERT_EQ(hits.size(), 1u);
  EXPECT_LT(hits[0].snippet.size(), TextSearcher::SNIPPET_BYTES);
}
