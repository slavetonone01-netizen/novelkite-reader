#pragma once

#include <I18n.h>

#include <cstddef>
#include <memory>
#include <string>

class Dictionary;
struct VocabularyContext;

// Quick dictionary lookup for the reader's word panel. The selected dictionary is
// searched first; other dictionaries that are already indexed follow, the ones
// whose name starts with the book's language first. English word forms
// (children -> child) are tried only after every dictionary missed the word itself.
namespace wordLookup {

// The open book's dc:language. Also marks the dictionary list for a rescan and forgets the last hit.
void setBookLanguage(const std::string& language);

// Reports progress that needs a repaint: "Looking up" once the search is slow, "Indexing" before an index build.
using StatusFn = void (*)(void* context, StrId status);

// The selected dictionary, kept open between lookups on one selection screen.
class SelectedDictionary {
 public:
  SelectedDictionary();
  ~SelectedDictionary();
  // Opens SETTINGS.dictionaryName on first use and builds its index when needed. Null when unusable.
  Dictionary* get(StatusFn status, void* context);

 private:
  std::unique_ptr<Dictionary> dictionary;
  bool tried = false;
  bool ready = false;
};

struct Preview {
  std::string headword;
  std::string pronunciation;                 // IPA such as /rʌn/, empty when the entry has none
  std::string text;                          // start of the definition as plain lines
  StrId status = StrId::STR_DICT_NOT_FOUND;  // shown when nothing was found
  bool found = false;
};

// vocabulary (optional) is appended to the vocabulary history after a hit.
void preview(const char* word, Preview& out, SelectedDictionary& selected, const VocabularyContext* vocabulary,
             StatusFn status, void* context);

// Forget the last hit, so Full Definition falls back to the selected dictionary.
void forget();

// Where Full Definition should look: the dictionary and word form the last preview
// of this word matched, or else the selected dictionary and the word itself.
const char* dictionaryFor(const std::string& word);
const char* formFor(const std::string& word);
// True when the last preview already added this word to the vocabulary history.
bool recorded(const std::string& word);

// Search query for a picked word: edge punctuation removed, cut to whole UTF-8 characters within maxBytes.
std::string searchQuery(const std::string& word, size_t maxBytes);

}  // namespace wordLookup
