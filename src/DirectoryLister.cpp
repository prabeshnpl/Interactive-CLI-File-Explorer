#include "DirectoryLister.h"
#include "FileMetadata.h"
#include <iostream>
#include <algorithm>
#include <iomanip>

std::vector<fs::directory_entry> DirectoryLister::collectSortedEntries(const fs::path& dirPath) {
    std::vector<fs::directory_entry> entries;
    std::error_code ec;

    for (auto it = fs::directory_iterator(dirPath, fs::directory_options::skip_permission_denied, ec);
         it != fs::directory_iterator() && !ec; ++it) {
        entries.push_back(*it);
    }

    // Sort: directories before files, then alphabetically within each group.
    // (std::sort with a custom comparator -- a standard-library search/sort
    // algorithm application, same family as the recursive search below.)
    std::sort(entries.begin(), entries.end(),
        [](const fs::directory_entry& a, const fs::directory_entry& b) {
            bool aIsDir = a.is_directory();
            bool bIsDir = b.is_directory();
            if (aIsDir != bIsDir) return aIsDir > bIsDir; // dirs first
            return a.path().filename().string() < b.path().filename().string();
        });

    return entries;
}

bool DirectoryLister::list(const fs::path& dirPath, bool longFormat) {
    std::error_code ec;
    if (!fs::exists(dirPath, ec) || ec) {
        std::cout << "ls: no such path: " << dirPath.string() << "\n";
        return false;
    }
    if (!fs::is_directory(dirPath, ec) || ec) {
        std::cout << "ls: not a directory: " << dirPath.string() << "\n";
        return false;
    }

    auto entries = collectSortedEntries(dirPath);

    if (entries.empty()) {
        std::cout << "(empty directory)\n";
        return true;
    }

    if (!longFormat) {
        for (const auto& entry : entries) {
            std::string name = entry.path().filename().string();
            std::cout << (entry.is_directory() ? name + "/" : name) << "\n";
        }
        return true;
    }

    // Long format: TYPE  SIZE  MODIFIED  NAME
    std::cout << std::left
               << std::setw(6)  << "TYPE"
               << std::setw(12) << "SIZE"
               << std::setw(21) << "MODIFIED"
               << "NAME\n";
    std::cout << std::string(60, '-') << "\n";

    for (const auto& entry : entries) {
        std::string type = entry.is_directory() ? "DIR" : "FILE";
        std::string size = entry.is_regular_file()
            ? FileMetadata::formatSize(entry.file_size(ec))
            : "-";
        std::string modified = FileMetadata::formatLastWriteTime(entry.path());
        std::string name = entry.path().filename().string();
        if (entry.is_directory()) name += "/";

        std::cout << std::left
                   << std::setw(6)  << type
                   << std::setw(12) << size
                   << std::setw(21) << modified
                   << name << "\n";
    }
    return true;
}
