#pragma once

// Which indexed books are on a shelf. The Library index is reached through
// BookSource so the matching is host-testable without a CLX1 file.

#include <cstdint>
#include <memory>
#include <string>

namespace shelves {

// The books of the Library index, by record ordinal (title order).
class BookSource {
 public:
  virtual ~BookSource() = default;
  virtual uint16_t bookCount() = 0;
  // Cheap: one record read.
  virtual bool fileSize(uint16_t ordinal, uint32_t& out) = 0;
  virtual bool fileName(uint16_t ordinal, std::string& out) = 0;
  // May cost an extra seek.
  virtual bool pathHash(uint16_t ordinal, uint64_t& out) = 0;
  virtual bool path(uint16_t ordinal, std::string& out) = 0;
};

enum class Shelf : uint8_t { Favorites, WantToRead, Reading, Finished };

// Ordinals of the books on `shelf`, ascending. The last store line of a path
// decides. A book is found by its path, whatever its size now; one that is no
// longer at its stored path but has the same file name and size in another
// folder (moved on a computer) is listed and relinked in the store.
// False when the store cannot be read or memory runs out; `count` is then 0.
bool collectShelf(Shelf shelf, BookSource& source, std::unique_ptr<uint16_t[]>& rows, uint16_t& count);

}  // namespace shelves
