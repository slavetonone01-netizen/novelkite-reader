#include "ShelfFormat.h"

#include <cstdio>

namespace shelves {
namespace {

void appendJsonString(std::string_view text, std::string& out) {
  out.push_back('"');
  for (const char c : text) {
    const auto byte = static_cast<unsigned char>(c);
    if (c == '"' || c == '\\') {
      out.push_back('\\');
      out.push_back(c);
    } else if (byte < 0x20) {
      char escaped[8];
      snprintf(escaped, sizeof(escaped), "\\u%04x", byte);
      out += escaped;
    } else {
      out.push_back(c);
    }
  }
  out.push_back('"');
}

void appendCodepoint(uint32_t cp, std::string& out) {
  if (cp < 0x80) {
    out.push_back(static_cast<char>(cp));
  } else if (cp < 0x800) {
    out.push_back(static_cast<char>(0xC0 | (cp >> 6)));
    out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
  } else if (cp < 0x10000) {
    out.push_back(static_cast<char>(0xE0 | (cp >> 12)));
    out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
    out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
  } else {
    out.push_back(static_cast<char>(0xF0 | (cp >> 18)));
    out.push_back(static_cast<char>(0x80 | ((cp >> 12) & 0x3F)));
    out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
    out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
  }
}

// Minimal reader for one flat JSON object. Nested values are skipped, so a
// later version can add arrays (for example named shelves) without breaking
// this parser.
class Reader {
 public:
  explicit Reader(std::string_view text) : s(text) {}

  void skipSpace() {
    while (pos < s.size() && (s[pos] == ' ' || s[pos] == '\t' || s[pos] == '\r' || s[pos] == '\n')) pos++;
  }
  bool consume(const char c) {
    skipSpace();
    if (pos >= s.size() || s[pos] != c) return false;
    pos++;
    return true;
  }
  bool atEnd() {
    skipSpace();
    return pos >= s.size();
  }
  char peek() {
    skipSpace();
    return pos < s.size() ? s[pos] : '\0';
  }

  bool readHex4(uint32_t& out) {
    if (pos + 4 > s.size()) return false;
    out = 0;
    for (int i = 0; i < 4; i++) {
      const char c = s[pos++];
      out <<= 4;
      if (c >= '0' && c <= '9') {
        out |= static_cast<uint32_t>(c - '0');
      } else if (c >= 'a' && c <= 'f') {
        out |= static_cast<uint32_t>(c - 'a' + 10);
      } else if (c >= 'A' && c <= 'F') {
        out |= static_cast<uint32_t>(c - 'A' + 10);
      } else {
        return false;
      }
    }
    return true;
  }

  bool readString(std::string& out) {
    out.clear();
    if (!consume('"')) return false;
    while (pos < s.size()) {
      const char c = s[pos++];
      if (c == '"') return true;
      if (static_cast<unsigned char>(c) < 0x20) return false;
      if (c != '\\') {
        out.push_back(c);
        continue;
      }
      if (pos >= s.size()) return false;
      const char e = s[pos++];
      switch (e) {
        case '"':
        case '\\':
        case '/':
          out.push_back(e);
          break;
        case 'b':
          out.push_back('\b');
          break;
        case 'f':
          out.push_back('\f');
          break;
        case 'n':
          out.push_back('\n');
          break;
        case 'r':
          out.push_back('\r');
          break;
        case 't':
          out.push_back('\t');
          break;
        case 'u': {
          uint32_t cp = 0;
          if (!readHex4(cp)) return false;
          if (cp >= 0xD800 && cp <= 0xDBFF) {
            uint32_t low = 0;
            if (pos + 2 > s.size() || s[pos] != '\\' || s[pos + 1] != 'u') return false;
            pos += 2;
            if (!readHex4(low) || low < 0xDC00 || low > 0xDFFF) return false;
            cp = 0x10000 + ((cp - 0xD800) << 10) + (low - 0xDC00);
          } else if (cp >= 0xDC00 && cp <= 0xDFFF) {
            return false;
          }
          appendCodepoint(cp, out);
          break;
        }
        default:
          return false;
      }
    }
    return false;
  }

