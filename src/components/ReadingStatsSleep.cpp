#include "ReadingStatsSleep.h"

#include <GfxRenderer.h>
#include <I18n.h>

#include <algorithm>
#include <cstdio>
#include <string>

#include "NovelKiteSplash.h"
#include "RecentBooksStore.h"
#include "fontIds.h"
#include "sync/ReadingSessionLog.h"
#include "util/ReadingStats.h"
#include "util/ReadingStatsText.h"

namespace {
constexpr const char* NOT_KNOWN = "-";
constexpr int MARGIN = 32;

// One figure in the 2 x 2 grid: a small label over a bold value, both cut to the cell.
void drawFigure(const GfxRenderer& renderer, const int x, const int y, const int width, const char* label,
                const std::string& value) {
  const std::string shownLabel = renderer.truncatedText(SMALL_FONT_ID, label, width);
  renderer.drawText(SMALL_FONT_ID, x, y, shownLabel.c_str());
  const std::string shownValue = renderer.truncatedText(UI_12_FONT_ID, value.c_str(), width, EpdFontFamily::BOLD);
  renderer.drawText(UI_12_FONT_ID, x, y + renderer.getLineHeight(SMALL_FONT_ID) + 4, shownValue.c_str(), true,
                    EpdFontFamily::BOLD);
}

// The last 7 days as bars over their day of the month, today in black and the days
// before in gray. Bars share one scale, so the longest day fills the chart.
void drawWeek(const GfxRenderer& renderer, const int top, const int height, const readingstats::Summary& stats) {
  const int width = renderer.getScreenWidth() - 2 * MARGIN;
  const int labelHeight = renderer.getLineHeight(SMALL_FONT_ID);
  const int barArea = height - labelHeight - 6;
  const int slot = width / 7;
  const int barWidth = slot * 3 / 5;
  const uint32_t longest = *std::max_element(stats.recentDaySeconds, stats.recentDaySeconds + 7);
  const int baseline = top + barArea;
  renderer.drawLine(MARGIN, baseline, MARGIN + width - 1, baseline);

  for (int i = 0; i < 7; i++) {
    const int x = MARGIN + i * slot + (slot - barWidth) / 2;
    if (longest > 0 && stats.recentDaySeconds[i] > 0) {
      const int barHeight = std::max(4, static_cast<int>(static_cast<uint64_t>(stats.recentDaySeconds[i]) *
                                                         (barArea - 4) / longest));
      if (i == 6) {
        renderer.fillRect(x, baseline - barHeight, barWidth, barHeight);
      } else {
        renderer.fillRectDither(x, baseline - barHeight, barWidth, barHeight, Color::DarkGray);
        renderer.drawRect(x, baseline - barHeight, barWidth, barHeight);
      }
    }
    char label[4];
    snprintf(label, sizeof(label), "%u", static_cast<unsigned>(stats.recentDayOfMonth[i]));
    const auto style = i == 6 ? EpdFontFamily::BOLD : EpdFontFamily::REGULAR;
    const int labelWidth = renderer.getTextWidth(SMALL_FONT_ID, label, style);
    renderer.drawText(SMALL_FONT_ID, MARGIN + i * slot + (slot - labelWidth) / 2, baseline + 6, label, true, style);
  }
}
}  // namespace

