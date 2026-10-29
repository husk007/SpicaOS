CC ?= cc
CPPFLAGS ?=
CFLAGS ?= -std=c99 -Wall -Wextra -Werror -pedantic -O2
LDLIBS ?= -lm
TEST_BIN := tests/.spica-gpx-test
SOURCES := src/spica_gpx.c tests/test_gpx.c

.PHONY: test clean

test: clean
	@set -eu; trap 'rm -f $(TEST_BIN)' EXIT; \
		$(CC) $(CPPFLAGS) $(CFLAGS) -Iinclude -I../services/include \
		$(SOURCES) $(LDLIBS) -o $(TEST_BIN); \
		./$(TEST_BIN)

clean:
	rm -f $(TEST_BIN)
