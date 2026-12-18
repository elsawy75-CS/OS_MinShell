/**
 * @file executor.h
 * @brief Declarations for executing parsed CommandLine structures using POSIX syscalls.
 */

#ifndef EXECUTOR_H
#define EXECUTOR_H

#include "ast.h"

/**
 * Executes a parsed CommandLine (assignment, simple command, or single pipeline).
 * @param line        Parsed command line AST.
 * @param should_exit Output flag set to 1 if 'exit' built-in ran.
 * @param last_status Updated with the exit status of the command line.
 */
void execute_line(CommandLine *line, int *should_exit, int *last_status);

/**
 * Non-blocking reap of any finished background child processes to prevent zombies.
 */
void reap_background_children(void);

#endif /* EXECUTOR_H */
