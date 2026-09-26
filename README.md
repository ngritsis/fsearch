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

## Build

From the directory containing `fsearch.c`:

```bash
gcc fsearch.c -o fsearch.exe -lshlwapi -mconsole -municode
```

### Flag reference

| Flag | Purpose |
|---|---|
| `-lshlwapi` | Links the Windows Shell Lightweight API library, which provides `PathMatchSpec` and other path/string helpers |
| `-mconsole` | Builds a console-subsystem executable (not a GUI app) |
| `-municode` | Uses the Unicode entry point (`_tmain`/`wmain`) so command-line arguments arrive as wide characters |

> **Note:** `-municode` is required because the program is written with the
> `TCHAR`/`_tmain` Unicode abstraction (`UNICODE` and `_UNICODE` are defined
> at the top of the source). Building without it will fail to link.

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