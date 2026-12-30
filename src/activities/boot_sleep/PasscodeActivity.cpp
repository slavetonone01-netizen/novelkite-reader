#include "PasscodeActivity.h"

#include <GfxRenderer.h>
#include <HalDisplay.h>
#include <HalGPIO.h>
#include <I18n.h>
#include <components/controls/button.h>

#include <algorithm>
#include <cstdio>
#include <cstring>

#include "HapticFeedback.h"
#include "MappedInputManager.h"
#include "components/UITheme.h"
#include "fontIds.h"

namespace fui = freeink::ui;

namespace {
constexpr fui::ActionId ACTION_KEY = 1;
constexpr int kDelete = -1;
constexpr int kCancel = -2;
#if FREEINK_CAP_TOUCH
constexpr int kColumns = 3;
constexpr int kRows = 4;
constexpr int8_t kKeys[kRows * kColumns] = {1, 2, 3, 4, 5, 6, 7, 8, 9, kCancel, 0, kDelete};
#endif

// What the wait line shows: whole minutes above 50 s, else seconds in steps
// of 10. Changes only when the text does, so the last minute repaints 6 times.
uint16_t waitShown(const uint16_t seconds) {
  if (seconds == 0) return 0;
  return seconds > 50 ? static_cast<uint16_t>(1000 + (seconds + 59) / 60)
                      : static_cast<uint16_t>((seconds + 9) / 10 * 10);
}
}  // namespace

PasscodeActivity::PasscodeActivity(GfxRenderer& renderer, MappedInputManager& mappedInput, const Mode mode,
                                   std::function<void()> onUnlocked)
    : Activity("Passcode", renderer, mappedInput),
      UiAppHost(renderer),
      mode(mode),
      step(mode == Mode::TurnOn ? Step::New : Step::Current),
      onUnlocked(std::move(onUnlocked)) {}

void PasscodeActivity::onEnter() {
  Activity::onEnter();
  resetUi();
  showCurrent = !mappedInput.hasTouch();
  shownWait = waitShown(passcode::waitSeconds());
  // A reset file the card would not let go of turns a new code off at the next start.
  if (mode != Mode::Unlock && mode != Mode::TurnOff && passcode::resetFilePresent()) notice = Notice::ResetFile;
  app.on(ACTION_KEY, &PasscodeActivity::onKeyEvent, this);
  app.setScreen(&PasscodeActivity::entryScreen, this);
  requestUpdate();
}

void PasscodeActivity::onExit() {
  // Sleep or a power cut must not shorten a wait.
  passcode::saveWait();
  memset(digits, 0, sizeof(digits));
  memset(firstCode, 0, sizeof(firstCode));
  Activity::onExit();
}

void PasscodeActivity::onKeyEvent(const fui::ActionEvent& event, void* user) {
  static_cast<PasscodeActivity*>(user)->handleKey(event.value);
}

void PasscodeActivity::handleKey(const int value) {
  if (value == kCancel) {
    if (mode != Mode::Unlock) finishWith(false);
    return;
  }
  if (value == kDelete) {
    deleteDigit();
    return;
  }
  if (value >= 0 && value <= 9) commitDigit(static_cast<uint8_t>(value));
}

void PasscodeActivity::resetEntry() {
  memset(digits, 0, sizeof(digits));
  count = 0;
  current = 0;
}

void PasscodeActivity::stepDigit(const int delta) {
  if (step == Step::Current && passcode::waitSeconds() > 0) return;
  {
    RenderLock lock;
    current = static_cast<uint8_t>((current + delta + 10) % 10);
    showCurrent = true;
    notice = Notice::None;
  }
  requestUpdate();
}

void PasscodeActivity::commitDigit(const uint8_t digit) {
  if (step == Step::Current && passcode::waitSeconds() > 0) return;
  {
    RenderLock lock;
    digits[count++] = digit;
    current = 0;
    notice = Notice::None;
  }
  if (count == passcode::DIGITS) {
    submit();
  } else {
    requestUpdate();
  }
}

void PasscodeActivity::deleteDigit() {
  if (count == 0 && mode != Mode::Unlock) {
    finishWith(false);
    return;
  }
  {
    RenderLock lock;
    if (count > 0) digits[--count] = 0;
    current = 0;
    notice = Notice::None;
  }
  requestUpdate();
}

