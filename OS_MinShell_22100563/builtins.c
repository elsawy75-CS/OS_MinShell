/**
 * @file builtins.c
 * @brief Implementation of built-in commands: cd, pwd, and exit.
 */

#include "builtins.h"

#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#ifndef PATH_MAX
#define PATH_MAX 4096
#endif

/**
 * Returns 1 if cmd_name matches one of the supported built-in commands.
 */
int is_builtin(const char *cmd_name) {
    if (!cmd_name) {
        return 0;
    }
    return (strcmp(cmd_name, "cd") == 0 ||
            strcmp(cmd_name, "pwd") == 0 ||
            strcmp(cmd_name, "exit") == 0);
}

/**
 * Executes 'cd', 'pwd', or 'exit' directly inside the calling process.
 */
int run_builtin(const Command *cmd, int *should_exit) {
    if (!cmd || cmd->argc == 0 || !cmd->args[0]) {
        return 1;
    }

    const char *name = cmd->args[0];

    /* Built-in: cd [dir] */
    if (strcmp(name, "cd") == 0) {
        if (cmd->argc < 2 || cmd->args[1][0] == '\0') {
            fprintf(stderr, "minishell: cd: missing directory argument\n");
            return 1;
        }
        if (cmd->argc > 2) {
            fprintf(stderr, "minishell: cd: too many arguments\n");
            return 1;
        }
        if (chdir(cmd->args[1]) != 0) {
            fprintf(stderr, "minishell: cd: %s: %s\n", cmd->args[1], strerror(errno));
            return 1;
        }
        return 0;
    }

    /* Built-in: pwd */
    if (strcmp(name, "pwd") == 0) {
        char cwd[PATH_MAX];
        if (!getcwd(cwd, sizeof(cwd))) {
            fprintf(stderr, "minishell: pwd: %s\n", strerror(errno));
            return 1;
        }
        printf("%s\n", cwd);
        fflush(stdout);
        return 0;
    }

    /* Built-in: exit [status] */
    if (strcmp(name, "exit") == 0) {
        int code = 0;
        if (cmd->argc >= 2) {
            char *endptr = NULL;
            errno = 0;
            long val = strtol(cmd->args[1], &endptr, 10);
            if (errno != 0 || endptr == cmd->args[1] || *endptr != '\0') {
                fprintf(stderr, "minishell: exit: %s: numeric argument required\n",
                        cmd->args[1]);
                code = 2;
            } else {
                code = (int)(val & 0xFF);
            }
        }
        if (should_exit) {
            *should_exit = 1;
        }
        return code;
    }

    return 1;
}
