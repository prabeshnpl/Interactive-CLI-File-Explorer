#ifndef SHELL_H
#define SHELL_H

#include <string>
#include <vector>
#include <map>
#include <functional>
#include "PathNavigator.h"

// Shell
// -----
// The interactive REPL. Reads a line, splits it into a command + args,
// and dispatches to a handler. Handlers are stored in a
// std::map<string, std::function<...>> -- the "Command pattern": each
// command is a decoupled unit of behavior looked up by name rather
// than a giant if/else or switch chain, so adding a new command later
// means adding one entry, not touching existing logic.
//
// The Shell itself contains no filesystem-walking logic -- it's a thin
// Facade that delegates to PathNavigator / DirectoryLister /
// FileSearcher / FileMetadata.
class Shell {
private:
    PathNavigator navigator;
    bool running;
    using CommandHandler = std::function<void(const std::vector<std::string>&)>;
    std::map<std::string, CommandHandler> commands;

    void registerCommands();
    static std::vector<std::string> tokenize(const std::string& line);

    // Command handlers
    void cmdHelp(const std::vector<std::string>& args);
    void cmdPwd(const std::vector<std::string>& args);
    void cmdLs(const std::vector<std::string>& args);
    void cmdCd(const std::vector<std::string>& args);
    void cmdTree(const std::vector<std::string>& args);
    void cmdFind(const std::vector<std::string>& args);
    void cmdFilter(const std::vector<std::string>& args);
    void cmdInfo(const std::vector<std::string>& args);
    void cmdExit(const std::vector<std::string>& args);

public:
    Shell();
    void run();
};

#endif // SHELL_H
