#pragma once

class SleepDeadline;

// The fonts the customer chose on the account page at app.novelkite.com, and
// hyphenation files for languages the firmware does not carry. On the way into
// sleep the reader asks which fonts are chosen and downloads each one into
// /.fonts/.nk-<Family>/ (hidden, so a half-done family never shows), resuming
// each file where it stopped; once every file matches its SHA-256 the folder is
// renamed to <Family> and the font appears under Font after the next wake.
// Families it made hold a .novelkite file and only those are removed, when
// they are no longer chosen and are not the font in use. Hyphenation files go
// to /hyphenation/<lang>.bin (see SdHyphenation.h).
namespace fontsync {

// Whether to check on this sleep: a NovelKite account is set up, the clock is
// trusted, and the last check or attempt is two hours old (ten minutes while a
// download is under way).
bool refreshDue();

// Records an attempt before the Wi-Fi join, so a failing network waits two hours.
void noteAttempt();

// Asks for the chosen fonts and brings the card in line, within the deadline.
// Wi-Fi must be connected.
void refresh(const SleepDeadline& deadline);

}  // namespace fontsync
