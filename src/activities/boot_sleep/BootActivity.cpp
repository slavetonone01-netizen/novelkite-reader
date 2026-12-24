#include "BootActivity.h"

#include <GfxRenderer.h>
#include <HalDisplay.h>
#include <I18n.h>

#include "CrossPointSettings.h"
#include "components/NovelKiteSplash.h"
#include "fontIds.h"

void BootActivity::onEnter() {
  Activity::onEnter();

  const auto pageHeight = renderer.getScreenHeight();
  const auto drawFrame = [&](const NovelKiteArt art) {
    renderer.clearScreen();
    drawNovelKiteSplash(renderer, tr(STR_BOOTING), art);
    renderer.drawCenteredText(SMALL_FONT_ID, pageHeight - 30, CROSSPOINT_VERSION);
    renderer.displayBuffer();
  };

  // Start-up Animation: the kite bobs a few times, as on the website, then
  // rests. Each frame is one fast refresh (about a third of a second).
  if (SETTINGS.startupAnimation) {
    for (const auto art :
         {NovelKiteArt::Flying1, NovelKiteArt::Flying2, NovelKiteArt::Flying3, NovelKiteArt::Flying2}) {
      drawFrame(art);
    }
  }
  drawFrame(NovelKiteArt::Awake);
}
