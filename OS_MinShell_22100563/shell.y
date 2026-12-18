/**
 * @file shell.y
 * @brief Bison parser specification for minishell.
 *
 * Builds a CommandLine AST representation rather than executing commands
 * directly inside grammar actions. Handles syntax errors gracefully via
 * yyerror() so the shell loop recovers and continues.
 */

%{
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ast.h"

int yylex(void);
void yyerror(const char *s);

/* Root AST node populated by yyparse() for each input line */
CommandLine *parsed_line = NULL;
%}

%union {
    char *str;
    Command *cmd;
    CommandLine *line;
}

%token <str> WORD
%token PIPE REDIR_IN REDIR_OUT REDIR_APPEND BG ASSIGN NEWLINE

%type <line> line
%type <cmd> command cmd_elements
%type <str> opt_assign_val

/* Ensure allocated strings/ASTs are freed if a syntax error occurs mid-line */
%destructor { free($$); } <str>
%destructor { cmd_free($$); } <cmd>
%destructor { cmdline_free($$); } <line>

%%

input
    : line {
        parsed_line = $1;
        YYACCEPT;
      }
    | error NEWLINE {
        parsed_line = NULL;
        yyerrok;
        YYABORT;
      }
    ;

line
    : NEWLINE {
        $$ = cmdline_create_empty();
      }
    | WORD ASSIGN opt_assign_val NEWLINE {
        $$ = cmdline_create_assign($1, $3);
        free($1);
        free($3);
      }
    | command NEWLINE {
        $$ = cmdline_create_simple($1, 0);
      }
    | command BG NEWLINE {
        $$ = cmdline_create_simple($1, 1);
      }
    | command PIPE command NEWLINE {
        $$ = cmdline_create_pipe($1, $3, 0);
      }
    | command PIPE command BG NEWLINE {
        $$ = cmdline_create_pipe($1, $3, 1);
      }
    ;

opt_assign_val
    : /* empty */ {
        $$ = strdup("");
      }
    | WORD {
        $$ = $1;
      }
    ;

command
    : cmd_elements {
        $$ = $1;
      }
    ;

cmd_elements
    : WORD {
        Command *cmd = cmd_create();
        cmd_add_arg(cmd, $1);
        free($1);
        $$ = cmd;
      }
    | cmd_elements WORD {
        cmd_add_arg($1, $2);
        free($2);
        $$ = $1;
      }
    | cmd_elements REDIR_IN WORD {
        cmd_set_input($1, $3);
        free($3);
        $$ = $1;
      }
    | cmd_elements REDIR_OUT WORD {
        cmd_set_output($1, $3, 0);
        free($3);
        $$ = $1;
      }
    | cmd_elements REDIR_APPEND WORD {
        cmd_set_output($1, $3, 1);
        free($3);
        $$ = $1;
      }
    ;

%%

/**
 * Reports syntax errors to stderr without terminating the shell.
 */
void yyerror(const char *s) {
    fprintf(stderr, "minishell: syntax error: %s\n", s ? s : "invalid command");
}
