#pragma once
#include <functional>
#include <string>

#include "activities/Activity.h"
#include "components/OptionPopup.h"

// Asks to confirm (cancel / confirm options under a short subject), or, as a
// notice, shows a longer message with one confirm option.
class ConfirmationActivity : public Activity {
 private:
  // Input data
  std::string heading;
  std::string body;
  std::string cancelLabel;
  std::string confirmLabel;
  bool notice;

  OptionPopup confirmPopup;

 public:
  ConfirmationActivity(GfxRenderer& renderer, MappedInputManager& mappedInput, const std::string& heading,
                       const std::string& body, const std::string& cancelLabel = {},
                       const std::string& confirmLabel = {}, bool notice = false);

  void onEnter() override;
  void loop() override;
  void render(RenderLock&& lock) override;
};
