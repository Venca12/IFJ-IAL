CC      = gcc
CFLAGS  = -std=c11 -Wall -Wextra -pedantic
TARGET  = ifj26

SRC_DIR = src
SRCS    = $(wildcard $(SRC_DIR)/*.c)
HDRS    = $(wildcard $(SRC_DIR)/*.h)

.PHONY: build check format clean

build: $(TARGET)
$(TARGET): $(SRCS) $(HDRS)
	$(CC) $(CFLAGS) $(SRCS) -o $@

format:
	clang-format --style=file -i $(SRCS) $(HDRS)

check:
	clang-format --style=file --dry-run -Werror $(SRCS) $(HDRS)

clean:
	rm -rf $(BUILD) $(TARGET)