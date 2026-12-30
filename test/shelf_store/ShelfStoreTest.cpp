#include <Fnv1a.h>
#include <gtest/gtest.h>

#include <cmath>
#include <string>
#include <vector>

#include "HalStorage.h"
#include "Memory.h"
#include "SeriesCache.h"
#include "ShelfFormat.h"
#include "ShelfQuery.h"
#include "ShelfStore.h"

using namespace shelves;

namespace {

constexpr char STORE[] = "/.crosspoint/shelves.jsonl";
constexpr char SERIES[] = "/.crosspoint/series.bin";

class ShelfTest : public ::testing::Test {
 protected:
  void SetUp() override {
    fake::reset();
    fake::failAlloc = -1;
  }
};

struct FakeBook {
  std::string path;
  uint32_t size;
};

class FakeSource : public BookSource {
 public:
  std::vector<FakeBook> books;
  unsigned hashReads = 0;

  uint16_t bookCount() override { return static_cast<uint16_t>(books.size()); }
  bool fileSize(const uint16_t ordinal, uint32_t& out) override {
    out = books.at(ordinal).size;
    return true;
  }
  bool fileName(const uint16_t ordinal, std::string& out) override {
    const std::string& p = books.at(ordinal).path;
    out = p.substr(p.find_last_of('/') + 1);
    return true;
  }
  bool pathHash(const uint16_t ordinal, uint64_t& out) override {
    hashReads++;
    const std::string& p = books.at(ordinal).path;
    out = fnv1a::hash64(p.data(), p.size());
    return true;
  }
  bool path(const uint16_t ordinal, std::string& out) override {
    out = books.at(ordinal).path;
    return true;
  }
};

std::vector<uint16_t> shelfRows(const Shelf shelf, FakeSource& source) {
  std::unique_ptr<uint16_t[]> rows;
  uint16_t count = 0;
  EXPECT_TRUE(collectShelf(shelf, source, rows, count));
  return std::vector<uint16_t>(rows.get(), rows.get() + count);
}

}  // namespace

// --- format -----------------------------------------------------------------

TEST(ShelfFormat, EntryRoundTripsWithEscapes) {
  ShelfEntry entry;
  entry.path = "/Books/\"Quoted\" \\ name\t\xC3\xA9.epub";
  entry.size = 123456;
  entry.status = ReadStatus::Finished;
  entry.favorite = true;
  entry.doc = "0123456789abcdef0123456789abcdef";
  entry.statusUpdated = 1767000000;
  entry.favoriteUpdated = 1767000100;
  std::string line;
  formatEntry(entry, line);
  EXPECT_EQ(line.find('\n'), std::string::npos);
  EXPECT_NE(line.find("\\u0009"), std::string::npos);

  ShelfEntry parsed;
  ASSERT_TRUE(parseEntry(line, parsed));
  EXPECT_EQ(parsed.path, entry.path);
  EXPECT_EQ(parsed.size, entry.size);
  EXPECT_EQ(parsed.status, entry.status);
  EXPECT_TRUE(parsed.favorite);
  EXPECT_EQ(parsed.doc, entry.doc);
  EXPECT_EQ(parsed.statusUpdated, entry.statusUpdated);
  EXPECT_EQ(parsed.favoriteUpdated, entry.favoriteUpdated);

  // No doc key while the id is unknown.
  entry.doc.clear();
  line.clear();
  formatEntry(entry, line);
  EXPECT_EQ(line.find("\"doc\""), std::string::npos);
}

TEST(ShelfFormat, ParsesForeignLayoutAndSkipsUnknownKeys) {
  ShelfEntry parsed;
  ASSERT_TRUE(parseEntry(
      R"( { "statusUpdated": 5, "shelves": ["Beach", {"x": [1, 2]}], "path": "/aé😀.epub",
            "favorite": false, "status": "want", "note": null } )",
      parsed));
  EXPECT_EQ(parsed.path, "/a\xC3\xA9\xF0\x9F\x98\x80.epub");
  EXPECT_EQ(parsed.status, ReadStatus::WantToRead);
  EXPECT_EQ(parsed.statusUpdated, 5);
  EXPECT_EQ(parsed.favoriteUpdated, 0);
}

