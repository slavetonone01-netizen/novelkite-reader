#pragma once

class GfxRenderer;

// The Reading Stats sleep screen: today's reading, the streak, the last 7 days as
// bars, words per minute, and the last book's progress and time left. Reads
// /.crosspoint/stats.bin once. Draws on a cleared portrait screen; doesn't refresh.
void drawReadingStatsSleep(const GfxRenderer& renderer);
