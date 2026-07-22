#include "DuplicateFinder.h"
#include <unordered_map>
#include <iostream>

namespace sfo {

std::vector<DuplicateGroup> DuplicateFinder::findDuplicates(const std::vector<FileInfo>& files) {
    wastedSpace_ = 0;
    duplicateFileCount_ = 0;

    // Phase 1: bucket by size.
    std::unordered_map<std::uintmax_t, std::vector<const FileInfo*>> bySize;
    for (const auto& f : files) {
        bySize[f.size].push_back(&f);
    }

    // Phase 2: only hash within buckets that have >1 candidate.
    std::unordered_map<std::string, std::vector<FileInfo>> byHash;
    for (const auto& [size, group] : bySize) {
        if (group.size() < 2) continue; // unique size -> can't be a duplicate

        for (const FileInfo* f : group) {
            try {
                std::string hash = FileManager::computeFileHash(f->path);
                byHash[hash].push_back(*f);
            } catch (const std::exception& e) {
                std::cerr << "  [skip] could not hash " << f->path << ": " << e.what() << "\n";
            }
        }
    }

    // Phase 3: any hash bucket with >1 file is a real duplicate group.
    std::vector<DuplicateGroup> result;
    for (auto& [hash, group] : byHash) {
        if (group.size() < 2) continue;

        wastedSpace_ += group[0].size * (group.size() - 1);
        duplicateFileCount_ += static_cast<int>(group.size()) - 1; // keep 1 original

        result.push_back(DuplicateGroup{hash, std::move(group)});
    }

    return result;
}

} // namespace sfo
