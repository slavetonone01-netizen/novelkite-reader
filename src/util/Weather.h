#pragma once

#include <cstddef>

// Home screen weather from NovelKite's server for SETTINGS.weatherPlace. The
// last answer is kept in /.crosspoint/weather.json with the place, units and
// time it was fetched for.
namespace weather {

// Whether the saved forecast is missing, for another place or units, or more
// than three hours past the last fetch or attempt. False without a place or a
// trusted clock, and after the server did not find the place until it changes.
bool refreshDue();

// Records an attempt before the WiFi join, so a failing network, server or
// place waits three hours like a fetch.
void noteAttempt();

// Fetches and saves a new forecast. WiFi must be connected.
void refresh();

// The Home status text for the saved forecast, with the condition word and
// without it (for narrow screens), or false when there is none for today.
// When the server did not find the place, both say so.
bool homeStatus(char* full, size_t fullSize, char* compact, size_t compactSize);

}  // namespace weather
