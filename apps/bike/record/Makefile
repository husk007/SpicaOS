CC ?= cc
CPPFLAGS ?=
CFLAGS ?= -std=c99 -Wall -Wextra -Werror -pedantic -O2
LDLIBS ?= -lm
TEST_BIN := tests/.spica-record-test
SOURCES := src/spica_record.c ../gpx/src/spica_gpx.c ../storage/src/spica_storage.c tests/test_record.c

.PHONY: test clean

test: clean
	$(CC) $(CPPFLAGS) $(CFLAGS) -Iinclude -I../gpx/include -I../storage/include -I../services/include $(SOURCES) $(LDLIBS) -o $(TEST_BIN)
	@trap 'rm -f $(TEST_BIN)' EXIT; ./$(TEST_BIN); PYTHONDONTWRITEBYTECODE=1 python3 tests/test_record_journal.py

clean:
	rm -f $(TEST_BIN)
