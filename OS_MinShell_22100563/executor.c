/**
 * @file executor.c
 * @brief Execution engine for minishell: fork/execvp, redirections, pipelines,
 *        built-in dispatch, and variable assignment.
 */

#include "executor.h"
#include "builtins.h"

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

/**
 * Reaps any background children that have already exited without blocking.
 */
void reap_background_children(void) {
    int status;
    pid_t pid;
    while ((pid = waitpid(-1, &status, WNOHANG)) > 0) {
        /* Silently reap zombie process */
    }
}

/**
 * Applies input (<) and output (>, >>) redirections using open() and dup2().
 * Closes temporary file descriptors immediately after duplicating.
 * @return 0 on success, -1 on error.
 */
static int apply_redirections(const Command *cmd) {
    if (!cmd) {
        return 0;
    }

    if (cmd->input_file) {
        int fd = open(cmd->input_file, O_RDONLY);
        if (fd < 0) {
            fprintf(stderr, "minishell: %s: %s\n", cmd->input_file, strerror(errno));
            return -1;
        }
        if (dup2(fd, STDIN_FILENO) < 0) {
            fprintf(stderr, "minishell: dup2: %s\n", strerror(errno));
            close(fd);
            return -1;
        }
        close(fd);
    }

    if (cmd->output_file) {
        int flags = O_WRONLY | O_CREAT | (cmd->append ? O_APPEND : O_TRUNC);
        int fd = open(cmd->output_file, flags, 0644);
        if (fd < 0) {
            fprintf(stderr, "minishell: %s: %s\n", cmd->output_file, strerror(errno));
            return -1;
        }
        if (dup2(fd, STDOUT_FILENO) < 0) {
            fprintf(stderr, "minishell: dup2: %s\n", strerror(errno));
            close(fd);
            return -1;
        }
        close(fd);
    }

    return 0;
}

/**
 * Extracts a POSIX-style exit status from waitpid()'s raw status integer.
 */
static int decode_wait_status(int status) {
    if (WIFEXITED(status)) {
        return WEXITSTATUS(status);
    }
    if (WIFSIGNALED(status)) {
        return 128 + WTERMSIG(status);
    }
    return 1;
}

/**
 * Executes a single command inside the current (child) process.
 * Does not return on success.
 */
static void exec_in_child(Command *cmd) {
    if (!cmd || cmd->argc == 0 || !cmd->args[0]) {
        _exit(0);
    }

    if (apply_redirections(cmd) < 0) {
        _exit(1);
    }

    /* Support built-ins when invoked inside a pipeline child (e.g., pwd | cat) */
    if (is_builtin(cmd->args[0])) {
        int dummy_exit = 0;
        int rc = run_builtin(cmd, &dummy_exit);
        _exit(rc);
    }

    execvp(cmd->args[0], cmd->args);
    if (errno == ENOENT) {
        fprintf(stderr, "minishell: %s: command not found\n", cmd->args[0]);
        _exit(127);
    }
    fprintf(stderr, "minishell: %s: %s\n", cmd->args[0], strerror(errno));
    _exit(126);
}

/**
 * Executes a built-in command in the parent process, temporarily saving and
 * restoring stdin/stdout if I/O redirections are specified.
 */
static int execute_builtin_in_parent(Command *cmd, int *should_exit) {
    int saved_in = -1;
    int saved_out = -1;
    int rc = 0;

    if (cmd->input_file) {
        saved_in = dup(STDIN_FILENO);
    }
    if (cmd->output_file) {
        saved_out = dup(STDOUT_FILENO);
    }

    if (apply_redirections(cmd) < 0) {
        rc = 1;
    } else {
        rc = run_builtin(cmd, should_exit);
    }

    if (saved_in >= 0) {
        dup2(saved_in, STDIN_FILENO);
        close(saved_in);
    }
    if (saved_out >= 0) {
        dup2(saved_out, STDOUT_FILENO);
        close(saved_out);
    }

    return rc;
}