void drawReadingStatsSleep(const GfxRenderer& renderer) {
  const int pageWidth = renderer.getScreenWidth();
  const int pageHeight = renderer.getScreenHeight();
  const int contentWidth = pageWidth - 2 * MARGIN;

  const auto& recent = RECENT_BOOKS.getBooks();
  const RecentBook* lastBook = recent.empty() ? nullptr : &recent.front();
  readingstats::Summary stats;
  readingstats::summarize(lastBook ? lastBook->path : std::string(), readingSessionLog::clockNow(), stats);

  // Title with the kite beside it.
  int y = 40;
  const int kiteHeight = 64;
  const int kiteWidth = novelKiteMarkWidth(kiteHeight);
  drawNovelKiteMark(renderer, MARGIN, y, kiteHeight);
  const int titleHeight = renderer.getLineHeight(UI_12_FONT_ID);
  const std::string title =
      renderer.truncatedText(UI_12_FONT_ID, tr(STR_READING_STATS), contentWidth - kiteWidth - 16, EpdFontFamily::BOLD);
  renderer.drawText(UI_12_FONT_ID, MARGIN + kiteWidth + 16, y + (kiteHeight - titleHeight) / 2, title.c_str(), true,
                    EpdFontFamily::BOLD);
  y += kiteHeight + 32;

  // Today, streak, last 7 days, words per minute.
  const int cellWidth = (contentWidth - 24) / 2;
  const int rowHeight = renderer.getLineHeight(SMALL_FONT_ID) + 4 + titleHeight + 24;
  const std::string today = stats.timeKnown ? readingstats::durationText(stats.todaySeconds) : NOT_KNOWN;
  const std::string streak = stats.timeKnown ? readingstats::countText(stats.currentStreak, tr(STR_STATS_DAY),
                                                                       tr(STR_STATS_DAYS))
                                             : NOT_KNOWN;
  const std::string week = stats.timeKnown ? readingstats::durationText(stats.weekSeconds) : NOT_KNOWN;
  const std::string speed = stats.wordsPerMinute > 0 ? std::to_string(stats.wordsPerMinute) : NOT_KNOWN;
  drawFigure(renderer, MARGIN, y, cellWidth, tr(STR_STATS_TODAY), today);
  drawFigure(renderer, MARGIN + cellWidth + 24, y, cellWidth, tr(STR_STATS_STREAK), streak);
  drawFigure(renderer, MARGIN, y + rowHeight, cellWidth, tr(STR_STATS_LAST_7_DAYS), week);
  drawFigure(renderer, MARGIN + cellWidth + 24, y + rowHeight, cellWidth, tr(STR_STATS_WORDS_PER_MINUTE), speed);
  y += 2 * rowHeight + 8;

  // The week as bars (needs the clock to know which day is which), left out on a screen
  // too short for it and the book below.
  const int footerY = pageHeight - 32 - renderer.getLineHeight(SMALL_FONT_ID);
  const int bookHeight = titleHeight + 10 + 2 * renderer.getLineHeight(UI_10_FONT_ID) + 8;
  constexpr int WEEK_HEIGHT = 170;
  if (stats.timeKnown && y + WEEK_HEIGHT + 40 + bookHeight <= footerY) {
    drawWeek(renderer, y, WEEK_HEIGHT, stats);
    y += WEEK_HEIGHT + 40;
  }

  // The last book: title, a progress bar with its percentage, and the time left.
  if (lastBook && stats.bookFound) {
    const std::string bookTitle = renderer.truncatedText(
        UI_12_FONT_ID, lastBook->title.empty() ? NOT_KNOWN : lastBook->title.c_str(), contentWidth, EpdFontFamily::BOLD);
    renderer.drawText(UI_12_FONT_ID, MARGIN, y, bookTitle.c_str(), true, EpdFontFamily::BOLD);
    y += titleHeight + 10;

    const int percent = stats.bookFinished ? 100 : stats.bookProgressBp / 100;
    char percentText[8];
    snprintf(percentText, sizeof(percentText), "%d%%", percent);
    const int percentWidth = renderer.getTextWidth(UI_10_FONT_ID, percentText, EpdFontFamily::BOLD);
    const int barWidth = contentWidth - percentWidth - 12;
    const int barHeight = 14;
    const int lineHeight = renderer.getLineHeight(UI_10_FONT_ID);
    const int barTop = y + (lineHeight - barHeight) / 2;
    renderer.drawRect(MARGIN, barTop, barWidth, barHeight, 2, true);
    const int filled = (barWidth - 6) * percent / 100;
    if (filled > 0) renderer.fillRect(MARGIN + 3, barTop + 3, filled, barHeight - 6);
    renderer.drawText(UI_10_FONT_ID, MARGIN + barWidth + 12, y, percentText, true, EpdFontFamily::BOLD);
    y += lineHeight + 8;

    std::string left;
    if (stats.bookFinished) {
      left = tr(STR_STATS_DONE);
    } else if (stats.bookSecondsLeft > 0) {
      left = std::string(tr(STR_STATS_TIME_LEFT)) + ": " + readingstats::durationText(stats.bookSecondsLeft);
    }
    if (!left.empty()) {
      const std::string shown = renderer.truncatedText(UI_10_FONT_ID, left.c_str(), contentWidth);
      renderer.drawText(UI_10_FONT_ID, MARGIN, y, shown.c_str());
    }
  }

  renderer.drawCenteredText(SMALL_FONT_ID, footerY, tr(STR_POWERED_BY_NOVELKITE));
}
