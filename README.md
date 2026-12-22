# fsearch

A fast, Unicode-aware file search tool for Windows. It recursively walks a
directory tree and reports every file matching a given name or wildcard
pattern — case-insensitively.

## Features

- **Case-insensitive** filename matching
- **Full Unicode support** — searches and prints non-ASCII filenames correctly
- **Wildcard support** — use `*` and `?` in the filename pattern (via `PathMatchSpec`)
- **Fast traversal** — uses a circular queue instead of recursion, and reads
  directory entries in large 64 KB chunks (`FIND_FIRST_EX_LARGE_FETCH`)
- **Skips reparse points** (symlinks/junctions) to avoid infinite loops
- **Handles long paths gracefully** — skips entries that exceed `MAX_PATH`
  instead of crashing
- Prints the total number of matches when finished

## Requirements

- **Windows** (uses the Win32 API)
- **MinGW-w64** (GCC for Windows) to build
- The console must be run **as Administrator** (the program checks for
  elevation via the process token and exits if not elevated)

## Project structure

```
fsearch/
├── src/
│   ├── main.c        # _tmain, CLI parsing, program flow
│   ├── queue.c/.h    # circular queue (BFS traversal)
│   ├── token.c/.h    # admin token check
│   ├── wildcard.c/.h # wildcard detection, escape handling
│   └── search.c/.h   # directory traversal + matching
├── Makefile
└── README.md
```

## Build

From the repository root:

```bash
make
```

Or, without Makefile:

```bash
gcc -DUNICODE -D_UNICODE \
    src/main.c src/queue.c src/token.c src/wildcard.c src/search.c \
    -lshlwapi -mconsole -municode \
    -o fsearch.exe
```

### Flag reference

| Flag | Purpose |
|---|---|
| `-DUNICODE` | Defines `UNICODE` for all `.c` files — makes `TCHAR` = `wchar_t` and Windows API calls use the wide (W) variants |
| `-D_UNICODE` | Defines `_UNICODE` for all `.c` files — makes `TCHAR` = `wchar_t` in the C runtime |
| `-lshlwapi` | Links the Windows Shell Lightweight API library, which provides `PathMatchSpec` and other path/string helpers |
| `-mconsole` | Builds a console-subsystem executable (not a GUI app) |
| `-municode` | Uses the Unicode entry point (`_tmain`/`wmain`) so command-line arguments arrive as wide characters |

> **Note:** `-DUNICODE -D_UNICODE` and `-municode` are both required. The
> program is written with the `TCHAR`/`_tmain` Unicode abstraction, so without
> them the build will fail to link (`undefined reference to WinMain`).

## Usage

Open **Command Prompt** or **PowerShell** as Administrator, then:

```bash
fsearch.exe "<filename>" "<starting directory>"
```

- **`<filename>`** — the file to search for. May contain wildcards `*` and `?`.
- **`<starting directory>`** — optional. The directory to start searching from.
  If omitted, the search starts in the **current working directory**.

Wrap each argument in double quotes, especially if it contains spaces.

## License

MIT License — see [LICENSE](LICENSE) for details.