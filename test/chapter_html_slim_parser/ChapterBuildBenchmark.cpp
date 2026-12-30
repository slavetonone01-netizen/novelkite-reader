// Host benchmark for the chapter build path: expat parse, CSS resolution, line
// breaking, page assembly and page serialization, as Section::startBuild runs them.
// Disabled by default. Run with:
//   ChapterHtmlSlimParserTest --gtest_also_run_disabled_tests --gtest_filter='*ChapterBuildBenchmark*'
// Glyph metrics come from the test renderer (8 px per glyph), so font lookups are
// counted, not timed. The output hash shows whether a change kept pagination.
// SD cost is modelled: the logged page writes are replayed unbuffered and through
// the SectorWriteBuffer the device uses for section files.
#include <Epub/Page.h>
#include <GfxRenderer.h>
#include <gtest/gtest.h>
#include <hal/SectorWriteBuffer.h>

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <new>
#include <string>

#include "Epub/WordWidthCache.h"
#include "test/ScopedTempDir.h"

#define class struct
#define private public
#include "Epub/parsers/ChapterHtmlSlimParser.h"
#undef private
#undef class

// Heap allocations during a build: each is a locked multi_heap call on the device.
namespace {
bool countAllocations = false;
size_t allocationCount = 0;
}  // namespace

void* operator new(const size_t size) {
  if (countAllocations) ++allocationCount;
  if (void* p = std::malloc(size ? size : 1)) return p;
  throw std::bad_alloc();
}
void* operator new[](const size_t size) { return operator new(size); }
void* operator new(const size_t size, const std::nothrow_t&) noexcept {
  if (countAllocations) ++allocationCount;
  return std::malloc(size ? size : 1);
}
void* operator new[](const size_t size, const std::nothrow_t& tag) noexcept { return operator new(size, tag); }
void operator delete(void* p) noexcept { std::free(p); }
void operator delete(void* p, size_t) noexcept { std::free(p); }
void operator delete[](void* p) noexcept { std::free(p); }
void operator delete[](void* p, size_t) noexcept { std::free(p); }

namespace {

constexpr const char* kWords[] = {
    "the",        "reader",       "opened",     "book",          "beside",   "window",    "each",
    "page",       "held",         "small",      "part",          "of",       "a",         "longer",
    "story",      "outside",      "light",      "moved",         "across",   "garden",    "while",
    "room",       "stayed",       "quiet",      "steady",        "pace",     "gave",      "every",
    "sentence",   "time",         "to",         "settle",        "clear",    "should",    "arrive",
    "quickly",    "remain",       "easy",       "read",          "and",      "in",        "she",
    "remembered", "nothing",      "particular", "except",        "warmth",   "afternoon", "however",
    "beneath",    "conversation", "was",        "uncomfortable", "he",       "said",      "that",
    "it",         "would",        "be",         "better",        "tomorrow", "morning",   "therefore",
    "carefully",
};
constexpr size_t kWordCount = sizeof(kWords) / sizeof(kWords[0]);

constexpr const char* kCss = R"CSS(
body { margin: 0; padding: 0; font-family: serif; }
p { text-indent: 1.2em; margin: 0; text-align: justify; }
p.first { text-indent: 0; }
p.noindent, .noindent { text-indent: 0; }
.calibre { display: block; font-size: 1em; }
.calibre1 { font-weight: bold; }
.calibre2 { font-style: italic; }
.chapter-title { font-size: 1.6em; text-align: center; margin-top: 2em; margin-bottom: 1em; }
h1, h2, h3 { font-weight: bold; text-align: center; }
h2.subtitle { font-size: 1.2em; font-style: italic; }
em, i { font-style: italic; }
strong, b { font-weight: bold; }
span.smallcaps { font-variant: small-caps; }
span.dialog { font-style: normal; }
div.section p { margin-bottom: 0; }
div.section p + p { text-indent: 1.5em; }
blockquote { margin: 1em 2em; }
blockquote p { text-indent: 0; font-style: italic; }
a { text-decoration: none; }
a.noteref { vertical-align: super; font-size: 0.7em; }
.center { text-align: center; }
.right { text-align: right; }
.break { margin-top: 1.5em; }
.x-ebookmaker p { margin-top: 0.2em; }
.part1 .chapter p.para { line-height: 1.3; }
.s1 { font-size: 0.9em; }
.s2 { font-size: 1.1em; }
.s3 { letter-spacing: 0.02em; }
.s4 { margin-left: 1em; }
.s5 { margin-right: 1em; }
.s6 { padding-left: 0.5em; }
.s7 { padding-right: 0.5em; }
.s8 { font-weight: normal; }
.s9 { font-style: normal; }
)CSS";

