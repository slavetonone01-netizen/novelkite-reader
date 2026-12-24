#include <gtest/gtest.h>

#include "Page.h"

namespace {

std::unique_ptr<PageLine> line(const std::vector<std::string>& words, const size_t hyphenatedWord = SIZE_MAX) {
  std::vector<int16_t> xpos(words.size(), 0);
  std::vector<EpdFontFamily::Style> styles(words.size(), EpdFontFamily::REGULAR);
  if (hyphenatedWord < words.size()) {
    styles[hyphenatedWord] = static_cast<EpdFontFamily::Style>(TextBlock::DISCRETIONARY_HYPHEN_FLAG);
  }
  return std::make_unique<PageLine>(std::make_unique<TextBlock>(words, xpos, styles, std::vector<uint8_t>{},
                                                                std::vector<uint16_t>{}),
                                    0, 0);
}

TEST(PageWordCount, CountsWordsNotPunctuationOrHyphenHalves) {
  Page page;
  page.elements.push_back(line({"“Well,", "—", "said", "she.”", "…"}));
  page.elements.push_back(line({"an", "extra-", "ordinary", "day", "42"}, 1));
  page.elements.push_back(line({"你", "好", "。", "café"}));
  page.elements.push_back(line({"«", "Bonjour", "»", "¿", "Qué?"}));
  // Well, said, she / an, ordinary, day, 42 / two CJK characters, café / Bonjour, Qué.
  EXPECT_EQ(page.wordCount(), 12u);
}

TEST(PageWordCount, EmptyPageHasNoWords) {
  Page page;
  EXPECT_EQ(page.wordCount(), 0u);
}

}  // namespace
