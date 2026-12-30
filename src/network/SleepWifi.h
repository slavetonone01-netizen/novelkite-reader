#pragma once

// Joins a saved Wi-Fi network for work nobody waits to watch: on the way into
// sleep, at the first start and for Sync On Wake. Defined in main.cpp, which
// documents the battery, scan and time limits it applies.
constexpr unsigned long SLEEP_JOIN_MS = 12000;
bool joinWifiForSleep(bool showPopup, unsigned long joinMs = SLEEP_JOIN_MS);
