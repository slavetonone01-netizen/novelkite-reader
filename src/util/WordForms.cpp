#include "WordForms.h"

#include <algorithm>
#include <cstdint>
#include <cstring>

#include "HtmlToPlainText.h"

namespace wordForms {
namespace {

struct Pair {
  const char* from;
  const char* to;
};

// Common English forms that no suffix rule reaches.
constexpr Pair IRREGULAR[] = {
    {"men", "man"},       {"women", "woman"},   {"feet", "foot"},    {"teeth", "tooth"},  {"geese", "goose"},
    {"mice", "mouse"},    {"people", "person"}, {"went", "go"},      {"gone", "go"},      {"was", "be"},
    {"were", "be"},       {"been", "be"},       {"is", "be"},        {"are", "be"},       {"am", "be"},
    {"did", "do"},        {"done", "do"},       {"had", "have"},     {"has", "have"},     {"saw", "see"},
    {"seen", "see"},      {"better", "good"},   {"best", "good"},    {"worse", "bad"},    {"worst", "bad"},
    {"thought", "think"}, {"brought", "bring"}, {"taught", "teach"}, {"caught", "catch"}, {"bought", "buy"},
};

// Language names and three-letter codes -> two-letter code, lower case ASCII.
constexpr Pair LANGUAGE_CODES[] = {
    {"eng", "en"},
    {"english", "en"},
    {"deu", "de"},
    {"ger", "de"},
    {"german", "de"},
    {"deutsch", "de"},
    {"fra", "fr"},
    {"fre", "fr"},
    {"french", "fr"},
    {"francais", "fr"},
    {"spa", "es"},
    {"spanish", "es"},
    {"espanol", "es"},
    {"ita", "it"},
    {"italian", "it"},
    {"italiano", "it"},
    {"por", "pt"},
    {"portuguese", "pt"},
    {"rus", "ru"},
    {"russian", "ru"},
    {"nld", "nl"},
    {"dutch", "nl"},
    {"nederlands", "nl"},
    {"polish", "pl"},
    {"polski", "pl"},
    {"swedish", "sv"},
    {"svenska", "sv"},
    {"czech", "cs"},
    {"ukrainian", "uk"},
    {"japanese", "ja"},
    {"chinese", "zh"},
    {"korean", "ko"},
    {"turkish", "tr"},
    {"greek", "el"},
    {"finnish", "fi"},
    {"danish", "da"},
    {"norwegian", "no"},
    {"hungarian", "hu"},
    // Native names cut at their first accented letter: Français, Español, Português.
    {"fran", "fr"},
    {"espa", "es"},
    {"portugu", "pt"},
};

char lowerAscii(const char c) { return c >= 'A' && c <= 'Z' ? static_cast<char>(c - 'A' + 'a') : c; }

// The leading ASCII word of a language tag or dictionary name as a two-letter code when known.
std::string languageCode(const std::string& text) {
  std::string code;
  for (const char c : text) {
    const char lower = lowerAscii(c);
    if (!((lower >= 'a' && lower <= 'z') || (lower >= '0' && lower <= '9'))) break;
    code.push_back(lower);
  }
  for (const auto& pair : LANGUAGE_CODES) {
    if (code == pair.from) return pair.to;
  }
  return code;
}

bool endsWith(const std::string& word, const char* suffix) {
  const size_t length = strlen(suffix);
  return word.size() > length + 1 && word.compare(word.size() - length, length, suffix) == 0;
}

void add(std::vector<std::string>& out, const std::string& word, std::string form) {
  if (form.size() < 2 || form == word) return;
  for (const auto& existing : out) {
    if (existing == form) return;
  }
  out.push_back(std::move(form));
}

uint32_t nextCodepoint(const std::string& text, size_t& i) {
  const auto c = static_cast<unsigned char>(text[i++]);
  if (c < 0x80) return c;
  const int extra = c >= 0xF0 ? 3 : c >= 0xE0 ? 2 : 1;
  uint32_t cp = c & (0x3F >> extra);
  for (int k = 0; k < extra && i < text.size(); ++k) cp = (cp << 6) | (static_cast<unsigned char>(text[i++]) & 0x3F);
  return cp;
}

// IPA letters, length and stress marks.
bool isIpa(const uint32_t cp) { return (cp >= 0x250 && cp <= 0x2FF) || cp == 0xE6 || cp == 0xF0 || cp == 0x3B8; }

bool sameAsciiInsensitive(const std::string& a, const std::string& b) {
  if (a.size() != b.size()) return false;
  for (size_t i = 0; i < a.size(); ++i) {
    if (lowerAscii(a[i]) != lowerAscii(b[i])) return false;
  }
  return true;
}

void movePronunciation(std::string& text, std::string& pronunciation) {
  constexpr size_t SEARCH_BYTES = 400;
  constexpr size_t MAX_IPA_BYTES = 80;
  for (size_t open = 0; open < text.size() && open < SEARCH_BYTES; ++open) {
    const char close = text[open] == '/' ? '/' : text[open] == '[' ? ']' : '\0';
    if (!close) continue;
    const size_t end = text.find(close, open + 1);
    if (end == std::string::npos || end == open + 1 || end - open > MAX_IPA_BYTES) continue;
    if (text.find('\n', open) < end) continue;
    bool ipa = false;
    for (size_t i = open + 1; i < end && !ipa;) ipa = isIpa(nextCodepoint(text, i));
    if (!ipa) continue;
    pronunciation = text.substr(open, end - open + 1);
    size_t from = open;
    size_t to = end + 1;
    while (to < text.size() && text[to] == ' ') ++to;
    if (to < text.size() && text[to] == '\n' && from > 0 && text[from - 1] == '\n') ++to;
    text.erase(from, to - from);
    return;
  }
}

}  // namespace

bool isEnglish(const std::string& language) {
  const std::string code = languageCode(language);
  return code.empty() || code == "en";
}

void englishForms(const std::string& word, std::vector<std::string>& out) {
  out.clear();
  out.reserve(6);
  for (const auto& pair : IRREGULAR) {
    if (word == pair.from) add(out, word, pair.to);
  }
  const size_t n = word.size();
  const auto cut = [&word, n](const size_t count) { return word.substr(0, n - count); };
  if (endsWith(word, "s'") || endsWith(word, "s\xE2\x80\x99")) add(out, word, cut(word.back() == '\'' ? 2 : 4));
  if (endsWith(word, "ren")) add(out, word, cut(3));          // children -> child
  if (endsWith(word, "men")) add(out, word, cut(3) + "man");  // firemen -> fireman
  if (endsWith(word, "ves")) {
    add(out, word, cut(3) + "f");   // wolves -> wolf
    add(out, word, cut(3) + "fe");  // knives -> knife
  }
  if (endsWith(word, "ied")) add(out, word, cut(3) + "y");    // tried -> try
  if (endsWith(word, "ying")) add(out, word, cut(4) + "ie");  // dying -> die
  if (endsWith(word, "ier")) add(out, word, cut(3) + "y");    // happier -> happy
  if (endsWith(word, "iest")) add(out, word, cut(4) + "y");   // happiest -> happy
  if (endsWith(word, "ily")) add(out, word, cut(3) + "y");    // happily -> happy
  if (endsWith(word, "ly")) add(out, word, cut(2));           // quickly -> quick
  if (endsWith(word, "est")) {
    add(out, word, cut(3));                                            // fastest -> fast
    add(out, word, cut(2));                                            // largest -> large
    if (n >= 6 && word[n - 4] == word[n - 5]) add(out, word, cut(4));  // biggest -> big
  }
  if (endsWith(word, "er")) {
    add(out, word, cut(2));                                            // faster -> fast
    add(out, word, cut(1));                                            // larger -> large
    if (n >= 5 && word[n - 3] == word[n - 4]) add(out, word, cut(3));  // bigger -> big
  }
}

bool matchesLanguage(const std::string& dictionaryName, const std::string& language) {
  const std::string code = languageCode(language);
  return !code.empty() && languageCode(dictionaryName) == code;
}

std::string previewText(std::string definition, const bool html, const std::string& headword,
                        std::string& pronunciation, const size_t maxBytes) {
  pronunciation.clear();
  // A capped read can end inside a UTF-8 character.
  size_t keep = definition.size();
  while (keep > 0 && (static_cast<unsigned char>(definition[keep - 1]) & 0xC0) == 0x80) --keep;
  if (keep > 0 && static_cast<unsigned char>(definition[keep - 1]) >= 0xC0) {
    const auto lead = static_cast<unsigned char>(definition[keep - 1]);
    const size_t length = lead >= 0xF0 ? 4 : lead >= 0xE0 ? 3 : 2;
    if (definition.size() - (keep - 1) < length) definition.resize(keep - 1);
  }
  if (html) {
    // A capped read can end inside a tag.
    const size_t lastOpen = definition.rfind('<');
    if (lastOpen != std::string::npos && definition.find('>', lastOpen) == std::string::npos) {
      definition.resize(lastOpen);
    }
    definition = htmlToPlainText(std::move(definition), '\x01');
  }
  std::string text;
  text.reserve(std::min(definition.size(), maxBytes + 1));
  size_t start = 0;
  bool firstLine = true;
  while (start < definition.size() && text.size() < maxBytes) {
    size_t end = definition.find('\n', start);
    if (end == std::string::npos) end = definition.size();
    std::string line;
    bool space = false;
    for (size_t i = start; i < end; ++i) {
      const char c = definition[i];
      if (c == '\x01' || c == '\r') continue;
      if (c == ' ' || c == '\t') {
        space = !line.empty();
        continue;
      }
      if (space) line.push_back(' ');
      space = false;
      line.push_back(c);
    }
    start = end + 1;
    if (line.empty()) continue;
    if (firstLine && sameAsciiInsensitive(line, headword)) {
      firstLine = false;
      continue;
    }
    firstLine = false;
    if (!text.empty()) text.push_back('\n');
    text += line;
  }
  movePronunciation(text, pronunciation);
  if (text.size() > maxBytes) {
    size_t end = maxBytes;
    while (end > 0 && (static_cast<unsigned char>(text[end]) & 0xC0) == 0x80) --end;
    text.resize(end);
  }
  return text;
}

}  // namespace wordForms
