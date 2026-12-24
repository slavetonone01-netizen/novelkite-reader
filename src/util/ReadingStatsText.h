#pragma once

#include <cstdint>
#include <string>

// Reading Stats values as the reader shows them, in the menu language. Shared by the
// Reading Stats screen and the Reading Stats sleep screen.
namespace readingstats {

// "2 h 5 min" / "45 min" / "0 min".
std::string durationText(uint32_t seconds);
// "1 page" / "12 pages": n followed by the singular or plural word.
std::string countText(uint32_t n, const char* one, const char* many);

}  // namespace readingstats
