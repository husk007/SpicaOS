CC ?= cc
CPPFLAGS ?=
CFLAGS ?= -std=c99 -Wall -Wextra -Werror -pedantic -O2
LDLIBS ?= -lm
TEST_BIN := tests/.spica-record-test
PROBE_BIN := tests/.spica-probe-test
PROBE_CLOSE_FAULT_BIN := tests/.spica-probe-close-fault-test
RESUME_BIN := tests/.spica-resume-test
RESUME_SNAPSHOT_RACE_BIN := tests/.spica-resume-snapshot-race-test
REPAIR_BIN := tests/.spica-repair-test
REPAIR_FIFO_RACE_BIN := tests/.spica-repair-fifo-race-test
REPAIR_SNAPSHOT_RACE_BIN := tests/.spica-repair-snapshot-race-test
PUBLISH_BIN := tests/.spica-publish-test
PUBLISH_PROBE_SWAP_BIN := tests/.spica-publish-probe-swap-test
SUMMARY_BIN := tests/.spica-summary-test
SUMMARY_SOURCE_CHANGE_BIN := tests/.spica-summary-source-change-test
SUMMARY_POSTLINK_BIN := tests/.spica-summary-postlink-test
POSTLINK_CLOSE_FAULT_BIN := tests/.spica-postlink-close-fault-test
OWNER_BIN := tests/.spica-owner-test
RECOVERY_BIN := tests/.spica-recovery-test
STARTUP_BIN := tests/.spica-startup-test
INTEGRATION_BIN := tests/.spica-integration-test
LIVE_INTEGRATION_BIN := tests/.spica-live-integration-test
RUNTIME_BIN := tests/.spica-runtime-test
FLOW_BIN := tests/.spica-flow-test
SCREEN_BIN := tests/.spica-screen-test
SERVICE_LOOP_BIN := tests/.spica-service-loop-test
PROBE_SOURCES := src/spica_record_probe.c ../storage/src/spica_storage.c tests/test_probe.c
# GNU/Linux-only close error injection: invalidate a verified torn prefix.
PROBE_CLOSE_FAULT_SOURCES := src/spica_record_probe.c ../storage/src/spica_storage.c tests/test_probe_close_fault.c
SOURCES := src/spica_record.c ../gpx/src/spica_gpx.c ../storage/src/spica_storage.c tests/test_record.c
RESUME_SOURCES := src/spica_record.c src/spica_record_resume.c src/spica_record_probe.c ../gpx/src/spica_gpx.c ../storage/src/spica_storage.c tests/test_resume.c
# GNU/Linux-only wrapper: change an earlier valid point after the locked GPX probe.
RESUME_SNAPSHOT_RACE_SOURCES := src/spica_record.c src/spica_record_resume.c \
	src/spica_record_probe.c ../gpx/src/spica_gpx.c \
	../storage/src/spica_storage.c tests/test_resume_snapshot_race.c
REPAIR_SOURCES := src/spica_record.c src/spica_record_resume.c src/spica_record_repair.c src/spica_record_probe.c ../gpx/src/spica_gpx.c ../storage/src/spica_storage.c tests/test_repair.c
# GNU/Linux-only linker wrapper: swap a regular journal name to FIFO at openat.
REPAIR_FIFO_RACE_SOURCES := src/spica_record_repair.c tests/test_repair_fifo_race.c
# GNU/Linux-only deterministic semantic/ctime snapshot changes at repair boundaries.
REPAIR_SNAPSHOT_RACE_SOURCES := src/spica_record_repair.c tests/test_repair_snapshot_race.c
PUBLISH_SOURCES := src/spica_record_publish.c src/spica_record_probe.c tests/test_publish.c
# GNU/Linux-only wrapper: append a valid journal record after the final probe.
PUBLISH_PROBE_SWAP_SOURCES := src/spica_record_publish.c src/spica_record_probe.c ../storage/src/spica_storage.c tests/test_publish_probe_swap.c
SUMMARY_SOURCES := src/spica_record_summary.c ../storage/src/spica_storage.c tests/test_summary.c
# GNU/Linux linker wrapper deterministically rewrites GPX during sidecar validation.
SUMMARY_SOURCE_CHANGE_SOURCES := src/spica_record_summary.c ../storage/src/spica_storage.c tests/test_summary_source_change.c
# GNU/Linux-only fsync wrapper: sidecar destination/staging after link.
SUMMARY_POSTLINK_SOURCES := src/spica_record_summary.c ../storage/src/spica_storage.c tests/test_summary_postlink_race.c
# Host-only GNU linker fault: output link succeeds, then temp/source close reports EIO.
POSTLINK_CLOSE_FAULT_SOURCES := src/spica_record_publish.c src/spica_record_summary.c \
	src/spica_record_probe.c ../storage/src/spica_storage.c \
	tests/test_postlink_close_fault.c
