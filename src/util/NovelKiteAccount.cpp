#include "NovelKiteAccount.h"

#include <BoardConfig.h>
#include <HalGPIO.h>
#include <HalPowerManager.h>

#include "OpdsServerStore.h"

namespace {
constexpr char ACCOUNT_CATALOG_PREFIX[] = "https://app.novelkite.com/opds";
}  // namespace

const OpdsServer* novelkite::account() {
  for (const OpdsServer& server : OPDS_STORE.getServers()) {
    if (server.url.rfind(ACCOUNT_CATALOG_PREFIX, 0) == 0 && !server.username.empty()) return &server;
  }
  return nullptr;
}

std::string novelkite::readerReport() {
#if FREEINK_DEVICE_X4 || FREEINK_DEVICE_X3
  const char* model = gpio.deviceIsX3() ? "x3" : "x4";
#else
  // Other boards send an empty model, which the account page leaves out.
  const char* model = BoardConfig::isX4Pro() ? "x4pro" : BoardConfig::isX4Classic() ? "x4c" : "";
#endif
  std::string report = std::string("model=") + model + "; fw=" + CROSSPOINT_VERSION;
  uint16_t battery = 0;
  if (powerManager.readBatteryPercentage(battery)) report += "; battery=" + std::to_string(battery);
  return report;
}
