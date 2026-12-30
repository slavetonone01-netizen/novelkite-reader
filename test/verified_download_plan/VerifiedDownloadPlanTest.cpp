#include <gtest/gtest.h>

#include <cstdio>
#include <cstring>
#include <string>

#include "VerifiedDownloadPlan.h"

using verified::Sha256;

namespace {
std::string hexOf(const uint8_t* d) {
  char b[65];
  for (int i = 0; i < 32; ++i) snprintf(b + 2 * i, 3, "%02x", d[i]);
  return b;
}
}  // namespace

TEST(VerifiedDownloadPlan, Sha256KnownAnswers) {
  uint8_t out[32];
  Sha256 s;
  s.begin();
  s.finish(out);
  EXPECT_EQ(hexOf(out), "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");
  s.begin();
  s.update(reinterpret_cast<const uint8_t*>("abc"), 3);
  s.finish(out);
  EXPECT_EQ(hexOf(out), "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
}

TEST(VerifiedDownloadPlan, Sha256CarriesOnFromASavedCopy) {
  // A million 'a' in uneven pieces, with the state copied as raw bytes half way (as saved to the card).
  static uint8_t a[1000];
  memset(a, 'a', sizeof(a));
  Sha256 s;
  s.begin();
  size_t left = 1000000, n = 1;
  bool copied = false;
  while (left) {
    size_t k = n % 997 + 1;
    if (k > left) k = left;
    s.update(a, k);
    left -= k;
    n += 37;
    if (!copied && left < 500000) {
      Sha256 saved;
      memcpy(&saved, &s, sizeof(s));
      s = saved;
      copied = true;
    }
  }
  uint8_t out[32];
  s.finish(out);
  EXPECT_EQ(hexOf(out), "cdc76e5c9914fb9281a1c7e284d73e67f1809a48a497200e046d39ccc7112cd0");
}

TEST(VerifiedDownloadPlan, NamesFromTheServerStayInsideTheFolder) {
  EXPECT_TRUE(verified::validId("wikt-es-es"));
  EXPECT_FALSE(verified::validId("../x"));
  EXPECT_FALSE(verified::validId("ab"));
  EXPECT_TRUE(verified::validName("Spanish Wiktionary"));
  EXPECT_TRUE(verified::validName("es-es.dict.dz"));
  EXPECT_FALSE(verified::validName(".novelkite"));
  EXPECT_FALSE(verified::validName(".."));
  EXPECT_FALSE(verified::validName("a/b"));
  EXPECT_FALSE(verified::validName("a\\b"));
  EXPECT_FALSE(verified::validName("trailing "));
}

TEST(VerifiedDownloadPlan, ParsesHexDigests) {
  uint8_t out[32];
  EXPECT_FALSE(verified::parseSha256("zz", out));
  EXPECT_FALSE(verified::parseSha256(nullptr, out));
  ASSERT_TRUE(verified::parseSha256("e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855", out));
  EXPECT_EQ(out[0], 0xe3);
  EXPECT_EQ(out[31], 0x55);
}

TEST(VerifiedDownloadPlan, ResumesFromTheLastCheckpoint) {
  EXPECT_EQ(verified::resumeOffset(100, true, 80), 80u);  // bytes after the checkpoint are cut off
  EXPECT_EQ(verified::resumeOffset(80, true, 80), 80u);
  EXPECT_EQ(verified::resumeOffset(50, true, 80), 0u);   // part shorter than its checkpoint
  EXPECT_EQ(verified::resumeOffset(100, false, 0), 0u);  // no checkpoint
}