uint32_t nextRandom(uint32_t& state) {
  state = state * 1664525u + 1013904223u;
  return state >> 8;
}

// ~60 KB chapter: paragraphs of 40-160 words with inline emphasis, links and spans.
std::string makeChapterHtml() {
  std::string html =
      "<?xml version=\"1.0\" encoding=\"utf-8\"?><html xmlns=\"http://www.w3.org/1999/xhtml\"><head><title>B</title>"
      "</head><body class=\"calibre\"><div class=\"section\"><h1 class=\"chapter-title\">Chapter One</h1>\n";
  uint32_t state = 12345;
  int paragraph = 0;
  while (html.size() < 60000) {
    const uint32_t kind = nextRandom(state) % 10;
    html += kind == 0 ? "<p class=\"first noindent\">" : kind == 1 ? "<p class=\"para s3\">" : "<p class=\"calibre\">";
    const int words = 40 + static_cast<int>(nextRandom(state) % 120);
    for (int w = 0; w < words; ++w) {
      const char* word = kWords[nextRandom(state) % kWordCount];
      const uint32_t decoration = nextRandom(state) % 40;
      if (decoration == 0) {
        html += "<em>";
        html += word;
        html += "</em>";
      } else if (decoration == 1) {
        html += "<span class=\"calibre1\">";
        html += word;
        html += "</span>";
      } else if (decoration == 2) {
        html += "<a href=\"notes.xhtml#n";
        html += std::to_string(paragraph);
        html += "\" class=\"noteref\">";
        html += std::to_string(w % 9 + 1);
        html += "</a>";
      } else {
        html += word;
      }
      html += (nextRandom(state) % 12 == 0) ? ", " : " ";
    }
    html += "end.</p>\n";
    ++paragraph;
  }
  html += "</div></body></html>";
  return html;
}

// BENCH_HTML / BENCH_CSS name a real chapter and stylesheet to time instead of the built-in ones.
std::string readFileOr(const char* envName, std::string fallback) {
  const char* path = std::getenv(envName);
  if (!path) return fallback;
  std::string bytes;
  if (std::FILE* file = std::fopen(path, "rb")) {
    char buf[4096];
    size_t n;
    while ((n = std::fread(buf, 1, sizeof(buf), file)) > 0) bytes.append(buf, n);
    std::fclose(file);
  }
  return bytes;
}

uint32_t fnv1a(const std::string& bytes) {
  uint32_t hash = 2166136261u;
  for (const unsigned char c : bytes) {
    hash = (hash ^ c) * 16777619u;
  }
  return hash;
}

struct BuildResult {
  double ms = 0;
  size_t pages = 0;
  size_t writes = 0;
  size_t seeks = 0;
  size_t bytes = 0;
  size_t advances = 0;
  size_t allocations = 0;
  size_t gaps = 0;
  uint32_t hash = 0;
  std::vector<size_t> writeSizes;
};

// SdFat cost of a write sequence starting at file offset `start`: calls into SdFat,
// sectors that pass through its one shared cache (each costs a single-sector write
// when evicted), and multi-sector direct transfers.
struct SdModel {
  size_t calls = 0;
  size_t cachedSectors = 0;
  size_t directTransfers = 0;
  size_t directSectors = 0;
};

