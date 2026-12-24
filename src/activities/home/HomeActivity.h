#pragma once
#include <functional>
#include <vector>

#include "./FileBrowserActivity.h"
#include "HomeMenu.h"
#include "RecentBooksStore.h"
#include "activities/Activity.h"
#include "components/CoverGridHomeUi.h"
#include "util/ButtonNavigator.h"

struct Rect;

class HomeActivity final : public Activity {
  std::unique_ptr<CoverGridHomeUi> coverGridUi;
  // Today's weather for the header ("" = none) and its form without the
  // condition word for narrow screens, read on enter.
  char weatherStatus[64] = "";
  char weatherCompact[48] = "";
  // The calendar's Home line ("Next: 3:00 PM Dentist"), empty when none.
  char calendarLine[256] = "";  // 60-character titles in any script
  // The cover grid home has no row for it.
  bool hasCalendarLine() const { return calendarLine[0] != '\0' && !coverGridUi; }
  ButtonNavigator buttonNavigator;
  int selectorIndex = 0;
  bool recentsLoading = false;
  bool recentsLoaded = false;
  bool firstRenderDone = false;
  // Offers an update found by the daily check; once per wake, after the first paint.
  bool offerUpdate();
  bool offerSetupNotice();
  bool hasOpdsServers = false;
  // The optional home menu slot shows Get Books (OPDS) when a server is
  // configured; NONE hides it. Plugins open from Settings, so Get Books stays.
  // NetworkModeSelectionActivity lists OPDS in exactly the other case.
  HomeMenuItem slotItem() const { return hasOpdsServers ? HomeMenuItem::OPDS_BROWSER : HomeMenuItem::NONE; }
  bool hasContinueReading = false;
  int continueReadingProgress = -1;
  bool coverRendered = false;      // Track if cover has been rendered once
  bool coverBufferStored = false;  // Track if cover buffer is stored
  uint8_t* coverBuffer = nullptr;  // HomeActivity's own buffer for cover image
  size_t coverBufferSize = 0;      // Bytes allocated to coverBuffer
  // Output polarity the snapshot was taken in (night mode stores images pre-inverted).
  bool coverBufferInverted = false;
  // Logical rect last passed to drawRecentBookCover. The cover snapshot only
  // needs to cover this region, not the entire framebuffer, so we cache the
  // tile instead of all 48 KB. Set in render() before the call.
  int coverRectX = 0;
  int coverRectY = 0;
  int coverRectW = 0;
  int coverRectH = 0;
  std::vector<RecentBook> recentBooks;
  const HomeMenuItem initialMenuItem;
  const bool cleanInitialRefresh;

  // Menu index of an item (used in onEnter). The OPDS browser is reached through
  // Send Files over Wi-Fi when Get Books is not on the menu, so it returns there.
  static int menuItemToIndex(HomeMenuItem item, HomeMenuItem slot, const bool calendar) {
    HomeMenuItem items[home_menu::MAX_ITEMS];
    const size_t count = home_menu::order(slot, items, calendar);
    if (item == HomeMenuItem::OPDS_BROWSER && slot != HomeMenuItem::OPDS_BROWSER) item = HomeMenuItem::FILE_TRANSFER;
    for (size_t i = 0; i < count; ++i) {
      if (items[i] == item) return static_cast<int>(i);
    }
    return 0;
  }

  // Item at a menu index (used in loop).
  static HomeMenuItem indexToMenuItem(int idx, HomeMenuItem slot, const bool calendar) {
    HomeMenuItem items[home_menu::MAX_ITEMS];
    const size_t count = home_menu::order(slot, items, calendar);
    return idx >= 0 && static_cast<size_t>(idx) < count ? items[idx] : HomeMenuItem::NONE;
  }
  void onRecentBookSelected(const std::string& path);
  void onFileBrowserOpen();
  void onLibraryOpen();
  void onReadingStatsOpen();
  void onSettingsOpen();
  void onFileTransferOpen();
  void onOpdsBrowserOpen();
  void onCalendarOpen();

  int getMenuItemCount() const;
  // The band the menu is drawn in: below the cover tile, down to the button hints.
  Rect menuRect() const;
  bool storeCoverBuffer();    // Store frame buffer for cover image
  bool restoreCoverBuffer();  // Restore frame buffer from stored cover
  void freeCoverBuffer();     // Free the stored cover buffer
  void loadRecentBooks(int maxBooks);
  // Returns whether a cover-grid book's cover changed (made, or found missing).
  bool loadRecentCovers(int coverHeight);
  void fillCoverGridFromLibrary();
  void resolveGridCoverPaths();
  void loadGridCover(RecentBook& book, int height, bool& showingLoading, Rect& popupRect);

 public:
  explicit HomeActivity(GfxRenderer& renderer, MappedInputManager& mappedInput,
                        HomeMenuItem initialMenuItemValue = HomeMenuItem::NONE, bool cleanInitialRefresh = false)
      : Activity("Home", renderer, mappedInput),
        initialMenuItem(initialMenuItemValue),
        cleanInitialRefresh(cleanInitialRefresh) {}
  void onEnter() override;
  void onExit() override;
  void loop() override;
  void render(RenderLock&&) override;
  bool isHomeActivity() const override { return true; }
};
