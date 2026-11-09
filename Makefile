CC      = gcc
CFLAGS  = -std=c11 -Wall -Wextra -pedantic
TARGET  = ifj26

SRC_DIR = src
SRCS    = $(wildcard $(SRC_DIR)/*.c)
HDRS    = $(wildcard $(SRC_DIR)/*.h)

.PHONY: build check format clean test_lexer format_lexer

build: $(TARGET)
$(TARGET): $(SRCS) $(HDRS)
	$(CC) $(CFLAGS) $(SRCS) -o $@ -lm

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

test_symtable: symtable
	@./symtable; \
	valgrind ./symtable --leak-check=full; \
	rm -f symtable

symtable: tests/test_symtable.c src/symtable.c src/symtable.h
	@$(CC) $(CFLAGS) -Isrc src/symtable.c $< -o $@ -lm

stresstest_symtable:  tests/test_symtable_stress.c src/symtable.c src/symtable.h
	$(CC) $(CFLAGS) -Isrc src/symtable.c $< -o test300k -lm -DTEST_FILENAME=\"test_files/consolidated_identifiers_all_no_dups.csv\"; \
	$(CC) $(CFLAGS) -Isrc src/symtable.c $< -o test30k -lm -DTEST_FILENAME=\"test_files/consolidated_identifiers_all_no_dups_30k.csv\"; \
	$(CC) $(CFLAGS) -Isrc src/symtable.c $< -o test3k -lm -DTEST_FILENAME=\"test_files/consolidated_identifiers_all_no_dups_3k.csv\"; \
	$(CC) $(CFLAGS) -Isrc src/symtable.c $< -o test300 -lm -DTEST_FILENAME=\"test_files/consolidated_identifiers_all_no_dups_300.csv\"

run_stress: stresstest_symtable
	./test300k; \
	./test30k; \
	./test3k; \
	./test300; \
	rm -f ./test300k ./test30k ./test3k ./test300