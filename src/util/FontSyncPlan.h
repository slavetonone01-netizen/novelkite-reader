#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

#include "network/VerifiedDownload.h"

// The parts of the NovelKite font download (FontSync.h) that need no network
// or card, kept apart so the host tests can check them.
namespace fontsync {

constexpr size_t MAX_FONTS = 6;
constexpr size_t MAX_FILES = 8;
constexpr size_t MAX_HYPH = 8;
constexpr uint32_t MAX_FILE_BYTES = 32 * 1024 * 1024;
// After this many size or checksum failures of one file or font version, it waits until it changes.
constexpr uint8_t MAX_FAILURES = 3;

struct RemoteFile {
  std::string name;
  uint32_t size = 0;
  uint8_t sha[32] = {};
};

struct RemoteFont {
  std::string id;
  std::string family;  // folder name on the card
  std::string version;
  std::vector<RemoteFile> files;
};

struct Answer {
  std::vector<RemoteFont> fonts;
  std::vector<RemoteFile> hyph;
};

// Parses the server's answer. False unless it is well formed and has a
// "fonts" array (empty when none are chosen): a reply without one must not
// read as "remove every font".
bool parseAnswer(const std::string& json, Answer& out);

struct Failure {
  std::string key;  // "h:<name>:<sha prefix>" or "f:<id>:<version>"
  uint8_t count = 0;
};

struct Hooks {
  std::function<bool()> stop;                              // true once this sleep's downloads must end
  std::function<verified::Got(const RemoteFile&)> hyph;    // one hyphenation file
  std::function<verified::Got(const RemoteFont&)> font;    // one whole font
};

// Hyphenation files first, then the fonts. A file or font that fails is
// skipped and the rest still get their turn; Bad ones are counted per key and
// skipped once they reach MAX_FAILURES. Only Stopped ends the run early, and
// is returned; otherwise Done. Counts for keys no longer offered are dropped.
verified::Got runAll(const Answer& answer, std::vector<Failure>& failures, const Hooks& hooks);

}  // namespace fontsync