  bool readInteger(int64_t& out) {
    skipSpace();
    bool negative = false;
    if (pos < s.size() && s[pos] == '-') {
      negative = true;
      pos++;
    }
    if (pos >= s.size() || s[pos] < '0' || s[pos] > '9') return false;
    uint64_t value = 0;
    while (pos < s.size() && s[pos] >= '0' && s[pos] <= '9') {
      if (value > (UINT64_MAX - 9) / 10) return false;
      value = value * 10 + static_cast<uint64_t>(s[pos++] - '0');
    }
    // A fraction or exponent is not an integer field.
    if (pos < s.size() && (s[pos] == '.' || s[pos] == 'e' || s[pos] == 'E')) return false;
    if (value > static_cast<uint64_t>(INT64_MAX)) return false;
    out = negative ? -static_cast<int64_t>(value) : static_cast<int64_t>(value);
    return true;
  }

  bool readBool(bool& out) {
    skipSpace();
    if (s.substr(pos, 4) == "true") {
      pos += 4;
      out = true;
      return true;
    }
    if (s.substr(pos, 5) == "false") {
      pos += 5;
      out = false;
      return true;
    }
    return false;
  }

  // Skips any JSON value, including nested arrays and objects.
  bool skipValue() {
    skipSpace();
    if (pos >= s.size()) return false;
    const char c = s[pos];
    if (c == '"') {
      std::string ignored;
      return readString(ignored);
    }
    if (c == '{' || c == '[') {
      int depth = 0;
      while (pos < s.size()) {
        const char d = s[pos];
        if (d == '"') {
          std::string ignored;
          if (!readString(ignored)) return false;
          continue;
        }
        pos++;
        if (d == '{' || d == '[') depth++;
        if (d == '}' || d == ']') {
          if (--depth == 0) return true;
        }
      }
      return false;
    }
    // Number, true, false or null.
    const size_t start = pos;
    while (pos < s.size() && s[pos] != ',' && s[pos] != '}' && s[pos] != ']' && s[pos] != ' ' && s[pos] != '\t') {
      pos++;
    }
    return pos > start;
  }

