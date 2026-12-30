#include "WordLookup.h"

#include <Arduino.h>
#include <Logging.h>
#include <Memory.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

#include <algorithm>
#include <cstring>
#include <vector>

#include "CrossPointSettings.h"
#include "Dictionary.h"
#include "DictionaryRegistry.h"
#include "WordForms.h"
#include "vocabulary/VocabularyStore.h"

namespace wordLookup {
namespace {

// Raw bytes read per entry and plain-text bytes kept: enough for a few lines.
constexpr uint32_t PREVIEW_ENTRY_BYTES = 2048;
constexpr size_t PREVIEW_TEXT_BYTES = 600;
// Past this, the panel shows "Looking up" before searching further.
constexpr unsigned long SLOW_LOOKUP_MS = 150;

std::string bookLanguage;
// Unselected dictionaries, the ones named after the book language first.
std::vector<std::string> otherNames;
std::string otherNamesSelection;
bool otherNamesStale = true;
// The last preview hit, for Full Definition.
std::string lastWord;
std::string lastForm;
char lastDictionary[DictionaryRegistry::MAX_NAME_BYTES] = "";
bool lastRecorded = false;

void indexYield(void*) { vTaskDelay(1); }

const std::vector<std::string>& otherDictionaries() {
  if (!otherNamesStale && otherNamesSelection == SETTINGS.dictionaryName) return otherNames;
  std::vector<DictionaryEntry> found;
  DictionaryRegistry::discover(found);
  otherNames.clear();
  otherNames.reserve(found.size());
  for (const bool wantMatch : {true, false}) {
    for (const auto& entry : found) {
      if (entry.name != SETTINGS.dictionaryName && wordForms::matchesLanguage(entry.name, bookLanguage) == wantMatch) {
        otherNames.push_back(entry.name);
      }
    }
  }
  otherNamesSelection = SETTINGS.dictionaryName;
  otherNamesStale = false;
  return otherNames;
}

StrId errorStatus(const Dictionary::LookupResult result) {
  switch (result) {
    case Dictionary::LookupResult::LowMemory:
      return StrId::STR_DICT_LOW_MEMORY;
    case Dictionary::LookupResult::Decompress:
      return StrId::STR_DICT_DECOMPRESS_ERROR;
    default:
      return StrId::STR_DICT_READ_FAILED;
  }
}

class Search {
 public:
  Search(const char* picked, std::string cleaned, Preview& out, const VocabularyContext* vocabulary, StatusFn status,
         void* context)
      : picked(picked),
        cleaned(std::move(cleaned)),
        out(out),
        vocabulary(vocabulary),
        status(status),
        context(context) {}

  const std::string& cleanedWord() const { return cleaned; }
  bool stopped() const { return stop; }

  void checkSlow() {
    if (slowShown || !status || millis() - started < SLOW_LOOKUP_MS) return;
    slowShown = true;
    status(context, StrId::STR_DICT_LOOKING_UP);
  }

  // True on a hit, which fills the preview.
  bool tryForm(Dictionary& dict, const char* name, const char* form) {
    auto result = Dictionary::LookupResult::NotFound;
    if (dict.lookup(form, definition, headword, &result)) {
      finish(dict, name, form);
      return true;
    }
    if (result != Dictionary::LookupResult::NotFound) {
      out.status = errorStatus(result);
      // Other dictionaries need the same memory; Full Definition frees the page first.
      stop = result == Dictionary::LookupResult::LowMemory;
    }
    return false;
  }

  void logMiss(const size_t dictionaries) const {
    LOG_INF("WLOOK", "'%s' not found in %u dictionaries, %lu ms", cleaned.c_str(), static_cast<unsigned>(dictionaries),
            millis() - started);
  }

 private:
  void finish(Dictionary& dict, const char* name, const char* form) {
    // The panel reads at most PREVIEW_ENTRY_BYTES of an entry; one that reached it may be cut.
    const bool cut = definition.size() >= PREVIEW_ENTRY_BYTES;
    lastRecorded = vocabulary && SETTINGS.vocabularyHistoryEnabled &&
                   VocabularyStore::append(*vocabulary, picked, headword, definition, dict.definitionsAreHtml(), cut);
    if (vocabulary && SETTINGS.vocabularyHistoryEnabled && !lastRecorded) {
      LOG_ERR("VOCAB", "Could not save successful dictionary lookup");
    }
    out.found = true;
    out.headword = headword;
    out.text = wordForms::previewText(std::move(definition), dict.definitionsAreHtml(), headword, out.pronunciation,
                                      PREVIEW_TEXT_BYTES);
    lastWord = cleaned;
    lastForm = form;
    snprintf(lastDictionary, sizeof(lastDictionary), "%s", name);
    LOG_INF("WLOOK", "'%s' found as '%s' in %s, %lu ms", cleaned.c_str(), headword.c_str(), name, millis() - started);
  }

