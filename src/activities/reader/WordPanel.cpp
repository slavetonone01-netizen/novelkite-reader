#include "WordPanel.h"

#include <GfxRenderer.h>
#include <I18n.h>
#include <Utf8.h>

#include <algorithm>
#include <vector>

#include "activities/RenderLock.h"
#include "components/UIScale.h"
#include "components/UITheme.h"
#include "util/Dictionary.h"

namespace {

constexpr WordPanel::Action ACTIONS[] = {WordPanel::Action::Highlight, WordPanel::Action::Search,
                                         WordPanel::Action::FullDefinition};
constexpr int BORDER = 2;

// Built-in UI fonts hold few IPA letters; a transcription with blanks is worse than none.
bool fontCovers(const GfxRenderer& renderer, const int fontId, const std::string& text) {
  const auto font = renderer.getFontMap().find(fontId);
  if (font == renderer.getFontMap().end()) return false;
  const auto* p = reinterpret_cast<const unsigned char*>(text.c_str());
  while (*p) {
    if (!font->second.getGlyph(utf8NextCodepoint(&p), EpdFontFamily::REGULAR)) return false;
  }
  return true;
}

}  // namespace

void WordPanel::open(const char* pickedWord, const bool offerFullDefinition) {
  wordLookup::forget();
  word = pickedWord ? pickedWord : "";
  title = Dictionary::cleanWord(pickedWord);
  preview = wordLookup::Preview{};
  fullDefinition = offerFullDefinition;
  pendingStatus = StrId::STR_DICT_LOOKING_UP;
  focus = 0;
  state = State::Pending;
}

void WordPanel::runLookup(const wordLookup::StatusFn status, void* context, const VocabularyContext* vocabulary) {
  wordLookup::Preview result;
  wordLookup::preview(word.c_str(), result, selectedDictionary, vocabulary, status, context);
  // The render task reads the preview; swap it in under the lock.
  RenderLock lock;
  preview = std::move(result);
  focus = preview.found ? 2 : 0;
  state = State::Ready;
}

WordPanel::Layout WordPanel::layout(const GfxRenderer& renderer, const int avoidTop, const int avoidBottom) const {
  const Rect safe = UITheme::getInstance().getScreenSafeArea(renderer, true, false);
  const auto& metrics = UITheme::getInstance().getMetrics();
  const auto spec = uiScaleSpec();
  Layout out;
  out.padding = metrics.menuSpacing * 2;
  out.buttonHeight = renderer.getLineHeight(spec.smallFontId) * 2 + metrics.menuSpacing * 2;
  const int textHeight = renderer.getLineHeight(spec.bodyFontId) * (1 + BODY_LINES);
  const int height = std::min(safe.height, out.padding * 3 + textHeight + out.buttonHeight);
  const int bottomY = safe.y + safe.height - height;
  const bool coversWord = avoidBottom > bottomY && avoidTop < safe.y + safe.height;
  out.panel = Rect{safe.x, coversWord ? safe.y : bottomY, safe.width, height};
  out.atTop = coversWord;
  return out;
}

Rect WordPanel::buttonRect(const Layout& layout, const int index) const {
  const int gap = UITheme::getInstance().getMetrics().menuSpacing;
  const int count = actionCount();
  const int width = (layout.panel.width - layout.padding * 2 - gap * (count - 1)) / count;
  return Rect{layout.panel.x + layout.padding + index * (width + gap),
              layout.panel.y + layout.panel.height - layout.padding - layout.buttonHeight, width, layout.buttonHeight};
}