TEST(ShelfFormat, UnknownStatusReadsAsNone) {
  ShelfEntry parsed;
  ASSERT_TRUE(parseEntry(R"({"path":"/a.epub","status":"abandoned"})", parsed));
  EXPECT_EQ(parsed.status, ReadStatus::None);
}

TEST(ShelfFormat, RejectsMalformedLines) {
  ShelfEntry parsed;
  EXPECT_FALSE(parseEntry("", parsed));
  EXPECT_FALSE(parseEntry(R"({"path":"/a.epub")", parsed));
  EXPECT_FALSE(parseEntry(R"({"path":"/a.epub"} trailing)", parsed));
  EXPECT_FALSE(parseEntry(R"({"status":"want"})", parsed));
  EXPECT_FALSE(parseEntry(R"({"path":""})", parsed));
  EXPECT_FALSE(parseEntry(R"({"path":"/a.epub","size":1.5})", parsed));
  EXPECT_FALSE(parseEntry(R"({"path":"/a\x.epub"})", parsed));
  EXPECT_FALSE(parseEntry(R"({"path":"/a\udc00.epub"})", parsed));
  EXPECT_FALSE(parseEntry(R"({"path":"/a.epub","favorite":"yes"})", parsed));
}

TEST(ShelfFormat, HeaderRoundTrips) {
  std::string header;
  formatHeader(header);
  int version = 0;
  ASSERT_TRUE(parseHeader(header, version));
  EXPECT_EQ(version, SHELF_FORMAT_VERSION);
  EXPECT_FALSE(parseHeader(R"({"format":"other","version":1})", version));
  ShelfEntry entry;
  EXPECT_FALSE(parseEntry(header, entry));
}

TEST(ShelfFormat, PathPrefixMatchesWholeComponents) {
  EXPECT_TRUE(pathHasPrefix("/Books/a.epub", "/Books/a.epub"));
  EXPECT_TRUE(pathHasPrefix("/Books/a.epub", "/Books"));
  EXPECT_TRUE(pathHasPrefix("/Books/a.epub", "/Books/"));
  EXPECT_FALSE(pathHasPrefix("/Bookshelf/a.epub", "/Books"));
  EXPECT_FALSE(pathHasPrefix("/Books", "/Books/a.epub"));
}

// --- store ------------------------------------------------------------------

TEST_F(ShelfTest, MissingStoreIsEmpty) {
  ShelfEntry entry;
  EXPECT_FALSE(findEntry("/a.epub", entry));
  EXPECT_TRUE(forEachEntry([](const ShelfEntry&, void*) { return true; }, nullptr));
}

TEST_F(ShelfTest, SetAndFindKeepOneLinePerBook) {
  ASSERT_TRUE(setStatus("/a.epub", 10, {}, ReadStatus::WantToRead, 100));
  ASSERT_TRUE(setFavorite("/b.epub", 20, {}, true, 200));
  ASSERT_TRUE(setFavorite("/a.epub", 0, {}, true, 300));

  ShelfEntry entry;
  ASSERT_TRUE(findEntry("/a.epub", entry));
  EXPECT_EQ(entry.status, ReadStatus::WantToRead);
  EXPECT_TRUE(entry.favorite);
  EXPECT_EQ(entry.size, 10u);  // size 0 means unknown and keeps the stored one
  EXPECT_EQ(entry.statusUpdated, 100);
  EXPECT_EQ(entry.favoriteUpdated, 300);

  const std::string text = fake::text(STORE);
  EXPECT_EQ(text.rfind("{\"format\":\"novelkite-shelves\",\"version\":1}\n", 0), 0u);
  // Header plus one line per book; the last changed book is last.
  EXPECT_EQ(std::count(text.begin(), text.end(), '\n'), 3);
  EXPECT_LT(text.find("/b.epub"), text.find("/a.epub"));
}

