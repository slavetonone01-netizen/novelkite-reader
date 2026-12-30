#include "LyraTilesTheme.h"

#include <GfxRenderer.h>

#include <algorithm>
#include <string>

#include "components/UITheme.h"
#include "fontIds.h"

namespace {
constexpr int COLUMNS = 3;
constexpr int TILE_GAP = 12;
constexpr int TILE_RADIUS = 12;
constexpr int TILE_BORDER = 2;
constexpr int TILE_TEXT_PADDING = 6;
constexpr int ICON_SIZE = 32;  // the menu icon bitmaps
constexpr int ICON_SCALE = 2;

// Draws a size x size 1-bit icon (MSB first, 0 = ink) with each pixel as a crisp
// scale x scale block, in the same rotated mapping as GfxRenderer::drawIcon; the
// renderer's own smooth scaling exists only on UI-scale boards.
void drawIconBlocks(const GfxRenderer& renderer, const uint8_t* bitmap, const int x, const int y, const int size,
                    const int scale) {
  const int rowBytes = (size + 7) / 8;
  for (int row = 0; row < size; row++) {
    for (int col = 0; col < size; col++) {
      if (((bitmap[row * rowBytes + (col >> 3)] >> (7 - (col & 7))) & 1) == 0) {
        renderer.fillRect(x + (size - 1 - row) * scale, y + col * scale, scale, scale);
      }
    }
  }
}
constexpr int ICON_GAP = 8;
}  // namespace

BaseTheme::MenuLayout LyraTilesTheme::getMenuLayout(const GfxRenderer&, const Rect rect, const int buttonCount,
                                                    int) const {
  const int pad = LyraMetrics::values.contentSidePadding;
  const int width = (rect.width - 2 * pad - (COLUMNS - 1) * TILE_GAP) / COLUMNS;
  const int rows = std::max(1, (buttonCount + COLUMNS - 1) / COLUMNS);
  // Square tiles, shorter when the rows don't fit.
  const int height = std::max(0, std::min(width, (rect.height - (rows - 1) * TILE_GAP) / rows));
  MenuLayout layout{rect.y, height, height + TILE_GAP, 0, rows};
  layout.columns = COLUMNS;
  layout.left = rect.x + pad;
  layout.colStep = width + TILE_GAP;
  layout.colWidth = width;
  return layout;
}

void LyraTilesTheme::drawButtonMenu(GfxRenderer& renderer, Rect rect, int buttonCount, int selectedIndex,
                                    const std::function<std::string(int index)>& buttonLabel,
                                    const std::function<UIIcon(int index)>& rowIcon) const {
  const MenuLayout layout = getMenuLayout(renderer, rect, buttonCount, selectedIndex);
  const int lineHeight = renderer.getLineHeight(UI_10_FONT_ID);
  const int iconSize = ICON_SIZE * ICON_SCALE;
  for (int i = 0; i < buttonCount; ++i) {
    const int x = layout.left + (i % COLUMNS) * layout.colStep;
    const int y = layout.top + (i / COLUMNS) * layout.pitch;
    const int w = layout.colWidth;
    const int h = layout.rowHeight;

    if (i == selectedIndex) renderer.fillRoundedRect(x, y, w, h, TILE_RADIUS, Color::LightGray);
    renderer.drawRoundedRect(x, y, w, h, TILE_BORDER, TILE_RADIUS, true);

    const std::string label = buttonLabel(i);
    const auto lines = renderer.wrappedText(UI_10_FONT_ID, label.c_str(), w - 2 * TILE_TEXT_PADDING, 2);
    const uint8_t* icon = rowIcon ? menuIcon(rowIcon(i)) : nullptr;
    const bool showIcon = icon != nullptr && h >= iconSize + ICON_GAP + lineHeight * 2;
    const int blockHeight = (showIcon ? iconSize + ICON_GAP : 0) + lineHeight * static_cast<int>(lines.size());
    int top = y + (h - blockHeight) / 2;
    if (showIcon) {
      drawIconBlocks(renderer, icon, x + (w - iconSize) / 2, top, ICON_SIZE, ICON_SCALE);
      top += iconSize + ICON_GAP;
    }
    for (const auto& line : lines) {
      const int lineWidth = renderer.getTextWidth(UI_10_FONT_ID, line.c_str());
      renderer.drawText(UI_10_FONT_ID, x + (w - lineWidth) / 2, top, line.c_str(), true);
      top += lineHeight;
    }
  }
}

void LyraTilesTheme::drawRecentBookCover(GfxRenderer& renderer, Rect rect, const std::vector<RecentBook>& recentBooks,
                                         const int selectorIndex, bool& coverRendered, bool& coverBufferStored,
                                         bool& bufferRestored, std::function<bool()> storeCoverBuffer,
                                         int progress) const {
  LyraTheme::drawRecentBookCover(renderer, rect, recentBooks, selectorIndex, coverRendered, coverBufferStored,
                                 bufferRestored, std::move(storeCoverBuffer), progress);
  const int pad = LyraMetrics::values.contentSidePadding;
  renderer.drawRoundedRect(rect.x + pad, rect.y, rect.width - 2 * pad, rect.height, TILE_BORDER, TILE_RADIUS, true);
}
