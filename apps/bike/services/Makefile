CC ?= gcc
CPPFLAGS ?=
CFLAGS ?= -std=c99 -Wall -Wextra -Werror -pedantic -O2
TEST_BIN := tests/.spica-services-test
SOURCES := src/spica_services.c sim/spica_sim.c tests/test_services.c

.PHONY: test clean

test: clean
	$(CC) $(CPPFLAGS) $(CFLAGS) -Iinclude -Isim $(SOURCES) -o $(TEST_BIN)
	@trap 'rm -f $(TEST_BIN)' EXIT; ./$(TEST_BIN)

clean:
	rm -f $(TEST_BIN)