TEST_F(ShelfTest, ClearingLeavesATombstone) {
  ASSERT_TRUE(setStatus("/a.epub", 10, {}, ReadStatus::Reading, 100));
  ASSERT_TRUE(setStatus("/a.epub", 10, {}, ReadStatus::None, 200));
  ShelfEntry entry;
  ASSERT_TRUE(findEntry("/a.epub", entry));
  EXPECT_TRUE(isCleared(entry));
  EXPECT_EQ(entry.statusUpdated, 200);
}

TEST_F(ShelfTest, KeepsUnknownLinesByteForByte) {
  const std::string foreign =
      R"({"path":"/x.epub","status":"want","favorite":false,"statusUpdated":1,"shelves":["Beach"]})";
  fake::put(STORE, "{\"format\":\"novelkite-shelves\",\"version\":1}\n" + foreign + "\nnot json\n");
  ASSERT_TRUE(setFavorite("/a.epub", 1, {}, true, 5));
  const std::string text = fake::text(STORE);
  EXPECT_NE(text.find(foreign + "\n"), std::string::npos);
  EXPECT_NE(text.find("not json\n"), std::string::npos);
}

TEST_F(ShelfTest, NeverRewritesANewerVersion) {
  const std::string original = "{\"format\":\"novelkite-shelves\",\"version\":2}\n{\"path\":\"/x.epub\"}\n";
  fake::put(STORE, original);
  EXPECT_FALSE(setFavorite("/a.epub", 1, {}, true, 5));
  EXPECT_EQ(fake::text(STORE), original);
  EXPECT_FALSE(fake::files.count("/.crosspoint/shelves.tmp"));
  // Still readable.
  ShelfEntry entry;
  EXPECT_TRUE(findEntry("/x.epub", entry));
}

TEST_F(ShelfTest, ReadErrorLeavesStoreUntouched) {
  ASSERT_TRUE(setFavorite("/a.epub", 1, {}, true, 5));
  const std::string before = fake::text(STORE);
  fake::failRead = 0;
  EXPECT_FALSE(setFavorite("/b.epub", 1, {}, true, 6));
  EXPECT_EQ(fake::text(STORE), before);
  EXPECT_FALSE(fake::files.count("/.crosspoint/shelves.tmp"));
}

TEST_F(ShelfTest, ReadsBackupLeftByPowerCut) {
  ASSERT_TRUE(setFavorite("/a.epub", 1, {}, true, 5));
  fake::files["/.crosspoint/shelves.jsonl.bak"] = fake::files[STORE];
  fake::files.erase(STORE);
  ShelfEntry entry;
  EXPECT_TRUE(findEntry("/a.epub", entry));
}

TEST_F(ShelfTest, MoveBookAndFolder) {
  ASSERT_TRUE(setFavorite("/Books/a.epub", 1, {}, true, 5));
  ASSERT_TRUE(setFavorite("/Books/Sub/b.epub", 2, {}, true, 5));
  ASSERT_TRUE(setFavorite("/Bookshelf/c.epub", 3, {}, true, 5));

  EXPECT_TRUE(moveBook("/Books/a.epub", "/Read/a.epub"));
  ShelfEntry entry;
  EXPECT_FALSE(findEntry("/Books/a.epub", entry));
  ASSERT_TRUE(findEntry("/Read/a.epub", entry));
  EXPECT_EQ(entry.favoriteUpdated, 5);  // a move is not a change of either field

  EXPECT_TRUE(moveBook("/Books", "/Library"));
  EXPECT_TRUE(findEntry("/Library/Sub/b.epub", entry));
  EXPECT_TRUE(findEntry("/Bookshelf/c.epub", entry));

  // An unmarked book does not rewrite the store.
  const unsigned before = fake::renames;
  EXPECT_FALSE(moveBook("/Other/x.epub", "/y.epub"));
  EXPECT_EQ(fake::renames, before);
}

