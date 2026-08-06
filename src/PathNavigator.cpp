#include "PathNavigator.h"
#include <cstdlib>
#include <iostream>

PathNavigator::PathNavigator() {
    currentPath = fs::current_path();
}

fs::path PathNavigator::resolve(const std::string& target) const {
    if (target.empty()) {
        return currentPath;
    }

    // "~" -> home directory (POSIX-friendly; falls back gracefully if unset)
    if (target == "~" || (target.size() > 1 && target[0] == '~' && target[1] == '/')) {
        const char* home = std::getenv("HOME");
        if (home != nullptr) {
            std::string rest = target.size() > 1 ? target.substr(1) : "";
            return fs::path(home) / fs::path(rest.empty() ? "" : rest.substr(1));
        }
    }

    fs::path targetPath(target);
    if (targetPath.is_absolute()) {
        return targetPath;
    }
    return currentPath / targetPath;
}

bool PathNavigator::changeDirectory(const std::string& target) {
    fs::path candidate = resolve(target);

    std::error_code ec;
    fs::path canonical = fs::weakly_canonical(candidate, ec);
    if (ec) {
        std::cout << "cd: cannot resolve path: " << target << "\n";
        return false;
    }

    if (!fs::exists(canonical, ec) || ec) {
        std::cout << "cd: no such directory: " << target << "\n";
        return false;
    }
    if (!fs::is_directory(canonical, ec) || ec) {
        std::cout << "cd: not a directory: " << target << "\n";
        return false;
    }

    currentPath = canonical;
    return true;
}

fs::path PathNavigator::getCurrentPath() const { return currentPath; }

std::string PathNavigator::getCurrentPathString() const { return currentPath.string(); }
