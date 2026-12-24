#pragma once

// Sets the clock chip from the internet while Wi-Fi is connected. No-op
// without a clock chip.
namespace clock_from_internet {

// Sets it now and records it (SETTINGS.clockHasBeenSynced,
// APP_STATE.clockSetAt). Returns false when the time request fails.
bool setNow();

// On joins that happen anyway: the first time, then once the last set is over
// a day old or in the future, so a chip that was set wrong puts itself right.
// After the first set, a failed request waits six hours, so a network that
// blocks the time service doesn't slow every join. Returns true when the clock was set now.
bool setIfDue();

}  // namespace clock_from_internet
