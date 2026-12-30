#include <gtest/gtest.h>

#include <fstream>
#include <iterator>
#include <string>
#include <vector>

#include "Epub/hyphenation/HyphenationCommon.h"
#include "Epub/hyphenation/Hyphenator.h"
#include "Epub/hyphenation/LanguageRegistry.h"

namespace {
size_t breaksFor(const char* lang, const char* word) {
  Hyphenator::setPreferredLanguage(lang);
  return Hyphenator::breakOffsets(word, false).size();
}
}  // namespace

// The small pattern sets built into the firmware for more UI languages.
TEST(HyphenationLanguages, BuiltInLanguagesBreakLongWords) {
  EXPECT_GT(breaksFor("da", "uafhængighed"), 0u);
  EXPECT_GT(breaksFor("sl", "neodvisnost"), 0u);
  EXPECT_GT(breaksFor("lt", "nepriklausomybė"), 0u);
  EXPECT_GT(breaksFor("bg", "независимост"), 0u);
  EXPECT_GT(breaksFor("be", "незалежнасць"), 0u);
  EXPECT_GT(breaksFor("ca", "independència"), 0u);
  EXPECT_GT(breaksFor("tr", "bağımsızlık"), 0u);
  EXPECT_GT(breaksFor("hr", "neovisnost"), 0u);
}

TEST(HyphenationLanguages, AliasesAndThreeLetterCodes) {
  EXPECT_EQ(breaksFor("bs", "neovisnost"), breaksFor("hr", "neovisnost"));
  EXPECT_EQ(breaksFor("dan", "uafhængighed"), breaksFor("da", "uafhængighed"));
  EXPECT_EQ(breaksFor("ca-ES-valencia", "independència"), breaksFor("ca", "independència"));
}

// Dutch, Czech, Slovak, Norwegian and Hungarian come from the SD card on a device; a host build has none.
TEST(HyphenationLanguages, SdLanguagesNeedTheirFile) {
  EXPECT_EQ(breaksFor("nl", "onafhankelijkheid"), 0u);
}

// SdHyphenation.cpp reads a hypher .bin as the generated headers do: root address dropped, offsets moved by 4.
TEST(HyphenationLanguages, RawTrieFileMatchesGeneratedTable) {
  std::ifstream in(std::string(HYPHENATION_RESOURCES_DIR) + "/hr.bin", std::ios::binary);
  const std::vector<uint8_t> bin((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
  ASSERT_GT(bin.size(), 8u);
  const size_t root = (size_t{bin[0]} << 24) | (size_t{bin[1]} << 16) | (size_t{bin[2]} << 8) | bin[3];
  const SerializedHyphenationPatterns patterns{root - 4, bin.data() + 4, bin.size() - 4};
  const LanguageHyphenator fromFile(patterns, isLatinLetter);
  const LanguageHyphenator* builtIn = getLanguageHyphenatorForPrimaryTag("hr");
  ASSERT_NE(builtIn, nullptr);
  for (const char* word : {"neovisnost", "sveučilište", "književnost", "prijateljstvo"}) {
    const auto cps = collectCodepoints(word);
    EXPECT_EQ(fromFile.breakIndexes(cps), builtIn->breakIndexes(cps)) << word;
    EXPECT_FALSE(fromFile.breakIndexes(cps).empty()) << word;
  }
}
