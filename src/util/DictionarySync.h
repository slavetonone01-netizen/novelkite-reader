#pragma once

// The dictionary the customer chose on the account page at app.novelkite.com.
// On the way into sleep the reader asks which one is chosen and downloads its
// files to /dictionaries/<folder>/, about a minute per sleep, resuming each
// file where it stopped. Files are checked against their SHA-256 and only then
// get their real names; a finished dictionary is turned on in Settings unless
// the reader already uses another one. Folders it made hold a .novelkite file,
// and only those are ever removed: at once when the choice is set to None, and
// once the new one is complete when the choice (or its version) changes.
class SleepDeadline;

namespace dictsync {

// Whether to check on this sleep: a NovelKite account is set up, the clock is
// trusted, and the last check or attempt is two hours old (ten minutes while a
// download is under way).
bool refreshDue();

// Records an attempt before the Wi-Fi join, so a failing network waits two hours.
void noteAttempt();

// Asks for the chosen dictionary and brings the card in line, stopping at the
// deadline. Wi-Fi must be connected.
void refresh(const SleepDeadline& deadline);

// True while a chosen dictionary is still being downloaded.
bool downloading();

}  // namespace dictsync
