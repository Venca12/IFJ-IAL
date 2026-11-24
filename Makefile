# Project: Compiler IFJ26
# Author: David Vencalek (xvencad00)
#
# make            builds the compiler ./ifj26 (the only target the evaluation runs)
# make fake       builds ./ifj26_fake with tests/fake_expr.c instead of src/expr.c (testing only)
# make test       prints the syntax tree (--ast) and the exit code for every tests/*.ifj26, with ./ifj26
# make test-fake  the same with ./ifj26_fake
# make e2e        end-to-end tests tests/e2e with ./ifj26 and the interpreter ic26int (tests/e2e/README.md)
# make e2e-fake   the same with ./ifj26_fake
#                 E2E="-v ERR_SYN BASE_FUNC" passes options and filters, IC26INT=path/to/ic26int the interpreter
# make valgrind   runs ./ifj26_fake on every tests/*.ifj26 under valgrind
# make check      checks the formatting (clang-format) without changing anything
# make format     formats the sources in place
# make zip        builds and checks the archive $(LOGIN).zip for the submission
# make clean      removes everything generated

CC = gcc
CPPFLAGS = -Isrc -MMD -MP
CFLAGS = -std=c11 -Wall -Wextra -pedantic -O2
LDLIBS = -lm

LOGIN = xvencad00
BIN = ifj26
FAKE_BIN = ifj26_fake

SRCS = $(wildcard src/*.c)
HDRS = $(wildcard src/*.h)
OBJS = $(SRCS:.c=.o)
FAKE_SRCS = $(filter-out src/expr.c,$(SRCS)) tests/fake_expr.c
FAKE_OBJS = $(FAKE_SRCS:.c=.o)
DEPS = $(OBJS:.o=.d) tests/fake_expr.d

TEST_PROGRAMS = $(wildcard tests/*.ifj26)
E2E =
E2E_RUN = python3 tests/e2e/run.py $(if $(IC26INT),-i $(IC26INT))
FORMAT_FILES = $(SRCS) $(HDRS) $(wildcard tests/*.c)

.PHONY: all fake test test-fake e2e e2e-fake valgrind check format zip clean

all: $(BIN)

$(BIN): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^ $(LDLIBS)

fake: $(FAKE_BIN)

$(FAKE_BIN): $(FAKE_OBJS)
	$(CC) $(CFLAGS) -o $@ $^ $(LDLIBS)

# -MMD -MP: every object depends exactly on the headers it includes (the .d files)
%.o: %.c
	$(CC) $(CPPFLAGS) $(CFLAGS) -c -o $@ $<

-include $(DEPS)

# $(1) = binary; prints the tree on stderr and the exit code of every test program
define run_tests
	@for prog in $(TEST_PROGRAMS); do \
		echo "=== $$prog"; \
		./$(1) --ast < $$prog; \
		echo "navratovy kod: $$?"; \
		echo; \
	done
endef

test: $(BIN)
	$(call run_tests,$(BIN))

test-fake: $(FAKE_BIN)
	$(call run_tests,$(FAKE_BIN))

e2e: $(BIN)
	$(E2E_RUN) -c ./$(BIN) $(E2E)

e2e-fake: $(FAKE_BIN)
	$(E2E_RUN) -c ./$(FAKE_BIN) $(E2E)

valgrind: $(FAKE_BIN)
	@for prog in $(TEST_PROGRAMS); do \
		printf '%s: ' "$$prog"; \
		valgrind -q --leak-check=full --error-exitcode=100 ./$(FAKE_BIN) < $$prog > /dev/null 2> valgrind.log; \
		code=$$?; \
		if [ $$code -eq 100 ]; then echo "CHYBA PAMETI (valgrind.log)"; exit 1; else echo "ok (kod $$code)"; fi; \
	done
	@rm -f valgrind.log

check:
	clang-format --dry-run --Werror $(FORMAT_FILES)

format:
	clang-format -i $(FORMAT_FILES)

# Checks the required files, packs the archive and builds it in an empty directory with a plain make
zip: clean
	@test -f rozdeleni || { echo "chybi soubor rozdeleni" >&2; exit 1; }
	@test -f rozsireni || { echo "chybi soubor rozsireni" >&2; exit 1; }
	@! grep -q "$$(printf '\r')" rozdeleni rozsireni || { echo "rozdeleni nebo rozsireni ma konce radku CRLF" >&2; exit 1; }
	@awk -F: 'NF != 3 { bad = 1 } { sum += $$3 } END { exit !(sum == 100 && !bad) }' rozdeleni \
		|| { echo "rozdeleni: kazdy radek osobni_cislo:login:procenta, soucet 100" >&2; exit 1; }
	@test -f dokumentace.pdf || echo "VAROVANI: chybi dokumentace.pdf (ve finalnim odevzdani je povinna)" >&2
	zip -q $(LOGIN).zip Makefile rozdeleni rozsireni $(SRCS) $(HDRS) $(wildcard dokumentace.pdf)
	@dir=$$(mktemp -d) && unzip -q $(LOGIN).zip -d $$dir && $(MAKE) -s -C $$dir > /dev/null 2>&1 \
		&& rm -rf $$dir && echo "archiv $(LOGIN).zip se po rozbaleni prelozi" \
		|| { echo "archiv se po rozbaleni NEPRELOZI ($$dir)" >&2; exit 1; }

clean:
	rm -f $(BIN) $(FAKE_BIN) $(OBJS) $(FAKE_OBJS) $(DEPS) valgrind.log $(LOGIN).zip