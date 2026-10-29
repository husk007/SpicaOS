CC ?= cc
CPPFLAGS ?=
CFLAGS ?= -std=c99 -Wall -Wextra -Werror -pedantic -O2
TEST_BIN := tests/.spica-storage-test
NAME_SWAP_BIN := tests/.spica-storage-name-swap-test
SCAN_CLOSE_FAULT_BIN := tests/.spica-storage-scan-close-fault-test
SOURCES := src/spica_storage.c tests/test_storage.c
NAME_SWAP_SOURCES := src/spica_storage.c tests/test_open_name_swap.c
SCAN_CLOSE_FAULT_SOURCES := src/spica_storage.c tests/test_scan_close_fault.c

.PHONY: test clean

test: clean
	@set -eu; trap 'rm -f $(TEST_BIN) $(NAME_SWAP_BIN) $(SCAN_CLOSE_FAULT_BIN)' EXIT; \
		$(CC) $(CPPFLAGS) $(CFLAGS) -Iinclude $(SOURCES) -o $(TEST_BIN); \
		$(CC) $(CPPFLAGS) $(CFLAGS) -Iinclude $(NAME_SWAP_SOURCES) -Wl,--wrap=read -o $(NAME_SWAP_BIN); \
		$(CC) $(CPPFLAGS) $(CFLAGS) -Iinclude $(SCAN_CLOSE_FAULT_SOURCES) -Wl,--wrap=close -Wl,--wrap=fsync -o $(SCAN_CLOSE_FAULT_BIN); \
		./$(TEST_BIN); \
		./$(NAME_SWAP_BIN); \
		./$(SCAN_CLOSE_FAULT_BIN)

clean:
	rm -f $(TEST_BIN) $(NAME_SWAP_BIN) $(SCAN_CLOSE_FAULT_BIN)
