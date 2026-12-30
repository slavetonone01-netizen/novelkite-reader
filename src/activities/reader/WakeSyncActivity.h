#pragma once

#include <CrossPointPosition.h>
#include <ProgressMapper.h>

#include <memory>
#include <string>

#include "activities/Activity.h"

class Epub;

// Sync On Wake (NovelKite). A woken reader shows its saved page first, then hands
// its place to this activity, which leaves that page on the panel while it joins
// Wi-Fi and fetches the book's newest place. A place ahead of this one is taken
// (a large step is offered first); anything else keeps the local place. Any button
// or the time limit stops the fetch. The reader comes back through a silent
// restart, as after a manual sync, so Wi-Fi and TLS leave no fragmented heap.
namespace wakesync {
void arm();        // main.cpp, when it reopens the book after a wake
bool takeArmed();  // the reader, once the woken page is on screen
}  // namespace wakesync

class WakeSyncActivity final : public Activity {
 public:
  WakeSyncActivity(GfxRenderer& renderer, MappedInputManager& mappedInput, std::string epubPath,
                   CrossPointPosition localPosition, SavedProgressPosition localProgress);

  void loop() override;

 private:
  void run();
  void ask(int percent, const std::string& chapter);
  void jumpAndReturn();
  void backToReader();

  std::string epubPath;
  CrossPointPosition localPosition;
  SavedProgressPosition localProgress;
  CrossPointPosition remotePosition{};
  std::shared_ptr<Epub> epub;  // metadata only, loaded once the radio is off
  bool started = false;
  bool wifiUsed = false;
};
