CC ?= cc
CPPFLAGS ?=
CFLAGS ?= -std=c99 -Wall -Wextra -Werror -pedantic -O2
BIN := tests/.spica-keys-test
.PHONY: test clean

test:
	@set -eu; trap 'rm -f $(BIN)' EXIT; \
	$(CC) $(CPPFLAGS) $(CFLAGS) -Iinclude -I../ride/include -I../services/include src/spica_keys.c tests/test_keys.c -o $(BIN); \
	./$(BIN)

clean:
	rm -f $(BIN)