SdModel modelSdWrites(const std::vector<size_t>& sizes, const size_t start) {
  constexpr size_t SECTOR = SectorWriteBuffer::SECTOR_SIZE;
  SdModel model;
  size_t offset = start;
  size_t lastCachedSector = SIZE_MAX;
  for (const size_t len : sizes) {
    ++model.calls;
    size_t pos = offset;
    const size_t end = offset + len;
    while (pos < end) {
      const size_t sector = pos / SECTOR;
      if (pos % SECTOR == 0 && end - pos >= SECTOR) {
        const size_t whole = (end - pos) / SECTOR;
        ++model.directTransfers;
        model.directSectors += whole;
        pos += whole * SECTOR;
        continue;
      }
      if (sector != lastCachedSector) {
        ++model.cachedSectors;
        lastCachedSector = sector;
      }
      pos = std::min(end, (sector + 1) * SECTOR);
    }
    offset = end;
  }
  return model;
}

std::vector<size_t> bufferedWriteSizes(const std::vector<size_t>& sizes, const size_t start, const size_t capacity) {
  SectorWriteBuffer buffer;
  EXPECT_TRUE(buffer.allocate(capacity));
  std::vector<size_t> out;
  size_t filePos = start;
  std::vector<uint8_t> scratch;
  const auto sink = [&](const uint8_t*, const size_t len) {
    out.push_back(len);
    filePos += len;
    return len;
  };
  for (const size_t len : sizes) {
    scratch.resize(len);
    buffer.write(scratch.data(), len, [&] { return filePos; }, sink);
  }
  buffer.flush(sink);
  return out;
}

BuildResult buildOnce(const std::string& htmlPath, const std::string& binPath, const std::string& cssDir,
                      const bool hyphenation, const bool widthCache) {
  // As Section::startBuild does; widths must come out the same with and without it.
  const WordWidthCachePtr cache = widthCache ? installWordWidthCache() : WordWidthCachePtr();
  GfxRenderer renderer;
  renderer.fontLineHeights[0] = 30;  // ~26 lines per page, close to a reader page
  CssParser cssParser{cssDir};
  {
    const std::string cssPath = cssDir + "/bench.css";
    {
      HalFile output;
      output.open(cssPath.c_str(), "wb");
      const std::string css = readFileOr("BENCH_CSS", kCss);
      output.write(css.data(), css.size());
    }
    HalFile input;
    input.open(cssPath.c_str(), "rb");
    EXPECT_EQ(cssParser.loadFromStream(input), CssParser::ParseResult::Complete);
  }
  HalFile out;
  EXPECT_TRUE(out.open(binPath.c_str(), "wb"));
  BuildResult result;
  ChapterHtmlSlimParser parser{nullptr,
                               htmlPath,
                               renderer,
                               0,
                               1.0f,
                               false,
                               0,
                               480,
                               800,
                               hyphenation,
                               false,
                               [&](std::unique_ptr<Page> page, uint16_t, uint16_t, uint32_t) {
                                 // Same calls as Section::onPageComplete.
                                 (void)out.position();
                                 EXPECT_TRUE(page->serialize(out));
                                 ++result.pages;
                               },
                               true,
                               "",
                               "",
                               0,
                               {},
                               nullptr,
                               &cssParser};
  HalFileTest::writeCalls = 0;
  HalFileTest::seekCalls = 0;
  HalFileTest::writeSizes = &result.writeSizes;
  result.writeSizes.reserve(1 << 18);
  allocationCount = 0;
  countAllocations = true;
  const auto start = std::chrono::steady_clock::now();
  EXPECT_TRUE(parser.parseAndBuildPages());
  countAllocations = false;
  result.allocations = allocationCount;
  out.close();
  const auto end = std::chrono::steady_clock::now();
  HalFileTest::writeSizes = nullptr;
  result.ms = std::chrono::duration<double, std::milli>(end - start).count();
  result.writes = HalFileTest::writeCalls;
  result.seeks = HalFileTest::seekCalls;
  result.advances = renderer.advanceCalls;
  result.gaps = renderer.gapCalls;
  std::FILE* file = std::fopen(binPath.c_str(), "rb");
  std::string bytes;
  if (file) {
    char buf[4096];
    size_t n;
    while ((n = std::fread(buf, 1, sizeof(buf), file)) > 0) bytes.append(buf, n);
    std::fclose(file);
  }
  result.bytes = bytes.size();
  result.hash = fnv1a(bytes);
  return result;
}

