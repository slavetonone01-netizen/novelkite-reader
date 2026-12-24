#pragma once
#include <ArduinoJson.h>
#include <PersistableStore.h>

#include <cstdint>
#include <string>

class CrossPointState : public PersistableStore<CrossPointState> {
  CrossPointState() = default;

  friend class PersistableStore<CrossPointState>;

 public:
  static constexpr uint8_t SLEEP_AVOID_REPEAT_LOOKBACK = 5;

  std::string openEpubPath;
  uint32_t sleepLcgCount = 0;
  uint32_t sleepLcgState = 0;
  uint32_t sleepOverlayLcgCount = 0;
  uint32_t sleepOverlayLcgState = 0;
  uint8_t readerActivityLoadCount = 0;
  bool lastSleepFromReader = false;
  bool showBootScreen = true;
  // Daily update check on the way into sleep: when it last ran (trusted epoch
  // seconds, 0 = never) and the newer version it found, which Home offers once.
  int64_t lastUpdateCheck = 0;
  uint8_t sleepsSinceUpdateCheck = 0;  // stands in for the day while there's no trusted time
  std::string updateReadyVersion;
  // Night Shift: the last start or end time it acted on (nightShift::lastBoundary), 0 = none.
  uint32_t nightShiftBoundary = 0;
  // Auto Flip: the side last held down that it acted on or skipped (autoFlip::NONE = none yet).
  uint8_t autoFlipSide = 0xFF;
  // Library storage bar: SD card use measured on the way into sleep (the FAT
  // scan takes seconds), and when (trusted epoch seconds, 0 = unknown).
  uint64_t storageUsedBytes = 0;
  uint64_t storageTotalBytes = 0;  // 0 = not measured yet
  int64_t storageMeasuredAt = 0;   // 0 = measure on the next sleep
  // When the clock chip was last set from the internet (epoch seconds, 0 = not yet).
  int64_t clockSetAt = 0;
  uint8_t storageSleepsSinceMeasure = 0;  // stands in for the hour while there's no trusted time
  // The last background Wi-Fi join was refused, most likely for a wrong
  // password; Home says so until a join succeeds.
  bool wifiPasswordRejected = false;

  static const char* getFilePath() { return "/.crosspoint/state.json"; }
  void toJson(JsonDocument& doc) const;
  bool fromJson(JsonVariantConst doc);

  void getSleepLCG(uint32_t& seed, uint32_t& state, uint16_t& indexesLeft, uint16_t& indexesTotal) const;
  void getSleepOverlayLCG(uint32_t& seed, uint32_t& state, uint16_t& indexesLeft, uint16_t& indexesTotal) const;

  void setSleepLCG(uint32_t seed, uint32_t state, uint16_t indexesLeft, uint16_t indexesTotal);
  void setSleepOverlayLCG(uint32_t seed, uint32_t state, uint16_t indexesLeft, uint16_t indexesTotal);
};

#define APP_STATE CrossPointState::getInstance()
