#include "FileSearcher.h"
#include <iostream>
#include <algorithm>
#include <cctype>

std::string FileSearcher::toLower(const std::string& s) {
    std::string result = s;
    std::transform(result.begin(), result.end(), result.begin(),
        [](unsigned char c) { return std::tolower(c); });
    return result;
}

// Brute-force / naive substring search, O(n*m):
// slide a window of pattern.length() across text, compare char by char.
// This is the textbook "naive pattern matching" algorithm -- included
// explicitly (rather than std::string::find) to demonstrate the
// searching-algorithm core concept requested for this project.
bool FileSearcher::containsSubstringCaseInsensitive(const std::string& text, const std::string& pattern) {
    if (pattern.empty()) return true;
    if (pattern.size() > text.size()) return false;

    std::string t = toLower(text);
    std::string p = toLower(pattern);

    const std::size_t n = t.size();
    const std::size_t m = p.size();

    for (std::size_t i = 0; i + m <= n; ++i) {
        std::size_t j = 0;
        while (j < m && t[i + j] == p[j]) {
            ++j;
        }
        if (j == m) {
            return true; // full pattern matched starting at index i
        }
    }
    return false;
}

std::vector<fs::path> FileSearcher::findByName(const fs::path& root, const std::string& pattern) {
    std::vector<fs::path> results;
    std::error_code ec;
    if (!fs::exists(root, ec) || !fs::is_directory(root, ec)) {
        std::cout << "find: not a valid directory: " << root.string() << "\n";
        return results;
    }
    findByNameRecursive(root, pattern, results);
    return results;
}

void FileSearcher::findByNameRecursive(const fs::path& dir, const std::string& pattern,
                                        std::vector<fs::path>& results) {
    std::error_code ec;
    fs::directory_iterator it(dir, fs::directory_options::skip_permission_denied, ec);
    if (ec) return; // can't read this directory (permissions, race condition, etc.) -- skip it

    for (; it != fs::directory_iterator(); it.increment(ec)) {
        if (ec) break;

        const fs::directory_entry& entry = *it;
        std::string filename = entry.path().filename().string();

        if (containsSubstringCaseInsensitive(filename, pattern)) {
            results.push_back(entry.path());
        }

        // Recurse into subdirectories, but never follow symlinks --
        // a symlink pointing back up the tree would otherwise recurse
        // forever.
        std::error_code typeEc;
        if (entry.is_directory(typeEc) && !entry.is_symlink(typeEc) && !typeEc) {
            findByNameRecursive(entry.path(), pattern, results); // <-- the recursive call
        }
    }
}

std::vector<fs::path> FileSearcher::filterByExtension(const fs::path& root, std::string extension) {
    std::vector<fs::path> results;
    std::error_code ec;
    if (!fs::exists(root, ec) || !fs::is_directory(root, ec)) {
        std::cout << "filter: not a valid directory: " << root.string() << "\n";
        return results;
    }

    // Normalize so both "txt" and ".txt" work as input.
    if (!extension.empty() && extension[0] != '.') {
        extension = "." + extension;
    }
    extension = toLower(extension);

    filterByExtensionRecursive(root, extension, results);
    return results;
}

void FileSearcher::filterByExtensionRecursive(const fs::path& dir, const std::string& extension,
                                               std::vector<fs::path>& results) {
    std::error_code ec;
    fs::directory_iterator it(dir, fs::directory_options::skip_permission_denied, ec);
    if (ec) return;

    for (; it != fs::directory_iterator(); it.increment(ec)) {
        if (ec) break;

        const fs::directory_entry& entry = *it;
        std::error_code typeEc;

        if (entry.is_regular_file(typeEc) && !typeEc) {
            std::string entryExt = toLower(entry.path().extension().string());
            if (entryExt == extension) {
                results.push_back(entry.path());
            }
        } else if (entry.is_directory(typeEc) && !entry.is_symlink(typeEc) && !typeEc) {
            filterByExtensionRecursive(entry.path(), extension, results); // <-- recursive call
        }
    }
}

void FileSearcher::printTree(const fs::path& root, int maxDepth) {
    std::error_code ec;
    if (!fs::exists(root, ec) || !fs::is_directory(root, ec)) {
        std::cout << "tree: not a valid directory: " << root.string() << "\n";
        return;
    }
    std::cout << root.string() << "\n";
    printTreeRecursive(root, "", 0, maxDepth);
}

void FileSearcher::printTreeRecursive(const fs::path& dir, const std::string& prefix,
                                       int depth, int maxDepth) {
    if (maxDepth >= 0 && depth >= maxDepth) return;

    std::error_code ec;
    std::vector<fs::directory_entry> entries;
    for (auto it = fs::directory_iterator(dir, fs::directory_options::skip_permission_denied, ec);
         it != fs::directory_iterator() && !ec; ++it) {
        entries.push_back(*it);
    }
    if (ec) return;

    std::sort(entries.begin(), entries.end(),
        [](const fs::directory_entry& a, const fs::directory_entry& b) {
            bool aIsDir = a.is_directory();
            bool bIsDir = b.is_directory();
            if (aIsDir != bIsDir) return aIsDir > bIsDir;
            return a.path().filename().string() < b.path().filename().string();
        });

    for (std::size_t i = 0; i < entries.size(); ++i) {
        bool isLast = (i == entries.size() - 1);
        const auto& entry = entries[i];
        std::string name = entry.path().filename().string();
        if (entry.is_directory()) name += "/";

        std::cout << prefix << (isLast ? "└── " : "├── ") << name << "\n";

        std::error_code typeEc;
        if (entry.is_directory(typeEc) && !entry.is_symlink(typeEc) && !typeEc) {
            std::string childPrefix = prefix + (isLast ? "    " : "│   ");
            printTreeRecursive(entry.path(), childPrefix, depth + 1, maxDepth); // <-- recursive call
        }
    }
}
