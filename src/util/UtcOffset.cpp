#include "UtcOffset.h"

#include <HalClock.h>

#include <cstdint>
#include <ctime>

namespace {
// Days since 1970-01-01 for a civil date (Howard Hinnant's days_from_civil).
int64_t daysFromCivil(int year, const unsigned month, const unsigned day) {
  year -= month <= 2;
  const int era = (year >= 0 ? year : year - 399) / 400;
  const unsigned yoe = static_cast<unsigned>(year - era * 400);
  const unsigned doy = (153 * (month + (month > 2 ? -3 : 9)) + 2) / 5 + day - 1;
  const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return static_cast<int64_t>(era) * 146097 + static_cast<int64_t>(doe) - 719468;
}

}  // namespace

bool clocktz::utcOffsetMinutes(int& out) {
  time_t utc;
  struct tm local;
  if (!halClock.utcNow(utc) || !halClock.localTime(local)) return false;
  const int64_t localSeconds = daysFromCivil(local.tm_year + 1900, local.tm_mon + 1, local.tm_mday) * 86400 +
                               local.tm_hour * 3600 + local.tm_min * 60 + local.tm_sec;
  // Rounded to the nearest whole minute (the two reads can straddle a
  // second); away from zero, since west of UTC the difference is negative.
  const int64_t diff = localSeconds - static_cast<int64_t>(utc);
  out = static_cast<int>((diff >= 0 ? diff + 30 : diff - 30) / 60);
  return true;
}