TEST_F(ShelfTest, SessionSetsReadingThenFinished) {
  EXPECT_FALSE(noteSession("/a.epub", 1, nullptr, 0, 500, 1));  // no page turned
  ShelfEntry entry;
  EXPECT_FALSE(findEntry("/a.epub", entry));

  EXPECT_TRUE(noteSession("/a.epub", 1, nullptr, 3, 500, 2));
  ASSERT_TRUE(findEntry("/a.epub", entry));
  EXPECT_EQ(entry.status, ReadStatus::Reading);
  EXPECT_FALSE(noteSession("/a.epub", 1, nullptr, 3, 600, 3));  // unchanged, no write

  EXPECT_TRUE(noteSession("/a.epub", 1, nullptr, 3, FINISHED_PROGRESS_BP, 4));
  ASSERT_TRUE(findEntry("/a.epub", entry));
  EXPECT_EQ(entry.status, ReadStatus::Finished);
  // Rereading a finished book keeps it finished.
  EXPECT_FALSE(noteSession("/a.epub", 1, nullptr, 3, 100, 5));

  ASSERT_TRUE(setStatus("/b.epub", 1, {}, ReadStatus::WantToRead, 1));
  EXPECT_TRUE(noteSession("/b.epub", 1, nullptr, 1, 100, 6));
  ASSERT_TRUE(findEntry("/b.epub", entry));
  EXPECT_EQ(entry.status, ReadStatus::Reading);
}

// --- shelf query ------------------------------------------------------------

TEST_F(ShelfTest, CollectsShelfInIndexOrder) {
  FakeSource source;
  source.books = {{"/a.epub", 10}, {"/b.epub", 20}, {"/c.epub", 30}, {"/d.epub", 40}};
  ASSERT_TRUE(setFavorite("/d.epub", 40, {}, true, 1));
  ASSERT_TRUE(setFavorite("/b.epub", 20, {}, true, 1));
  ASSERT_TRUE(setStatus("/c.epub", 30, {}, ReadStatus::Finished, 1));
  ASSERT_TRUE(setFavorite("/gone.epub", 50, {}, true, 1));

  EXPECT_EQ(shelfRows(Shelf::Favorites, source), (std::vector<uint16_t>{1, 3}));
  EXPECT_EQ(shelfRows(Shelf::Finished, source), (std::vector<uint16_t>{2}));
  EXPECT_TRUE(shelfRows(Shelf::WantToRead, source).empty());
  // Only books whose size is on the shelf cost a path-hash read.
  source.hashReads = 0;
  shelfRows(Shelf::Finished, source);
  EXPECT_EQ(source.hashReads, 1u);
}

TEST_F(ShelfTest, RelinksABookMovedOnAComputer) {
  ASSERT_TRUE(setFavorite("/Inbox/novel.epub", 77, {}, true, 1));
  FakeSource source;
  source.books = {{"/Other/novel.epub", 77}, {"/Fiction/novel.epub", 77}, {"/x.epub", 1}};
  // Same size, different name: not the same book.
  source.books[0].path = "/Other/different.epub";

  EXPECT_EQ(shelfRows(Shelf::Favorites, source), (std::vector<uint16_t>{1}));
  ShelfEntry entry;
  EXPECT_FALSE(findEntry("/Inbox/novel.epub", entry));
  ASSERT_TRUE(findEntry("/Fiction/novel.epub", entry));
  EXPECT_TRUE(entry.favorite);
}

TEST_F(ShelfTest, ShelfAllocationFailureIsReported) {
  ASSERT_TRUE(setFavorite("/a.epub", 1, {}, true, 1));
  FakeSource source;
  source.books = {{"/a.epub", 1}};
  std::unique_ptr<uint16_t[]> rows;
  uint16_t count = 7;
  fake::failAlloc = 0;
  EXPECT_FALSE(collectShelf(Shelf::Favorites, source, rows, count));
  EXPECT_EQ(count, 0);
}

// --- review fixes -----------------------------------------------------------

