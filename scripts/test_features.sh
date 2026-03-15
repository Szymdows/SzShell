#!/usr/bin/env szshell
# ─────────────────────────────────────────────────────────────────────────────
#  SzShell example script — test_features.sh
#  Run with:  szshell scripts/test_features.sh
#  Works on Windows, macOS, and Linux.
# ─────────────────────────────────────────────────────────────────────────────

echo "=== SzShell Feature Test ==="
echo ""

# ── Variable assignment ───────────────────────────────────────────────────────
NAME=World
echo "Hello, ${NAME}!"

# ── Quoted assignment ─────────────────────────────────────────────────────────
GREETING="Hello from SzShell"
echo "$GREETING"

# ── Chaining with && ──────────────────────────────────────────────────────────
echo "Testing && chaining..." && echo "  -> && works!"

# ── Chaining with || ──────────────────────────────────────────────────────────
echo "Testing || chaining..." || echo "  -> this should NOT print"

# ── Semicolon chaining ────────────────────────────────────────────────────────
echo "Line 1" ; echo "Line 2" ; echo "Line 3"

# ── Export ───────────────────────────────────────────────────────────────────
export MY_VAR=szshell_rocks
echo "Exported MY_VAR=${MY_VAR}"

# ── Aliases ───────────────────────────────────────────────────────────────────
alias greet="echo Hi there"
greet
unalias greet

# ── Redirect output (uses local dir, works on all platforms) ──────────────────
echo "Redirect test line 1" > szshell_test.txt
echo "Redirect test line 2" >> szshell_test.txt
echo "Contents of redirect test file:"
echo "  -> check szshell_test.txt in this directory"

# ── Nested variable expansion ─────────────────────────────────────────────────
PREFIX=Sz
SUFFIX=Shell
echo "Shell name: ${PREFIX}${SUFFIX}"

# ── $? exit code ─────────────────────────────────────────────────────────────
echo "Exit code of last command: $?"

# ── type builtin ─────────────────────────────────────────────────────────────
type echo
type cd
type pwd

echo ""
echo "=== All tests passed ==="
