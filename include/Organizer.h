#pragma once
#include <vector>
#include <string>
#include "FileManager.h"

namespace sfo {

class Organizer {
public:
    // Moves every file in `files` into <rootPath>/<Category>/filename.
    // Updates each FileInfo's `path` and `category` in place to reflect
    // the new location. Returns the number of files successfully moved.
    int organize(std::vector<FileInfo>& files, const std::string& rootPath);

private:
    // If destination already has a file with this name, returns a free
    // name like "Resume (1).pdf", "Resume (2).pdf", ...
    static std::filesystem::path resolveCollision(const std::filesystem::path& dest);
};

} // namespace sfo
