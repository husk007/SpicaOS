CC ?= cc
CPPFLAGS ?=
CFLAGS ?= -std=c99 -Wall -Wextra -Werror -pedantic -O2
BIN := tests/.spica-keys-test
OWNER_BIN := tests/.spica-keys-owner-test
OWNER_INC := -Iinclude -I../ride/include -I../services/include -I../record/include -I../gpx/include -I../storage/include -I../render/include
.PHONY: test clean

test:
	@set -eu; trap 'rm -f $(BIN) $(OWNER_BIN)' EXIT; \
	$(CC) $(CPPFLAGS) $(CFLAGS) -Iinclude -I../ride/include -I../services/include src/spica_keys.c tests/test_keys.c -o $(BIN); \
	./$(BIN); \
	$(CC) $(CPPFLAGS) $(CFLAGS) $(OWNER_INC) src/spica_keys.c src/spica_keys_owner.c tests/test_keys_owner.c -o $(OWNER_BIN); \
	./$(OWNER_BIN)

clean:
	rm -f $(BIN) $(OWNER_BIN)