void PasscodeActivity::submit() {
  // NVS work runs before the lock; only what buildScreen reads changes under it.
  bool done = false;
  bool wrong = false;
  Step nextStep = step;
  Notice nextNotice = Notice::None;
  switch (step) {
    case Step::Current:
      if (!passcode::check(digits)) {
        wrong = true;
        // A saved code that can't be read never matches: point to the reset, not "wrong".
        nextNotice = passcode::codeReadable() ? Notice::Wrong : Notice::Unreadable;
      } else if (mode == Mode::Change) {
        nextStep = Step::New;
      } else if (mode == Mode::TurnOff && !passcode::clear()) {
        nextNotice = Notice::SaveFailed;
      } else {
        done = true;
      }
      break;
    case Step::New:
      nextStep = Step::Repeat;
      break;
    case Step::Repeat:
      nextStep = Step::New;
      if (memcmp(firstCode, digits, sizeof(firstCode)) != 0) {
        wrong = true;
        nextNotice = Notice::Mismatch;
      } else if (passcode::resetFilePresent()) {
        nextNotice = Notice::ResetFile;
      } else if (passcode::set(firstCode)) {
        done = true;
      } else {
        nextNotice = Notice::SaveFailed;
      }
      break;
  }
  const uint16_t wait = waitShown(passcode::waitSeconds());
  {
    RenderLock lock;
    if (step == Step::New) {
      memcpy(firstCode, digits, sizeof(firstCode));
    } else if (step == Step::Repeat) {
      memset(firstCode, 0, sizeof(firstCode));
    }
    step = nextStep;
    notice = nextNotice;
    resetEntry();
    shownWait = wait;
  }
  // Touch boards can buzz; e-ink cannot shake without slow refreshes.
  if (wrong) haptic_feedback::touchAction(true);
  if (done) {
    finishWith(true);
    return;
  }
  requestUpdate();
}

void PasscodeActivity::finishWith(const bool done) {
  if (finished) return;
  finished = true;
  if (mode == Mode::Unlock) {
    passcode::markUnlocked();
    if (onUnlocked) onUnlocked();
    return;
  }
  ActivityResult result;
  result.isCancelled = !done;
  setResult(std::move(result));
  finish();
}

void PasscodeActivity::loop() {
  if (finished) return;
  const auto route = routeTouch(mappedInput);
  if (route.routed && app.invalidated()) requestUpdate();
  if (route) return;

  const uint16_t wait = waitShown(passcode::waitSeconds());
  if (wait != shownWait) {
    {
      RenderLock lock;
      shownWait = wait;
    }
    requestUpdate();
  }

  using Button = MappedInputManager::Button;
  if (mappedInput.wasReleased(Button::Back)) {
    deleteDigit();
    return;
  }
  if (mappedInput.wasReleased(Button::Confirm)) {
    // On touch boards the first press shows the digit the buttons will change.
    if (showCurrent) {
      commitDigit(current);
    } else {
      stepDigit(0);
    }
    return;
  }
  buttonNavigator.onPressAndContinuous({Button::Left}, [this] { stepDigit(-1); });
  buttonNavigator.onPressAndContinuous({Button::Right}, [this] { stepDigit(1); });
  // Edge side buttons (X3, X4 Pro): Up is the left one, so it counts down.
  const int upDelta = gpio.hasEdgeSideButtons() ? -1 : 1;
  buttonNavigator.onPressAndContinuous({Button::Up}, [this, upDelta] { stepDigit(upDelta); });
  buttonNavigator.onPressAndContinuous({Button::Down}, [this, upDelta] { stepDigit(-upDelta); });
}

void PasscodeActivity::entryScreen(UiScreen& screen, void* user) {
  static_cast<PasscodeActivity*>(user)->buildScreen(screen);
}