TEST(ShelfFormat, MergeTakesEachFieldFromItsLatestChange) {
  ShelfEntry a;
  a.path = "/a.epub";
  a.status = ReadStatus::Finished;
  a.statusUpdated = 10;
  a.favorite = false;
  a.favoriteUpdated = 1;
  ShelfEntry b;
  b.path = "/b.epub";
  b.size = 7;
  b.doc = "doc";
  b.status = ReadStatus::Reading;
  b.statusUpdated = 5;
  b.favorite = true;
  b.favoriteUpdated = 20;
  const ShelfEntry merged = mergeEntries(a, b);
  EXPECT_EQ(merged.path, "/a.epub");
  EXPECT_EQ(merged.size, 7u);
  EXPECT_EQ(merged.doc, "doc");
  EXPECT_EQ(merged.status, ReadStatus::Finished);
  EXPECT_TRUE(merged.favorite);
  EXPECT_EQ(merged.favoriteUpdated, 20);
}

TEST_F(ShelfTest, BookStaysOnShelfWhenItsSizeChanges) {
  ASSERT_TRUE(setFavorite("/a.epub", 100, {}, true, 1));
  FakeSource source;
  source.books = {{"/a.epub", 250}, {"/b.epub", 100}};  // re-sent: same path, new size
  EXPECT_EQ(shelfRows(Shelf::Favorites, source), (std::vector<uint16_t>{0}));
}

TEST_F(ShelfTest, UnknownSizeKeepsTheStoredOne) {
  ASSERT_TRUE(setFavorite("/a.epub", 100, DocId{"doc1", 100}, true, 1));
  ASSERT_TRUE(setStatus("/a.epub", 0, {}, ReadStatus::Reading, 2));
  ShelfEntry entry;
  ASSERT_TRUE(findEntry("/a.epub", entry));
  EXPECT_EQ(entry.size, 100u);
  EXPECT_EQ(entry.doc, "doc1");
  // A session records a new size and doc without changing the status.
  EXPECT_TRUE(noteSession("/a.epub", 120, [](const std::string&) { return std::string("doc2"); }, 1, 100, 3));
  ASSERT_TRUE(findEntry("/a.epub", entry));
  EXPECT_EQ(entry.size, 120u);
  EXPECT_EQ(entry.doc, "doc2");
  EXPECT_EQ(entry.status, ReadStatus::Reading);
  EXPECT_EQ(entry.statusUpdated, 2);
}

TEST_F(ShelfTest, LastLineOfAPathDecidesTheShelf) {
  fake::put(STORE,
            "{\"format\":\"novelkite-shelves\",\"version\":1}\n"
            "{\"path\":\"/a.epub\",\"size\":1,\"status\":\"want\",\"favorite\":true}\n"
            "{\"path\":\"/b.epub\",\"size\":2,\"status\":\"want\",\"favorite\":true}\n"
            "{\"path\":\"/a.epub\",\"size\":1,\"status\":\"finished\",\"favorite\":false}\n"
            "{\"path\":\"/b.epub\",\"size\":2,\"status\":\"want\",\"favorite\":true}\n");
  FakeSource source;
  source.books = {{"/a.epub", 1}, {"/b.epub", 2}};
  EXPECT_EQ(shelfRows(Shelf::Favorites, source), (std::vector<uint16_t>{1}));
  EXPECT_EQ(shelfRows(Shelf::WantToRead, source), (std::vector<uint16_t>{1}));
  EXPECT_EQ(shelfRows(Shelf::Finished, source), (std::vector<uint16_t>{0}));

  // The next change to the book collapses its lines into one.
  ASSERT_TRUE(setFavorite("/a.epub", 1, {}, true, 9));
  const std::string text = fake::text(STORE);
  EXPECT_EQ(text.find("/a.epub"), text.rfind("/a.epub"));
  ShelfEntry entry;
  ASSERT_TRUE(findEntry("/a.epub", entry));
  EXPECT_EQ(entry.status, ReadStatus::Finished);
  EXPECT_TRUE(entry.favorite);
}

