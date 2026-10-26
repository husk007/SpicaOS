CC ?= cc
CPPFLAGS ?=
CFLAGS ?= -std=c99 -Wall -Wextra -Werror -pedantic -O2
LDLIBS ?= -lm
CONTRACT_BIN := tests/.spica-dashboard-contract-test
PIXEL_BIN := tests/.spica-dashboard-pixel-test
RECORD_BIN := tests/.spica-dashboard-record-test
LOOP_BIN := tests/.spica-dashboard-loop-test
INCLUDES := -Iinclude -I../render/include -I../services/include -I../record/include -I../ride/include -I../gpx/include -I../storage/include

.PHONY: test clean

test: clean
	$(CC) $(CPPFLAGS) $(CFLAGS) $(INCLUDES) src/spica_dashboard.c tests/test_dashboard.c $(LDLIBS) -o $(CONTRACT_BIN)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(INCLUDES) src/spica_dashboard.c ../render/src/spica_render.c tests/test_dashboard_pixels.c $(LDLIBS) -o $(PIXEL_BIN)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(INCLUDES) src/spica_dashboard_record.c tests/test_dashboard_record.c $(LDLIBS) -o $(RECORD_BIN)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(INCLUDES) src/spica_dashboard_loop.c tests/test_dashboard_loop.c $(LDLIBS) -o $(LOOP_BIN)
	@set -e; trap 'rm -f $(CONTRACT_BIN) $(PIXEL_BIN) $(RECORD_BIN) $(LOOP_BIN) $(LOOP_BIN)' EXIT; ./$(CONTRACT_BIN); ./$(PIXEL_BIN); ./$(RECORD_BIN); ./$(LOOP_BIN)

clean:
	rm -f $(CONTRACT_BIN) $(PIXEL_BIN) $(RECORD_BIN)
