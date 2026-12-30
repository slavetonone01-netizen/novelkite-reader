#pragma once

// Photos the customer added on the account page at app.novelkite.com. On the
// way into sleep the reader downloads new ones to /Photos or, for sleep screen
// photos, /sleep, moves renamed or switched ones and deletes removed ones. It
// only touches files it saved itself, listed in /.crosspoint/photos.json. The
// first sleep screen photo switches the default NovelKite sleep screen to Custom.
class SleepDeadline;

namespace photosync {

// Whether to check on this sleep: a NovelKite account is set up, the clock is
// trusted, and the last check or attempt is two hours old (ten minutes when
// the last check left photos to download).
bool refreshDue();

// Records an attempt before the Wi-Fi join, so a failing network waits two hours.
void noteAttempt();

// Gets the list and brings the card in line, downloading for about a minute or
// until the deadline; photos left over follow on later sleeps. Wi-Fi must be connected.
void refresh(const SleepDeadline& deadline);

}  // namespace photosync