 private:
  std::string_view s;
  size_t pos = 0;
};

// Walks the members of one object, calling onMember(key, reader) for each.
template <typename OnMember>
bool readObject(std::string_view line, OnMember&& onMember) {
  Reader reader(line);
  if (!reader.consume('{')) return false;
  if (reader.peek() == '}') {
    reader.consume('}');
    return reader.atEnd();
  }
  std::string key;
  while (true) {
    if (!reader.readString(key) || !reader.consume(':')) return false;
    if (!onMember(key, reader)) return false;
    if (reader.consume(',')) continue;
    if (!reader.consume('}')) return false;
    return reader.atEnd();
  }
}

}  // namespace

const char* statusName(const ReadStatus status) {
  switch (status) {
    case ReadStatus::WantToRead:
      return "want";
    case ReadStatus::Reading:
      return "reading";
    case ReadStatus::Finished:
      return "finished";
    case ReadStatus::None:
    default:
      return "none";
  }
}

bool statusFromName(const std::string_view name, ReadStatus& out) {
  if (name == "none") {
    out = ReadStatus::None;
  } else if (name == "want") {
    out = ReadStatus::WantToRead;
  } else if (name == "reading") {
    out = ReadStatus::Reading;
  } else if (name == "finished") {
    out = ReadStatus::Finished;
  } else {
    return false;
  }
  return true;
}

void formatHeader(std::string& out) {
  out.clear();
  out += "{\"format\":";
  appendJsonString(SHELF_FORMAT_NAME, out);
  out += ",\"version\":";
  out += std::to_string(SHELF_FORMAT_VERSION);
  out.push_back('}');
}

bool parseHeader(const std::string_view line, int& version) {
  bool named = false;
  int64_t parsedVersion = -1;
  std::string value;
  const bool ok = readObject(line, [&](const std::string& key, Reader& reader) {
    if (key == "format") {
      if (!reader.readString(value)) return false;
      named = value == SHELF_FORMAT_NAME;
      return true;
    }
    if (key == "version") return reader.readInteger(parsedVersion);
    return reader.skipValue();
  });
  if (!ok || !named || parsedVersion < 0 || parsedVersion > INT32_MAX) return false;
  version = static_cast<int>(parsedVersion);
  return true;
}

void formatEntry(const ShelfEntry& entry, std::string& out) {
  out += "{\"path\":";
  appendJsonString(entry.path, out);
  out += ",\"size\":";
  out += std::to_string(entry.size);
  if (!entry.doc.empty()) {
    out += ",\"doc\":";
    appendJsonString(entry.doc, out);
  }
  if (entry.docSize != 0) {
    out += ",\"docSize\":";
    out += std::to_string(entry.docSize);
  }
  out += ",\"status\":";
  appendJsonString(statusName(entry.status), out);
  out += ",\"statusUpdated\":";
  out += std::to_string(entry.statusUpdated);
  out += ",\"favorite\":";
  out += entry.favorite ? "true" : "false";
  out += ",\"favoriteUpdated\":";
  out += std::to_string(entry.favoriteUpdated);
  if (entry.missing) out += ",\"missing\":true";
  out.push_back('}');
}

bool parseEntry(const std::string_view line, ShelfEntry& out) {
  out = ShelfEntry{};
  bool havePath = false;
  std::string value;
  int64_t legacyUpdated = 0;
  const bool ok = readObject(line, [&](const std::string& key, Reader& reader) {
    if (key == "path") {
      havePath = reader.readString(out.path);
      return havePath;
    }
    if (key == "size" || key == "docSize") {
      int64_t size = 0;
      if (!reader.readInteger(size)) return false;
      (key == "size" ? out.size : out.docSize) = size >= 0 && size <= UINT32_MAX ? static_cast<uint32_t>(size) : 0;
      return true;
    }
    if (key == "status") {
      if (!reader.readString(value)) return false;
      // A status from a newer version reads as none rather than failing the line.
      if (!statusFromName(value, out.status)) out.status = ReadStatus::None;
      return true;
    }
    if (key == "doc") return reader.readString(out.doc);
    if (key == "favorite") return reader.readBool(out.favorite);
    if (key == "statusUpdated") return reader.readInteger(out.statusUpdated);
    if (key == "favoriteUpdated") return reader.readInteger(out.favoriteUpdated);
    if (key == "missing") return reader.readBool(out.missing);
    // Early development files had one timestamp for both fields.
    if (key == "updated") return reader.readInteger(legacyUpdated);
    return reader.skipValue();
  });
  if (out.statusUpdated == 0) out.statusUpdated = legacyUpdated;
  if (out.favoriteUpdated == 0) out.favoriteUpdated = legacyUpdated;
  return ok && havePath && !out.path.empty();
}

ShelfEntry mergeEntries(const ShelfEntry& primary, const ShelfEntry& other) {
  ShelfEntry merged = primary;
  if (merged.size == 0) merged.size = other.size;
  if (merged.doc.empty() && merged.docSize == 0) {
    merged.doc = other.doc;
    merged.docSize = other.docSize;
  }
  merged.missing = false;
  if (other.statusUpdated > primary.statusUpdated) {
    merged.status = other.status;
    merged.statusUpdated = other.statusUpdated;
  }
  if (other.favoriteUpdated > primary.favoriteUpdated) {
    merged.favorite = other.favorite;
    merged.favoriteUpdated = other.favoriteUpdated;
  }
  return merged;
}

bool pathHasPrefix(const std::string_view path, const std::string_view prefix) {
  if (prefix.empty() || path.size() < prefix.size() || path.substr(0, prefix.size()) != prefix) return false;
  return path.size() == prefix.size() || path[prefix.size()] == '/' || prefix.back() == '/';
}

}  // namespace shelves
