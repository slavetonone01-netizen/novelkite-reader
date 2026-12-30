#include <ClippingStore.h>
#include <HalStorage.h>
#include <Utf8.h>
#include <clippings/SleepHighlight.h>
#include <gtest/gtest.h>

#include <set>
#include <string>
#include <vector>

namespace {
using sleepHighlight::Highlight;
using sleepHighlight::Order;

// Saves `texts` as one book's clippings and returns its store path.
std::string saveBook(const std::string& path, const std::string& title, const std::string& author,
                     const std::vector<std::string>& texts) {
  ClippingStore store;
  EXPECT_TRUE(store.loadForBook(path, title, author, "epub"));
  for (const auto& text : texts) {
    EXPECT_EQ(store.addClipping(0, 0, 0, 1, 0, 0, 1, "Chapter", 0, text, 1, 0, 3), ClippingStore::AddResult::Added);
  }
  store.unload();
  std::string found;
  for (const auto& [file, node] : fake::files) {
    if (file.ends_with(".bin") && file.find(std::to_string(std::hash<std::string>{}(path))) != std::string::npos) {
      found = file;
    }
  }
  EXPECT_FALSE(found.empty());
  return found;
}
}  // namespace

TEST(SleepHighlight, NothingSavedFindsNothing) {
  fake::reset();
  Highlight out;
  EXPECT_FALSE(sleepHighlight::pick(Order::Latest, 0, out));
  EXPECT_FALSE(sleepHighlight::pick(Order::Random, 7, out));
  saveBook("/empty.epub", "Empty", "", {""});
  EXPECT_FALSE(sleepHighlight::pick(Order::Latest, 0, out));
  EXPECT_FALSE(sleepHighlight::pick(Order::Random, 0, out));
}

TEST(SleepHighlight, LatestUsesSavedTimeThenStoreTimeThenPosition) {
  fake::reset();
  const std::string a = saveBook("/a.epub", "Book A", "Ann", {"a one", "a two"});
  const std::string b = saveBook("/b.epub", "Book B", "Ben", {"b one"});
  fake::files.at(a)->time = 5;
  fake::files.at(b)->time = 3;
  Highlight out;
  ASSERT_TRUE(sleepHighlight::pick(Order::Latest, 0, out));
  EXPECT_EQ(out.text, "a two");
  EXPECT_EQ(out.title, "Book A");
  EXPECT_EQ(out.author, "Ann");

  fake::files.at(b)->time = 9;
  ASSERT_TRUE(sleepHighlight::pick(Order::Latest, 0, out));
  EXPECT_EQ(out.text, "b one");
  EXPECT_EQ(out.title, "Book B");
}

TEST(SleepHighlight, RandomReachesEveryClippingAndSkipsEmptyOnes) {
  fake::reset();
  saveBook("/a.epub", "Book A", "Ann", {"a one", "a two"});
  saveBook("/b.epub", "Book B", "", {"", "b two"});
  // Sidecar files are not stores.
  fake::add("/.crosspoint/clippings/epub_1.bin.bak", "junk");
  fake::add("/.crosspoint/clippings/epub_2.bin.tmp", "junk");
  std::set<std::string> seen;
  for (uint32_t value = 0; value < 8; ++value) {
    Highlight out;
    ASSERT_TRUE(sleepHighlight::pick(Order::Random, value, out));
    seen.insert(out.text);
  }
  EXPECT_EQ(seen, (std::set<std::string>{"a one", "a two", "b two"}));
}

TEST(SleepHighlight, LongTextIsCutAndWhitespaceFolded) {
  fake::reset();
  std::string text = "  First line\n\nsecond\tline ";
  while (text.size() < 3000) text += "\xc3\xa9t\xc3\xa9 ";  // "été "
  saveBook("/Books/Long Book.epub", "", "", {text});
  Highlight out;
  ASSERT_TRUE(sleepHighlight::pick(Order::Latest, 0, out));
  EXPECT_EQ(out.title, "Long Book");
  EXPECT_TRUE(out.author.empty());
  EXPECT_TRUE(out.text.starts_with("First line second line \xc3\xa9t\xc3\xa9"));
  EXPECT_TRUE(out.text.ends_with("\xe2\x80\xa6"));
  EXPECT_LE(out.text.size(), sleepHighlight::TEXT_MAX + 3);
  EXPECT_EQ(out.text.find("  "), std::string::npos);
  // The cut lands on a character boundary.
  const std::string body = out.text.substr(0, out.text.size() - 3);
  EXPECT_EQ(utf8SafeTruncateBuffer(body.data(), static_cast<int>(body.size())), static_cast<int>(body.size()));
}

TEST(SleepHighlight, DamagedStoreIsSkipped) {
  fake::reset();
  const std::string a = saveBook("/a.epub", "Book A", "", {"a one"});
  saveBook("/b.epub", "Book B", "", {"b one"});
  // The header and count survive; the record is cut off.
  fake::files.at(a)->bytes.resize(30);
  Highlight out;
  ASSERT_TRUE(sleepHighlight::pick(Order::Latest, 0, out));
  EXPECT_EQ(out.text, "b one");
  for (uint32_t value = 0; value < 2; ++value) {
    ASSERT_TRUE(sleepHighlight::pick(Order::Random, value, out));
    EXPECT_EQ(out.text, "b one");
  }
}

TEST(SleepHighlight, ReadsOlderStoreLayouts) {
  for (const uint8_t version : {uint8_t{1}, uint8_t{3}}) {
    fake::reset();
    std::string bytes;
    const auto put = [&](const auto value) { bytes.append(reinterpret_cast<const char*>(&value), sizeof(value)); };
    const auto putString = [&](const std::string& value) {
      put(static_cast<uint32_t>(value.size()));
      bytes += value;
    };
    put(version);
    put(uint16_t{2});
    putString("Old Book");
    putString("Old Author");
    putString("/old.epub");
    for (const std::string text : {"old one", "old two"}) {
      for (int i = 0; i < 8; ++i) put(uint16_t{0});
      put(uint32_t{100});
      if (version >= 3) put(uint32_t{1});
      bytes.append(CLIPPING_CHAPTER_TITLE_MAX, '\0');
      if (version == 1) {
        put(static_cast<uint32_t>(text.size()));
      } else {
        put(static_cast<uint16_t>(text.size()));
      }
      bytes += text;
    }
    fake::add("/.crosspoint/clippings/epub_42.bin", bytes);
    Highlight out;
    ASSERT_TRUE(sleepHighlight::pick(Order::Latest, 0, out)) << int(version);
    EXPECT_EQ(out.text, "old two");
    EXPECT_EQ(out.title, "Old Book");
    EXPECT_EQ(out.author, "Old Author");
    ASSERT_TRUE(sleepHighlight::pick(Order::Random, 0, out));
    EXPECT_EQ(out.text, "old one");
  }
}
