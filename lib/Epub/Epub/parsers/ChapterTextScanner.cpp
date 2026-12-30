#include "ChapterTextScanner.h"

#include <HalStorage.h>
#include <Logging.h>
#include <Print.h>
#include <XmlParserUtils.h>
#include <expat.h>
#include <strings.h>

#include "Epub.h"
#include "Epub/Section.h"
#include "Epub/VisibleTextUtils.h"

namespace {

constexpr int FILE_READ_SIZE = 2048;
constexpr size_t ZIP_CHUNK_SIZE = 4096;

bool isBlockElement(const char* qName) {
  static constexpr const char* BLOCKS[] = {
      "p",  "div", "br", "h1",         "h2",  "h3", "h4",    "h5",      "h6",      "li",     "tr",         "td",
      "th", "dt",  "dd", "blockquote", "pre", "hr", "table", "section", "article", "figure", "figcaption", "aside"};
  const char* const name = xmlLocalName(qName);
  for (const char* block : BLOCKS) {
    if (strcasecmp(name, block) == 0) return true;
  }
  return false;
}

struct Scan {
  XML_Parser parser;
  ChapterTextSink& sink;
  VisibleTextUtils::Scope scope{};
  bool stopped = false;
};

void XMLCALL onStart(void* userData, const XML_Char* name, const XML_Char**) {
  auto& scan = *static_cast<Scan*>(userData);
  scan.scope.enterElement(name);
  if (scan.scope.counts() && isBlockElement(name)) scan.sink.blockBreak();
}

void XMLCALL onEnd(void* userData, const XML_Char* name) {
  auto& scan = *static_cast<Scan*>(userData);
  if (scan.scope.counts() && isBlockElement(name)) scan.sink.blockBreak();
  scan.scope.leaveElement(name);
}

void XMLCALL onText(void* userData, const XML_Char* text, const int len) {
  auto& scan = *static_cast<Scan*>(userData);
  if (scan.scope.counts()) scan.sink.text(text, len);
}

// Entities expat does not know (&nbsp; and friends) arrive here, as in ChapterHtmlSlimParser.
void XMLCALL onDefault(void* userData, const XML_Char* text, const int len) {
  const auto value = VisibleTextUtils::entityText(text, len);
  if (!value.empty()) onText(userData, value.data(), static_cast<int>(value.size()));
}

// Ends the read on a short write; Epub::readItemContentsToStream treats that as an early stop.
class ParserPrint final : public Print {
 public:
  explicit ParserPrint(Scan& scan) : scan(scan) {}

  size_t write(uint8_t c) override { return write(&c, 1); }
  size_t write(const uint8_t* buffer, const size_t size) override {
    if (ended) return 0;
    if (XML_Parse(scan.parser, reinterpret_cast<const char*>(buffer), static_cast<int>(size), XML_FALSE) !=
        XML_STATUS_OK) {
      ended = true;
      return 0;
    }
    if (scan.sink.stopRequested()) {
      scan.stopped = true;
      ended = true;
      return 0;
    }
    return size;
  }

  bool ended = false;

 private:
  Scan& scan;
};

}  // namespace

ChapterScanStatus scanChapterText(const Epub& epub, const int spineIndex, ChapterTextSink& sink) {
  XML_Parser parser = XML_ParserCreate(nullptr);
  if (!parser) {
    LOG_ERR("CTS", "OOM: XML parser");
    return ChapterScanStatus::Failed;
  }
  Scan scan{parser, sink};
  XML_SetUserData(parser, &scan);
  XML_SetElementHandler(parser, onStart, onEnd);
  XML_SetCharacterDataHandler(parser, onText);
  XML_SetDefaultHandlerExpand(parser, onDefault);

  bool read = false;
  HalFile file;
  // Most chapters of a book not yet read have no cache: check first, so each is not a failed open.
  const auto cachePath = Section::htmlCachePathFor(epub, spineIndex);
  if (Storage.exists(cachePath.c_str()) && Storage.openFileForRead("CTS", cachePath, file)) {
    read = true;
    while (file.available() > 0) {
      void* const buffer = XML_GetBuffer(parser, FILE_READ_SIZE);
      const int len = buffer ? static_cast<int>(file.read(buffer, FILE_READ_SIZE)) : 0;
      if (len <= 0) {
        read = false;
        break;
      }
      // A markup error ends the chapter where it stands, as the page layout does.
      if (XML_ParseBuffer(parser, len, file.available() == 0) != XML_STATUS_OK) break;
      if (sink.stopRequested()) {
        scan.stopped = true;
        break;
      }
    }
    file.close();
  } else {
    ParserPrint out(scan);
    read = epub.readItemContentsToStream(epub.getSpineItem(spineIndex).href, out, ZIP_CHUNK_SIZE,
                                         /*allowEarlyStop=*/true);
    if (read && !out.ended) XML_Parse(parser, nullptr, 0, XML_TRUE);
  }
  destroyXmlParser(parser);

  if (scan.stopped) return ChapterScanStatus::Stopped;
  if (!read) {
    LOG_ERR("CTS", "Could not read spine %d", spineIndex);
    return ChapterScanStatus::Failed;
  }
  return ChapterScanStatus::Done;
}
