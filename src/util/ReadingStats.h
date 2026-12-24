#pragma once

#include <cstdint>
#include <string>

// Reading Stats: how much the reader reads, kept in /.crosspoint/stats.bin.
// The file is a fixed 5.4 KB of records (a 400-day ring of daily totals, all-time
// totals, the most recent books, and the books ever finished), so updating it needs
// no JSON parse and only a small heap block on the ESP32-C3. It is written when a
// reading session is flushed (leaving a book, going to sleep), never on a page turn.
// A session counts toward the day it ends. Layout: docs/file-formats.md.
namespace readingstats {

// Adds one reading session. epochNow is the current Unix time, or 0 when the clock
// is unknown: the time then counts toward the all-time totals but no day or streak.
// progressBp is where the book was left and maxProgressBp the furthest point reached
// (0..10000, a finish counts even after going back); gainBp is the progress read.
// words and wordSeconds are the steadily read pages' words and time, for words per minute.
void record(const std::string& bookPath, int64_t epochNow, uint32_t seconds, uint16_t pages, uint16_t progressBp,
            uint16_t maxProgressBp, uint16_t gainBp, uint32_t words, uint32_t wordSeconds);

// Re-keys a book's stats after its file is renamed or moved.
void moveBook(const std::string& from, const std::string& to);

struct Summary {
  bool timeKnown = false;  // today, last 7/30 days and streaks need the clock
  uint32_t todaySeconds = 0;
  uint32_t todayPages = 0;
  uint32_t weekSeconds = 0;  // last 7 days, today included
  uint32_t weekPages = 0;
  uint32_t monthSeconds = 0;  // last 30 days, today included
  uint32_t monthPages = 0;
  uint32_t totalSeconds = 0;
  uint32_t totalPages = 0;
  uint32_t booksFinished = 0;
  uint16_t currentStreak = 0;  // days in a row, ending today or yesterday
  uint16_t bestStreak = 0;
  uint32_t wordsPerMinute = 0;  // 0 = not enough steady reading yet
  // Reading time on each of the last 7 days, oldest first (index 6 = today); needs the clock.
  uint32_t recentDaySeconds[7] = {};
  uint8_t recentDayOfMonth[7] = {};  // 1..31, the same days, for labelling them
  bool bookFound = false;            // bookPath has been read since stats began
  uint32_t bookSeconds = 0;
  uint16_t bookProgressBp = 0;
  bool bookFinished = false;
  uint32_t bookSecondsLeft = 0;  // 0 = not enough reading yet to estimate
};

// Fills summary for the screen; bookPath (may be empty) picks the book rows.
void summarize(const std::string& bookPath, int64_t epochNow, Summary& summary);

}  // namespace readingstats
