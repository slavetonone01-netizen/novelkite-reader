#pragma once

#include <cstdint>
#include <functional>
#include <string>

class OptionPopup;

// Firmware glue for the shelf store (lib/Shelves): the clock and file size the
// store needs, and the menu shared by the Library and the reader.
namespace shelf_actions {

// Menu for one book: Favorite on or off, and its read status. `onChanged` runs
// after a choice has been stored.
void showPopup(OptionPopup& popup, const std::string& path, const std::string& title, std::function<void()> onChanged);

// Records a finished reading session (see shelves::noteSession).
void noteSession(const std::string& path, uint16_t pagesRead, uint16_t maxProgressBp);

// Re-keys a marked book after a rename or move.
void moveBook(const std::string& from, const std::string& to);

}  // namespace shelf_actions
