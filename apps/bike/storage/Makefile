CC ?= cc
CPPFLAGS ?=
CFLAGS ?= -std=c99 -Wall -Wextra -Werror -pedantic -O2
TEST_BIN := tests/.spica-storage-test
NAME_SWAP_BIN := tests/.spica-storage-name-swap-test
SOURCES := src/spica_storage.c tests/test_storage.c
NAME_SWAP_SOURCES := src/spica_storage.c tests/test_open_name_swap.c

.PHONY: test clean

test: clean
	@set -eu; trap 'rm -f $(TEST_BIN) $(NAME_SWAP_BIN)' EXIT; \
		$(CC) $(CPPFLAGS) $(CFLAGS) -Iinclude $(SOURCES) -o $(TEST_BIN); \
		$(CC) $(CPPFLAGS) $(CFLAGS) -Iinclude $(NAME_SWAP_SOURCES) -Wl,--wrap=read -o $(NAME_SWAP_BIN); \
		./$(TEST_BIN); \
		./$(NAME_SWAP_BIN)

clean:
	rm -f $(TEST_BIN) $(NAME_SWAP_BIN)
