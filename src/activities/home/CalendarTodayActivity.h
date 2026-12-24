#pragma once

#include <string>
#include <vector>

#include "activities/UiListActivity.h"
#include "util/CalendarEvents.h"

// Today's (and tomorrow's) events from the linked calendar, opened from the
// calendar line on Home: the title, and the time or "All day" beside it,
// under "Today" and "Tomorrow" headings. Rows do nothing when chosen.
class CalendarTodayActivity final : public UiListActivity {
 public:
  CalendarTodayActivity(GfxRenderer& renderer, MappedInputManager& mappedInput);

 private:
  int listCount() const override { return static_cast<int>(rows.size()); }
  void buildScreen(UiScreen& screen) override;
  void activateIndex(int) override {}
  const char* headerTitle() const override;

  std::vector<calendar::Event> events;
  std::vector<std::string> times;  // owns each row's value text
  std::vector<freeink::ui::ListItem> rows;
};
