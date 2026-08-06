#ifndef PATHNAVIGATOR_H
#define PATHNAVIGATOR_H

#include <filesystem>
#include <string>

namespace fs = std::filesystem;

// PathNavigator
// -------------
// Owns the single piece of mutable session state: "where are we right
// now". Everything else (listing, searching) takes a path as a
// parameter rather than reaching into global state, but the shell
// itself needs *some* notion of a current directory to support `cd`
// with relative paths -- that lives here, encapsulated behind
// changeDirectory()/currentPath() rather than a raw public field.
class PathNavigator {
private:
    fs::path currentPath;

public:
    PathNavigator();

    // Resolves `target` against currentPath (handles absolute paths,
    // "..", "~", and plain relative names). Returns true and updates
    // state on success; returns false (leaving state unchanged) if the
    // target doesn't exist or isn't a directory.
    bool changeDirectory(const std::string& target);

    fs::path getCurrentPath() const;
    std::string getCurrentPathString() const;

    // Resolves a possibly-relative path against the current directory
    // without changing state -- used by ls/find/filter/info so they
    // can accept an optional path argument.
    fs::path resolve(const std::string& target) const;
};

#endif // PATHNAVIGATOR_H
