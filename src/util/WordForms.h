#pragma once

#include <string>
#include <vector>

// Text helpers for the word panel's lookup, kept free of device code for host tests.
namespace wordForms {

// True for an English book or one with no language set.
bool isEnglish(const std::string& language);

// Base forms to try for an English word the dictionary does not list
// (children -> child, wolves -> wolf, happier -> happy, went -> go).
// Adds only forms Dictionary::lookup does not already try itself.
void englishForms(const std::string& word, std::vector<std::string>& out);

// True when the first word of a dictionary folder name names the book language:
// its code or name ("en-en", "eng_wiktionary", "English Wiktionary", "Deutsch").
bool matchesLanguage(const std::string& dictionaryName, const std::string& language);

// The start of a definition as plain lines, at most maxBytes. A leading line that
// repeats the headword is dropped, and the first IPA transcription (/.../ or [...])
// is moved to pronunciation. The result ends on a whole UTF-8 character.
std::string previewText(std::string definition, bool html, const std::string& headword, std::string& pronunciation,
                        size_t maxBytes);

}  // namespace wordForms
