# Makefile for CSE233 Assignment 3 - minishell
# Builds the minishell executable using Flex, Bison, and GCC.

CC      = gcc
CFLAGS  = -Wall -Wextra -std=c11 -D_POSIX_C_SOURCE=200809L -g
FLEX    = flex
BISON   = bison

TARGET  = minishell
SRCS    = main.c ast.c builtins.c executor.c shell.tab.c lex.yy.c
OBJS    = $(SRCS:.c=.o)

.PHONY: all clean test

all: $(TARGET)

shell.tab.c shell.tab.h: shell.y ast.h
	$(BISON) -d -o shell.tab.c shell.y

lex.yy.c: shell.l shell.tab.h
	$(FLEX) -o lex.yy.c shell.l

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

# Generated Flex/Bison files may trigger minor sign-compare warnings
lex.yy.o: lex.yy.c shell.tab.h
	$(CC) $(CFLAGS) -Wno-sign-compare -Wno-unused-function -c lex.yy.c -o lex.yy.o

shell.tab.o: shell.tab.c shell.tab.h
	$(CC) $(CFLAGS) -Wno-unused-function -c shell.tab.c -o shell.tab.o

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $(TARGET) $(OBJS)

test: $(TARGET)
	bash test_minishell.sh

clean:
	rm -f $(TARGET) $(OBJS) lex.yy.c shell.tab.c shell.tab.h