TEST_F(ShelfTest, MoveDropsAStaleLineAtTheTarget) {
  ASSERT_TRUE(setFavorite("/old/a.epub", 1, {}, true, 1));
  ASSERT_TRUE(setStatus("/new/a.epub", 1, {}, ReadStatus::Finished, 2));  // a file since deleted
  ASSERT_TRUE(moveBook("/old/a.epub", "/new/a.epub"));
  const std::string text = fake::text(STORE);
  EXPECT_EQ(text.find("/new/a.epub"), text.rfind("/new/a.epub"));
  EXPECT_EQ(text.find("/old/a.epub"), std::string::npos);
  ShelfEntry entry;
  ASSERT_TRUE(findEntry("/new/a.epub", entry));
  EXPECT_TRUE(entry.favorite);
  EXPECT_EQ(entry.status, ReadStatus::None);
}

TEST_F(ShelfTest, RelinkMergesWithAnEntryAtTheNewPath) {
  ASSERT_TRUE(setFavorite("/Inbox/novel.epub", 77, {}, true, 5));
  ASSERT_TRUE(setStatus("/Fiction/novel.epub", 77, {}, ReadStatus::WantToRead, 3));
  FakeSource source;
  source.books = {{"/Fiction/novel.epub", 77}};
  // The want line already matches by path, so only the favorite needs the relink.
  EXPECT_EQ(shelfRows(Shelf::Favorites, source), (std::vector<uint16_t>{0}));
  const std::string text = fake::text(STORE);
  EXPECT_EQ(text.find("/Fiction/novel.epub"), text.rfind("/Fiction/novel.epub"));
  EXPECT_EQ(text.find("/Inbox/novel.epub"), std::string::npos);
  ShelfEntry entry;
  ASSERT_TRUE(findEntry("/Fiction/novel.epub", entry));
  EXPECT_TRUE(entry.favorite);
  EXPECT_EQ(entry.status, ReadStatus::WantToRead);
}

TEST(PressToStop, IgnoresTheHoldThatStartedTheScan) {
  PressToStop held(true);
  EXPECT_FALSE(held.shouldStop(true));  // the long-press is still down
  EXPECT_FALSE(held.shouldStop(true));
  EXPECT_FALSE(held.shouldStop(false));  // released
  EXPECT_TRUE(held.shouldStop(true));    // a new press

  PressToStop idle(false);
  EXPECT_FALSE(idle.shouldStop(false));
  EXPECT_TRUE(idle.shouldStop(true));
}

// --- round-2 fixes ----------------------------------------------------------

namespace {
unsigned docReads = 0;
std::string failingDoc(const std::string&) {
  docReads++;
  return {};
}
std::string goodDoc(const std::string&) {
  docReads++;
  return "abc";
}
}  // namespace

TEST_F(ShelfTest, SessionReadsTheStoreOnce) {
  ASSERT_TRUE(setStatus("/a.epub", 10, DocId{"abc", 10}, ReadStatus::Reading, 1));
  fake::readOpens = 0;
  docReads = 0;
  EXPECT_FALSE(noteSession("/a.epub", 10, goodDoc, 2, 500, 2));  // nothing to change
  EXPECT_EQ(fake::readOpens, 1u);
  EXPECT_EQ(docReads, 0u);
}

TEST_F(ShelfTest, FailedDocIdIsNotRetriedAtTheSameSize) {
  docReads = 0;
  EXPECT_TRUE(noteSession("/a.epub", 10, failingDoc, 2, 500, 1));
  EXPECT_EQ(docReads, 1u);
  ShelfEntry entry;
  ASSERT_TRUE(findEntry("/a.epub", entry));
  EXPECT_TRUE(entry.doc.empty());
  EXPECT_EQ(entry.docSize, 10u);

  EXPECT_FALSE(noteSession("/a.epub", 10, failingDoc, 2, 600, 2));
  EXPECT_EQ(docReads, 1u);

  // A new file size tries again.
  EXPECT_TRUE(noteSession("/a.epub", 12, goodDoc, 2, 600, 3));
  EXPECT_EQ(docReads, 2u);
  ASSERT_TRUE(findEntry("/a.epub", entry));
  EXPECT_EQ(entry.doc, "abc");
  EXPECT_EQ(entry.docSize, 12u);
}

