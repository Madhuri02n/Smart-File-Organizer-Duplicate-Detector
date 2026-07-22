#include "FileManager.h"
#include <algorithm>
#include <cctype>
#include <fstream>
#include <stdexcept>
#include <unordered_map>
#include <sstream>
#include <iomanip>
#include <iostream>

namespace fs = std::filesystem;

namespace sfo {

FileManager::FileManager(std::string rootPath) : rootPath_(std::move(rootPath)) {}

static std::string toLower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char c) { return std::tolower(c); });
    return s;
}

std::string FileManager::categorize(const std::string& extensionIn) {
    static const std::unordered_map<std::string, std::string> table = {
        {".pdf", "Documents"}, {".doc", "Documents"}, {".docx", "Documents"},
        {".txt", "Documents"}, {".rtf", "Documents"}, {".odt", "Documents"},
        {".xls", "Documents"}, {".xlsx", "Documents"}, {".ppt", "Documents"},
        {".pptx", "Documents"}, {".csv", "Documents"},

        {".jpg", "Images"}, {".jpeg", "Images"}, {".png", "Images"},
        {".gif", "Images"}, {".bmp", "Images"}, {".svg", "Images"},
        {".webp", "Images"}, {".heic", "Images"},

        {".mp4", "Videos"}, {".mov", "Videos"}, {".avi", "Videos"},
        {".mkv", "Videos"}, {".wmv", "Videos"}, {".flv", "Videos"},

        {".mp3", "Music"}, {".wav", "Music"}, {".flac", "Music"},
        {".aac", "Music"}, {".ogg", "Music"},

        {".zip", "Archives"}, {".rar", "Archives"}, {".7z", "Archives"},
        {".tar", "Archives"}, {".gz", "Archives"},

        {".exe", "Programs"}, {".msi", "Programs"}, {".dmg", "Programs"},
        {".apk", "Programs"}, {".sh", "Programs"},
    };

    std::string ext = toLower(extensionIn);
    auto it = table.find(ext);
    return it != table.end() ? it->second : "Others";
}

void FileManager::scan() {
    files_.clear();

    fs::path root(rootPath_);
    if (!fs::exists(root) || !fs::is_directory(root)) {
        throw std::runtime_error("Path does not exist or is not a directory: " + rootPath_);
    }

    // recursive_directory_iterator can throw on files we don't have permission
    // to read (e.g. system folders). We skip those instead of crashing.
    fs::recursive_directory_iterator it(
        root, fs::directory_options::skip_permission_denied);
    fs::recursive_directory_iterator end;

    for (; it != end; ++it) {
        try {
            if (!it->is_regular_file()) continue;

            FileInfo info;
            info.path = it->path().string();
            info.filename = it->path().filename().string();
            info.extension = toLower(it->path().extension().string());
            info.size = fs::file_size(it->path());
            info.category = categorize(info.extension);

            files_.push_back(std::move(info));
        } catch (const fs::filesystem_error& e) {
            // A file may vanish between iteration and file_size() (race,
            // broken symlink, etc). Log and keep going rather than abort.
            std::cerr << "  [skip] " << e.what() << "\n";
        }
    }
}

std::vector<FileInfo> FileManager::searchFiles(const std::string& keyword) const {
    std::string needle = toLower(keyword);
    std::vector<FileInfo> results;

    for (const auto& f : files_) {
        if (toLower(f.filename).find(needle) != std::string::npos) {
            results.push_back(f);
        }
    }
    return results;
}

std::vector<FileInfo> FileManager::getLargestFiles(int topN) const {
    std::vector<FileInfo> sorted = files_;
    std::sort(sorted.begin(), sorted.end(),
              [](const FileInfo& a, const FileInfo& b) { return a.size > b.size; });

    if (static_cast<int>(sorted.size()) > topN) {
        sorted.resize(topN);
    }
    return sorted;
}

std::string FileManager::computeFileHash(const fs::path& filePath) {
    // FNV-1a 64-bit, streamed in 64KB chunks so we never load a whole
    // multi-GB video into memory just to hash it.
    constexpr std::uint64_t FNV_OFFSET = 14695981039346656037ULL;
    constexpr std::uint64_t FNV_PRIME  = 1099511628211ULL;

    std::ifstream file(filePath, std::ios::binary);
    if (!file) {
        throw std::runtime_error("Cannot open file for hashing: " + filePath.string());
    }

    std::uint64_t hash = FNV_OFFSET;
    std::vector<char> buffer(65536);

    while (file.read(buffer.data(), buffer.size()) || file.gcount() > 0) {
        std::streamsize bytesRead = file.gcount();
        for (std::streamsize i = 0; i < bytesRead; ++i) {
            hash ^= static_cast<unsigned char>(buffer[i]);
            hash *= FNV_PRIME;
        }
    }

    std::ostringstream oss;
    oss << std::hex << std::setw(16) << std::setfill('0') << hash;
    return oss.str();
}

} // namespace sfo
