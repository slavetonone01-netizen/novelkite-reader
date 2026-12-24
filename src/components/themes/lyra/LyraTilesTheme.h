#pragma once

#include "components/themes/lyra/LyraTheme.h"

class GfxRenderer;

// Lyra with Home's menu as a grid of icon tiles under the book card, which is
// framed as one larger tile in the same space. Other screens look like Lyra.
class LyraTilesTheme : public LyraTheme {
 public:
  MenuLayout getMenuLayout(const GfxRenderer& renderer, Rect rect, int buttonCount, int selectedIndex) const override;
  void drawButtonMenu(GfxRenderer& renderer, Rect rect, int buttonCount, int selectedIndex,
                      const std::function<std::string(int index)>& buttonLabel,
                      const std::function<UIIcon(int index)>& rowIcon) const override;
  void drawRecentBookCover(GfxRenderer& renderer, Rect rect, const std::vector<RecentBook>& recentBooks,
                           const int selectorIndex, bool& coverRendered, bool& coverBufferStored, bool& bufferRestored,
                           std::function<bool()> storeCoverBuffer, int progress) const override;
  bool homeMenuIsGrid() const override { return true; }

 protected:
  // Get Books is the top-left tile, not under the kite.
  bool kiteStringToMenu() const override { return false; }
};
