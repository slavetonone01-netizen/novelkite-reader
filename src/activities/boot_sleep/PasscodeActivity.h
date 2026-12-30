#pragma once

#include <functional>

#include "activities/Activity.h"
#include "components/UiAppHost.h"
#include "util/ButtonNavigator.h"
#include "util/PasscodeLock.h"

// Passcode Lock entry: four digit slots. Buttons change the current digit
// (Left/Right and the side buttons), Confirm moves on, Back deletes. Touch
// boards also get a 3x4 number pad.
class PasscodeActivity final : public Activity, private UiAppHost {
 public:
  enum class Mode : uint8_t {
    Unlock,   // start-up and wake: no way out but the code
    TurnOn,   // choose a code, then type it again
    TurnOff,  // current code, then the lock is off
    Change,   // current code, then a new one twice
  };

  // onUnlocked runs once the right code is in (Unlock only); it opens the next screen.
  PasscodeActivity(GfxRenderer& renderer, MappedInputManager& mappedInput, Mode mode,
                   std::function<void()> onUnlocked = nullptr);

  void onEnter() override;
  void onExit() override;
  void loop() override;
  void render(RenderLock&&) override;
  // Home must not restart the lock (or skip it, on the way to Home).
  bool handleHomeGesture() override { return mode == Mode::Unlock; }

 private:
  enum class Step : uint8_t { Current, New, Repeat };
  enum class Notice : uint8_t { None, Wrong, Unreadable, Mismatch, SaveFailed, ResetFile };

  static void entryScreen(UiScreen& screen, void* user);
  static void onKeyEvent(const freeink::ui::ActionEvent& event, void* user);
  void buildScreen(UiScreen& screen);
#if FREEINK_CAP_TOUCH
  void buildKeypad(UiScreen& screen, freeink::ui::Rect area);
#endif
  void handleKey(int value);
  void stepDigit(int delta);
  void commitDigit(uint8_t digit);
  void deleteDigit();
  void submit();
  void finishWith(bool done);
  void resetEntry();

  const Mode mode;
  Step step;
  Notice notice = Notice::None;
  std::function<void()> onUnlocked;
  ButtonNavigator buttonNavigator;

  passcode::Code digits{};
  passcode::Code firstCode{};  // the new code, until it is typed again
  uint8_t count = 0;
  uint8_t current = 0;  // the digit the buttons are changing
  bool showCurrent = false;
  bool firstRenderDone = false;
  bool finished = false;
  uint16_t shownWait = 0;
};
