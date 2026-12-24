#include "ReadingStatsActivity.h"

#include <I18n.h>

#include "MappedInputManager.h"
#include "RecentBooksStore.h"
#include "components/UITheme.h"
#include "sync/ReadingSessionLog.h"
#include "util/ReadingStats.h"
#include "util/ReadingStatsText.h"

namespace fui = freeink::ui;

namespace {
enum Row {
  ROW_TODAY = 0,
  ROW_WEEK,
  ROW_MONTH,
  ROW_ALL_TIME,
  ROW_BOOKS_FINISHED,
  ROW_STREAK,
  ROW_BEST_STREAK,
  ROW_SPEED,
  ROW_WORDS_PER_MINUTE,
  ROW_LAST_BOOK,
  ROW_BOOK_TIME,
  ROW_TIME_LEFT,
  ROW_COUNT,
};
static_assert(ROW_COUNT == ReadingStatsActivity::ITEM_COUNT, "Reading Stats rows and ITEM_COUNT differ");

constexpr const char* NOT_KNOWN = "-";

using readingstats::countText;
using readingstats::durationText;

// "1 h 20 min, 85 pages"
std::string timeAndPages(const uint32_t seconds, const uint32_t pages) {
  return durationText(seconds) + ", " + countText(pages, tr(STR_STATS_PAGE), tr(STR_STATS_PAGES));
}

// `text` cut at a character boundary and ended with "…" so it measures at most maxWidth.
std::string fitWidth(fui::DrawTarget& target, const fui::TextStyle& style, const std::string& text, int maxWidth) {
  if (target.measureText(style.font, text.c_str(), style).width <= maxWidth) return text;
  std::string cut = text;
  while (!cut.empty()) {
    while (!cut.empty() && (static_cast<uint8_t>(cut.back()) & 0xC0) == 0x80) cut.pop_back();
    if (!cut.empty()) cut.pop_back();
    while (!cut.empty() && cut.back() == ' ') cut.pop_back();
    const std::string shown = cut + "\u2026";
    if (target.measureText(style.font, shown.c_str(), style).width <= maxWidth) return shown;
  }
  return "\u2026";
}
}  // namespace

ReadingStatsActivity::ReadingStatsActivity(GfxRenderer& renderer, MappedInputManager& mappedInput)
    : UiListActivity("ReadingStats", renderer, mappedInput) {}

const char* ReadingStatsActivity::headerTitle() const { return tr(STR_READING_STATS); }

void ReadingStatsActivity::onEnter() {
  UiListActivity::onEnter();
  static constexpr StrId LABELS[ROW_COUNT] = {
      StrId::STR_STATS_TODAY,       StrId::STR_STATS_LAST_7_DAYS, StrId::STR_STATS_LAST_30_DAYS,
      StrId::STR_STATS_ALL_TIME,    StrId::STR_STATS_FINISHED,    StrId::STR_STATS_STREAK,
      StrId::STR_STATS_BEST_STREAK, StrId::STR_STATS_SPEED,       StrId::STR_STATS_WORDS_PER_MINUTE,
      StrId::STR_STATS_LAST_BOOK,   StrId::STR_STATS_BOOK_TIME,   StrId::STR_STATS_TIME_LEFT,
  };
  for (int i = 0; i < ROW_COUNT; i++) {
    rowItems_[i].label = I18N.get(LABELS[i]);
    rowItems_[i].actionValue = static_cast<int16_t>(i);
  }

  // The most recently opened book (Recent Books is most-recent-first).
  const auto& recent = RECENT_BOOKS.getBooks();
  const RecentBook* lastBook = recent.empty() ? nullptr : &recent.front();

  readingstats::Summary stats;
  readingstats::summarize(lastBook ? lastBook->path : std::string(), readingSessionLog::clockNow(), stats);

  if (stats.timeKnown) {
    rowValues_[ROW_TODAY] = timeAndPages(stats.todaySeconds, stats.todayPages);
    rowValues_[ROW_WEEK] = timeAndPages(stats.weekSeconds, stats.weekPages);
    rowValues_[ROW_MONTH] = timeAndPages(stats.monthSeconds, stats.monthPages);
    rowValues_[ROW_STREAK] = countText(stats.currentStreak, tr(STR_STATS_DAY), tr(STR_STATS_DAYS));
  } else {
    // Without the clock (never on Wi-Fi) only the all-time totals are known.
    rowValues_[ROW_TODAY] = rowValues_[ROW_WEEK] = rowValues_[ROW_MONTH] = rowValues_[ROW_STREAK] = NOT_KNOWN;
  }
  rowValues_[ROW_ALL_TIME] = timeAndPages(stats.totalSeconds, stats.totalPages);
  rowValues_[ROW_BOOKS_FINISHED] = std::to_string(stats.booksFinished);
  rowValues_[ROW_BEST_STREAK] = countText(stats.bestStreak, tr(STR_STATS_DAY), tr(STR_STATS_DAYS));
  // Pages per hour, once there are a few minutes to average over.
  rowValues_[ROW_SPEED] =
      stats.totalSeconds >= 300
          ? std::to_string(static_cast<unsigned long>(
                (static_cast<uint64_t>(stats.totalPages) * 3600 + stats.totalSeconds / 2) / stats.totalSeconds))
          : NOT_KNOWN;
  // From pages read at a steady pace only (ReaderSession), once there are 5 minutes of them.
  rowValues_[ROW_WORDS_PER_MINUTE] = stats.wordsPerMinute > 0 ? std::to_string(stats.wordsPerMinute) : NOT_KNOWN;
  rowValues_[ROW_LAST_BOOK] = lastBook && !lastBook->title.empty() ? lastBook->title : NOT_KNOWN;
  rowValues_[ROW_BOOK_TIME] = stats.bookFound ? durationText(stats.bookSeconds) : NOT_KNOWN;
  if (stats.bookFinished) {
    rowValues_[ROW_TIME_LEFT] = tr(STR_STATS_DONE);
  } else {
    rowValues_[ROW_TIME_LEFT] = stats.bookSecondsLeft > 0 ? durationText(stats.bookSecondsLeft) : NOT_KNOWN;
  }
}

void ReadingStatsActivity::buildScreen(UiScreen& screen) {
  const auto& metrics = UITheme::getInstance().getMetrics();
  screen.setContentMarginFromScreen(fui::Insets{static_cast<int16_t>(metrics.topPadding + metrics.headerHeight), 0,
                                                static_cast<int16_t>(metrics.buttonHintsHeight), 0});
  screen.spacer(static_cast<int16_t>(metrics.verticalSpacing));

  for (int i = 0; i < ITEM_COUNT; i++) {
    rowItems_[i].value = rowValues_[i].c_str();
  }

  fui::ListProps props;
  props.items = rowItems_;
  props.count = ITEM_COUNT;
  props.action = ACTION_ROW;
  props.inputMask = fui::InputTouch;  // physical buttons stay in loop()
  props.valueInset = 8;
  props.labelText = screen.theme().smallText;
  props.labelText.maxLines = 1;
  // A long title gives way to its label: shorten it, measured in the font the list draws
  // values with, to just over half the row.
  const fui::ListProps themed = screen.resolveListProps(props);
  lastBookShown_ =
      fitWidth(screen.target(), themed.valueText, rowValues_[ROW_LAST_BOOK], renderer.getScreenWidth() * 55 / 100);
  rowItems_[ROW_LAST_BOOK].value = lastBookShown_.c_str();
  syncListViewport(screen, props);
  screen.list(props);
}
