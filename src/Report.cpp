#include "Report.h"
#include <fstream>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <filesystem>

namespace fs = std::filesystem;

namespace sfo {

std::string Report::formatSize(std::uintmax_t bytes) {
    const char* units[] = {"B", "KB", "MB", "GB", "TB"};
    double size = static_cast<double>(bytes);
    int unitIndex = 0;

    while (size >= 1024.0 && unitIndex < 4) {
        size /= 1024.0;
        ++unitIndex;
    }

    std::ostringstream oss;
    oss << std::fixed << std::setprecision(2) << size << " " << units[unitIndex];
    return oss.str();
}

void Report::generate(const ReportData& data, const std::string& outputPath) const {
    fs::path out(outputPath);
    if (out.has_parent_path()) {
        fs::create_directories(out.parent_path());
    }

    std::ofstream file(out);
    if (!file) {
        throw std::runtime_error("Could not create report file: " + outputPath);
    }

    file << "========================================\n";
    file << "     SMART FILE ORGANIZER - CLEANUP REPORT\n";
    file << "========================================\n\n";
    file << "Scanned Folder : " << data.scannedPath << "\n";
    file << "Total Files    : " << data.totalFiles << "\n";
    file << "Duplicates     : " << data.duplicateFiles << "\n";
    file << "Storage Saved  : " << formatSize(data.storageSaved) << "\n\n";

    file << "---- Storage by Category ----\n";
    for (const auto& [category, bytes] : data.categoryTotals) {
        file << "  " << std::left << std::setw(12) << category
             << formatSize(bytes) << "\n";
    }

    file << "\n---- Largest Files ----\n";
    for (const auto& f : data.largestFiles) {
        file << "  " << std::left << std::setw(40) << f.filename
             << formatSize(f.size) << "\n";
    }

    file << "\n---- Duplicate Groups ----\n";
    if (data.duplicateGroups.empty()) {
        file << "  None found.\n";
    } else {
        int groupNum = 1;
        for (const auto& group : data.duplicateGroups) {
            file << "  Group " << groupNum++ << ":\n";
            for (const auto& f : group.files) {
                file << "    - " << f.path << " (" << formatSize(f.size) << ")\n";
            }
        }
    }

    file << "\n========================================\n";
}

} // namespace sfo
