#pragma once

#include <string>

#include "activities/UiListActivity.h"

// Reading Stats, opened from Home: time and pages read today, in the last 7 and
// 30 days and in all, reading streaks, speed, and the last book's time and time
// left. Read-only rows; the numbers come from util/ReadingStats.
class ReadingStatsActivity final : public UiListActivity {
 public:
  explicit ReadingStatsActivity(GfxRenderer& renderer, MappedInputManager& mappedInput);

  static constexpr int ITEM_COUNT = 12;

  void onEnter() override;

 private:
  int listCount() const override { return ITEM_COUNT; }
  void buildScreen(UiScreen& screen) override;
  void activateIndex(int) override {}
  const char* headerTitle() const override;

  std::string rowValues_[ITEM_COUNT];
  std::string lastBookShown_;  // the last book's title, shortened to fit beside its label
  freeink::ui::ListItem rowItems_[ITEM_COUNT]{};
};
