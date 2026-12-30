#include "HighlightSleep.h"

#include <GfxRenderer.h>
#include <I18n.h>
#include <esp_random.h>

#include <algorithm>
#include <string>
#include <vector>

#include "CrossPointSettings.h"
#include "NovelKiteSplash.h"
#include "fontIds.h"

namespace {
constexpr int MARGIN = 40;
constexpr int KITE_HEIGHT = 48;
constexpr int RULE_WIDTH = 56;
constexpr int GAP = 24;

int linePitch(const GfxRenderer& renderer, const int fontId) {
  const int height = renderer.getLineHeight(fontId);
  return height + height / 4;
}

void drawCentredLines(const GfxRenderer& renderer, const int fontId, const std::vector<std::string>& lines, int y,
                      const int pitch, const EpdFontFamily::Style style) {
  const int pageWidth = renderer.getScreenWidth();
  for (const auto& line : lines) {
    const int width = renderer.getTextWidth(fontId, line.c_str(), style);
    renderer.drawText(fontId, (pageWidth - width) / 2, y, line.c_str(), true, style);
    y += pitch;
  }
}
}  // namespace

bool pickSleepHighlight(sleepHighlight::Highlight& out) {
  const auto order = SETTINGS.sleepHighlightOrder == CrossPointSettings::HIGHLIGHT_LATEST
                         ? sleepHighlight::Order::Latest
                         : sleepHighlight::Order::Random;
  return sleepHighlight::pick(order, esp_random(), out);
}

void drawHighlightSleep(const GfxRenderer& renderer, const sleepHighlight::Highlight& highlight) {
  const int pageWidth = renderer.getScreenWidth();
  const int pageHeight = renderer.getScreenHeight();
  const int contentWidth = pageWidth - 2 * MARGIN;

  const int kiteWidth = novelKiteMarkWidth(KITE_HEIGHT);
  drawNovelKiteMark(renderer, (pageWidth - kiteWidth) / 2, MARGIN, KITE_HEIGHT);
  const int top = MARGIN + KITE_HEIGHT + GAP;
  const int footerY = pageHeight - 32 - renderer.getLineHeight(SMALL_FONT_ID);
  const int bottom = footerY - GAP;

  // Title (up to two lines) and author under a short rule.
  const int titlePitch = renderer.getLineHeight(UI_12_FONT_ID);
  const auto titleLines =
      renderer.wrappedText(UI_12_FONT_ID, highlight.title.c_str(), contentWidth, 2, EpdFontFamily::BOLD);
  const std::string author = highlight.author.empty()
                                 ? std::string()
                                 : renderer.truncatedText(UI_10_FONT_ID, highlight.author.c_str(), contentWidth);
  const int authorHeight = author.empty() ? 0 : 6 + renderer.getLineHeight(UI_10_FONT_ID);
  const int attributionHeight = GAP + 2 + GAP + static_cast<int>(titleLines.size()) * titlePitch + authorHeight;

  // The passage in the larger UI font when it fits whole, else the smaller one,
  // cut with an ellipsis on its last line.
  const int passageSpace = bottom - top - attributionHeight;
  int fontId = UI_12_FONT_ID;
  int pitch = linePitch(renderer, fontId);
  int maxLines = std::max(1, passageSpace / pitch);
  auto lines = renderer.wrappedText(fontId, highlight.text.c_str(), contentWidth, maxLines + 1);
  if (static_cast<int>(lines.size()) > maxLines) {
    fontId = UI_10_FONT_ID;
    pitch = linePitch(renderer, fontId);
    maxLines = std::max(1, passageSpace / pitch);
    lines = renderer.wrappedText(fontId, highlight.text.c_str(), contentWidth, maxLines);
  }

  // The passage and attribution as one block, centred in the space left.
  const int passageHeight = static_cast<int>(lines.size()) * pitch;
  int y = top + std::max(0, (bottom - top - passageHeight - attributionHeight) / 2);
  drawCentredLines(renderer, fontId, lines, y, pitch, EpdFontFamily::REGULAR);
  y += passageHeight + GAP;
  renderer.fillRect((pageWidth - RULE_WIDTH) / 2, y, RULE_WIDTH, 2);
  y += 2 + GAP;
  drawCentredLines(renderer, UI_12_FONT_ID, titleLines, y, titlePitch, EpdFontFamily::BOLD);
  y += static_cast<int>(titleLines.size()) * titlePitch;
  if (!author.empty()) {
    renderer.drawCenteredText(UI_10_FONT_ID, y + 6, author.c_str());
  }

  renderer.drawCenteredText(SMALL_FONT_ID, footerY, tr(STR_POWERED_BY_NOVELKITE));
}
