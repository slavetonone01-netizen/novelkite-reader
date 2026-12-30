#include "WakeSyncActivity.h"

#include <Epub.h>
#include <GfxRenderer.h>
#include <HalGPIO.h>
#include <I18n.h>
#include <KOReaderSyncClient.h>
#include <Logging.h>
#include <Memory.h>
#include <ProgressComparison.h>
#include <WiFi.h>

#include <cmath>
#include <cstdio>
#include <utility>

#include "EpubReaderUtils.h"
#include "SilentRestart.h"
#include "activities/ActivityManager.h"
#include "activities/RenderLock.h"
#include "activities/util/ConfirmationActivity.h"
#include "network/SleepWifi.h"
#include "sync/SyncEngine.h"
#include "sync/SyncRequest.h"
#include "sync/WakeSyncDecision.h"

namespace {
bool armed = false;

// The page is already readable, so the fetch gets a short join and an overall limit.
constexpr unsigned long WAKE_JOIN_MS = 8000;
constexpr unsigned long WAKE_SYNC_BUDGET_MS = 15000;
unsigned long wakeDeadline = 0;

// Any button means the reader is wanted now; the HTTP client's timeout still
// bounds a request already under way.
bool stopWakeSync() {
  gpio.update();
  return gpio.wasAnyPressed() || millis() > wakeDeadline;
}

struct StopScope {
  StopScope() {
    wakeDeadline = millis() + WAKE_SYNC_BUDGET_MS;
    SyncRequest::setStopCheck(stopWakeSync);
  }
  ~StopScope() { SyncRequest::setStopCheck(nullptr); }
};

void radioOff() {
  if (WiFi.getMode() == WIFI_MODE_NULL) return;
  WiFi.disconnect(true);
  WiFi.mode(WIFI_OFF);
}
}  // namespace

void wakesync::arm() { armed = true; }

bool wakesync::takeArmed() { return std::exchange(armed, false); }

WakeSyncActivity::WakeSyncActivity(GfxRenderer& renderer, MappedInputManager& mappedInput, std::string epubPath,
                                   CrossPointPosition localPosition, SavedProgressPosition localProgress)
    : Activity("WakeSync", renderer, mappedInput),
      epubPath(std::move(epubPath)),
      localPosition(localPosition),
      localProgress(std::move(localProgress)) {}

// Nothing is drawn while the fetch runs: the woken page stays on the panel.
void WakeSyncActivity::loop() {
  if (started) return;
  started = true;
  run();
}

void WakeSyncActivity::run() {
  KOReaderProgress remote;
  {
    StopScope stopScope;
    // Only a joined network leaves TLS-sized holes in the heap worth a restart; a scan does not.
    wifiUsed = joinWifiForSleep(false, WAKE_JOIN_MS);
    if (!wifiUsed) {
      LOG_INF("WSY", "Sync on wake: no network");
      backToReader();
      return;
    }
    const std::string documentHash = syncEngine::documentId(epubPath);
    if (documentHash.empty() || SyncRequest::stopRequested()) {
      LOG_INF("WSY", "Sync on wake: stopped before the request");
      backToReader();
      return;
    }
    const KOReaderSyncClient::Error result = KOReaderSyncClient::getProgress(documentHash, remote);
    radioOff();
    if (result != KOReaderSyncClient::OK) {
      LOG_INF("WSY", "Sync on wake: no place fetched (%d)", static_cast<int>(result));
      backToReader();
      return;
    }
  }

  epub = std::make_shared<Epub>(epubPath, "/.crosspoint");
  epub->setupCacheDir();
  if (!epub->load(false, true)) {
    LOG_ERR("WSY", "Sync on wake: could not load the book");
    backToReader();
    return;
  }
  {
    // Same mapping as KOReaderSyncActivity::performSync (upstream); keep the two in step.
    // The chapter mapper borrows the framebuffer; the panel keeps showing the page.
    RenderLock lock;
    GfxRenderer::FrameBufferLoan loan(renderer);
    const SavedProgressPosition koPos = {remote.progress, remote.percentage};
    remotePosition =
        ProgressMapper::toCrossPoint(epub, koPos, renderer, localPosition.spineIndex, localPosition.totalPages);
    if (!remotePosition.hasVisibleTextOffset && remote.position.has_value()) {
      const bool sameXPath = remote.position->xpath == remote.progress;
      if (const auto rich = ProgressMapper::fromRichPosition(epub, *remote.position, renderer, sameXPath)) {
        remotePosition = *rich;
      }
    }
  }

  const ProgressComparison comparison =
      compareProgress(localPosition, localProgress.percentage, remotePosition, remote.percentage);
  const WakeSyncStep step = wakeSyncStep(comparison, localProgress.percentage, remote.percentage);
  LOG_INF("WSY", "Sync on wake: local=%.4f remote=%.4f from %s, comparison=%d step=%d", localProgress.percentage,
          remote.percentage, remote.device.c_str(), static_cast<int>(comparison), static_cast<int>(step));
  switch (step) {
    case WakeSyncStep::Stay:
      backToReader();
      return;
    case WakeSyncStep::Jump:
      jumpAndReturn();
      return;
    case WakeSyncStep::Ask: {
      const int tocIndex = epub->getTocIndexForSpineIndex(remotePosition.spineIndex);
      const float percent = std::isfinite(remote.percentage) ? remote.percentage : 0.0f;
      ask(static_cast<int>(std::lround(std::fmin(std::fmax(percent, 0.0f), 1.0f) * 100.0f)),
          tocIndex >= 0 ? epub->getTocItem(tocIndex).title : std::string());
      return;
    }
  }
}

void WakeSyncActivity::ask(const int percent, const std::string& chapter) {
  char heading[96];
  snprintf(heading, sizeof(heading), tr(STR_CONTINUE_FROM_PERCENT), percent);
  auto confirmation = makeUniqueNoThrow<ConfirmationActivity>(renderer, mappedInput, heading, chapter,
                                                              tr(STR_STAY_HERE), tr(STR_CONTINUE_READING));
  if (!confirmation) {
    LOG_ERR("WSY", "OOM: continue question");
    backToReader();
    return;
  }
  startActivityForResult(std::move(confirmation), [this](const ActivityResult& result) {
    if (result.isCancelled) {
      backToReader();
    } else {
      jumpAndReturn();
    }
  });
}

void WakeSyncActivity::jumpAndReturn() {
  std::optional<uint32_t> offset;
  if (remotePosition.hasVisibleTextOffset) offset = remotePosition.visibleTextOffset;
  if (!EpubReaderUtils::saveProgress(*epub, remotePosition.spineIndex, remotePosition.pageNumber, 0, offset)) {
    LOG_ERR("WSY", "Sync on wake: could not save the fetched place");
  }
  backToReader();
}

void WakeSyncActivity::backToReader() {
  epub.reset();
  radioOff();
  if (wifiUsed) {
    silentRestartToReader();
    return;
  }
  activityManager.goToReader(epubPath);
}
