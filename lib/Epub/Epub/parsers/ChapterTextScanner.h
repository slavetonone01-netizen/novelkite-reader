#pragma once

class Epub;

// Receives one chapter's visible text: exactly the text ChapterHtmlSlimParser counts toward
// visible-text offsets, in document order, without laying out pages.
class ChapterTextSink {
 public:
  virtual ~ChapterTextSink() = default;
  virtual void text(const char* utf8, int len) = 0;
  // A block element opened or closed (paragraph, heading, line break, cell).
  virtual void blockBreak() = 0;
  // Polled after each read; true ends the scan early.
  virtual bool stopRequested() = 0;
};

enum class ChapterScanStatus { Done, Stopped, Failed };

// Streams the spine item through expat in 2-4 KB reads: from the unzipped HTML cache when the
// reader already wrote it, else straight out of the zip. RAM use does not grow with the chapter.
ChapterScanStatus scanChapterText(const Epub& epub, int spineIndex, ChapterTextSink& sink);
