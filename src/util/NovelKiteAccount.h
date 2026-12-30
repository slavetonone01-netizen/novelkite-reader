#pragma once

#include <string>

struct OpdsServer;

namespace novelkite {

// The saved catalog for the customer's NovelKite account, which carries the
// reader's sign-in for app.novelkite.com, or null when the card has none.
const OpdsServer* account();

// What this reader tells the account page when it checks in (header
// X-NovelKite-Reader): "model=x4pro; fw=2.1.0-...; battery=87".
std::string readerReport();

// Points CrossPoint Sync at the account (app.novelkite.com/sync) when it has no
// sign-in and no server of its own yet, so the account's readers keep place, bookmarks and
// highlights in step: Binary document matching, Sync Clippings and Sync On Sleep
// on, Sync On Wake left off. A sign-in the customer set up is never changed; the
// account's own sign-in follows the reader's key when the setup page writes a new one.
void setUpReadingSync();

}  // namespace novelkite