TEST_F(ShelfTest, OverwritingMoveDropsTheTargetLine) {
  ASSERT_TRUE(setFavorite("/b.epub", 5, {}, true, 1));
  // An unmarked source moved over the marked target (WebDAV Overwrite).
  EXPECT_TRUE(moveBook("/a.epub", "/b.epub"));
  ShelfEntry entry;
  EXPECT_FALSE(findEntry("/b.epub", entry));
  FakeSource source;
  source.books = {{"/b.epub", 9}};
  EXPECT_TRUE(shelfRows(Shelf::Favorites, source).empty());
}

TEST(ShelfFormat, LegacyUpdatedFillsBothTimestamps) {
  ShelfEntry entry;
  ASSERT_TRUE(parseEntry(R"({"path":"/a.epub","status":"want","favorite":true,"updated":42})", entry));
  EXPECT_EQ(entry.statusUpdated, 42);
  EXPECT_EQ(entry.favoriteUpdated, 42);
  ASSERT_TRUE(parseEntry(R"({"path":"/a.epub","updated":42,"statusUpdated":7})", entry));
  EXPECT_EQ(entry.statusUpdated, 7);
  EXPECT_EQ(entry.favoriteUpdated, 42);
}

TEST_F(ShelfTest, DeletedBookStopsTheFullSearch) {
  ASSERT_TRUE(setFavorite("/gone.epub", 50, {}, true, 1));
  ASSERT_TRUE(setFavorite("/a.epub", 10, {}, true, 1));
  FakeSource source;
  source.books = {{"/a.epub", 10}, {"/b.epub", 20}, {"/c.epub", 30}};

  source.hashReads = 0;
  EXPECT_EQ(shelfRows(Shelf::Favorites, source), (std::vector<uint16_t>{0}));
  EXPECT_EQ(source.hashReads, 4u);  // pass 1 for /a.epub, then the full search
  ShelfEntry entry;
  ASSERT_TRUE(findEntry("/gone.epub", entry));
  EXPECT_TRUE(entry.missing);

  source.hashReads = 0;
  EXPECT_EQ(shelfRows(Shelf::Favorites, source), (std::vector<uint16_t>{0}));
  EXPECT_EQ(source.hashReads, 1u);  // flagged: no full search

  // Back on the card at its size: pass 1 finds it and clears the flag.
  source.books.push_back({"/gone.epub", 50});
  EXPECT_EQ(shelfRows(Shelf::Favorites, source), (std::vector<uint16_t>{0, 3}));
  ASSERT_TRUE(findEntry("/gone.epub", entry));
  EXPECT_FALSE(entry.missing);
}

TEST_F(ShelfTest, ResentBookStoresItsNewSize) {
  ASSERT_TRUE(setFavorite("/a.epub", 100, {}, true, 1));
  FakeSource source;
  source.books = {{"/a.epub", 250}};
  EXPECT_EQ(shelfRows(Shelf::Favorites, source), (std::vector<uint16_t>{0}));
  ShelfEntry entry;
  ASSERT_TRUE(findEntry("/a.epub", entry));
  EXPECT_EQ(entry.size, 250u);
  source.hashReads = 0;
  EXPECT_EQ(shelfRows(Shelf::Favorites, source), (std::vector<uint16_t>{0}));
  EXPECT_EQ(source.hashReads, 1u);
}

// --- series cache -----------------------------------------------------------

namespace {

struct SeriesFixture {
  const char* path;
  const char* series;
  float position;
};

std::vector<SeriesFixture> seriesBooks;
unsigned seriesReads = 0;

bool fakeSeriesReader(const std::string& path, std::string& series, float& position, void*) {
  seriesReads++;
  for (const auto& book : seriesBooks) {
    if (path == book.path) {
      series = book.series;
      position = book.position;
      return true;
    }
  }
  return false;
}

std::vector<std::pair<uint16_t, std::string>> listSeries(const uint16_t bookCount) {
  SeriesList list;
  EXPECT_TRUE(collectSeries(bookCount, list));
  std::vector<std::pair<uint16_t, std::string>> out;
  for (uint16_t i = 0; i < list.count; i++) out.emplace_back(list.rows[i].ordinal, list.name(list.rows[i].seriesId));
  return out;
}

}  // namespace

