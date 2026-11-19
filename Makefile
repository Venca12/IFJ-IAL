CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -pedantic -O2
LDLIBS = -lm

SRCS = $(wildcard src/*.c)
OBJS = $(SRCS:.c=.o)
BIN = ifj26

.PHONY: all clean

all: $(BIN)

$(BIN): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^ $(LDLIBS)

src/%.o: src/%.c $(wildcard src/*.h)
	$(CC) $(CFLAGS) -c -o $@ $<

clean:
	rm -f $(BIN) $(OBJS)