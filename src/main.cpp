#include <iostream>
#include <iomanip>
#include <string>
#include <map>
#include <limits>

#include "FileManager.h"
#include "DuplicateFinder.h"
#include "Organizer.h"
#include "Report.h"

using namespace sfo;

static std::string formatSize(std::uintmax_t bytes) {
    const char* units[] = {"B", "KB", "MB", "GB", "TB"};
    double size = static_cast<double>(bytes);
    int i = 0;
    while (size >= 1024.0 && i < 4) { size /= 1024.0; ++i; }
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(2) << size << " " << units[i];
    return oss.str();
}

static void printMenu() {
    std::cout << "\n==== Smart File Organizer ====\n"
              << "1. Scan Folder\n"
              << "2. Organize Files\n"
              << "3. Find Duplicates\n"
              << "4. Storage Analyzer\n"
              << "5. Largest Files\n"
              << "6. Search Files\n"
              << "7. Generate Cleanup Report\n"
              << "0. Exit\n"
              << "Choose an option: ";
}

int main() {
    FileManager manager(""); // real root set on first scan
    std::string currentPath;
    bool hasScanned = false;

    // Cache the most recent duplicate scan so option 7 doesn't force a rescan.
    std::vector<DuplicateGroup> lastDuplicates;
    DuplicateFinder dupFinder;

    int choice = -1;
    while (choice != 0) {
        printMenu();
        if (!(std::cin >> choice)) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            std::cout << "Invalid input, please enter a number.\n";
            continue;
        }

        try {
            switch (choice) {
                case 1: { // Scan Folder
                    std::cout << "Enter folder path to scan: ";
                    std::cin >> std::ws;
                    std::getline(std::cin, currentPath);

                    manager = FileManager(currentPath);
                    std::cout << "\nScanning...\n";
                    manager.scan();
                    hasScanned = true;

                    std::cout << "\u2713 " << manager.fileCount() << " Files Found\n";
                    std::cout << "\u2713 Scan Completed\n";
                    break;
                }

                case 2: { // Organize Files
                    if (!hasScanned) { std::cout << "Scan a folder first (option 1).\n"; break; }
                    std::vector<FileInfo> files = manager.getFiles();
                    Organizer organizer;
                    int moved = organizer.organize(files, currentPath);
                    std::cout << "\u2713 " << moved << " files organized into category folders.\n";
                    // Re-scan so subsequent options see the new locations.
                    manager.scan();
                    break;
                }

                case 3: { // Find Duplicates
                    if (!hasScanned) { std::cout << "Scan a folder first (option 1).\n"; break; }
                    std::cout << "\nSearching for duplicates...\n";
                    lastDuplicates = dupFinder.findDuplicates(manager.getFiles());

                    if (lastDuplicates.empty()) {
                        std::cout << "No duplicate files found.\n";
                    } else {
                        std::cout << "\nDuplicate Files Found\n";
                        for (const auto& group : lastDuplicates) {
                            for (const auto& f : group.files) {
                                std::cout << "  " << f.filename << "  (" << f.path << ")\n";
                            }
                            std::cout << "  ----\n";
                        }
                        std::cout << "Total wasted space: "
                                  << formatSize(dupFinder.totalWastedSpace()) << "\n";
                    }
                    break;
                }

                case 4: { // Storage Analyzer
                    if (!hasScanned) { std::cout << "Scan a folder first (option 1).\n"; break; }
                    std::map<std::string, std::uintmax_t> totals;
                    for (const auto& f : manager.getFiles()) totals[f.category] += f.size;

                    std::cout << "\n---- Storage by Category ----\n";
                    for (const auto& [cat, bytes] : totals) {
                        std::cout << "  " << std::left << std::setw(12) << cat
                                  << formatSize(bytes) << "\n";
                    }
                    break;
                }

                case 5: { // Largest Files
                    if (!hasScanned) { std::cout << "Scan a folder first (option 1).\n"; break; }
                    std::cout << "How many top files? ";
                    int n; std::cin >> n;
                    auto largest = manager.getLargestFiles(n);

                    std::cout << "\n---- Largest Files ----\n";
                    for (const auto& f : largest) {
                        std::cout << "  " << f.filename << "  " << formatSize(f.size) << "\n";
                    }
                    break;
                }

                case 6: { // Search Files
                    if (!hasScanned) { std::cout << "Scan a folder first (option 1).\n"; break; }
                    std::cout << "Search: ";
                    std::string keyword; std::cin >> keyword;
                    auto results = manager.searchFiles(keyword);

                    std::cout << "\nResults:\n";
                    if (results.empty()) std::cout << "  No matches found.\n";
                    for (const auto& f : results) std::cout << "  " << f.filename << "\n";
                    break;
                }

                case 7: { // Cleanup Report
                    if (!hasScanned) { std::cout << "Scan a folder first (option 1).\n"; break; }

                    if (lastDuplicates.empty()) {
                        lastDuplicates = dupFinder.findDuplicates(manager.getFiles());
                    }

                    ReportData data;
                    data.scannedPath = currentPath;
                    data.totalFiles = manager.fileCount();
                    data.duplicateFiles = dupFinder.totalDuplicateFiles();
                    data.storageSaved = dupFinder.totalWastedSpace();
                    data.largestFiles = manager.getLargestFiles(5);
                    data.duplicateGroups = lastDuplicates;
                    for (const auto& f : manager.getFiles()) data.categoryTotals[f.category] += f.size;

                    Report report;
                    std::string outPath = "reports/CleanupReport.txt";
                    report.generate(data, outPath);
                    std::cout << "\u2713 Report written to " << outPath << "\n";
                    break;
                }

                case 0:
                    std::cout << "Goodbye!\n";
                    break;

                default:
                    std::cout << "Unknown option.\n";
            }
        } catch (const std::exception& e) {
            std::cout << "Error: " << e.what() << "\n";
        }
    }

    return 0;
}
