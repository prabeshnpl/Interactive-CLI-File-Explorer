#ifndef FILESEARCHER_H
#define FILESEARCHER_H

#include <filesystem>
#include <string>
#include <vector>

namespace fs = std::filesystem;

// FileSearcher
// ------------
// Everything recursive lives here: walking a directory tree to find
// files by (partial) name, filtering by extension, and printing an
// indented tree view. Each public entry point sets up state, then
// delegates to a private `...Recursive` helper that calls itself on
// subdirectories -- the classic "public wrapper + recursive helper"
// shape, which also makes it easy to guard against symlink loops and
// permission errors in one place (the wrapper) instead of at every
// recursive call site.
class FileSearcher {
public:
    // Recursively searches `root` for entries whose filename contains
    // `pattern` (case-insensitive substring match, implemented with a
    // hand-rolled naive string-search rather than std::string::find,
    // to make the "searching algorithm" explicit).
    static std::vector<fs::path> findByName(const fs::path& root, const std::string& pattern);

    // Recursively collects every regular file under `root` whose
    // extension matches `extension` (e.g. ".txt" or "txt", both accepted).
    static std::vector<fs::path> filterByExtension(const fs::path& root, std::string extension);

    // Recursively prints an indented tree of `root` up to `maxDepth`
    // levels deep (maxDepth < 0 means unlimited).
    static void printTree(const fs::path& root, int maxDepth = -1);

    // Naive (Brute-force) substring search: O(n*m) worst case, no
    // reliance on std::string::find/std::search. Case-insensitive.
    // Exposed publicly mainly so it's easy to unit-test in isolation.
    static bool containsSubstringCaseInsensitive(const std::string& text, const std::string& pattern);

private:
    static void findByNameRecursive(const fs::path& dir, const std::string& pattern,
                                     std::vector<fs::path>& results);

    static void filterByExtensionRecursive(const fs::path& dir, const std::string& extension,
                                            std::vector<fs::path>& results);

    static void printTreeRecursive(const fs::path& dir, const std::string& prefix,
                                    int depth, int maxDepth);

    static std::string toLower(const std::string& s);
};

#endif // FILESEARCHER_H
