#pragma once

#include <cstddef>
#include <cstdint>
#include <string>

// Picks one saved clipping from all books' stores under /.crosspoint/clippings
// for the Highlight sleep screen. Reads record headers only; the chosen text is
// read once and capped, so no store is loaded into RAM.
namespace sleepHighlight {
// Bytes of passage read; more could not fit on the screen anyway.
constexpr size_t TEXT_MAX = 1024;
constexpr size_t TITLE_MAX = 256;

struct Highlight {
  std::string text;  // whitespace runs folded to one space; ends in "…" when cut
  std::string title;
  std::string author;
};

enum class Order : uint8_t { Random, Latest };

// Random: `randomValue` picks a clipping uniformly. Latest: the newest by saved
// time, then by store modification time, then by position in its store.
// False when no book has a clipping with text.
bool pick(Order order, uint32_t randomValue, Highlight& out);
}  // namespace sleepHighlight
