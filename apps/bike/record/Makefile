CC ?= cc
CPPFLAGS ?=
CFLAGS ?= -std=c99 -Wall -Wextra -Werror -pedantic -O2
LDLIBS ?= -lm
TEST_BIN := tests/.spica-record-test
PROBE_BIN := tests/.spica-probe-test
RESUME_BIN := tests/.spica-resume-test
REPAIR_BIN := tests/.spica-repair-test
PUBLISH_BIN := tests/.spica-publish-test
PROBE_SOURCES := src/spica_record_probe.c ../storage/src/spica_storage.c tests/test_probe.c
SOURCES := src/spica_record.c ../gpx/src/spica_gpx.c ../storage/src/spica_storage.c tests/test_record.c
RESUME_SOURCES := src/spica_record.c src/spica_record_resume.c src/spica_record_probe.c ../gpx/src/spica_gpx.c ../storage/src/spica_storage.c tests/test_resume.c
REPAIR_SOURCES := src/spica_record.c src/spica_record_resume.c src/spica_record_repair.c src/spica_record_probe.c ../gpx/src/spica_gpx.c ../storage/src/spica_storage.c tests/test_repair.c
PUBLISH_SOURCES := src/spica_record_publish.c src/spica_record_probe.c tests/test_publish.c

.PHONY: test clean

test: clean
	$(CC) $(CPPFLAGS) $(CFLAGS) -Iinclude -I../gpx/include -I../storage/include -I../services/include $(SOURCES) $(LDLIBS) -o $(TEST_BIN)
	$(CC) $(CPPFLAGS) $(CFLAGS) -Iinclude -I../gpx/include -I../storage/include -I../services/include $(PROBE_SOURCES) $(LDLIBS) -o $(PROBE_BIN)
	$(CC) $(CPPFLAGS) $(CFLAGS) -Iinclude -I../gpx/include -I../storage/include -I../services/include $(RESUME_SOURCES) $(LDLIBS) -o $(RESUME_BIN)
	$(CC) $(CPPFLAGS) $(CFLAGS) -Iinclude -I../gpx/include -I../storage/include -I../services/include $(REPAIR_SOURCES) $(LDLIBS) -o $(REPAIR_BIN)
	$(CC) $(CPPFLAGS) $(CFLAGS) -Iinclude -I../storage/include $(PUBLISH_SOURCES) $(LDLIBS) -o $(PUBLISH_BIN)
	@trap 'rm -f $(TEST_BIN) $(PROBE_BIN) $(RESUME_BIN) $(REPAIR_BIN) $(PUBLISH_BIN)' EXIT; ./$(TEST_BIN); ./$(PROBE_BIN); ./$(RESUME_BIN); ./$(REPAIR_BIN); ./$(PUBLISH_BIN); PYTHONDONTWRITEBYTECODE=1 python3 tests/test_record_journal.py

clean:
	rm -f $(TEST_BIN) $(PROBE_BIN) $(RESUME_BIN) $(REPAIR_BIN) $(PUBLISH_BIN)
