#include "VerifiedDownload.h"

#include <HalStorage.h>
#include <Logging.h>

#include <cstring>

#include "HttpDownloader.h"
#include "util/StorageUse.h"

namespace {
// A file's hash state is saved this often, so a reset loses at most this much.
constexpr size_t CHECKPOINT_BYTES = 256 * 1024;
constexpr uint32_t CHECKPOINT_MAGIC = 0x31444b4e;  // "NKD1"

bool loadCheckpoint(const std::string& path, verified::Sha256& sha) {
  HalFile file;
  if (!Storage.exists(path.c_str()) || !Storage.openFileForRead("VDL", path, file)) return false;
  uint32_t magic = 0;
  const bool ok = file.read(&magic, sizeof(magic)) == static_cast<int>(sizeof(magic)) && magic == CHECKPOINT_MAGIC &&
                  file.read(&sha, sizeof(sha)) == static_cast<int>(sizeof(sha));
  file.close();
  return ok;
}

void saveCheckpoint(const std::string& path, const verified::Sha256& sha) {
  HalFile file;
  if (!Storage.openFileForWrite("VDL", path, file)) return;
  file.write(&CHECKPOINT_MAGIC, sizeof(CHECKPOINT_MAGIC));
  file.write(&sha, sizeof(sha));
  file.close();
}
}  // namespace

size_t verified::fileSize(const std::string& path) {
  HalFile file;
  if (!Storage.exists(path.c_str()) || !Storage.openFileForRead("VDL", path, file)) return SIZE_MAX;
  const size_t size = file.fileSize();
  file.close();
  return size;
}

verified::Got verified::download(const std::string& url, const std::string& dest, const uint32_t size,
                                 const uint8_t sha256[32], const std::string& username, const std::string& password,
                                 const std::function<bool()>& stop, size_t& got) {
  const char* name = dest.c_str() + dest.rfind('/') + 1;
  const size_t have = fileSize(dest);
  if (have == size) return Got::Done;  // only ever renamed after its hash matched
  if (have != SIZE_MAX) Storage.remove(dest.c_str());
  const std::string part = dest + ".part";
  const std::string checkpoint = dest + ".nkp";

  Sha256 sha;
  const bool saved = loadCheckpoint(checkpoint, sha);
  HalFile file = Storage.open(part.c_str(), O_RDWR | O_CREAT);
  if (!file) {
    LOG_ERR("VDL", "Can't open %s", part.c_str());
    return Got::Failed;
  }
  size_t at = resumeOffset(file.fileSize(), saved, sha.bytes);
  if (at > size) at = 0;
  if (at == 0) sha.begin();
  if ((file.fileSize() != at && !file.truncate(at)) || !file.seekSet(at)) {
    LOG_ERR("VDL", "Can't resume %s", part.c_str());
    file.close();
    return Got::Failed;
  }

  if (at < size) {
    const size_t from = at;
    size_t sinceCheckpoint = 0;
    bool tooBig = false;
    bool stopped = false;
    const auto onData = [&](const uint8_t* data, const size_t len) {
      if (len > size - at) {
        tooBig = true;
        return false;
      }
      if (file.write(data, len) != len) return false;
      sha.update(data, len);
      at += len;
      sinceCheckpoint += len;
      if (sinceCheckpoint >= CHECKPOINT_BYTES) {
        file.flush();
        saveCheckpoint(checkpoint, sha);
        sinceCheckpoint = 0;
      }
      return true;
    };
    const auto deadline = [&] {
      stopped = stopped || stop();
      return stopped;
    };
    // A server that ignores Range would send the whole file again every sleep and never finish: stop instead.
    bool rangeIgnored = false;
    const auto onRestart = [&] {
      if (from > 0) {
        rangeIgnored = true;
        return false;
      }
      at = 0;
      sha.begin();
      return file.truncate(0) && file.seekSet(0);
    };
    const auto result = HttpDownloader::fetchFrom(url, at, onData, onRestart, deadline, username, password);
    file.flush();
    got += at > from ? at - from : 0;
    if (tooBig) {
      file.close();
      Storage.remove(part.c_str());
      Storage.remove(checkpoint.c_str());
      LOG_ERR("VDL", "%s is bigger than the server said", name);
      return Got::Bad;
    }
    saveCheckpoint(checkpoint, sha);
    if (rangeIgnored) {
      // Start over next time without Range, so a file that fits one sleep can still finish.
      file.close();
      Storage.remove(part.c_str());
      Storage.remove(checkpoint.c_str());
      LOG_ERR("VDL", "The server ignored the resume request for %s", name);
      return Got::Failed;
    }
    if (result != HttpDownloader::OK && at < size) {
      file.close();
      if (stopped) return Got::Stopped;
      LOG_ERR("VDL", "%s stopped at %u of %u bytes (%d)", name, static_cast<unsigned>(at),
              static_cast<unsigned>(size), static_cast<int>(result));
      return Got::Failed;
    }
  }
  file.close();

  Sha256 check = sha;
  uint8_t digest[32];
  check.finish(digest);
  if (at != size || memcmp(digest, sha256, sizeof(digest)) != 0) {
    Storage.remove(part.c_str());
    Storage.remove(checkpoint.c_str());
    LOG_ERR("VDL", "%s does not match its checksum; downloading it again later", name);
    return Got::Bad;
  }
  if (!Storage.rename(part.c_str(), dest.c_str())) {
    LOG_ERR("VDL", "Can't rename %s", part.c_str());
    return Got::Failed;
  }
  Storage.remove(checkpoint.c_str());
  storage_use::markChanged();
  return Got::Done;
}