OWNER_SOURCES := src/spica_record_owner.c tests/test_owner.c
RECOVERY_SOURCES := src/spica_record_recovery.c tests/test_recovery.c
STARTUP_SOURCES := src/spica_record_startup.c tests/test_startup.c
RUNTIME_SOURCES := src/spica_record_runtime.c tests/test_runtime.c
FLOW_SOURCES := src/spica_record_flow.c tests/test_flow.c
SCREEN_SOURCES := src/spica_record_flow.c src/spica_record_screen.c \
	../render/src/spica_render.c tests/test_screen.c
SERVICE_LOOP_SOURCES := src/spica_record_service_loop.c tests/test_service_loop.c

# Full POSIX host integration: no mocked internal record/ride/GPX/storage APIs.
INTEGRATION_CORE_SOURCES := src/spica_record.c src/spica_record_resume.c \
	src/spica_record_probe.c src/spica_record_publish.c \
	src/spica_record_recovery.c src/spica_record_startup.c \
	src/spica_record_summary.c src/spica_record_owner.c \
	src/spica_record_runtime.c src/spica_record_flow.c \
	../gpx/src/spica_gpx.c ../storage/src/spica_storage.c \
	../ride/src/spica_ride.c
INTEGRATION_SOURCES := $(INTEGRATION_CORE_SOURCES) tests/test_integration.c
LIVE_INTEGRATION_CPPFLAGS := -Iinclude -I../ride/include -I../gpx/include -I../storage/include -I../services/include -I../services/sim -I../render/include -I../keys/include -I../dashboard/include
LIVE_INTEGRATION_SOURCES := $(INTEGRATION_CORE_SOURCES) \
	src/spica_record_screen.c src/spica_record_service_loop.c \
	../keys/src/spica_keys.c ../keys/src/spica_keys_owner.c \
	../dashboard/src/spica_dashboard.c ../dashboard/src/spica_dashboard_record.c \
	../render/src/spica_render.c ../services/src/spica_services.c \
	../services/sim/spica_sim.c tests/test_live_integration.c

.PHONY: test integration clean _integration_run _test_run

# Targeted real-source replay for faster fault/regression diagnosis on a
# complete host checkout; no mocked in-project record dependencies.
integration: clean
	@set -eu; trap '$(MAKE) --no-print-directory clean >/dev/null' EXIT; $(MAKE) --no-print-directory _integration_run

_integration_run:
	$(CC) $(CPPFLAGS) $(CFLAGS) -Iinclude -I../ride/include -I../gpx/include -I../storage/include -I../services/include $(INTEGRATION_SOURCES) $(LDLIBS) -o $(INTEGRATION_BIN)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LIVE_INTEGRATION_CPPFLAGS) $(LIVE_INTEGRATION_SOURCES) $(LDLIBS) -o $(LIVE_INTEGRATION_BIN)
	@set -e; trap 'rm -f $(INTEGRATION_BIN) $(LIVE_INTEGRATION_BIN)' EXIT; ./$(INTEGRATION_BIN); ./$(LIVE_INTEGRATION_BIN)

test: clean
	@set -eu; trap '$(MAKE) --no-print-directory clean >/dev/null' EXIT; $(MAKE) --no-print-directory _test_run

