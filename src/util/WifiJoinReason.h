#pragma once

#include <cstdint>

// Why the last Wi-Fi station join dropped, from the ESP-IDF disconnect event,
// so a failed join can say "the password may be wrong" instead of "timeout".
namespace wifi_join_reason {

// Starts listening for disconnect events (once) and forgets the last reason.
// Call before WiFi.begin().
void arm();

// The raw reason code of the last disconnect since arm(), 0 when none.
uint8_t last();

// The router refused the key: 15 (4-way handshake timeout, what a wrong WPA2
// password produces) or 202 (AUTH_FAIL). Other auth timeouts also happen
// with a weak signal and are retried by the core, so they don't count.
constexpr bool isPasswordRefusal(const uint8_t reason) { return reason == 15 || reason == 202; }

// No access point with that name answered (201, NO_AP_FOUND).
constexpr bool isNetworkMissing(const uint8_t reason) { return reason == 201; }

}  // namespace wifi_join_reason
