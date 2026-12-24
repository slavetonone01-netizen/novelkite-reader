#include "NovelKiteSplash.h"

#include <GfxRenderer.h>
#include <I18n.h>

#include <algorithm>
#include <memory>
#include <new>

#include "fontIds.h"
#include "images/NovelKiteFlying.h"
#include "images/NovelKiteLogo.h"
#include "images/NovelKiteSleeping.h"

namespace {
constexpr size_t LOGO_BYTES = static_cast<size_t>((kNovelKiteLogoWidth + 7) / 8) * kNovelKiteLogoHeight;
static_assert(sizeof(NovelKiteLogo) == LOGO_BYTES && sizeof(NovelKiteFlying1) == LOGO_BYTES &&
                  sizeof(NovelKiteFlying2) == LOGO_BYTES && sizeof(NovelKiteFlying3) == LOGO_BYTES,
              "the animation frames are drawn on the logo's canvas");
}  // namespace

namespace {
// Nearest-pixel sampling through drawPixel, so the art is upright in any
// orientation. Source columns are worked out once, in integers: the C3 has no
// FPU, and a divide per pixel would add a noticeable pause to the full-screen
// logo. The table (2 bytes per drawn column, at most ~1 KB) is on the heap so
// Home's render task doesn't carry it on its stack; without it, columns are
// worked out per pixel. Draws at most the art's own size.
void drawScaled(const GfxRenderer& renderer, const uint8_t* bitmap, const int artW, const int artH, const int left,
                const int top, const int w, const int h) {
  const int rowBytes = (artW + 7) / 8;
  if (w <= 0 || h <= 0 || w > artW || h > artH) return;
  std::unique_ptr<uint16_t[]> srcCol(new (std::nothrow) uint16_t[w]);
  if (srcCol) {
    for (int x = 0; x < w; x++) srcCol[x] = static_cast<uint16_t>(std::min(artW - 1, x * artW / w));
  }
  for (int y = 0; y < h; y++) {
    const uint8_t* row = bitmap + std::min(artH - 1, y * artH / h) * rowBytes;
    for (int x = 0; x < w; x++) {
      const int sx = srcCol ? srcCol[x] : std::min(artW - 1, x * artW / w);
      if ((row[sx >> 3] >> (7 - (sx & 7))) & 1) renderer.drawPixel(left + x, top + y, true);
    }
  }
}
}  // namespace

int novelKiteMarkWidth(const int height) {
  return std::min(height, kNovelKiteLogoHeight) * kNovelKiteLogoWidth / kNovelKiteLogoHeight;
}

NovelKiteStringEnd drawNovelKiteMark(const GfxRenderer& renderer, const int left, const int top, const int height) {
  const int h = std::min(height, kNovelKiteLogoHeight);
  const int w = h * kNovelKiteLogoWidth / kNovelKiteLogoHeight;
  drawScaled(renderer, NovelKiteLogo, kNovelKiteLogoWidth, kNovelKiteLogoHeight, left, top, w, h);
  // In the art, the string ends about halfway across and 95% down.
  return {left + w * 49 / 100, top + h * 95 / 100};
}

void drawNovelKiteSplash(const GfxRenderer& renderer, const char* status, const NovelKiteArt art) {
  const bool sleeping = art == NovelKiteArt::Sleeping;
  const uint8_t* bitmap = NovelKiteLogo;
  switch (art) {
    case NovelKiteArt::Sleeping:
      bitmap = NovelKiteSleeping;
      break;
    case NovelKiteArt::Flying1:
      bitmap = NovelKiteFlying1;
      break;
    case NovelKiteArt::Flying2:
      bitmap = NovelKiteFlying2;
      break;
    case NovelKiteArt::Flying3:
      bitmap = NovelKiteFlying3;
      break;
    case NovelKiteArt::Awake:
      break;
  }
  const int artW = sleeping ? kNovelKiteSleepingWidth : kNovelKiteLogoWidth;
  const int artH = sleeping ? kNovelKiteSleepingHeight : kNovelKiteLogoHeight;
  const int pageWidth = renderer.getScreenWidth();
  const int pageHeight = renderer.getScreenHeight();
  const int captionHeight = renderer.getLineHeight(UI_12_FONT_ID);
  const int statusHeight = status ? renderer.getLineHeight(SMALL_FONT_ID) : 0;
  const int gap = 24;
  const int textBlock = gap + captionHeight + (status ? 8 + statusHeight : 0);

  // Fill about 85% of the width, shrinking to leave room for the text below.
  const float scale = std::min({1.0f, pageWidth * 0.85f / artW, (pageHeight * 0.92f - textBlock) / artH});
  const int logoW = static_cast<int>(artW * scale);
  const int logoH = static_cast<int>(artH * scale);
  const int top = (pageHeight - logoH - textBlock) / 2;
  const int left = (pageWidth - logoW) / 2;

  drawScaled(renderer, bitmap, artW, artH, left, top, logoW, logoH);

  const int captionY = top + logoH + gap;
  renderer.drawCenteredText(UI_12_FONT_ID, captionY, tr(STR_POWERED_BY_NOVELKITE), true, EpdFontFamily::BOLD);
  if (status) renderer.drawCenteredText(SMALL_FONT_ID, captionY + captionHeight + 8, status);
}
