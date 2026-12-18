/**
 * @file ast.h
 * @brief Data structures and helper declarations for representing parsed
 *        commands and command lines (Abstract Syntax Tree / IR).
 */

#ifndef AST_H
#define AST_H

/**
 * Represents a single command with its arguments and optional I/O redirections.
 */
typedef struct Command {
    char **args;        /* NULL-terminated argument vector (args[0] = cmd) */
    int argc;           /* Number of arguments currently stored            */
    int cap;            /* Allocated capacity of args array                */
    char *input_file;   /* Filename for '<' redirection, or NULL           */
    char *output_file;  /* Filename for '>' or '>>' redirection, or NULL   */
    int append;         /* 0 for truncate ('>'), 1 for append ('>>')       */
} Command;

/**
 * Identifies the kind of command line produced by the parser.
 */
typedef enum LineType {
    LINE_EMPTY = 0,
    LINE_SIMPLE,
    LINE_PIPE,
    LINE_ASSIGN
} LineType;

/**
 * Represents a complete parsed command line.
 */
typedef struct CommandLine {
    LineType type;
    Command *cmd1;      /* Primary command (LINE_SIMPLE or left of pipe)   */
    Command *cmd2;      /* Second command (right of pipe, LINE_PIPE only)  */
    char *assign_name;  /* Variable name (LINE_ASSIGN only)                */
    char *assign_val;   /* Variable value (LINE_ASSIGN only)               */
    int background;     /* 1 if terminated with '&', 0 otherwise           */
} CommandLine;

/* Command construction and manipulation */
Command *cmd_create(void);
void cmd_add_arg(Command *cmd, const char *arg);
void cmd_set_input(Command *cmd, const char *filename);
void cmd_set_output(Command *cmd, const char *filename, int append);
void cmd_free(Command *cmd);

/* CommandLine construction and cleanup */
CommandLine *cmdline_create_empty(void);
CommandLine *cmdline_create_simple(Command *cmd, int background);
CommandLine *cmdline_create_pipe(Command *cmd1, Command *cmd2, int background);
CommandLine *cmdline_create_assign(const char *name, const char *val);
void cmdline_free(CommandLine *line);

/* Simple environment variable expansion ($VAR -> value or "") */
char *expand_vars(const char *input);

#endif /* AST_H */
