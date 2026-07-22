# Smart File Organizer & Duplicate Detector

A C++17 desktop utility that scans a folder, organizes files by type,
finds true duplicates by content (not filename), analyzes storage usage,
and writes a cleanup report.

## Build

Requires a C++17 compiler (g++ 9+/clang 10+, tested with g++13).

```bash
g++ -std=c++17 -Wall -Iinclude src/*.cpp -o organizer
```

## Run

```bash
./organizer
```

Then follow the on-screen menu. Try it on `sample_data/` first — it
contains genuine duplicates (identical content, different names) so
you can see duplicate detection work without touching your real files.

```
1. Scan Folder            -> point it at sample_data (or any folder)
3. Find Duplicates        -> see Resume.pdf / Resume (1).pdf flagged
4. Storage Analyzer       -> per-category totals
7. Generate Cleanup Report -> writes reports/CleanupReport.txt
2. Organize Files         -> ONLY run this on a folder you don't mind
                              reorganized — it moves files for real
```

## Architecture

| Module            | Responsibility                                              |
|--------------------|--------------------------------------------------------------|
| `FileManager`      | Scans a folder recursively, builds `FileInfo` records, hashes file content, searches/sorts |
| `DuplicateFinder`  | Groups files by size then by content hash to find true duplicates |
| `Organizer`        | Moves files into category folders, resolving name collisions |
| `Report`           | Formats scan/duplicate/storage stats into `CleanupReport.txt` |
| `main.cpp`         | Menu loop that wires the above together                     |

### Why duplicates are detected by content, not by name

`Resume.pdf` and `Resume (1).pdf` are flagged as duplicates because
their bytes are identical. `Resume_Final.pdf` is *not* flagged, even
though the name is similar, because its content differs. Detection is:

1. Group files by size (free — already known from the scan).
2. Only hash files that share a size with at least one other file
   (avoids hashing every file in a large folder).
3. Files whose hash also matches are true duplicates.

Hashing uses FNV-1a, streamed in 64KB chunks so a multi-GB video is
never fully loaded into memory just to check it.

### C++ concepts used

- **Classes/objects/constructors** — `FileManager`, `Organizer`, `DuplicateFinder`, `Report`
- **STL** — `std::vector<FileInfo>`, `std::unordered_map` for hash grouping, `std::map` for sorted category totals, `std::string` throughout
- **`std::filesystem`** — recursive scanning, `create_directories`, `rename`, `copy_file`, `file_size`
- **Exception handling** — `try/catch` around every filesystem operation that can fail (permissions, missing paths, races), `std::runtime_error` for invalid input
- **Modular design** — each class only depends on `FileInfo`, so you could swap the CLI in `main.cpp` for a GUI without touching the other four files

## Folder structure

```
SmartFileOrganizer/
├── src/            FileManager.cpp, DuplicateFinder.cpp, Organizer.cpp, Report.cpp, main.cpp
├── include/        matching .h headers
├── reports/         CleanupReport.txt gets written here
├── sample_data/     test files with real duplicates baked in
└── README.md
```
