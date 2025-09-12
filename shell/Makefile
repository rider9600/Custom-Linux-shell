# Makefile for C Shell Project

CC = gcc
CFLAGS = -std=c99 -D_POSIX_C_SOURCE=200809L -D_XOPEN_SOURCE=700 \
         -Wall -Wextra -Werror -Wno-unused-parameter -fno-asm
INCLUDE = -Iinclude

SRCDIR = src
OBJDIR = src
BINDIR = .

SOURCES = \
    $(SRCDIR)/main.c \
    $(SRCDIR)/prompt.c \
    $(SRCDIR)/parser.c \
    $(SRCDIR)/new_parser.c \
    $(SRCDIR)/executor.c \
    $(SRCDIR)/background.c \
    $(SRCDIR)/history.c \
    $(SRCDIR)/activities.c \
    $(SRCDIR)/job_control.c \
    $(SRCDIR)/signals.c \
    $(SRCDIR)/builtin.c \
    $(SRCDIR)/redirection.c \
    $(SRCDIR)/ping_cmd.c

OBJECTS = $(SOURCES:.c=.o)
TARGET = shell.out

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(OBJECTS)
	$(CC) $(CFLAGS) $(INCLUDE) -o $(BINDIR)/$@ $^

$(SRCDIR)/%.o: $(SRCDIR)/%.c include/*.h
	$(CC) $(CFLAGS) $(INCLUDE) -c $< -o $@

clean:
	rm -f $(SRCDIR)/*.o $(BINDIR)/$(TARGET)
