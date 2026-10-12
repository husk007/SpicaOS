CC ?= cc
CPPFLAGS ?=
CFLAGS ?= -std=c99 -Wall -Wextra -Werror -pedantic -O2
BIN := tests/.spica-render-test
SOURCES := src/spica_render.c tests/test_render.c

.PHONY: test snapshot clean

test: clean
	$(CC) $(CPPFLAGS) $(CFLAGS) -Iinclude -I../services/include $(SOURCES) -o $(BIN)
	@trap 'rm -f $(BIN)' EXIT; ./$(BIN)

snapshot: clean
	$(CC) $(CPPFLAGS) $(CFLAGS) -Iinclude -I../services/include $(SOURCES) -o $(BIN)
	@trap 'rm -f $(BIN)' EXIT; ./$(BIN) --ppm > tests/dashboard.ppm

clean:
	rm -f $(BIN) tests/dashboard.ppm
