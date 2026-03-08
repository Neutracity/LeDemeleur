# Makefile for the OCR Word Search Solver project.
#
# This file compiles the main application which uses GTK+ 3.0 and the math library.
#
# Targets:
#   all     - (Default) Compiles the executable.
#   clean   - Removes the executable and other generated files.
#
# Project requirements:
# - Compiles with 'gcc'
# - Uses flags: -Wall -Wextra

# --- Variables ---

# Compiler
CC = gcc

# Executable name
EXEC = preprocessing

# Source files
SRCS = preprocessing.c main.c

# Compiler warning flags (as required by project specs)
CFLAGS = -Wall -Wextra

# Libraries to link
# -lm is for the math library (e.g., for rotations)
LIBS = -lm

# Get all flags (compiler and linker) for GTK+ 3.0
# $(shell ...) executes the command in the shell and captures the output.
GTK_FLAGS = $(shell pkg-config --cflags --libs gtk+-3.0)

# Files to remove with 'make clean'
CLEAN_FILES = $(EXEC) result.png

# --- Targets ---

# Default target: build the executable
# .PHONY means 'all' is just a command, not a file.
.PHONY: all
all: $(EXEC)

# Rule to build the executable
# This expands to:
# gcc preprocessing.c -o preprocessing -lm $(pkg-config --cflags --libs gtk+-3.0) -Wall -Wextra
$(EXEC): $(SRCS)
	$(CC) $(SRCS) -o $(EXEC) $(LIBS) $(GTK_FLAGS) $(CFLAGS)

# Target to clean up the directory
# .PHONY means 'clean' is just a command.
.PHONY: clean
clean:
	# rm -f removes the files without error if they don't exist.
	rm -f $(CLEAN_FILES)
