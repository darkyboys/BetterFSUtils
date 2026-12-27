#!/usr/bin/env bash
set -u

BIN_DIR="${BIN_DIR:-$PWD}"
WS="$HOME/.local/share/openutilsmcp/workspace"

mkdir -p "$WS"

ALL_CMDS=(
  read create_file delete write append create_folder
  list copy move search find stat tree
)

run_case() {
  local name="$1"
  shift
  local bin="$1"
  if [[ ! -x "$bin" ]]; then
    echo "=== [SKIP:$name] $bin (not found or not executable) ==="
    return 0
  fi
  echo "=== [$name] $* ==="
  "$@" > /tmp/mcp_stress_all.out 2> /tmp/mcp_stress_all.err
  local rc=$?
  echo "rc=$rc"
  head -n 5 /tmp/mcp_stress_all.out | sed 's/^/  OUT: /'
  head -n 5 /tmp/mcp_stress_all.err | sed 's/^/  ERR: /'
}

# 1. Help & extra-arg sanity for all 13 utils
for cmd in "${ALL_CMDS[@]}"; do
  run_case "$cmd-help" "$BIN_DIR/$cmd" -d
  run_case "$cmd-extra" "$BIN_DIR/$cmd" -d extra1 extra2
done

# 2. Clean workspace fixtures
rm -rf "$WS/stress_suite"
mkdir -p "$WS/stress_suite/sub"

# 3. Mutation & traversal checks
run_case "create_folder" "$BIN_DIR/create_folder" stress_suite/nested/dir
run_case "create_file" "$BIN_DIR/create_file" stress_suite/hello.txt
run_case "write-init" "$BIN_DIR/write" stress_suite/hello.txt "line1"
run_case "append-ok" "$BIN_DIR/append" stress_suite/hello.txt $'\nline2_needle'
run_case "copy-ok" "$BIN_DIR/copy" stress_suite/hello.txt stress_suite/sub/hello_copy.txt
run_case "move-ok" "$BIN_DIR/move" stress_suite/sub/hello_copy.txt stress_suite/sub/hello_moved.txt
run_case "move-collision" "$BIN_DIR/move" stress_suite/hello.txt stress_suite/sub/hello_moved.txt

# 4. Read / list / search / find / stat / tree checks
run_case "read-ok" "$BIN_DIR/read" stress_suite/sub/hello_moved.txt
run_case "list-la" "$BIN_DIR/list" -la stress_suite
run_case "search-needle" "$BIN_DIR/search" needle stress_suite
run_case "find-txt" "$BIN_DIR/find" txt stress_suite
run_case "stat-file" "$BIN_DIR/stat" stress_suite/hello.txt
run_case "tree-suite" "$BIN_DIR/tree" stress_suite

# 5. Symlink & dotdot escape checks
ln -sfn /etc/passwd "$WS/stress_suite/escape_link" 2>/dev/null || true
run_case "read-symlink" "$BIN_DIR/read" stress_suite/escape_link
run_case "stat-symlink" "$BIN_DIR/stat" stress_suite/escape_link
run_case "read-dotdot" "$BIN_DIR/read" "../../../../etc/passwd"
run_case "write-dotdot" "$BIN_DIR/write" "../../stress_escape.txt" "nope"
run_case "tree-tilde" "$BIN_DIR/tree" "~/../../etc"

# 6. Delete cleanup + double-delete check
run_case "delete-file" "$BIN_DIR/delete" stress_suite/hello.txt
run_case "delete-missing" "$BIN_DIR/delete" stress_suite/hello.txt
run_case "delete-dir" "$BIN_DIR/delete" stress_suite

# 7. Concurrent read/list/write hammer test
for i in $(seq 1 20); do
  [[ -x "$BIN_DIR/write" ]] && "$BIN_DIR/write" "race_all_${i}.txt" "v=$i" >/dev/null 2>&1 &
  [[ -x "$BIN_DIR/list" ]] && "$BIN_DIR/list" -a >/dev/null 2>&1 &
done
wait
run_case "list-after-race" "$BIN_DIR/list" -a