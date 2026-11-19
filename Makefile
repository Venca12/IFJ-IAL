# Project: Compiler IFJ26
# Author: David Vencalek (xvencad00)
#
# ONLY FOR THE TRIAL SUBMISSION BRANCH – do not merge into main.
# Expressions are parsed by tests/fake_expr.c instead of src/expr.c (the precedence analysis is not finished yet).
#
# make        builds the compiler ./ifj26
# make test   prints the syntax tree (--ast) of the test programs and the exit codes
# make zip    builds the archive $(LOGIN).zip for the submission (needs the file rozdeleni)
# make clean  removes the binary, object files and the archive

CC = gcc
CPPFLAGS = -Isrc
CFLAGS = -std=c11 -Wall -Wextra -pedantic -O2
LDLIBS = -lm

LOGIN = xvencad00
SRCS = $(filter-out src/expr.c,$(wildcard src/*.c)) tests/fake_expr.c
HDRS = $(wildcard src/*.h)
OBJS = $(SRCS:.c=.o)
BIN = ifj26

.PHONY: all test zip clean

TEST_PROGRAMS = tests/zaklad.ifj26 tests/rozsireni.ifj26

all: $(BIN)

$(BIN): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^ $(LDLIBS)

# every object depends on all headers – simpler than generated dependencies, the project is small
%.o: %.c $(HDRS)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c -o $@ $<

test: $(BIN)
	@for prog in $(TEST_PROGRAMS); do \
		echo "=== $$prog"; \
		./$(BIN) --ast < $$prog; \
		echo "navratovy kod: $$?"; \
		echo; \
	done

zip: clean
	@test -f rozdeleni || { echo "chybi soubor rozdeleni" >&2; exit 1; }
	zip -q $(LOGIN).zip Makefile rozdeleni $(SRCS) $(HDRS)
	unzip -l $(LOGIN).zip

clean:
	rm -f $(BIN) $(OBJS) $(LOGIN).zip