TEST_F(ShelfTest, SeriesCacheOrdersBySeriesThenPosition) {
  seriesReads = 0;
  seriesBooks = {{"/a.epub", "Zeta", 2},    {"/b.epub", "alpha", 3},    {"/c.epub", "Zeta", 1},
                 {"/d.epub", "alpha", NAN}, {"/e.epub", "Alpha", 1.5f}, {"/f.epub", "", 0}};
  FakeSource source;
  source.books = {{"/a.epub", 1}, {"/b.epub", 2}, {"/c.epub", 3}, {"/d.epub", 4},
                  {"/e.epub", 5}, {"/f.epub", 6}, {"/g.txt", 7}};
  ASSERT_TRUE(updateSeriesCache(source, fakeSeriesReader, nullptr, nullptr));
  EXPECT_EQ(seriesReads, 6u);  // the TXT is not parsed

  const auto rows = listSeries(7);
  // "Alpha" and "alpha" are distinct names that fold alike; known positions first.
  const std::vector<std::pair<uint16_t, std::string>> expected = {
      {4, "Alpha"}, {1, "alpha"}, {3, "alpha"}, {2, "Zeta"}, {0, "Zeta"}};
  EXPECT_EQ(rows, expected);

  SeriesList list;
  ASSERT_TRUE(collectSeries(7, list));
  EXPECT_TRUE(std::isnan(list.rows[2].position));
  EXPECT_FLOAT_EQ(list.rows[0].position, 1.5f);
  EXPECT_FALSE(collectSeries(8, list));  // written for another index
}

TEST_F(ShelfTest, SeriesCacheReusesUnchangedBooks) {
  seriesReads = 0;
  seriesBooks = {{"/a.epub", "One", 1}, {"/b.epub", "Two", 1}, {"/c.epub", "One", 2}};
  FakeSource source;
  source.books = {{"/a.epub", 1}, {"/b.epub", 2}};
  ASSERT_TRUE(updateSeriesCache(source, fakeSeriesReader, nullptr, nullptr));
  EXPECT_EQ(seriesReads, 2u);

  // Unchanged: no parse and no rewrite.
  const std::string before = fake::text(SERIES);
  ASSERT_TRUE(updateSeriesCache(source, fakeSeriesReader, nullptr, nullptr));
  EXPECT_EQ(seriesReads, 2u);
  EXPECT_EQ(fake::text(SERIES), before);

  // One book added in the middle, one replaced by a different size.
  source.books = {{"/a.epub", 1}, {"/c.epub", 3}, {"/b.epub", 9}};
  ASSERT_TRUE(updateSeriesCache(source, fakeSeriesReader, nullptr, nullptr));
  EXPECT_EQ(seriesReads, 4u);
  const std::vector<std::pair<uint16_t, std::string>> expected = {{0, "One"}, {1, "One"}, {2, "Two"}};
  EXPECT_EQ(listSeries(3), expected);
}

TEST_F(ShelfTest, StoppedSeriesScanContinuesLater) {
  seriesReads = 0;
  seriesBooks = {{"/a.epub", "S", 1}, {"/b.epub", "S", 2}, {"/c.epub", "S", 3}};
  FakeSource source;
  source.books = {{"/a.epub", 1}, {"/b.epub", 2}, {"/c.epub", 3}};
  auto stopAfterOne = [](uint16_t, uint16_t, void* context) {
    auto* left = static_cast<int*>(context);
    return (*left)-- > 0;
  };
  int left = 1;
  ASSERT_TRUE(updateSeriesCache(source, fakeSeriesReader, stopAfterOne, &left));
  EXPECT_EQ(seriesReads, 1u);
  EXPECT_EQ(listSeries(3).size(), 1u);

  ASSERT_TRUE(updateSeriesCache(source, fakeSeriesReader, nullptr, nullptr));
  EXPECT_EQ(seriesReads, 3u);
  EXPECT_EQ(listSeries(3).size(), 3u);
}
