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

}  // namespace novelkite
