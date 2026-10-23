CC ?= cc
CPPFLAGS ?=
CFLAGS ?= -std=c99 -Wall -Wextra -Werror -pedantic -O2
LDLIBS ?= -lm
TEST_BIN := tests/.spica-record-test
PROBE_BIN := tests/.spica-probe-test
PROBE_SOURCES := src/spica_record_probe.c ../storage/src/spica_storage.c tests/test_probe.c
SOURCES := src/spica_record.c ../gpx/src/spica_gpx.c ../storage/src/spica_storage.c tests/test_record.c

.PHONY: test clean

test: clean
	$(CC) $(CPPFLAGS) $(CFLAGS) -Iinclude -I../gpx/include -I../storage/include -I../services/include $(SOURCES) $(LDLIBS) -o $(TEST_BIN)
	$(CC) $(CPPFLAGS) $(CFLAGS) -Iinclude -I../gpx/include -I../storage/include -I../services/include $(PROBE_SOURCES) $(LDLIBS) -o $(PROBE_BIN)
	@trap 'rm -f $(TEST_BIN) $(PROBE_BIN)' EXIT; ./$(TEST_BIN); ./$(PROBE_BIN); PYTHONDONTWRITEBYTECODE=1 python3 tests/test_record_journal.py

clean:
	rm -f $(TEST_BIN) $(PROBE_BIN)
