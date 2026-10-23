CC ?= cc
CPPFLAGS ?=
CFLAGS ?= -std=c99 -Wall -Wextra -Werror -pedantic -O2
LDLIBS ?= -lm
TEST_BIN := tests/.spica-ride-test
SOURCES := src/spica_ride.c tests/test_ride.c

.PHONY: test clean

test: clean
	$(CC) $(CPPFLAGS) $(CFLAGS) -Iinclude -I../services/include $(SOURCES) $(LDLIBS) -o $(TEST_BIN)
	@trap 'rm -f $(TEST_BIN)' EXIT; ./$(TEST_BIN)

clean:
	rm -f $(TEST_BIN)
