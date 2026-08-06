#include "Shell.h"
#include "DirectoryLister.h"
#include "FileSearcher.h"
#include "FileMetadata.h"
#include <iostream>
#include <sstream>
#include <algorithm>

Shell::Shell() : running(true) {
    registerCommands();
}

void Shell::registerCommands() {
    commands["help"]   = [this](const auto& a) { cmdHelp(a); };
    commands["pwd"]    = [this](const auto& a) { cmdPwd(a); };
    commands["ls"]     = [this](const auto& a) { cmdLs(a); };
    commands["cd"]     = [this](const auto& a) { cmdCd(a); };
    commands["tree"]   = [this](const auto& a) { cmdTree(a); };
    commands["find"]   = [this](const auto& a) { cmdFind(a); };
    commands["filter"] = [this](const auto& a) { cmdFilter(a); };
    commands["info"]   = [this](const auto& a) { cmdInfo(a); };
    commands["exit"]   = [this](const auto& a) { cmdExit(a); };
    commands["quit"]   = [this](const auto& a) { cmdExit(a); };
}

std::vector<std::string> Shell::tokenize(const std::string& line) {
    std::vector<std::string> tokens;
    std::istringstream iss(line);
    std::string tok;
    while (iss >> tok) {
        tokens.push_back(tok);
    }
    return tokens;
}

void Shell::cmdHelp(const std::vector<std::string>&) {
    std::cout <<
        "Commands:\n"
        "  pwd                       Print current directory\n"
        "  ls [-l] [path]            List directory contents (\"-l\" for details)\n"
        "  cd <path>                 Change current directory (supports .. and ~)\n"
        "  tree [path] [depth]       Recursively print a directory tree\n"
        "  find <name> [path]        Recursively search for files/dirs containing <name>\n"
        "  filter <ext> [path]       Recursively list all files with a given extension\n"
        "  info <path>               Show detailed metadata for a file or directory\n"
        "  help                      Show this message\n"
        "  exit | quit               Leave the program\n"
        "\n"
        "[path] arguments default to the current directory when omitted.\n";
}

void Shell::cmdPwd(const std::vector<std::string>&) {
    std::cout << navigator.getCurrentPathString() << "\n";
}

void Shell::cmdLs(const std::vector<std::string>& args) {
    bool longFormat = false;
    std::string pathArg;

    for (const auto& a : args) {
        if (a == "-l") {
            longFormat = true;
        } else {
            pathArg = a;
        }
    }

    fs::path target = navigator.resolve(pathArg);
    DirectoryLister::list(target, longFormat);
}

void Shell::cmdCd(const std::vector<std::string>& args) {
    if (args.empty()) {
        // `cd` with no args -> go home, mirroring typical shell behavior
        navigator.changeDirectory("~");
        return;
    }
    navigator.changeDirectory(args[0]);
}

void Shell::cmdTree(const std::vector<std::string>& args) {
    std::string pathArg;
    int depth = -1;

    for (const auto& a : args) {
        bool isNumber = !a.empty() && std::all_of(a.begin(), a.end(), ::isdigit);
        if (isNumber) {
            depth = std::stoi(a);
        } else {
            pathArg = a;
        }
    }

    fs::path target = navigator.resolve(pathArg);
    FileSearcher::printTree(target, depth);
}

void Shell::cmdFind(const std::vector<std::string>& args) {
    if (args.empty()) {
        std::cout << "Usage: find <name> [path]\n";
        return;
    }
    std::string pattern = args[0];
    std::string pathArg = args.size() > 1 ? args[1] : "";
    fs::path target = navigator.resolve(pathArg);

    auto results = FileSearcher::findByName(target, pattern);
    if (results.empty()) {
        std::cout << "No matches for \"" << pattern << "\" under " << target.string() << "\n";
        return;
    }
    std::cout << "Found " << results.size() << " match(es):\n";
    for (const auto& p : results) {
        std::cout << "  " << p.string() << (fs::is_directory(p) ? "/" : "") << "\n";
    }
}

void Shell::cmdFilter(const std::vector<std::string>& args) {
    if (args.empty()) {
        std::cout << "Usage: filter <extension> [path]\n";
        return;
    }
    std::string ext = args[0];
    std::string pathArg = args.size() > 1 ? args[1] : "";
    fs::path target = navigator.resolve(pathArg);

    auto results = FileSearcher::filterByExtension(target, ext);
    if (results.empty()) {
        std::cout << "No files with extension \"" << ext << "\" under " << target.string() << "\n";
        return;
    }
    std::cout << "Found " << results.size() << " file(s):\n";
    for (const auto& p : results) {
        auto sz = fs::file_size(p);
        std::cout << "  " << p.string() << "  (" << FileMetadata::formatSize(sz) << ")\n";
    }
}

void Shell::cmdInfo(const std::vector<std::string>& args) {
    std::string pathArg = args.empty() ? "" : args[0];
    fs::path target = navigator.resolve(pathArg);
    FileMetadata::printDetailedInfo(target);
}

void Shell::cmdExit(const std::vector<std::string>&) {
    std::cout << "Goodbye!\n";
    running = false;
}

void Shell::run() {
    std::cout << "Interactive File Explorer -- type 'help' for commands.\n";

    while (running) {
        std::cout << "\n" << navigator.getCurrentPathString() << " $ ";
        std::string line;
        if (!std::getline(std::cin, line)) {
            break; // EOF (e.g. piped input ran out)
        }

        auto tokens = tokenize(line);
        if (tokens.empty()) continue;

        std::string command = tokens[0];
        std::vector<std::string> args(tokens.begin() + 1, tokens.end());

        auto it = commands.find(command);
        if (it == commands.end()) {
            std::cout << "Unknown command: " << command << " (try 'help')\n";
            continue;
        }
        it->second(args);
    }
}
