/**
 * @file builtins.h
 * @brief Declarations for built-in shell commands executed inside the shell process.
 */

#ifndef BUILTINS_H
#define BUILTINS_H

#include "ast.h"

/**
 * Checks whether the given command name is a built-in command (cd, pwd, exit).
 * @return 1 if built-in, 0 otherwise.
 */
int is_builtin(const char *cmd_name);

/**
 * Executes a built-in command in the current process.
 * @param cmd         Parsed command structure.
 * @param should_exit Output flag set to 1 when 'exit' is executed.
 * @return Exit status (0 on success, non-zero on error).
 */
int run_builtin(const Command *cmd, int *should_exit);

#endif /* BUILTINS_H */
