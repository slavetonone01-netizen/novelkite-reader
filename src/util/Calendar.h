#pragma once

#include <cstddef>
#include <vector>

#include "CalendarEvents.h"

// Calendar events from NovelKite's server for the customer's linked calendar
// (account page). Fetched on the way into sleep with the reader's NovelKite
// account sign-in, kept in /.crosspoint/calendar.json.
namespace calendar {

// Whether to fetch on this sleep: a NovelKite account is set up, the clock is
// trusted, and the saved answer is over two hours old (three when no
// calendar is linked) or from another day.
bool refreshDue();

// Records an attempt before the Wi-Fi join, so a failing network or server
// waits like a fetch.
void noteAttempt();

// Fetches and saves the events. Wi-Fi must be connected.
void refresh();

// Today's and tomorrow's saved events, or false when there are none to show.
bool load(std::vector<Event>& out);

// The Home line ("Next: 3:00 PM Dentist"), or false when there is nothing to show.
bool homeLine(char* out, size_t size);

}  // namespace calendar
