# BetterFSUtils

Sandboxed C++17 filesystem utilities for OpenUtilsMCP, scoped to `~/.local/share/openutilsmcp/workspace`.

## Sandbox Architecture (`sandbox.hh`)

- Isolates each invocation with `unshare(CLONE_NEWUSER | CLONE_NEWNS)`, `PR_SET_NO_NEW_PRIVS`, and `pivot_root` so `/` inside the tool is the workspace directory.
- Bind-mounts the workspace with `MS_NOSUID | MS_NODEV` (and optional read-only remount).
- Uses a per-PID `.old_root_<pid>` mount slot plus an `flock`-backed lockfile on the host before `pivot_root` to prevent concurrent mount collisions.

## Binaries

### Read & Inspection

- **`read`** (`read <path>` | `read -d`)  
  Reads a regular file inside the workspace and prints its contents.
- **`list`** (`list [options] [path]`)  
  Lists directory contents with `[DIR]`, `[FILE]`, `[LINK]`, and `[OTHER]` labels. Supports `-a`, `-A`, `-l`, `-al`, `-la`, and `-d`.
- **`search`** (`search <query> [path]`)  
  Searches file contents (single file or recursive directory) using case-sensitive substring matching, outputting `path:line: content`.
- **`find`** (`find <query> [path]`)  
  Finds files and directories by name matching (case-sensitive substring, recursive when `path` is omitted).
- **`stat`** (`stat <path>`)  
  Prints metadata for a path: name, type, file size (for regular files), extension, raw clock-tick modification time, and `rwx` permissions.
- **`tree`** (`tree <path>` | `tree -d`)  
  Prints a recursive, depth-indented view of files, directories, and symlinks.

### Create, Write & Modify

- **`create_file`** (`create_file <path>` | `create_file -d`)  
  Creates an empty file at `<path>`.
- **`create_folder`** (`create_folder <path>` | `create_folder -d`)  
  Creates a directory, automatically creating missing parent and nested directories.
- **`write`** (`write <path> [content]` | `write -d`)  
  Creates missing parent directories and writes/truncates `<path>` with `[content]`, or creates an empty file if omitted.
- **`append`** (`append <path> [content]` | `append -d`)  
  Appends `[content]` to a file (or creates an empty file if omitted).

### Move, Copy & Delete

- **`copy`** (`copy <source> <destination>` | `copy -d`)  
  Copies a file or directory to `<destination>`.
- **`move`** (`move <source> <destination>` | `move -d`)  
  Moves or renames a file or directory, creating missing destination parent directories; fails if `<destination>` already exists.
- **`delete`** (`delete <path>` | `delete -d`)  
  Deletes a file or directory inside the workspace.

## Build & Install

```bash
make
mkdir -p ~/.local/share/openutilsmcp/utils
make install
```

Thank you