void WordPanel::render(const GfxRenderer& renderer, const int avoidTop, const int avoidBottom) const {
  const Layout l = layout(renderer, avoidTop, avoidBottom);
  const Rect& panel = l.panel;
  const auto& metrics = UITheme::getInstance().getMetrics();
  const auto spec = uiScaleSpec();
  renderer.fillRect(panel.x, panel.y, panel.width, panel.height, false);
  const int edgeY = l.atTop ? panel.y + panel.height - BORDER : panel.y;
  renderer.fillRect(panel.x, edgeY, panel.width, BORDER, true);

  const int left = panel.x + l.padding;
  const int textWidth = panel.width - l.padding * 2;
  int y = panel.y + l.padding;
  const std::string& heading = preview.found ? preview.headword : title;
  const std::string shownTitle =
      renderer.truncatedText(spec.bodyFontId, heading.c_str(), textWidth, EpdFontFamily::BOLD);
  renderer.drawText(spec.bodyFontId, left, y, shownTitle.c_str(), true, EpdFontFamily::BOLD);
  if (!preview.pronunciation.empty() && fontCovers(renderer, spec.bodyFontId, preview.pronunciation)) {
    const int titleWidth = renderer.getTextWidth(spec.bodyFontId, shownTitle.c_str(), EpdFontFamily::BOLD);
    const int gap = metrics.menuSpacing * 2;
    const int remaining = textWidth - titleWidth - gap;
    if (remaining > 0) {
      const std::string ipa = renderer.truncatedText(spec.bodyFontId, preview.pronunciation.c_str(), remaining);
      renderer.drawText(spec.bodyFontId, left + titleWidth + gap, y, ipa.c_str());
    }
  }

  const int lineHeight = renderer.getLineHeight(spec.bodyFontId);
  y += lineHeight;
  if (state == State::Pending || !preview.found) {
    const StrId status = state == State::Pending ? pendingStatus : preview.status;
    const std::string statusText = renderer.truncatedText(spec.bodyFontId, I18N.get(status), textWidth);
    renderer.drawText(spec.bodyFontId, left, y, statusText.c_str());
  } else {
    int linesLeft = BODY_LINES;
    size_t start = 0;
    const std::string& text = preview.text;
    while (linesLeft > 0 && start < text.size()) {
      size_t end = text.find('\n', start);
      if (end == std::string::npos) end = text.size();
      const std::string paragraph = text.substr(start, end - start);
      start = end + 1;
      for (const auto& line : renderer.wrappedText(spec.bodyFontId, paragraph.c_str(), textWidth, linesLeft)) {
        renderer.drawText(spec.bodyFontId, left, y, line.c_str());
        y += lineHeight;
        --linesLeft;
      }
    }
  }

  static constexpr StrId LABELS[] = {StrId::STR_HIGHLIGHT_FROM_HERE, StrId::STR_SEARCH_IN_BOOK,
                                     StrId::STR_FULL_DEFINITION};
  for (int i = 0; i < actionCount(); ++i) {
    const Rect button = buttonRect(l, i);
    const bool focused = state == State::Ready && i == focus;
    renderer.fillRoundedRect(button.x, button.y, button.width, button.height, metrics.controlRadius,
                             focused ? Color::Black : Color::White);
    renderer.drawRoundedRect(button.x, button.y, button.width, button.height, 1, metrics.controlRadius, true);
    UITheme::drawCenteredWrappedText(renderer, button, spec.smallFontId, I18N.get(LABELS[i]), 2, !focused,
                                     EpdFontFamily::REGULAR, UITheme::TextVerticalAlignment::CENTER);
  }
}

WordPanel::Action WordPanel::handleButtons(const bool previous, const bool next, const bool confirm, const bool back) {
  if (state != State::Ready) return back ? Action::Close : Action::None;
  if (back) return Action::Close;
  if (confirm) return ACTIONS[focus];
  if (previous || next) {
    const int count = actionCount();
    focus = (focus + (next ? 1 : count - 1)) % count;
    return Action::Redraw;
  }
  return Action::None;
}

WordPanel::Action WordPanel::handleTap(const GfxRenderer& renderer, const int x, const int y, const int avoidTop,
                                       const int avoidBottom) const {
  if (state != State::Ready) return Action::None;
  const Layout l = layout(renderer, avoidTop, avoidBottom);
  const Rect& panel = l.panel;
  if (x < panel.x || x >= panel.x + panel.width || y < panel.y || y >= panel.y + panel.height) return Action::Close;
  for (int i = 0; i < actionCount(); ++i) {
    const Rect button = buttonRect(l, i);
    if (x >= button.x && x < button.x + button.width && y >= button.y && y < button.y + button.height) {
      return ACTIONS[i];
    }
  }
  return Action::None;
}
