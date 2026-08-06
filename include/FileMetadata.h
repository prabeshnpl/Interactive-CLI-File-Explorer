#ifndef FILEMETADATA_H
#define FILEMETADATA_H

#include <filesystem>
#include <string>

namespace fs = std::filesystem;

// FileMetadata
// ------------
// Pure static utility namespace-like class: takes raw std::filesystem
// data (byte counts, file_time_type, file_status) and turns it into
// human-readable strings. Deliberately has no state and no knowledge
// of navigation/search/UI -- just formatting.
class FileMetadata {
public:
    // "1536" -> "1.50 KB", handles B / KB / MB / GB / TB
    static std::string formatSize(uintmax_t bytes);

    // Converts a filesystem last-write-time into "YYYY-MM-DD HH:MM:SS".
    // C++17's file_time_type isn't directly convertible to time_t via
    // the standard library until C++20's clock_cast, so this uses the
    // "now vs now" delta trick to bridge file_clock -> system_clock.
    static std::string formatLastWriteTime(const fs::path& p);

    // "regular file", "directory", "symlink", "other"
    static std::string fileTypeString(const fs::path& p);

    // Octal-ish rwx summary, e.g. "rw-r--r--" (best-effort, POSIX-flavored)
    static std::string permissionsString(const fs::path& p);

    // One-line summary combining the above, used by the "info" command
    static void printDetailedInfo(const fs::path& p);
};

#endif // FILEMETADATA_H
