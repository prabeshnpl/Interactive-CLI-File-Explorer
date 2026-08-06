# Interactive CLI File Explorer / Searching Tool

A console-based C++17 utility for navigating the filesystem, listing
directory contents, recursively searching for files by name or
extension, and inspecting file metadata (size, type, last-modified
date, permissions) — all built on `std::filesystem`.

## Folder Structure

```
FileExplorerCLI/
├── include/               # Headers (public interfaces)
│   ├── FileMetadata.h
│   ├── PathNavigator.h
│   ├── DirectoryLister.h
│   ├── FileSearcher.h
│   └── Shell.h
├── src/                    # Implementations
│   ├── FileMetadata.cpp
│   ├── PathNavigator.cpp
│   ├── DirectoryLister.cpp
│   ├── FileSearcher.cpp
│   ├── Shell.cpp
│   └── main.cpp             # Entry point
├── obj/                     # Compiled object files (created by make)
├── bin/                     # Final executable (created by make)
├── Makefile
└── README.md
```
## How to Build & Run

Requires a C++17 compiler with `std::filesystem` support (g++ ≥ 8,
clang++ ≥ 7).

- `g++ -std=c++17 -Wall -Wextra -Iinclude src/*.cpp -o bin/file_explorer`
- `./bin/file_explorer`

## Commands

| Command | Description |
|---|---|
| `pwd` | Print current directory |
| `ls [-l] [path]` | List directory contents; `-l` shows type/size/modified date |
| `cd <path>` | Change directory (supports `..`, `~`, relative and absolute paths) |
| `tree [path] [depth]` | Recursively print an indented directory tree, optional depth limit |
| `find <name> [path]` | Recursively search for files/directories whose name contains `<name>` |
| `filter <ext> [path]` | Recursively list all files with a given extension (`txt` or `.txt` both work) |
| `info <path>` | Show detailed metadata: type, size, modified date, permissions |
| `help` | List all commands |
| `exit` / `quit` | Leave the program |

`[path]` arguments are optional and default to the current directory
when omitted. Paths can be relative or absolute.

**Note:** the line parser splits on whitespace, so paths containing
spaces aren't supported as-is — wrap-in-quotes handling would be a
natural first extension (see below).

## Architecture & Design

| Class | Responsibility | Pattern-ish label |
|---|---|---|
| `PathNavigator` | Owns the current-directory session state; resolves relative/`~`/`..` paths | State holder |
| `DirectoryLister` | Lists *one level* of a directory (non-recursive), sorted, plain or long format | Single Responsibility |
| `FileSearcher` | All recursive tree-walking: find-by-name, filter-by-extension, tree printing | Recursive algorithm module |
| `FileMetadata` | Static formatting utilities: byte sizes, timestamps, permissions, type strings | Utility / Data Mapper |
| `Shell` | REPL: tokenizes input, dispatches to a registered handler, prints results | **Command pattern** + Facade |

### Why `DirectoryLister` and `FileSearcher` are split

`DirectoryLister` never recurses. It's a plain "show me what's in
this one folder" tool (`ls`). `FileSearcher` is where all the
recursion and tree-walking logic lives (`find`, `filter`, `tree`).
Keeping the non-recursive and recursive filesystem walks in separate
classes makes it obvious, when reading either file, whether you're
looking at a single `directory_iterator` pass or a self-calling
traversal and it means `ls` calling into `find`'s internals (or vice
versa) is structurally impossible.

### Recursion

`FileSearcher` uses the classic **"public wrapper + private recursive
helper"** shape for all three of its recursive operations:

- `findByName()` → `findByNameRecursive()`
- `filterByExtension()` → `filterByExtensionRecursive()`
- `printTree()` → `printTreeRecursive()`

Each recursive helper:
1. Opens the current directory with `std::filesystem::directory_iterator`
   (using `skip_permission_denied` so one unreadable folder doesn't
   abort the whole walk).
2. Processes each entry (match check, extension check, or print).
3. If the entry is a directory **and not a symlink**, recurses into it.

The symlink check is deliberate — following a symlink that points back
up the tree (or to itself) would cause unbounded/infinite recursion.
Skipping symlinked directories during traversal is the simplest safe
default; a `--follow-symlinks` flag with cycle detection (tracking
visited canonical paths) would be the natural next step if needed.

### Searching algorithm

Rather than leaning entirely on `std::string::find`, `FileSearcher`
includes a hand-rolled **naive (brute-force) substring search**,
`containsSubstringCaseInsensitive()`: it slides a window across the
filename and compares character-by-character, which is the textbook
O(n·m) string-matching algorithm. It's used for the `find` command's
name matching. (Swapping in Knuth-Morris-Pratt or Boyer-Moore later
would only require replacing this one function — everything else in
`FileSearcher` is agnostic to *how* the match is decided.)

Directory listings (`ls`, `tree`) are sorted with `std::sort` and a
custom comparator (directories first, then alphabetical) — a standard
application of a library sorting algorithm alongside the hand-written
search.

### `std::filesystem` usage

- `fs::directory_iterator` — one level of listing (`DirectoryLister`,
  and the "one level" step inside each recursive call in `FileSearcher`).
- `fs::exists`, `fs::is_directory`, `fs::is_regular_file`, `fs::is_symlink`,
  `fs::symlink_status` — type/existence checks, all using the
  `std::error_code` overloads so a bad path or a permissions problem
  returns gracefully instead of throwing.
- `fs::file_size`, `fs::last_write_time`, `fs::status().permissions()` —
  metadata (`FileMetadata`).
- `fs::weakly_canonical`, `fs::absolute` — path resolution (`PathNavigator`).
- `fs::file_time_type` → readable date: C++17 doesn't have
  `clock_cast` (that's C++20), so `FileMetadata::formatLastWriteTime`
  bridges `file_clock` to `system_clock` with the "diff between two
  `now()` calls" trick, documented inline in the code.

### Command pattern in `Shell`

Commands are stored as `std::map<std::string, std::function<...>>`
rather than an `if/else`/`switch` chain. Adding a new command (say,
`grep <text> <ext>`) means adding one line to `registerCommands()` and
one handler method — no existing dispatch logic needs to change.

