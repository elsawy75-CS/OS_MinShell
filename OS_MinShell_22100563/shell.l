/**
 * @file shell.l
 * @brief Flex lexical analyzer specification for minishell.
 *
 * Tokenizes command lines into WORDs, operators (|, <, >, >>, &, =),
 * and NEWLINE tokens. Ignores horizontal whitespace and '#' comments.
 */

%{
#include <stdlib.h>
#include <string.h>
#include "ast.h"
#include "shell.tab.h"
%}

%option noyywrap
%option nounput
%option noinput

%%

[ \t\r]+                { /* Ignore spaces, tabs, and carriage returns */ }
#[^\n]*                 { /* Ignore comments starting with '#' */ }

">>"                    { return REDIR_APPEND; }
">"                     { return REDIR_OUT; }
"<"                     { return REDIR_IN; }
"|"                     { return PIPE; }
"&"                     { return BG; }
"="                     { return ASSIGN; }
\n                      { return NEWLINE; }

[^ \t\r\n|<>&=]+        {
                            yylval.str = strdup(yytext);
                            if (!yylval.str) {
                                return 0;
                            }
                            return WORD;
                        }

%%
