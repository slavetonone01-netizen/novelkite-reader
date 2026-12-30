#pragma once

#include <cstdint>
#include <string>

#include "components/themes/BaseTheme.h"
#include "util/WordLookup.h"

class GfxRenderer;

// Panel shown after a word is picked in the reader: the word, its pronunciation
// and the start of its definition, with Highlight from Here, Search in Book and
// Full Definition underneath. It sits at the bottom of the screen, or at the top
// when the word is in the lower part, so the word stays visible.
class WordPanel {
 public:
  enum class Action : uint8_t { None, Redraw, Close, Highlight, Search, FullDefinition };

  // The lookup runs on the next runLookup(), so the panel is drawn once with its result.
  // fullDefinition: offer Full Definition even when the preview fails (a dictionary is selected).
  void open(const char* word, bool fullDefinition);
  void close() { state = State::Closed; }
  bool isOpen() const { return state != State::Closed; }
  bool lookupPending() const { return state == State::Pending; }
  // Runs on the loop task without the render lock; status may repaint the panel.
  void runLookup(wordLookup::StatusFn status, void* context, const VocabularyContext* vocabulary);
  // Text shown while the lookup runs; set under the render lock.
  void showStatus(StrId status) { pendingStatus = status; }

  // avoidTop/avoidBottom: screen rows of the picked word, which the panel must not cover.
  void render(const GfxRenderer& renderer, int avoidTop, int avoidBottom) const;
  Action handleButtons(bool previous, bool next, bool confirm, bool back);
  Action handleTap(const GfxRenderer& renderer, int x, int y, int avoidTop, int avoidBottom) const;

 private:
  enum class State : uint8_t { Closed, Pending, Ready };
  static constexpr int BODY_LINES = 4;

  struct Layout {
    Rect panel;
    int padding = 0;
    int buttonHeight = 0;
    bool atTop = false;
  };

  int actionCount() const { return preview.found || fullDefinition ? 3 : 2; }
  Layout layout(const GfxRenderer& renderer, int avoidTop, int avoidBottom) const;
  Rect buttonRect(const Layout& layout, int index) const;

  State state = State::Closed;
  bool fullDefinition = false;
  StrId pendingStatus = StrId::STR_DICT_LOOKING_UP;
  int focus = 0;
  std::string word;   // as picked, for the vocabulary history
  std::string title;  // without edge punctuation
  wordLookup::Preview preview;
  wordLookup::SelectedDictionary selectedDictionary;
};
