// Shelves tab of the Library (fork-owned). Kept apart from
// LibraryListActivity.cpp so upstream merges touch only its small hooks.

#include <I18n.h>
#include <Logging.h>

#include "LibraryListActivity.h"
#include "util/ShelfActions.h"

namespace fui = freeink::ui;

// Four equal slots cut "Recent" and "Shelves" at 480 px. Each tab is sized to
// its label instead, with the spare width spread as padding; the small font is
// the fallback, and equal slots the last resort.
void LibraryListActivity::adjustTabBar(UiScreen& screen, fui::TabBarProps& props, const int barWidth) {
  // Natural width of all tab labels, with their sort arrows, in `text`.
  const auto labelsWidth = [&screen, &props](const fui::TextStyle& text) {
    int width = 0;
    for (int i = 0; i < props.count; i++) {
      const fui::TabItem& tab = props.tabs[i];
      if (tab.label) width += screen.target().measureText(text.font, tab.label, text).width;
      if (tab.indicator != fui::TabIndicator::None) width += props.indicatorSize + props.indicatorGap;
    }
    return width;
  };
  const int fixed = props.count * (props.tabInset.left + props.tabInset.right) + props.gap * (props.count - 1);
  int spare = barWidth - fixed - labelsWidth(props.text);
  if (spare < 0) {
    const fui::TextStyle small = screen.theme().smallText;
    const int smallSpare = barWidth - fixed - labelsWidth(small);
    if (smallSpare < 0) return;  // equal slots; the longest labels are cut
    props.text = small;
    spare = smallSpare;
  }
  // Spare width becomes even padding inside each pill; the rest centers the row.
  const int pad = spare / (2 * props.count);
  props.layout = fui::TabBarLayout::ContentWidth;
  props.contentInset.left = static_cast<int16_t>(pad);
  props.contentInset.right = static_cast<int16_t>(pad);
  props.leadingInset = static_cast<int16_t>((spare - pad * 2 * props.count) / 2);
}

bool LibraryListActivity::shelfListShown() const { return shelvesTabActive() && query.empty() && !shelves.isOpen(); }

bool LibraryListActivity::shelfBooksShown() const { return shelvesTabActive() && query.empty() && shelves.isOpen(); }

void LibraryListActivity::openShelf(const int shelf) {
  if (shelf < 0 || shelf >= LibraryShelves::COUNT) return;
  app.clearTapFlash();
  {
    // The Series scan reads the card and draws its progress popup.
    RenderLock lock(*this);
    shelfListSelection = shelf + 1;
    shelves.open(shelf, index, renderer);
    auto& nav = activeNav();
    nav.selected = shelves.count() > 0 ? 1 : 0;
    nav.top = 0;
  }
  // A button pressed to stop the Series scan must not act on its release.
  swallowHeldReleases();
  requestUpdate(shelves.isSeries());
}

void LibraryListActivity::closeShelf() {
  {
    RenderLock lock(*this);
    shelves.close();
    auto& nav = activeNav();
    nav.selected = shelfListSelection;
    nav.top = 0;
    nav.followOnBuild = true;
  }
  requestUpdate();
}

void LibraryListActivity::refreshShelf() {
  if (!shelves.isOpen()) return;
  shelves.refresh(index, renderer);
  auto& nav = activeNav();
  const int count = listCount();
  if (count == 0) {
    nav.selected = 0;
  } else if (nav.selected > count) {
    nav.selected = count;
  }
  nav.followOnBuild = true;
}

bool LibraryListActivity::resolveBook(const int entry, std::string& path, std::string& title) {
  if (!index.isOpen() || entry < 0 || entry >= bookRowCount()) return false;
  const uint16_t ordinal = index.ordinalForRow(sortOrder, static_cast<uint16_t>(rowFor(entry)));
  library::ClixRecord record{};
  std::string author;
  if (ordinal == 0xFFFF || !index.readRecord(ordinal, record) || !index.readPath(record, path) ||
      !rowTextFor(entry, title, author)) {
    LOG_ERR("LIB", "cannot resolve shelf row %d", entry);
    return false;
  }
  return true;
}

void LibraryListActivity::showShelfBookOptions(const int entry) {
  std::string path;
  std::string title;
  if (!resolveBook(entry, path, title)) return;
  const char* OPTIONS[] = {tr(STR_OPEN), tr(STR_LIBRARY_TAB_SHELVES), tr(STR_DELETE)};
  app.clearTapFlash();
  optionPopup.show(tr(STR_LIBRARY), title.c_str(), OPTIONS, 3, 0, [this, path, title](const int choice) {
    swallowHeldReleases();
    if (choice == 0) {
      openBookByPath(path);
    } else if (choice == 1) {
      showShelfPopup(path, title);
    } else if (choice == 2) {
      promptDeleteBookByPath(path, title);
    }
  });
  requestUpdate();
}

void LibraryListActivity::showShelfPopup(const std::string& path, const std::string& title) {
  app.clearTapFlash();
  shelf_actions::showPopup(optionPopup, path, title, [this] {
    swallowHeldReleases();
    // A status change can move the book off the open shelf; Series does not depend on it.
    if (shelfBooksShown() && !shelves.isSeries()) {
      RenderLock lock(*this);
      refreshShelf();
    }
  });
  requestUpdate();
}

void LibraryListActivity::decorateSeriesRow(const int entry, const bool firstRow, fui::ListItem& item,
                                            std::string& heading, std::string& author) const {
  const uint16_t id = shelves.seriesIdAt(entry);
  if (firstRow || entry == 0 || shelves.seriesIdAt(entry - 1) != id) {
    heading = shelves.seriesNameAt(entry);
    item.sectionHeading = heading.c_str();
  }
  std::string position;
  shelves.formatSeriesPosition(entry, position);
  if (!position.empty()) author = author.empty() ? position : position + " \xC2\xB7 " + author;
  if (!author.empty()) item.subtitle = author.c_str();
}
