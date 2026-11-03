CC      = gcc
CFLAGS  = -std=c11 -Wall -Wextra -pedantic
TARGET  = ifj26

SRC_DIR = src
SRCS    = $(wildcard $(SRC_DIR)/*.c)
HDRS    = $(wildcard $(SRC_DIR)/*.h)

.PHONY: build check format clean test_lexer format_lexer

build: $(TARGET)
$(TARGET): $(SRCS) $(HDRS)
	$(CC) $(CFLAGS) $(SRCS) -o $@

format:
	clang-format --style=file -i $(SRCS) $(HDRS)

check:
	clang-format --style=file --dry-run -Werror $(SRCS) $(HDRS)

clean:
	rm -rf $(BUILD) $(TARGET)


# AI-assisted code
# Prompt: "Nastav Makefile, aby make test_lexer spoustel vsechny lexer testy"
TEST_SRCS = $(wildcard tests/test_lexer_*.c)
TEST_BINS = $(patsubst tests/%.c,%,$(TEST_SRCS))

test_lexer: $(TEST_BINS)
	@status=0; \
	for test in $(TEST_BINS); do \
		./$$test || status=$$?; \
	done; \
	rm -f $(TEST_BINS); \
	exit $$status

test_lexer_%: tests/test_lexer_%.c src/lexer.c src/lexer.h
	@$(CC) $(CFLAGS) -Isrc src/lexer.c $< -o $@


LEXER_TESTS = $(wildcard tests/test_lexer_*.c)

format_lexer:
	@clang-format --style=file -i src/lexer.c src/lexer.h $(LEXER_TESTS)

test_linked_list: linked_list
	@./linked_list; \
	valgrind ./linked_list; \
	rm -f linked_list

linked_list: tests/test_linked_list.c src/linked_list.c src/linked_list.h
	@$(CC) $(CFLAGS) -Isrc src/linked_list.c $< -o $@