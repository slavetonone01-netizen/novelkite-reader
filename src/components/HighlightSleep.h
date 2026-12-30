#pragma once

#include "clippings/SleepHighlight.h"

class GfxRenderer;

// Picks a clipping for the Highlight sleep screen, random or latest as set in
// Settings. False when there is none yet.
bool pickSleepHighlight(sleepHighlight::Highlight& out);

// The Highlight sleep screen: the passage centred, then the book's title and
// author. Draws on a cleared screen; doesn't refresh.
void drawHighlightSleep(const GfxRenderer& renderer, const sleepHighlight::Highlight& highlight);
