#include "WifiJoinReason.h"

#include <WiFi.h>

#include <atomic>

namespace {
std::atomic<uint8_t> lastReason{0};
bool listening = false;
}  // namespace

void wifi_join_reason::arm() {
  lastReason.store(0);
  if (listening) return;
  listening = true;
  WiFi.onEvent([](WiFiEvent_t,
                  WiFiEventInfo_t info) { lastReason.store(static_cast<uint8_t>(info.wifi_sta_disconnected.reason)); },
               ARDUINO_EVENT_WIFI_STA_DISCONNECTED);
}

uint8_t wifi_join_reason::last() { return lastReason.load(); }
