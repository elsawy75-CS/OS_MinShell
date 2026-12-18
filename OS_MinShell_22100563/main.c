/**
 * @file main.c
 * @brief Main loop (REPL) for minishell.
 *
 * Displays a prompt, reads full lines from stdin using getline(), feeds each
 * line through the Flex/Bison parser to produce an AST, executes the AST,
 * and cleans up resources on exit or EOF (Ctrl-D).
 */

#define _POSIX_C_SOURCE 200809L

#include "ast.h"
#include "executor.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

/* Parser entry points and Flex buffer helpers */
extern int yyparse(void);
extern CommandLine *parsed_line;

typedef struct yy_buffer_state *YY_BUFFER_STATE;
extern YY_BUFFER_STATE yy_scan_string(const char *yy_str);
extern void yy_delete_buffer(YY_BUFFER_STATE buffer);

/**
 * Ensures the input line passed to Flex/Bison always ends with a newline.
 */
static char *ensure_trailing_newline(const char *line, size_t len) {
    if (len > 0 && line[len - 1] == '\n') {
        char *copy = malloc(len + 1);
        if (!copy) {
            perror("minishell: malloc");
            exit(EXIT_FAILURE);
        }
        memcpy(copy, line, len + 1);
        return copy;
    }

    char *copy = malloc(len + 2);
    if (!copy) {
        perror("minishell: malloc");
        exit(EXIT_FAILURE);
    }
    memcpy(copy, line, len);
    copy[len] = '\n';
    copy[len + 1] = '\0';
    return copy;
}

int main(void) {
    char *input_buf = NULL;
    size_t buf_cap = 0;
    int should_exit = 0;
    int last_status = 0;

    while (!should_exit) {
        /* Clean up any completed background processes */
        reap_background_children();

        printf("minishell> ");
        fflush(stdout);

        ssize_t nread = getline(&input_buf, &buf_cap, stdin);
        if (nread < 0) {
            /* EOF (Ctrl-D): exit cleanly */
            if (isatty(STDIN_FILENO)) {
                printf("\n");
            }
            break;
        }

        char *line_with_nl = ensure_trailing_newline(input_buf, (size_t)nread);

        parsed_line = NULL;
        YY_BUFFER_STATE buf = yy_scan_string(line_with_nl);
        int parse_rc = yyparse();
        yy_delete_buffer(buf);
        free(line_with_nl);

        if (parse_rc == 0 && parsed_line != NULL) {
            execute_line(parsed_line, &should_exit, &last_status);
            cmdline_free(parsed_line);
            parsed_line = NULL;
        } else {
            last_status = 2;
        }
    }

    free(input_buf);
    return last_status;
}