  std::string picked;
  std::string cleaned;
  Preview& out;
  const VocabularyContext* vocabulary;
  StatusFn status;
  void* context;
  unsigned long started = millis();
  bool slowShown = false;
  bool stop = false;
  std::string definition;
  std::string headword;
};

// Opens a dictionary for the panel; false when it is unusable or not indexed yet.
bool openIndexed(Dictionary& dict, const char* name) {
  if (!dict.open(name) || dict.needsIndex()) return false;
  dict.setEntryByteLimit(PREVIEW_ENTRY_BYTES);
  return true;
}

}  // namespace

SelectedDictionary::SelectedDictionary() = default;
SelectedDictionary::~SelectedDictionary() = default;

Dictionary* SelectedDictionary::get(const StatusFn status, void* context) {
  if (tried) return ready ? dictionary.get() : nullptr;
  tried = true;
  if (SETTINGS.dictionaryName[0] == '\0') return nullptr;
  dictionary = makeUniqueNoThrow<Dictionary>();
  if (!dictionary) {
    LOG_ERR("WLOOK", "OOM: dictionary (%u bytes)", static_cast<unsigned>(sizeof(Dictionary)));
    return nullptr;
  }
  if (!dictionary->open(SETTINGS.dictionaryName)) return nullptr;
  if (dictionary->needsIndex()) {
    if (status) status(context, StrId::STR_DICT_INDEXING);
    if (!dictionary->buildIndex(&indexYield, nullptr)) return nullptr;
  }
  dictionary->setEntryByteLimit(PREVIEW_ENTRY_BYTES);
  ready = true;
  return dictionary.get();
}

void setBookLanguage(const std::string& language) {
  bookLanguage = language;
  otherNamesStale = true;
  forget();
}

void forget() {
  lastWord.clear();
  lastForm.clear();
  lastDictionary[0] = '\0';
  lastRecorded = false;
}

void preview(const char* word, Preview& out, SelectedDictionary& selected, const VocabularyContext* vocabulary,
             const StatusFn status, void* context) {
  forget();
  out = Preview{};
  Search search(word, Dictionary::cleanWord(word), out, vocabulary, status, context);
  const std::string& cleaned = search.cleanedWord();
  if (cleaned.empty()) return;

  // Pass 1: the word itself (with the dictionary's own .syn forms and stems), selected dictionary first.
  Dictionary* chosen = selected.get(status, context);
  if (chosen) search.checkSlow();
  if (chosen && search.tryForm(*chosen, SETTINGS.dictionaryName, cleaned.c_str())) return;
  if (search.stopped()) return;
  const auto& names = otherDictionaries();
  if (!chosen && names.empty()) {
    out.status = SETTINGS.dictionaryName[0] != '\0' ? StrId::STR_DICT_ERROR : StrId::STR_DICT_NO_DICT_SET;
    return;
  }
  std::unique_ptr<Dictionary> other;
  if (!names.empty()) {
    other = makeUniqueNoThrow<Dictionary>();
    if (!other) LOG_ERR("WLOOK", "OOM: dictionary (%u bytes)", static_cast<unsigned>(sizeof(Dictionary)));
  }
  // Unselected dictionaries are used only once indexed; the panel never builds their index.
  std::vector<bool> indexed(names.size(), false);
  for (size_t i = 0; other && i < names.size() && !search.stopped(); ++i) {
    search.checkSlow();
    vTaskDelay(1);
    if (!openIndexed(*other, names[i].c_str())) continue;
    indexed[i] = true;
    if (search.tryForm(*other, names[i].c_str(), cleaned.c_str())) return;
  }

  // Pass 2: English word forms, in the same order.
  std::vector<std::string> forms;
  if (wordForms::isEnglish(bookLanguage)) wordForms::englishForms(cleaned, forms);
  for (size_t f = 0; chosen && f < forms.size() && !search.stopped(); ++f) {
    search.checkSlow();
    if (search.tryForm(*chosen, SETTINGS.dictionaryName, forms[f].c_str())) return;
  }
  for (size_t i = 0; other && !forms.empty() && i < names.size() && !search.stopped(); ++i) {
    if (!indexed[i]) continue;
    search.checkSlow();
    vTaskDelay(1);
    if (!openIndexed(*other, names[i].c_str())) continue;
    for (size_t f = 0; f < forms.size() && !search.stopped(); ++f) {
      if (search.tryForm(*other, names[i].c_str(), forms[f].c_str())) return;
    }
  }
  const size_t searched = std::count(indexed.begin(), indexed.end(), true) + (chosen ? 1 : 0);
  // Nothing usable was searched: say why instead of "Not Found".
  if (searched == 0 && out.status == StrId::STR_DICT_NOT_FOUND) {
    out.status = SETTINGS.dictionaryName[0] != '\0' ? StrId::STR_DICT_ERROR : StrId::STR_DICT_NO_DICT_SET;
  }
  search.logMiss(searched);
}

const char* dictionaryFor(const std::string& word) {
  return !lastWord.empty() && Dictionary::cleanWord(word.c_str()) == lastWord ? lastDictionary
                                                                              : SETTINGS.dictionaryName;
}

const char* formFor(const std::string& word) {
  return !lastWord.empty() && Dictionary::cleanWord(word.c_str()) == lastWord ? lastForm.c_str() : word.c_str();
}

bool recorded(const std::string& word) {
  return lastRecorded && !lastWord.empty() && Dictionary::cleanWord(word.c_str()) == lastWord;
}

std::string searchQuery(const std::string& word, const size_t maxBytes) {
  std::string query = Dictionary::cleanWord(word.c_str());
  if (query.empty()) query = word;
  if (query.size() > maxBytes) {
    size_t end = maxBytes;
    while (end > 0 && (static_cast<uint8_t>(query[end]) & 0xC0) == 0x80) --end;
    query.resize(end);
  }
  return query;
}

}  // namespace wordLookup
