#include "HighlightPreviewActivity.h"

#include <GfxRenderer.h>
#include <HalDisplay.h>
#include <I18n.h>

#include "MappedInputManager.h"
#include "components/HighlightSleep.h"
#include "components/NovelKiteSplash.h"

void HighlightPreviewActivity::onEnter() {
  Activity::onEnter();
  // Picked here, on the loop task, so render() does no SD scan.
  found = pickSleepHighlight(highlight);
  requestUpdate();
}

void HighlightPreviewActivity::loop() {
  int x = 0;
  int y = 0;
  if (mappedInput.wasReleased(MappedInputManager::Button::Back) ||
      mappedInput.wasReleased(MappedInputManager::Button::Confirm) || mappedInput.wasScreenTapped(x, y)) {
    finish();
  }
}

void HighlightPreviewActivity::render(RenderLock&&) {
  renderer.clearScreen();
  if (found) {
    drawHighlightSleep(renderer, highlight);
  } else {
    drawNovelKiteSplash(renderer, tr(STR_NO_CLIPPINGS), NovelKiteArt::Sleeping);
  }
  renderer.displayBuffer(HalDisplay::HALF_REFRESH);
}
