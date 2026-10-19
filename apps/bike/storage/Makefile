CC ?= cc
CPPFLAGS ?=
CFLAGS ?= -std=c99 -Wall -Wextra -Werror -pedantic -O2
TEST_BIN := tests/.spica-storage-test
SOURCES := src/spica_storage.c tests/test_storage.c

.PHONY: test clean

test: clean
	$(CC) $(CPPFLAGS) $(CFLAGS) -Iinclude $(SOURCES) -o $(TEST_BIN)
	@trap 'rm -f $(TEST_BIN)' EXIT; ./$(TEST_BIN)

clean:
	rm -f $(TEST_BIN)
