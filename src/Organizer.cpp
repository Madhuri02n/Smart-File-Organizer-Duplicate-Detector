#include "Organizer.h"
#include <iostream>

namespace fs = std::filesystem;

namespace sfo {

fs::path Organizer::resolveCollision(const fs::path& dest) {
    if (!fs::exists(dest)) return dest;

    fs::path stem = dest.stem();
    fs::path ext = dest.extension();
    fs::path parent = dest.parent_path();

    int counter = 1;
    fs::path candidate;
    do {
        candidate = parent / (stem.string() + " (" + std::to_string(counter) + ")" + ext.string());
        ++counter;
    } while (fs::exists(candidate));

    return candidate;
}

int Organizer::organize(std::vector<FileInfo>& files, const std::string& rootPath) {
    fs::path root(rootPath);
    int movedCount = 0;

    for (auto& file : files) {
        try {
            fs::path categoryDir = root / file.category;
            fs::create_directories(categoryDir); // no-op if it already exists

            fs::path source(file.path);
            fs::path dest = resolveCollision(categoryDir / file.filename);

            std::error_code ec;
            fs::rename(source, dest, ec);

            if (ec) {
                // rename() fails across filesystems/devices -> fall back
                // to copy then remove the original.
                fs::copy_file(source, dest, fs::copy_options::overwrite_existing);
                fs::remove(source);
            }

            file.path = dest.string();
            file.filename = dest.filename().string();
            ++movedCount;

        } catch (const std::exception& e) {
            std::cerr << "  [skip] could not move " << file.path << ": " << e.what() << "\n";
        }
    }

    return movedCount;
}

} // namespace sfo
