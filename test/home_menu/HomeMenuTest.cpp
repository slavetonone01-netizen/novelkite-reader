#include <gtest/gtest.h>

#include <vector>

#include "HomeMenu.h"

namespace {
std::vector<HomeMenuItem> orderFor(const HomeMenuItem slot) {
  HomeMenuItem items[home_menu::MAX_ITEMS];
  const size_t count = home_menu::order(slot, items);
  return {items, items + count};
}
}  // namespace

TEST(HomeMenu, GetBooksLeads) {
  EXPECT_EQ(orderFor(HomeMenuItem::OPDS_BROWSER),
            (std::vector<HomeMenuItem>{HomeMenuItem::OPDS_BROWSER, HomeMenuItem::LIBRARY, HomeMenuItem::FILE_BROWSER,
                                       HomeMenuItem::FILE_TRANSFER, HomeMenuItem::READING_STATS,
                                       HomeMenuItem::SETTINGS_MENU}));
}

TEST(HomeMenu, NoSlot) {
  EXPECT_EQ(orderFor(HomeMenuItem::NONE),
            (std::vector<HomeMenuItem>{HomeMenuItem::LIBRARY, HomeMenuItem::FILE_BROWSER, HomeMenuItem::FILE_TRANSFER,
                                       HomeMenuItem::READING_STATS, HomeMenuItem::SETTINGS_MENU}));
}

TEST(HomeMenu, CalendarLineLeads) {
  HomeMenuItem items[home_menu::MAX_ITEMS];
  const size_t count = home_menu::order(HomeMenuItem::OPDS_BROWSER, items, true);
  ASSERT_EQ(count, home_menu::MAX_ITEMS);
  EXPECT_EQ(items[0], HomeMenuItem::CALENDAR);
  EXPECT_EQ(items[1], HomeMenuItem::OPDS_BROWSER);
}
