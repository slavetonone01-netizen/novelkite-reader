#include "NovelKiteAccount.h"

#include <BoardConfig.h>
#include <HalGPIO.h>
#include <HalPowerManager.h>
#include <KOReaderCredentialStore.h>
#include <Logging.h>

#include "OpdsServerStore.h"

namespace {
constexpr char ACCOUNT_CATALOG_PREFIX[] = "https://app.novelkite.com/opds";
constexpr char READING_SYNC_URL[] = "https://app.novelkite.com/sync";
}  // namespace

const OpdsServer* novelkite::account() {
  for (const OpdsServer& server : OPDS_STORE.getServers()) {
    if (server.url.rfind(ACCOUNT_CATALOG_PREFIX, 0) == 0 && !server.username.empty()) return &server;
  }
  return nullptr;
}

void novelkite::setUpReadingSync() {
  const OpdsServer* server = account();
  if (!server || server->password.empty()) return;
  const bool ours = KOREADER_STORE.getServerUrl() == READING_SYNC_URL;
  if (!KOREADER_STORE.hasCredentials() && (ours || KOREADER_STORE.getServerUrl().empty())) {
    KOREADER_STORE.setServerUrl(READING_SYNC_URL);
    KOREADER_STORE.setServerType(KOReaderServerType::CROSSPOINT);
    // The same file has the same id on every reader, whatever it is called.
    KOREADER_STORE.setMatchMethod(DocumentMatchMethod::BINARY);
    KOREADER_STORE.setSyncClippings(true);
    KOREADER_STORE.setSyncOnSleep(true);
  } else if (!ours || KOREADER_STORE.getUsername() != server->username ||
             KOREADER_STORE.getPassword() == server->password) {
    // Only a new key for the same account sign-in is followed.
    return;
  }
  KOREADER_STORE.setCredentials(server->username, server->password);
  KOREADER_STORE.saveToFile();
  LOG_INF("NK", "Reading sync uses the NovelKite account");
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
