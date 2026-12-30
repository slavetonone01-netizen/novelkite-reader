#pragma once

#include "activities/Activity.h"
#include "clippings/SleepHighlight.h"

// "Show Highlight Now" in Display settings: the Highlight sleep screen as it
// would look, or the NovelKite screen saying there are no clippings yet.
// Back, Confirm or a tap returns.
class HighlightPreviewActivity final : public Activity {
 public:
  HighlightPreviewActivity(GfxRenderer& renderer, MappedInputManager& mappedInput)
      : Activity("HighlightPreview", renderer, mappedInput) {}

  void onEnter() override;
  void loop() override;
  void render(RenderLock&&) override;

 private:
  sleepHighlight::Highlight highlight;
  bool found = false;
};
