#pragma once

// The clock's current UTC offset, for servers that answer in local dates
// (weather, calendar).
namespace clocktz {

// Minutes east of UTC right now, from the clock's local time. False when the
// clock can't be read.
bool utcOffsetMinutes(int& out);

}  // namespace clocktz
