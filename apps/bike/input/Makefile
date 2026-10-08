CC ?= gcc
CPPFLAGS ?=
CFLAGS ?= -std=c99 -Wall -Wextra -Werror -pedantic -O2
TEST_BIN := tests/.spica-input-test
SOURCES := src/spica_input.c tests/test_input.c

.PHONY: test clean

test: clean
	$(CC) $(CPPFLAGS) $(CFLAGS) -Iinclude -I../services/include $(SOURCES) -o $(TEST_BIN)
	@trap 'rm -f $(TEST_BIN)' EXIT; ./$(TEST_BIN)

clean:
	rm -f $(TEST_BIN)