_test_run:
	$(CC) $(CPPFLAGS) $(CFLAGS) -Iinclude -I../gpx/include -I../storage/include -I../services/include $(SOURCES) $(LDLIBS) -o $(TEST_BIN)
	$(CC) $(CPPFLAGS) $(CFLAGS) -Iinclude -I../gpx/include -I../storage/include -I../services/include $(PROBE_SOURCES) -Wl,--wrap=read $(LDLIBS) -o $(PROBE_BIN)
	$(CC) $(CPPFLAGS) $(CFLAGS) -Iinclude -I../storage/include $(PROBE_CLOSE_FAULT_SOURCES) -Wl,--wrap=close $(LDLIBS) -o $(PROBE_CLOSE_FAULT_BIN)
	$(CC) $(CPPFLAGS) $(CFLAGS) -Iinclude -I../gpx/include -I../storage/include -I../services/include $(RESUME_SOURCES) $(LDLIBS) -o $(RESUME_BIN)
	$(CC) $(CPPFLAGS) $(CFLAGS) -Iinclude -I../gpx/include -I../storage/include -I../services/include $(RESUME_SNAPSHOT_RACE_SOURCES) -Wl,--wrap=spica_record_probe -Wl,--wrap=close $(LDLIBS) -o $(RESUME_SNAPSHOT_RACE_BIN)
	$(CC) $(CPPFLAGS) $(CFLAGS) -Iinclude -I../gpx/include -I../storage/include -I../services/include $(REPAIR_SOURCES) $(LDLIBS) -o $(REPAIR_BIN)
	$(CC) $(CPPFLAGS) $(CFLAGS) -Iinclude -I../storage/include $(REPAIR_FIFO_RACE_SOURCES) -Wl,--wrap=openat $(LDLIBS) -o $(REPAIR_FIFO_RACE_BIN)
	$(CC) $(CPPFLAGS) $(CFLAGS) -Iinclude -I../storage/include $(REPAIR_SNAPSHOT_RACE_SOURCES) -Wl,--wrap=fstatat $(LDLIBS) -o $(REPAIR_SNAPSHOT_RACE_BIN)
	$(CC) $(CPPFLAGS) $(CFLAGS) -Iinclude -I../storage/include $(PUBLISH_SOURCES) $(LDLIBS) -o $(PUBLISH_BIN)
	$(CC) $(CPPFLAGS) $(CFLAGS) -Iinclude -I../storage/include $(PUBLISH_PROBE_SWAP_SOURCES) -Wl,--wrap=spica_record_probe -Wl,--wrap=fsync $(LDLIBS) -o $(PUBLISH_PROBE_SWAP_BIN)
	$(CC) $(CPPFLAGS) $(CFLAGS) -Iinclude -I../ride/include -I../storage/include -I../services/include $(SUMMARY_SOURCES) $(LDLIBS) -o $(SUMMARY_BIN)
	$(CC) $(CPPFLAGS) $(CFLAGS) -Iinclude -I../ride/include -I../storage/include -I../services/include $(SUMMARY_SOURCE_CHANGE_SOURCES) -Wl,--wrap=fstatat $(LDLIBS) -o $(SUMMARY_SOURCE_CHANGE_BIN)
	$(CC) $(CPPFLAGS) $(CFLAGS) -Iinclude -I../ride/include -I../storage/include -I../services/include $(SUMMARY_POSTLINK_SOURCES) -Wl,--wrap=fsync $(LDLIBS) -o $(SUMMARY_POSTLINK_BIN)
	$(CC) $(CPPFLAGS) $(CFLAGS) -Iinclude -I../ride/include -I../storage/include -I../services/include $(POSTLINK_CLOSE_FAULT_SOURCES) -Wl,--wrap=linkat -Wl,--wrap=close $(LDLIBS) -o $(POSTLINK_CLOSE_FAULT_BIN)
	$(CC) $(CPPFLAGS) $(CFLAGS) -Iinclude -I../ride/include -I../gpx/include -I../storage/include -I../services/include $(OWNER_SOURCES) $(LDLIBS) -o $(OWNER_BIN)
	$(CC) $(CPPFLAGS) $(CFLAGS) -Iinclude -I../ride/include -I../gpx/include -I../storage/include -I../services/include $(RECOVERY_SOURCES) $(LDLIBS) -o $(RECOVERY_BIN)
	$(CC) $(CPPFLAGS) $(CFLAGS) -Iinclude -I../ride/include -I../gpx/include -I../storage/include -I../services/include $(STARTUP_SOURCES) $(LDLIBS) -o $(STARTUP_BIN)
	$(CC) $(CPPFLAGS) $(CFLAGS) -Iinclude -I../ride/include -I../gpx/include -I../storage/include -I../services/include $(INTEGRATION_SOURCES) $(LDLIBS) -o $(INTEGRATION_BIN)
	$(CC) $(CPPFLAGS) $(CFLAGS) -Iinclude -I../ride/include -I../gpx/include -I../storage/include -I../services/include $(RUNTIME_SOURCES) $(LDLIBS) -o $(RUNTIME_BIN)
	$(CC) $(CPPFLAGS) $(CFLAGS) -Iinclude -I../ride/include -I../gpx/include -I../storage/include -I../services/include $(FLOW_SOURCES) $(LDLIBS) -o $(FLOW_BIN)
	$(CC) $(CPPFLAGS) $(CFLAGS) -Iinclude -I../ride/include -I../gpx/include -I../storage/include -I../services/include -I../render/include $(SCREEN_SOURCES) $(LDLIBS) -o $(SCREEN_BIN)
	$(CC) $(CPPFLAGS) $(CFLAGS) -Iinclude -I../ride/include -I../gpx/include -I../storage/include -I../services/include -I../render/include -I../keys/include -I../dashboard/include $(SERVICE_LOOP_SOURCES) $(LDLIBS) -o $(SERVICE_LOOP_BIN)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LIVE_INTEGRATION_CPPFLAGS) $(LIVE_INTEGRATION_SOURCES) $(LDLIBS) -o $(LIVE_INTEGRATION_BIN)
	@set -e; trap 'rm -f $(LIVE_INTEGRATION_BIN) $(SERVICE_LOOP_BIN) $(SCREEN_BIN) $(INTEGRATION_BIN) $(RUNTIME_BIN) $(FLOW_BIN) $(STARTUP_BIN) $(TEST_BIN) $(PROBE_BIN) $(PROBE_CLOSE_FAULT_BIN) $(RESUME_BIN) $(RESUME_SNAPSHOT_RACE_BIN) $(REPAIR_BIN) $(REPAIR_FIFO_RACE_BIN) $(REPAIR_SNAPSHOT_RACE_BIN) $(PUBLISH_BIN) $(PUBLISH_PROBE_SWAP_BIN) $(SUMMARY_BIN) $(SUMMARY_SOURCE_CHANGE_BIN) $(SUMMARY_POSTLINK_BIN) $(POSTLINK_CLOSE_FAULT_BIN) $(OWNER_BIN) $(RECOVERY_BIN)' EXIT; ./$(TEST_BIN); ./$(PROBE_BIN); ./$(PROBE_CLOSE_FAULT_BIN); ./$(RESUME_BIN); ./$(RESUME_SNAPSHOT_RACE_BIN); ./$(REPAIR_BIN); ./$(REPAIR_FIFO_RACE_BIN); ./$(REPAIR_SNAPSHOT_RACE_BIN); ./$(PUBLISH_BIN); ./$(PUBLISH_PROBE_SWAP_BIN); ./$(SUMMARY_BIN); ./$(SUMMARY_SOURCE_CHANGE_BIN); ./$(SUMMARY_POSTLINK_BIN); ./$(POSTLINK_CLOSE_FAULT_BIN); ./$(OWNER_BIN); ./$(RECOVERY_BIN); ./$(STARTUP_BIN); ./$(INTEGRATION_BIN); ./$(LIVE_INTEGRATION_BIN); ./$(RUNTIME_BIN); ./$(FLOW_BIN); ./$(SCREEN_BIN); ./$(SERVICE_LOOP_BIN); PYTHONDONTWRITEBYTECODE=1 python3 tests/test_record_journal.py

clean:
	rm -f $(LIVE_INTEGRATION_BIN) $(SERVICE_LOOP_BIN) $(SCREEN_BIN) $(FLOW_BIN) $(RUNTIME_BIN) $(INTEGRATION_BIN) $(STARTUP_BIN) $(TEST_BIN) $(PROBE_BIN) $(PROBE_CLOSE_FAULT_BIN) $(RESUME_BIN) $(RESUME_SNAPSHOT_RACE_BIN) $(REPAIR_BIN) $(REPAIR_FIFO_RACE_BIN) $(REPAIR_SNAPSHOT_RACE_BIN) $(PUBLISH_BIN) $(PUBLISH_PROBE_SWAP_BIN) $(SUMMARY_BIN) $(SUMMARY_SOURCE_CHANGE_BIN) $(SUMMARY_POSTLINK_BIN) $(POSTLINK_CLOSE_FAULT_BIN) $(OWNER_BIN) $(RECOVERY_BIN)
