#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>

#include "VerifiedDownloadPlan.h"

// One file from a NovelKite catalog (a dictionary, font or hyphenation file)
// downloaded so it can carry on across sleeps and is only ever used whole.
// The bytes go to <dest>.part, and the SHA-256 state is saved to <dest>.nkp
// every 256 KB, so a later call resumes with a Range request from the last
// checkpoint. Once the size and SHA-256 match, the part is renamed to <dest>.
namespace verified {

// Bad: the file can't match what the server said (size or checksum), so retrying the same version won't help.
enum class Got { Done, Stopped, Failed, Bad };

// Brings <dest> in line with a file of `size` bytes and this SHA-256. `stop`
// is asked while data arrives and while the client waits, so a deadline holds
// against a stalled server; Stopped when it ended the transfer. `got` grows
// by the bytes received this time.
Got download(const std::string& url, const std::string& dest, uint32_t size, const uint8_t sha[32],
             const std::string& username, const std::string& password, const std::function<bool()>& stop,
             size_t& got);

// Size of the file at path, or SIZE_MAX when there is none.
size_t fileSize(const std::string& path);

}  // namespace verified
