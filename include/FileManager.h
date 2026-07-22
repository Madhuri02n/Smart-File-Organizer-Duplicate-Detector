#pragma once
#include <string>
#include <vector>
#include <cstdint>
#include <filesystem>

namespace sfo {

// One record per file discovered during a scan.
struct FileInfo {
    std::string path;       // full path on disk
    std::string filename;   // e.g. "Resume.pdf"
    std::string extension;  // e.g. ".pdf" (lowercase)
    std::uintmax_t size;    // bytes
    std::string category;   // "Documents", "Images", ...
};

class FileManager {
public:
    explicit FileManager(std::string rootPath);

    // Recursively scans rootPath_ and fills files_.
    // Throws std::runtime_error if the path doesn't exist / isn't a directory.
    void scan();

    const std::vector<FileInfo>& getFiles() const { return files_; }
    std::size_t fileCount() const { return files_.size(); }

    // Case-insensitive substring search on filename.
    std::vector<FileInfo> searchFiles(const std::string& keyword) const;

    // Top N files by size, descending.
    std::vector<FileInfo> getLargestFiles(int topN) const;

    // Maps an extension to a category folder name.
    static std::string categorize(const std::string& extension);

    // Content hash (FNV-1a, streamed in chunks) used for duplicate detection.
    // Two files with the same hash are (for practical purposes) identical.
    static std::string computeFileHash(const std::filesystem::path& filePath);

private:
    std::string rootPath_;
    std::vector<FileInfo> files_;
};

} // namespace sfo
