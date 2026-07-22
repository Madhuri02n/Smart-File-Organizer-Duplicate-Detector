#pragma once
#include <string>
#include <map>
#include <vector>
#include "FileManager.h"
#include "DuplicateFinder.h"

namespace sfo {

struct ReportData {
    std::string scannedPath;
    std::size_t totalFiles = 0;
    int duplicateFiles = 0;
    std::uintmax_t storageSaved = 0;   // bytes wasted by duplicates
    std::map<std::string, std::uintmax_t> categoryTotals; // category -> bytes
    std::vector<FileInfo> largestFiles;
    std::vector<DuplicateGroup> duplicateGroups;
};

class Report {
public:
    // Writes a human-readable report to outputPath (creates parent dirs).
    void generate(const ReportData& data, const std::string& outputPath) const;

private:
    static std::string formatSize(std::uintmax_t bytes);
};

} // namespace sfo
