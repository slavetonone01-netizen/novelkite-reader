#pragma once

#include <ProgressComparison.h>

#include <cmath>
#include <cstdint>

// What Sync On Wake does with the place fetched for the woken book. It never
// moves the reader back: a cloud place behind or level with this one is kept
// local. A small step forward is taken at once; a large one is offered first,
// as is one whose percentages disagree with the chapter comparison.
enum class WakeSyncStep : uint8_t { Stay, Jump, Ask };

// Five percent of the book: about a chapter in a novel.
constexpr float WAKE_SYNC_ASK_AT = 0.05f;

inline WakeSyncStep wakeSyncStep(const ProgressComparison comparison, const float localPercentage,
                                 const float remotePercentage) {
  if (comparison != ProgressComparison::RemoteAhead) return WakeSyncStep::Stay;
  if (!std::isfinite(localPercentage) || !std::isfinite(remotePercentage)) return WakeSyncStep::Ask;
  const float step = remotePercentage - localPercentage;
  return step < 0.0f || step >= WAKE_SYNC_ASK_AT ? WakeSyncStep::Ask : WakeSyncStep::Jump;
}
