#pragma once

// In-memory card for the shelf store tests.

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace fake {

struct Node {
  bool directory = false;
  std::vector<uint8_t> bytes;
};

inline std::map<std::string, std::shared_ptr<Node>> files;
inline int failRead = -1;  // fail the n-th read from now (0 = next)
inline int failRename = -1;
inline unsigned renames = 0;
inline unsigned readOpens = 0;

inline bool fail(int& count) {
  if (count < 0) return false;
  if (count == 0) {
    count = -1;
    return true;
  }
  --count;
  return false;
}

inline void reset() {
  files.clear();
  failRead = -1;
  failRename = -1;
  renames = 0;
  readOpens = 0;
}

inline void put(const std::string& path, const std::string& text) {
  auto node = std::make_shared<Node>();
  node->bytes.assign(text.begin(), text.end());
  files[path] = node;
}

inline std::string text(const std::string& path) {
  const auto it = files.find(path);
  if (it == files.end()) return {};
  return std::string(it->second->bytes.begin(), it->second->bytes.end());
}

}  // namespace fake

class HalFile {
 public:
  std::shared_ptr<fake::Node> node;
  size_t pos = 0;

  explicit operator bool() const { return bool(node); }
  bool close() {
    node.reset();
    return true;
  }
  size_t position() const { return pos; }
  size_t fileSize() const { return node ? node->bytes.size() : 0; }
  bool seekSet(const size_t offset) {
    if (!node || offset > node->bytes.size()) return false;
    pos = offset;
    return true;
  }
  bool seekCur(const int64_t offset) { return seekSet(static_cast<size_t>(static_cast<int64_t>(pos) + offset)); }
  int read(void* out, size_t size) {
    if (!node || fake::fail(fake::failRead)) return -1;
    size = std::min(size, node->bytes.size() - std::min(pos, node->bytes.size()));
    if (size) std::memcpy(out, node->bytes.data() + pos, size);
    pos += size;
    return static_cast<int>(size);
  }
  size_t write(const uint8_t* data, const size_t size) {
    if (!node) return 0;
    node->bytes.resize(std::max(node->bytes.size(), pos + size));
    if (size) std::memcpy(node->bytes.data() + pos, data, size);
    pos += size;
    return size;
  }
  size_t write(const void* data, const size_t size) { return write(static_cast<const uint8_t*>(data), size); }
};

class HalStorage {
 public:
  static HalStorage& getInstance() {
    static HalStorage storage;
    return storage;
  }
  bool exists(const char* path) const { return fake::files.count(path) != 0; }
  bool mkdir(const char*) { return true; }
  bool openFileForRead(const char*, const char* path, HalFile& file) {
    fake::readOpens++;
    const auto it = fake::files.find(path);
    file = HalFile{};
    if (it == fake::files.end()) return false;
    file.node = it->second;
    return true;
  }
  bool openFileForWrite(const char*, const char* path, HalFile& file) {
    fake::put(path, "");
    file = HalFile{};
    file.node = fake::files[path];
    return true;
  }
  bool remove(const char* path) { return fake::files.erase(path) != 0; }
  bool rename(const char* from, const char* to) {
    if (fake::fail(fake::failRename) || !exists(from) || exists(to)) return false;
    fake::renames++;
    fake::files[to] = fake::files[from];
    fake::files.erase(from);
    return true;
  }
  bool replaceFile(const char* tmpPath, const char* path) {
    if (!exists(tmpPath) || fake::fail(fake::failRename)) return false;
    fake::files[path] = fake::files[tmpPath];
    fake::files.erase(tmpPath);
    return true;
  }
};

#define Storage HalStorage::getInstance()
