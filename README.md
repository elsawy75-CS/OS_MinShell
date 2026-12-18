# CSE233 – Assignment 3: Mini Shell (`minishell`)

A Bash-like Unix shell implemented in **C** on Linux/Ubuntu using **Flex** (`shell.l`), **Bison** (`shell.y`), and POSIX system calls (`fork`, `execvp`, `waitpid`, `pipe`, `dup2`, `open`, `close`).

## Prerequisites (Ubuntu / Debian)

```bash
sudo apt update
sudo apt install build-essential flex bison
```

## Build & Run

```bash
# Build the minishell executable
make

# Run interactively
./minishell

# Run the automated test suite
make test

# Clean generated files and binaries
make clean
```

## Project Structure

| File | Purpose |
|------|---------|
| `shell.l` | Flex lexical analyzer tokenizing `WORD`, `\|`, `<`, `>`, `>>`, `&`, `=`, `NEWLINE`, and ignoring whitespace/`#` comments. |
| `shell.y` | Bison grammar builder creating a `CommandLine` AST (no execution inside grammar actions) with `yyerror` recovery. |
| `ast.h` / `ast.c` | Command & CommandLine AST definitions, memory management, and `$VAR` expansion helper. |
| `builtins.h` / `builtins.c` | Built-in commands executed inside the shell process: `cd [dir]`, `pwd`, and `exit [code]`. |
| `executor.h` / `executor.c` | Execution engine handling `fork`/`execvp`, I/O redirections, single pipelines, variable assignment, and zombie reaping. |
| `main.c` | Main REPL loop displaying `minishell> `, reading lines with `getline()`, invoking Flex/Bison, and handling EOF (Ctrl-D). |
| `Makefile` | Compiles the project cleanly with `bison -d`, `flex`, and `gcc`. |
| `test_minishell.sh` | Automated test suite covering all functional requirements and edge cases. |
| `test_results.log` | Captured output log from running `test_minishell.sh`. |

## Implemented Features

1. **Shell Loop & Prompt**: Prints `minishell> `, reads full command lines, ignores empty/whitespace-only lines and `#` comments, and exits cleanly on `Ctrl-D` (EOF).
2. **Command Execution**: Uses `fork()` + `execvp()` to run external programs with arguments and resolves commands via `PATH` when no `/` is present.
3. **Built-in Commands**:
   - `cd [dir]` — changes working directory; reports informative errors if omitted, extra arguments given, or path is invalid.
   - `pwd` — prints the current working directory.
   - `exit [status]` — terminates the shell cleanly and frees allocated memory.
4. **Environment Variables**: Inherits parent environment, expands `$VAR` (empty string if undefined), and supports `NAME=value` assignment via `setenv()`.
5. **I/O Redirection**: Supports `< file` (input), `> file` (truncate/create), and `>> file` (append/create) using `open()` and `dup2()`, closing all temporary file descriptors.
6. **Pipelines**: Supports single pipelines (`cmd1 | cmd2`) using `pipe()`, two child processes, and `dup2()`.
7. **Error Handling & Robustness**: Reports clear errors for invalid commands, failed `cd`, missing redirection files, and syntax errors; recovers cleanly to the prompt without crashing.

## Extra Features

- `NAME=value` environment variable assignment (including empty assignment `NAME=`).
- Optional background execution with `&` and non-blocking reaping of finished child processes via `waitpid(-1, &status, WNOHANG)`.
- Comment lines starting with `#`.
- Built-ins work both with redirections (e.g., `pwd > file`) and inside pipelines (e.g., `pwd | cat`).

## Known Limitations

- Supports only a single pipeline (`cmd1 | cmd2`), not multi-stage pipelines (`cmd1 | cmd2 | cmd3`).
- Does not support quoting (`"..."`, `'...'`), escape characters (`\`), or wildcard globbing (`*`, `?`).
- Variable assignment `NAME=value` is recognized as a standalone line (not inline command prefixes like `FOO=1 cmd`).