void runBenchmark(const bool hyphenation) {
  const ScopedTempDir tempDir;
  const std::string htmlPath = (tempDir.path() / "chapter.xhtml").string();
  const std::string binPath = (tempDir.path() / "chapter.bin").string();
  const std::string html = readFileOr("BENCH_HTML", makeChapterHtml());
  {
    HalFile file;
    ASSERT_TRUE(file.open(htmlPath.c_str(), "wb"));
    ASSERT_EQ(file.write(html.data(), html.size()), html.size());
  }
  BuildResult best;
  best.ms = 1e9;
  BuildResult uncached;
  uncached.ms = 1e9;
  constexpr int RUNS = 15;
  for (int i = 0; i < 2 * RUNS; ++i) {
    const bool widthCache = (i % 2) == 0;
    const BuildResult run = buildOnce(htmlPath, binPath, tempDir.path().string(), hyphenation, widthCache);
    if (i > 0) {
      EXPECT_EQ(run.hash, best.ms < 1e9 ? best.hash : uncached.hash);
    }
    BuildResult& slot = widthCache ? best : uncached;
    if (run.ms < slot.ms) slot = run;
  }
  std::printf("[BENCH] without word width cache: best=%.3f ms advances/page=%.1f hash=%08x\n", uncached.ms,
              static_cast<double>(uncached.advances) / uncached.pages, uncached.hash);
  ASSERT_GT(best.pages, 0u);
  std::printf(
      "[BENCH] hyphenation=%d html=%zu B pages=%zu best=%.3f ms (%.1f us/page) writes/page=%.1f seeks=%zu "
      "bin=%zu B (%.0f B/page) advances/page=%.1f gaps/page=%.0f allocs/page=%.0f hash=%08x\n",
      hyphenation ? 1 : 0, html.size(), best.pages, best.ms, best.ms * 1000.0 / best.pages,
      static_cast<double>(best.writes) / best.pages, best.seeks, best.bytes,
      static_cast<double>(best.bytes) / best.pages, static_cast<double>(best.advances) / best.pages,
      static_cast<double>(best.gaps) / best.pages, static_cast<double>(best.allocations) / best.pages, best.hash);
  // Section files start after a 41-byte header, so the page data starts unaligned.
  constexpr size_t HEADER = 41;
  const auto report = [&](const char* label, const std::vector<size_t>& sizes) {
    const SdModel m = modelSdWrites(sizes, HEADER);
    const double pages = static_cast<double>(best.pages);
    std::printf(
        "[BENCH]   SD %-14s calls/page=%7.1f cached-sector writes/page=%5.1f direct transfers/page=%4.1f "
        "(%4.1f sectors)\n",
        label, m.calls / pages, m.cachedSectors / pages, m.directTransfers / pages, m.directSectors / pages);
  };
  report("unbuffered", best.writeSizes);
  report("buffer 2 KB", bufferedWriteSizes(best.writeSizes, HEADER, 2048));
  report("buffer 8 KB", bufferedWriteSizes(best.writeSizes, HEADER, 8192));
}

}  // namespace

TEST(ChapterBuildBenchmark, DISABLED_ProseChapter) { runBenchmark(false); }
TEST(ChapterBuildBenchmark, DISABLED_ProseChapterHyphenated) { runBenchmark(true); }
