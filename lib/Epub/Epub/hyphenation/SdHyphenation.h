#pragma once

#include <string>

class LanguageHyphenator;

// Hyphenation patterns too large to build into the firmware, read from
// /hyphenation/<tag>.bin on the SD card (a typst/hypher trie, unchanged).
// No-PSRAM boards map the file from internal flash through FlashBlobCache, so
// it costs no heap but must fit a slot (128 KB); PSRAM boards read it into
// PSRAM. One language is loaded at a time; asking for another releases it.
// Returns nullptr when there is no usable file for the tag.
const LanguageHyphenator* sdHyphenatorFor(const std::string& primaryTag);
