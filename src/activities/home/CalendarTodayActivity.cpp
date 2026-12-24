#include "CalendarTodayActivity.h"

#include <I18n.h>

#include "CrossPointSettings.h"
#include "components/UITheme.h"
#include "util/Calendar.h"

namespace fui = freeink::ui;

CalendarTodayActivity::CalendarTodayActivity(GfxRenderer& renderer, MappedInputManager& mappedInput)
    : UiListActivity("CalendarToday", renderer, mappedInput) {
  calendar::load(events);
  // The strings first: rows keep pointers into them.
  times.reserve(events.size());
  const bool twelveHour = SETTINGS.clockFormat == 1;
  for (const calendar::Event& e : events) {
    if (e.allDay) {
      times.emplace_back(tr(STR_CALENDAR_ALL_DAY));
      continue;
    }
    char from[16], to[16];
    calendar::formatTime(from, sizeof(from), e.start, twelveHour);
    calendar::formatTime(to, sizeof(to), e.end, twelveHour);
    times.emplace_back(std::string(from) + " - " + to);
  }
  rows.reserve(events.size());
  for (size_t i = 0; i < events.size(); i++) {
    fui::ListItem row;
    row.label = events[i].title.c_str();
    row.value = times[i].c_str();
    row.actionValue = static_cast<int16_t>(i);
    if (i == 0 || events[i].day != events[i - 1].day) {
      row.sectionHeading = events[i].day == 0 ? tr(STR_CALENDAR_TODAY) : tr(STR_CALENDAR_TOMORROW);
    }
    rows.push_back(row);
  }
}

const char* CalendarTodayActivity::headerTitle() const { return tr(STR_CALENDAR); }

void CalendarTodayActivity::buildScreen(UiScreen& screen) {
  const auto& metrics = UITheme::getInstance().getMetrics();
  screen.setContentMarginFromScreen(fui::Insets{static_cast<int16_t>(metrics.topPadding + metrics.headerHeight), 0,
                                                static_cast<int16_t>(metrics.buttonHintsHeight), 0});
  screen.spacer(static_cast<int16_t>(metrics.verticalSpacing));
  fui::ListProps props;
  props.items = rows.data();
  props.count = static_cast<uint16_t>(rows.size());
  props.action = ACTION_ROW;
  props.inputMask = fui::InputTouch;
  syncListViewport(screen, props);
  screen.list(props);
}
