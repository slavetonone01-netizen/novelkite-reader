#pragma once

#include <map>
#include <string>
#include <vector>

// What the reader must do to match the photo list on the account page. Works
// from the saved list only; PhotoSync handles missing files and name clashes.
namespace photosync {

struct Remote {
  std::string id;
  std::string name;  // file name without ".bmp"
  bool sleep = false;
};

struct Step {
  enum Kind { Remove, Move, Download };
  Kind kind;
  std::string id;
  std::string from;  // the current file (Remove, Move)
  std::string to;    // where the photo belongs (Move, Download)
};

// "/sleep/Name.bmp" for sleep screen photos, "/Photos/Name.bmp" for the rest.
std::string pathFor(const Remote& photo);

// Steps in order: removals first, so moves and downloads can reuse their names.
// `saved` maps each photo id the reader has to the file it saved it as.
std::vector<Step> plan(const std::vector<Remote>& remote, const std::map<std::string, std::string>& saved);

}  // namespace photosync