void PasscodeActivity::buildScreen(UiScreen& screen) {
  const auto& theme = screen.theme();
  auto& target = screen.target();
  const bool touch = mappedInput.hasTouch();
  const auto safe = UITheme::getInstance().getScreenSafeArea(renderer, !touch, false);
  const fui::Rect bounds{fui::clampI16(safe.x), fui::clampI16(safe.y), fui::clampI16(safe.width),
                         fui::clampI16(safe.height)};
  const fui::Paint ink = fui::Paint::solid(fui::Color::Black);

  StrId titleId = StrId::STR_ENTER_PASSCODE;
  if (step == Step::New) {
    titleId = StrId::STR_NEW_PASSCODE;
  } else if (step == Step::Repeat) {
    titleId = StrId::STR_REPEAT_PASSCODE;
  } else if (mode != Mode::Unlock) {
    titleId = StrId::STR_CURRENT_PASSCODE;
  }

  int16_t y = static_cast<int16_t>(bounds.y + (touch ? theme.spaceLg : bounds.height / 6));
  fui::TextStyle title = theme.titleText;
  title.align = fui::TextAlign::Center;
  title.maxLines = 2;
  const int16_t titleHeight = static_cast<int16_t>(target.lineHeight(title.font) * 2);
  target.text({bounds.x, y, bounds.width, titleHeight}, I18N.get(titleId), title);
  y = static_cast<int16_t>(y + titleHeight + theme.spaceLg);

  // Digit slots: typed digits show as dots; the one the buttons change shows its number.
  const int16_t slot = static_cast<int16_t>(std::clamp<int>(bounds.width / 7, 28, 64));
  const int16_t slotGap = static_cast<int16_t>(slot / 3);
  const int16_t rowWidth = static_cast<int16_t>(passcode::DIGITS * slot + (passcode::DIGITS - 1) * slotGap);
  const int16_t rowX = static_cast<int16_t>(bounds.x + (bounds.width - rowWidth) / 2);
  const bool waiting = step == Step::Current && shownWait != 0;
  for (uint8_t i = 0; i < passcode::DIGITS; ++i) {
    const fui::Rect box{static_cast<int16_t>(rowX + i * (slot + slotGap)), y, slot, slot};
    const bool active = i == count && !waiting;
    target.stroke(box, ink, active ? 3 : 1, 4);
    if (i < count) {
      const int16_t dot = static_cast<int16_t>(slot / 4);
      target.fill(
          {static_cast<int16_t>(box.x + (slot - dot) / 2), static_cast<int16_t>(box.y + (slot - dot) / 2), dot, dot},
          ink, 255);
    } else if (active && showCurrent) {
      static constexpr const char* NUMBERS[] = {"0", "1", "2", "3", "4", "5", "6", "7", "8", "9"};
      const int16_t lineHeight = target.lineHeight(title.font);
      target.text({box.x, static_cast<int16_t>(box.y + (slot - lineHeight) / 2), slot, lineHeight}, NUMBERS[current],
                  title);
    }
  }
  y = static_cast<int16_t>(y + slot + theme.spaceLg);

  // One line for what just happened, or the wait.
  char line[128] = "";
  if (waiting) {
    if (shownWait >= 1000) {
      snprintf(line, sizeof(line), tr(STR_PASSCODE_WAIT_MINUTES), shownWait - 1000);
    } else {
      snprintf(line, sizeof(line), tr(STR_PASSCODE_WAIT_SECONDS), shownWait);
    }
  } else if (notice == Notice::Wrong) {
    snprintf(line, sizeof(line), "%s", tr(STR_WRONG_PASSCODE));
  } else if (notice == Notice::Unreadable) {
    snprintf(line, sizeof(line), "%s", tr(STR_PASSCODE_FORGOT));
  } else if (notice == Notice::Mismatch) {
    snprintf(line, sizeof(line), "%s", tr(STR_PASSCODES_DIFFERENT));
  } else if (notice == Notice::SaveFailed) {
    snprintf(line, sizeof(line), "%s", tr(STR_ERROR_GENERAL_FAILURE));
  } else if (notice == Notice::ResetFile) {
    snprintf(line, sizeof(line), "%s", tr(STR_PASSCODE_REMOVE_RESET_FILE));
  }
  fui::TextStyle body = theme.bodyText;
  body.align = fui::TextAlign::Center;
  body.maxLines = 2;
  const int16_t bodyHeight = static_cast<int16_t>(target.lineHeight(body.font) * 2);
  if (line[0] != '\0') target.text({bounds.x, y, bounds.width, bodyHeight}, line, body);
  y = static_cast<int16_t>(y + bodyHeight);

  fui::TextStyle small = theme.smallText;
  small.align = fui::TextAlign::Center;
  small.maxLines = 2;
  const int16_t smallHeight = static_cast<int16_t>(target.lineHeight(small.font) * 2);
  if (step == Step::Current) {
    // Touch: under the message, above the pad. Buttons: at the foot of the screen.
    const int16_t forgotY = touch ? y : static_cast<int16_t>(bounds.bottom() - smallHeight - theme.spaceLg);
    target.text({bounds.x, forgotY, bounds.width, smallHeight}, tr(STR_PASSCODE_FORGOT), small);
  }
#if FREEINK_CAP_TOUCH
  if (touch) {
    y = static_cast<int16_t>(y + smallHeight + theme.spaceMd);
    buildKeypad(screen, {bounds.x, y, bounds.width, fui::clampI16(bounds.bottom() - y - theme.spaceLg)});
  }
#endif
}

