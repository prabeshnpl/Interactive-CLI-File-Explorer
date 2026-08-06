#ifndef DIRECTORYLISTER_H
#define DIRECTORYLISTER_H

#include <filesystem>
#include <string>
#include <vector>

namespace fs = std::filesystem;

// DirectoryLister
// ---------------
// Lists the immediate contents of a single directory (non-recursive --
// recursion is reserved for FileSearcher, keeping the two concerns
// separate). Collects entries into a vector, sorts them
// (directories first, then alphabetically) and prints either a
// compact or a "long format" (-l) view with metadata.
class DirectoryLister {
public:
    // Prints directory contents to stdout.
    // longFormat = true shows type/size/modified date per entry (like `ls -l`).
    // Returns false if the path doesn't exist or isn't a directory.
    static bool list(const fs::path& dirPath, bool longFormat);

private:
    static std::vector<fs::directory_entry> collectSortedEntries(const fs::path& dirPath);
};

#endif // DIRECTORYLISTER_H