/**
 * Executes a simple (non-piped) command.
 */
static int execute_simple(Command *cmd, int background, int *should_exit) {
    if (!cmd || cmd->argc == 0 || !cmd->args[0]) {
        return 0;
    }

    /* Built-in commands run directly in the shell process */
    if (is_builtin(cmd->args[0]) && !background) {
        return execute_builtin_in_parent(cmd, should_exit);
    }

    pid_t pid = fork();
    if (pid < 0) {
        fprintf(stderr, "minishell: fork: %s\n", strerror(errno));
        return 1;
    }

    if (pid == 0) {
        exec_in_child(cmd);
    }

    if (background) {
        printf("[background] pid %d\n", (int)pid);
        fflush(stdout);
        return 0;
    }

    int status = 0;
    if (waitpid(pid, &status, 0) < 0) {
        fprintf(stderr, "minishell: waitpid: %s\n", strerror(errno));
        return 1;
    }
    return decode_wait_status(status);
}

/**
 * Executes a single pipeline of the form: cmd1 | cmd2.
 * Uses pipe() and two child processes connected via dup2().
 */
static int execute_pipeline(Command *cmd1, Command *cmd2, int background) {
    int pipefd[2];
    if (pipe(pipefd) < 0) {
        fprintf(stderr, "minishell: pipe: %s\n", strerror(errno));
        return 1;
    }

    /* First child: stdout -> pipe write end */
    pid_t pid1 = fork();
    if (pid1 < 0) {
        fprintf(stderr, "minishell: fork: %s\n", strerror(errno));
        close(pipefd[0]);
        close(pipefd[1]);
        return 1;
    }
    if (pid1 == 0) {
        if (dup2(pipefd[1], STDOUT_FILENO) < 0) {
            fprintf(stderr, "minishell: dup2: %s\n", strerror(errno));
            _exit(1);
        }
        close(pipefd[0]);
        close(pipefd[1]);
        exec_in_child(cmd1);
    }

    /* Second child: stdin <- pipe read end */
    pid_t pid2 = fork();
    if (pid2 < 0) {
        fprintf(stderr, "minishell: fork: %s\n", strerror(errno));
        close(pipefd[0]);
        close(pipefd[1]);
        waitpid(pid1, NULL, 0);
        return 1;
    }
    if (pid2 == 0) {
        if (dup2(pipefd[0], STDIN_FILENO) < 0) {
            fprintf(stderr, "minishell: dup2: %s\n", strerror(errno));
            _exit(1);
        }
        close(pipefd[0]);
        close(pipefd[1]);
        exec_in_child(cmd2);
    }

    /* Parent closes both ends so cmd2 receives EOF when cmd1 finishes */
    close(pipefd[0]);
    close(pipefd[1]);

    if (background) {
        printf("[background] pipeline pids %d, %d\n", (int)pid1, (int)pid2);
        fflush(stdout);
        return 0;
    }

    int status1 = 0, status2 = 0;
    waitpid(pid1, &status1, 0);
    waitpid(pid2, &status2, 0);
    return decode_wait_status(status2);
}

/**
 * Top-level dispatcher for executing a parsed CommandLine.
 */
void execute_line(CommandLine *line, int *should_exit, int *last_status) {
    if (!line) {
        return;
    }

    switch (line->type) {
        case LINE_EMPTY:
            break;

        case LINE_ASSIGN:
            if (setenv(line->assign_name, line->assign_val, 1) != 0) {
                fprintf(stderr, "minishell: setenv: %s\n", strerror(errno));
                *last_status = 1;
            } else {
                *last_status = 0;
            }
            break;

        case LINE_SIMPLE:
            *last_status = execute_simple(line->cmd1, line->background, should_exit);
            break;

        case LINE_PIPE:
            *last_status = execute_pipeline(line->cmd1, line->cmd2, line->background);
            break;
    }
}
