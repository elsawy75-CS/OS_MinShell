#!/usr/bin/env bash
# test_minishell.sh - Automated test suite for CSE233 Assignment 3 (minishell)
# Runs typical and edge-case commands and records the complete output log.

set -u

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
SHELL_BIN="$SCRIPT_DIR/minishell"
TMPDIR_TEST="$(mktemp -d /tmp/minishell_test_XXXXXX)"
trap 'rm -rf "$TMPDIR_TEST"' EXIT

if [[ ! -x "$SHELL_BIN" ]]; then
    echo "Error: $SHELL_BIN not found or not executable. Run 'make' first." >&2
    exit 1
fi

echo "============================================================"
echo "  CSE233 Assignment 3 - minishell Automated Test Log"
echo "  Environment: $(uname -srm)"
echo "  Flex: $(flex --version)"
echo "  Bison: $(bison --version | head -n 1)"
echo "  GCC: $(gcc --version | head -n 1)"
echo "============================================================"
echo ""

echo "--- TEST 1: Empty lines, whitespace-only lines, comments, basic commands ---"
"$SHELL_BIN" << 'EOF'

   
	  
# This is a comment line
echo Hello from minishell
echo arg1 arg2 arg3
/bin/echo full path execution
exit
EOF
echo "Exit code: $?"
echo ""

echo "--- TEST 2: Built-in commands (pwd, cd, error handling) ---"
"$SHELL_BIN" << EOF
pwd
cd $TMPDIR_TEST
pwd
cd
cd /nonexistent_dir_12345
pwd
exit 0
EOF
echo "Exit code: $?"
echo ""

echo "--- TEST 3: Environment variables and NAME=value assignment ---"
"$SHELL_BIN" << 'EOF'
echo HOME is $HOME
echo UNDEF [$NO_SUCH_VAR_12345]
COURSE=CSE233
echo Course is $COURSE
EMPTY=
echo EMPTY [$EMPTY]
exit
EOF
echo "Exit code: $?"
echo ""

echo "--- TEST 4: I/O Redirection (>, >>, <, and missing input file) ---"
"$SHELL_BIN" << EOF
echo line1 > $TMPDIR_TEST/out.txt
echo line2 >> $TMPDIR_TEST/out.txt
echo line3 >> $TMPDIR_TEST/out.txt
cat < $TMPDIR_TEST/out.txt
wc -l < $TMPDIR_TEST/out.txt
echo overwritten > $TMPDIR_TEST/out.txt
cat $TMPDIR_TEST/out.txt
cat < $TMPDIR_TEST/does_not_exist.txt
exit
EOF
echo "Exit code: $?"
echo ""

echo "--- TEST 5: Single Pipeline (cmd1 | cmd2) ---"
"$SHELL_BIN" << EOF
echo alpha > $TMPDIR_TEST/words.txt
echo beta >> $TMPDIR_TEST/words.txt
echo gamma >> $TMPDIR_TEST/words.txt
cat $TMPDIR_TEST/words.txt | wc -l
cat $TMPDIR_TEST/words.txt | grep beta
pwd | cat
exit
EOF
echo "Exit code: $?"
echo ""

echo "--- TEST 6: Invalid commands, syntax errors, and recovery ---"
"$SHELL_BIN" << 'EOF'
nonexistentcommand123
ls |
| ls
echo hello >
echo recovered after syntax errors
exit
EOF
echo "Exit code: $?"
echo ""

echo "--- TEST 7: Background execution (&) ---"
"$SHELL_BIN" << 'EOF'
sleep 0.1 &
echo after background launch
exit
EOF
echo "Exit code: $?"
echo ""

echo "--- TEST 8: EOF (Ctrl-D) clean exit ---"
printf "echo before EOF\n" | "$SHELL_BIN"
echo "Exit code: $?"
echo ""

echo "============================================================"
echo "  All test scenarios completed."
echo "============================================================"
