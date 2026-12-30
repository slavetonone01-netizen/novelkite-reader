#pragma once

#include <cstdint>

// Passcode Lock: a 4-digit code asked for at start-up and on every wake. Only
// a salted SHA-256 of the code is kept, in NVS, with the wrong-try count and
// the remaining wait, so a power cycle neither clears the lock nor the wait.
// The SD card is not encrypted, so this keeps out casual eyes only.
namespace passcode {

constexpr uint8_t DIGITS = 4;
using Code = uint8_t[DIGITS];  // one digit 0-9 per element

// Takes the "unlocked across a software restart" marker and clears it. Call
// first in setup(), before anything that can restart the chip, so a restart
// that happens before load() can't carry the marker into a later start.
void captureRestart();
// Ends the unlock for restarts: called on the way into sleep, since a wake must ask.
void forgetSession();

// Reads the saved state from NVS. Call once at boot, before the SD card, so a
// reader whose card fails is still locked. A saved code that cannot be read
// keeps the reader locked until a reset from the card.
void load();
// A reset file on the card, or a run of the setup page (setupJustRan), turns
// the lock off. Call once at boot, after the card.
void applyReset(bool setupJustRan);
// A reset file is still on the card (it could not be deleted), so the next
// start would turn the lock off again.
bool resetFilePresent();
// False when a saved code exists but can't be read: only a reset opens the reader.
bool codeReadable();

bool enabled();
// Enabled and not unlocked since this start. Unlocking lasts through a
// software restart (silentRestart() and the like), not through sleep or a power cut.
bool locked();
void markUnlocked();

// Seconds left of the wait after too many wrong codes (0 = none). Counts down
// only while the reader is on.
uint16_t waitSeconds();
// Saves the remaining wait, so a power cut resumes it rather than ending it.
void saveWait();

// Checks a code and counts a wrong one; false during a wait.
bool check(const Code& code);
// Turns the lock on with this code (or changes it).
bool set(const Code& code);
// Turns the lock off. On failure the lock stays as it was.
bool clear();

}  // namespace passcode
