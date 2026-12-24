#pragma once

class GfxRenderer;

// Which NovelKite logo to draw: the start-up kite, the sleeping one with a
// nightcap, or a frame of the start-up animation (on the Awake canvas).
enum class NovelKiteArt { Awake, Sleeping, Flying1, Flying2, Flying3 };

// Draws the NovelKite logo, as large as the screen allows, with "Powered by
// NovelKite" under it and an optional smaller status line below that. Used by
// the start-up screen and the sleep screens. Doesn't clear or refresh.
void drawNovelKiteSplash(const GfxRenderer& renderer, const char* status, NovelKiteArt art = NovelKiteArt::Awake);

// Where the kite's string ends, for a line drawn on from it.
struct NovelKiteStringEnd {
  int x;
  int y;
};

// Draws the resting NovelKite kite at (left, top), `height` pixels tall (at
// most the art's size), with its width in proportion. Doesn't clear or refresh.
NovelKiteStringEnd drawNovelKiteMark(const GfxRenderer& renderer, int left, int top, int height);
// Width of the kite drawn at `height` by drawNovelKiteMark.
int novelKiteMarkWidth(int height);
