#include "FileMetadata.h"
#include <iostream>
#include <iomanip>
#include <sstream>
#include <chrono>
#include <ctime>
#include <array>

std::string FileMetadata::formatSize(uintmax_t bytes) {
    static const char* units[] = {"B", "KB", "MB", "GB", "TB"};
    double size = static_cast<double>(bytes);
    int unitIndex = 0;

    while (size >= 1024.0 && unitIndex < 4) {
        size /= 1024.0;
        ++unitIndex;
    }

    std::ostringstream oss;
    if (unitIndex == 0) {
        oss << bytes << " " << units[unitIndex]; // whole bytes, no decimals
    } else {
        oss << std::fixed << std::setprecision(2) << size << " " << units[unitIndex];
    }
    return oss.str();
}

std::string FileMetadata::formatLastWriteTime(const fs::path& p) {
    std::error_code ec;
    fs::file_time_type ftime = fs::last_write_time(p, ec);
    if (ec) {
        return "unknown";
    }

    // Bridge file_clock -> system_clock without C++20's clock_cast.
    // (now_file - now_sys) gives the offset between the two clocks'
    // epochs; subtracting it converts a file_clock time_point into
    // one expressible in system_clock terms.
    using namespace std::chrono;
    auto sctp = time_point_cast<system_clock::duration>(
        ftime - fs::file_time_type::clock::now() + system_clock::now());

    std::time_t tt = system_clock::to_time_t(sctp);
    std::tm tmBuf{};
#if defined(_WIN32)
    localtime_s(&tmBuf, &tt);
#else
    localtime_r(&tt, &tmBuf);
#endif

    std::ostringstream oss;
    oss << std::put_time(&tmBuf, "%Y-%m-%d %H:%M:%S");
    return oss.str();
}

std::string FileMetadata::fileTypeString(const fs::path& p) {
    std::error_code ec;
    auto status = fs::symlink_status(p, ec);
    if (ec) return "unknown";

    if (fs::is_symlink(status)) return "symlink";
    if (fs::is_directory(status)) return "directory";
    if (fs::is_regular_file(status)) return "regular file";
    if (fs::is_fifo(status)) return "fifo";
    if (fs::is_socket(status)) return "socket";
    if (fs::is_block_file(status)) return "block device";
    if (fs::is_character_file(status)) return "character device";
    return "other";
}

std::string FileMetadata::permissionsString(const fs::path& p) {
    std::error_code ec;
    fs::perms perm = fs::status(p, ec).permissions();
    if (ec) return "?????????";

    auto bit = [&](fs::perms b, char c) {
        return (perm & b) != fs::perms::none ? c : '-';
    };

    std::string result;
    result += bit(fs::perms::owner_read, 'r');
    result += bit(fs::perms::owner_write, 'w');
    result += bit(fs::perms::owner_exec, 'x');
    result += bit(fs::perms::group_read, 'r');
    result += bit(fs::perms::group_write, 'w');
    result += bit(fs::perms::group_exec, 'x');
    result += bit(fs::perms::others_read, 'r');
    result += bit(fs::perms::others_write, 'w');
    result += bit(fs::perms::others_exec, 'x');
    return result;
}

void FileMetadata::printDetailedInfo(const fs::path& p) {
    std::error_code ec;
    if (!fs::exists(p, ec)) {
        std::cout << "Path does not exist: " << p.string() << "\n";
        return;
    }

    std::cout << "Path:        " << fs::absolute(p).string() << "\n";
    std::cout << "Type:        " << fileTypeString(p) << "\n";

    if (fs::is_regular_file(p, ec)) {
        uintmax_t sz = fs::file_size(p, ec);
        std::cout << "Size:        " << (ec ? "unknown" : formatSize(sz)) << "\n";
    } else if (fs::is_directory(p, ec)) {
        std::size_t count = 0;
        std::error_code iterEc;
        for (auto it = fs::directory_iterator(p, iterEc);
             it != fs::directory_iterator() && !iterEc; ++it) {
            ++count;
        }
        std::cout << "Entries:     " << count << "\n";
    }

    std::cout << "Modified:    " << formatLastWriteTime(p) << "\n";
    std::cout << "Permissions: " << permissionsString(p) << "\n";
}
