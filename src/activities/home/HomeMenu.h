#pragma once

#include <cstddef>

enum class HomeMenuItem {
  NONE,
  FILE_BROWSER,
  LIBRARY,
  READING_STATS,
  OPDS_BROWSER,
  FILE_TRANSFER,
  SETTINGS_MENU,
  CALENDAR
};

// The Home menu in screen order (after Continue Reading): the calendar's
// "Next: 3:00 PM Dentist" line when there is one, Get Books when it is the
// slot, then Library, Files & Photos, Send Files over Wi-Fi, Reading Stats
// and Settings. Plugins open from Settings. HomeActivity's render, index
// mapping and CoverGridHomeUi's tabs all read it.
namespace home_menu {

constexpr size_t MAX_ITEMS = 7;

inline size_t order(const HomeMenuItem slot, HomeMenuItem (&out)[MAX_ITEMS], const bool calendar = false) {
  size_t n = 0;
  if (calendar) out[n++] = HomeMenuItem::CALENDAR;
  if (slot == HomeMenuItem::OPDS_BROWSER) out[n++] = slot;
  out[n++] = HomeMenuItem::LIBRARY;
  out[n++] = HomeMenuItem::FILE_BROWSER;
  out[n++] = HomeMenuItem::FILE_TRANSFER;
  out[n++] = HomeMenuItem::READING_STATS;
  out[n++] = HomeMenuItem::SETTINGS_MENU;
  return n;
}

}  // namespace home_menu
