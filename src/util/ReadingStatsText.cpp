#include "ReadingStatsText.h"

#include <I18n.h>

#include <cstdio>

namespace readingstats {

std::string durationText(const uint32_t seconds) {
  const uint32_t minutes = seconds / 60;
  char buf[32];
  if (minutes >= 60) {
    snprintf(buf, sizeof(buf), "%lu %s %lu %s", static_cast<unsigned long>(minutes / 60), tr(STR_STATS_HOURS_SHORT),
             static_cast<unsigned long>(minutes % 60), tr(STR_STATS_MINUTES_SHORT));
  } else {
    snprintf(buf, sizeof(buf), "%lu %s", static_cast<unsigned long>(minutes), tr(STR_STATS_MINUTES_SHORT));
  }
  return buf;
}

std::string countText(const uint32_t n, const char* one, const char* many) {
  char buf[32];
  snprintf(buf, sizeof(buf), "%lu %s", static_cast<unsigned long>(n), n == 1 ? one : many);
  return buf;
}

}  // namespace readingstats
