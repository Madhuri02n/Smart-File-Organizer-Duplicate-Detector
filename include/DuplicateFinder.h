#pragma once
#include <vector>
#include <cstdint>
#include "FileManager.h"

namespace sfo {

struct DuplicateGroup {
    std::string hash;
    std::vector<FileInfo> files; // 2+ files with identical content
};

class DuplicateFinder {
public:
    // Two-phase detection:
    //   1) group by file size (cheap, no disk reads)
    //   2) within each size group with >1 file, hash contents and
    //      group again by hash (expensive, but only runs on candidates)
    std::vector<DuplicateGroup> findDuplicates(const std::vector<FileInfo>& files);

    // Bytes that could be freed by keeping one copy per duplicate group
    // and deleting the rest.
    std::uintmax_t totalWastedSpace() const { return wastedSpace_; }
    int totalDuplicateFiles() const { return duplicateFileCount_; }

private:
    std::uintmax_t wastedSpace_ = 0;
    int duplicateFileCount_ = 0;
};

} // namespace sfo