// Button-only builds draw no pad, so they carry none of its code or static.
#if FREEINK_CAP_TOUCH
void PasscodeActivity::buildKeypad(UiScreen& screen, const fui::Rect area) {
  const auto& theme = screen.theme();
  const int16_t gap = theme.spaceMd;
  const int16_t width = fui::clampI16(std::min<int>(area.width * 3 / 4, 3 * 120 + 2 * gap));
  const int16_t height =
      fui::clampI16(std::min<int>(area.height, kRows * std::max<int>(theme.rowHeight, theme.minTouchSize) * 3 / 2));
  const int16_t cellWidth = static_cast<int16_t>((width - (kColumns - 1) * gap) / kColumns);
  const int16_t cellHeight = static_cast<int16_t>((height - (kRows - 1) * gap) / kRows);
  if (cellWidth <= 0 || cellHeight <= 0) return;
  const int16_t left = static_cast<int16_t>(area.x + (area.width - width) / 2);
  const bool waiting = step == Step::Current && shownWait != 0;
  static constexpr const char* NUMBERS[] = {"0", "1", "2", "3", "4", "5", "6", "7", "8", "9"};
  // One render-only button, as in the percent pad: its styles are large for the C3 stack.
  static fui::ButtonProps key;
  key.action = ACTION_KEY;
  key.inputMask = fui::InputTouch;
  key.text = theme.titleText;
  key.styles = fui::defaultKeyStyles();
  key.radius = 3;
  key.minTouchSize = std::min({theme.minTouchSize, cellWidth, cellHeight});
  for (int i = 0; i < kRows * kColumns; ++i) {
    key.value = kKeys[i];
    key.icon = key.value == kDelete ? fui::lucideDeleteIcon28() : fui::BitmapRef{};
    key.label = key.value >= 0 ? NUMBERS[key.value] : key.value == kCancel ? tr(STR_CANCEL) : nullptr;
    // Unlock has no way out; a wait takes no digits.
    key.enabled = key.value == kCancel ? mode != Mode::Unlock : !(waiting && key.value >= 0);
    if (key.value == kCancel && mode == Mode::Unlock) key.label = nullptr;
    const auto x = static_cast<int16_t>(left + (i % kColumns) * (cellWidth + gap));
    const auto y = static_cast<int16_t>(area.y + (i / kColumns) * (cellHeight + gap));
    fui::button(screen.frame(), {x, y, cellWidth, cellHeight}, key);
  }
}
#endif

void PasscodeActivity::render(RenderLock&&) {
  // A full screen, not a popup: nothing of the menu, cover or page under it may show.
  renderer.clearScreen();
  renderUi();
  const bool canLeave = mode != Mode::Unlock && count == 0;
  const auto labels = mappedInput.mapLabels(canLeave ? tr(STR_BACK) : tr(STR_DELETE), tr(STR_OK_BUTTON), "-", "+");
  GUI.drawButtonHints(renderer, labels.btn1, labels.btn2, labels.btn3, labels.btn4);
  // The first frame replaces the sleep screen or splash: clean it, so no ghost of a cover stays.
  renderer.displayBuffer(mode == Mode::Unlock && !firstRenderDone ? HalDisplay::HALF_REFRESH
                                                                  : HalDisplay::FAST_REFRESH);
  firstRenderDone = true;
}
