#include "PhotoSyncPlan.h"

#include <strings.h>

#include <set>

std::string photosync::pathFor(const Remote& photo) {
  return std::string(photo.sleep ? "/sleep/" : "/Photos/") + photo.name + ".bmp";
}

std::vector<photosync::Step> photosync::plan(const std::vector<Remote>& remote,
                                             const std::map<std::string, std::string>& saved) {
  std::vector<Step> steps;
  steps.reserve(remote.size() + saved.size());
  std::set<std::string> wanted;
  for (const Remote& photo : remote) wanted.insert(photo.id);
  for (const auto& [id, path] : saved) {
    if (!wanted.count(id)) steps.push_back({Step::Remove, id, path, ""});
  }
  for (const Remote& photo : remote) {
    const std::string to = pathFor(photo);
    const auto have = saved.find(photo.id);
    if (have == saved.end()) {
      steps.push_back({Step::Download, photo.id, "", to});
    } else if (strcasecmp(have->second.c_str(), to.c_str()) != 0) {  // the card ignores case
      steps.push_back({Step::Move, photo.id, have->second, to});
    }
  }
  return steps;
}
