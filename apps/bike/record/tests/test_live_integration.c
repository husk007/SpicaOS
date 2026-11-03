#define _POSIX_C_SOURCE 200809L
#include "spica_record_service_loop.h"
#include "spica_sim.h"

#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

/* End-to-end host replay with real ride/GPX/storage/flow/screen code.
 * Only the physical service interfaces are simulated. */
typedef struct {
    char path[sizeof("/tmp/spica-live-it-XXXXXX")];
    int dirfd;
    spica_sim_t sim;
    spica_services_t services;
    spica_record_flow_t flow;
    spica_record_service_loop_t loop;
    spica_canvas_t canvas;
    spica_ride_config_t ride;
    spica_gpx_config_t gpx;
    spica_record_flow_request_t request;
} fixture_t;

static fixture_t test;
static uint16_t pixels[320u * 480u];

static void fixture_open(void)
{
    spica_store_status_t result;
    memset(&test, 0, sizeof(test));
    memcpy(test.path, "/tmp/spica-live-it-XXXXXX", sizeof(test.path));
    assert(mkdtemp(test.path) != NULL);
    test.dirfd = open(test.path, O_RDONLY | O_DIRECTORY);
    assert(test.dirfd >= 0);
    test.ride = spica_ride_default_config();
    test.gpx = spica_gpx_default_config();
    test.request = (spica_record_flow_request_t){
        "ride.srl", "ride.gpx", "ride.summary", &test.ride, &test.gpx, 1000u
    };
    spica_record_flow_init(&test.flow);
    result = spica_record_flow_scan(&test.flow, test.dirfd, "ride.srl");
    assert(result.code == SPICA_STORE_MISSING);
    assert(test.flow.option_count == 1u);
    assert(spica_canvas_bind(&test.canvas, pixels, 320u * 480u,
                             320u, 480u, 320u));
    spica_sim_init(&test.sim);
    test.sim.monotonic_ms = 1000u;
    spica_sim_bind(&test.sim, &test.services);
}

static void fixture_close(void)
{
    static const char *const names[] = {
        "ride.srl", "ride.gpx", "ride.summary", ".ride.gpx.pending",
        ".ride.summary.pending", "fresh.srl", "fresh.gpx",
        "fresh.summary", ".fresh.gpx.pending", ".fresh.summary.pending"
    };
    size_t i;
    assert(!test.loop.started);
    for (i = 0u; i < sizeof(names) / sizeof(names[0]); ++i)
        assert(unlinkat(test.dirfd, names[i], 0) == 0 || errno == ENOENT);
    assert(close(test.dirfd) == 0);
    assert(rmdir(test.path) == 0);
}

static void start_loop(void)
{
    assert(spica_record_service_loop_start(&test.loop, &test.services,
            &test.flow, &test.canvas, &test.request) == SPICA_OK);
}

static void queue_key(spica_input_action_t action)
{
    spica_input_event_t event = { action, true, false, test.sim.monotonic_ms };
    assert(spica_sim_push_input(&test.sim, &event) == SPICA_OK);
}

static void release_key(spica_input_action_t action)
{
    spica_input_event_t event = { action, false, false, test.sim.monotonic_ms };
    assert(spica_sim_push_input(&test.sim, &event) == SPICA_OK);
}

static void begin_ride(void)
{
    queue_key(SPICA_INPUT_CONFIRM);
    assert(spica_record_service_loop_step(&test.loop) == SPICA_OK);
    assert(test.flow.runtime.state == SPICA_RUNTIME_RECORDING);
}

static void position(uint64_t monotonic_ms, int64_t utc_ms, double latitude)
{
    spica_gps_fix_t fix = {0};
    fix.valid = true;
    fix.fix_quality = 1u;
    fix.latitude_deg = latitude;
    fix.longitude_deg = 21.0;
    fix.speed_mps = 5.0f;
    fix.utc_ms = utc_ms;
    test.sim.monotonic_ms = monotonic_ms;
    assert(spica_sim_push_gps(&test.sim, &fix) == SPICA_OK);
    assert(spica_record_service_loop_step(&test.loop) == SPICA_OK);
}

static void file_text(const char *name, char *text, size_t cap)
{
    int fd = openat(test.dirfd, name, O_RDONLY | O_NOFOLLOW);
    ssize_t count = 0;
    size_t used = 0u;
    assert(fd >= 0 && cap > 1u);
    while (used < cap - 1u &&
           (count = read(fd, text + used, cap - used - 1u)) > 0)
        used += (size_t)count;
    assert(used < cap - 1u && count == 0);
    assert(close(fd) == 0);
    text[used] = '\0';
}

static void test_finish_with_real_recording(void)
{
    char xml[8192], summary[4096];
    spica_record_probe_t probe;
    unsigned i;
    fixture_open();
    start_loop();
    assert(test.sim.frames_presented == 1u);
    begin_ride();
    /* One bounded queue must support a much longer ride replay than its
     * eight-slot capacity when each GPS fix is consumed by the loop. */
    for (i = 0u; i < 20u; ++i) {
        position(1500u + i * 1500u, INT64_C(1700000000000) +
                 (int64_t)(i * 1500u), 52.0 + (double)i * 0.00001);
    }
    test.sim.monotonic_ms = 31000u;
    queue_key(SPICA_INPUT_START_STOP);
    assert(spica_record_service_loop_step(&test.loop) == SPICA_OK);
    assert(test.flow.runtime.state == SPICA_RUNTIME_COMPLETE);
    assert(spica_record_service_loop_stop(&test.loop) == SPICA_OK);
    assert(spica_record_probe(test.dirfd, "ride.srl", &probe).code == SPICA_STORE_OK);
    assert(probe.finished && probe.points == 20u);
    file_text("ride.gpx", xml, sizeof(xml));
    assert(strstr(xml, "<trkpt ") != NULL);
    file_text("ride.summary", summary, sizeof(summary));
    assert(strstr(summary, "status=finished\n") != NULL);
    assert(strstr(summary, "metrics=available\n") != NULL);
    fixture_close();
}

static void test_service_fault_explicit_interrupt_and_recovery(void)
{
    char xml[8192], summary[4096];
    spica_store_status_t scanned;
    fixture_open();
    start_loop();
    begin_ride();
    position(1500u, INT64_C(1700000000000), 52.0);
    /* This point has not reached the periodic checkpoint when GPS fails.
     * Owner-approved interruption must sync it before the close, without
     * requiring the broken GPS/clock/display service to recover. */
    assert(test.flow.runtime.owner.recorder.pending_checkpoint);
    assert(test.flow.runtime.owner.recorder.last_checkpoint_ms == 1000u);
    spica_sim_set_available(&test.sim, SPICA_SIM_GPS, false);
    test.sim.monotonic_ms = 2000u;
    assert(spica_record_service_loop_step(&test.loop) == SPICA_ERR_UNAVAILABLE);
    assert(test.loop.faulted);
    assert(spica_record_service_loop_stop(&test.loop) == SPICA_ERR_UNAVAILABLE);
    assert(spica_record_service_loop_interrupt(&test.loop) == SPICA_OK);
    assert(!test.flow.runtime.owner.recorder.pending_checkpoint);
    /* The interrupt checkpoint is stamped with the last observed fix time
     * (1500 ms), not the failed service clock (2000 ms). */
    assert(test.flow.runtime.owner.recorder.last_checkpoint_ms == 1500u);
    assert(test.flow.runtime.state == SPICA_RUNTIME_INTERRUPTED);
    assert(spica_record_service_loop_stop(&test.loop) == SPICA_OK);

    /* Fresh read-only scan: no automatic recovery, deletion or rewrite. */
    memset(&test.loop, 0, sizeof(test.loop));
    spica_record_flow_init(&test.flow);
    scanned = spica_record_flow_scan(&test.flow, test.dirfd, "ride.srl");
    assert(scanned.code == SPICA_STORE_OK);
    assert(test.flow.runtime.startup.kind == SPICA_STARTUP_CLEAN_UNFINISHED);
    assert(test.flow.option_count == 3u);
    spica_sim_init(&test.sim);
    test.sim.monotonic_ms = 5000u;
    spica_sim_bind(&test.sim, &test.services);
    start_loop();
    queue_key(SPICA_INPUT_PAGE_NEXT);
    assert(spica_record_service_loop_step(&test.loop) == SPICA_ERR_AGAIN);
    assert(test.flow.options[test.flow.selected] == SPICA_FLOW_RECOVER);
    queue_key(SPICA_INPUT_CONFIRM);
    assert(spica_record_service_loop_step(&test.loop) == SPICA_OK);
    assert(test.flow.runtime.state == SPICA_RUNTIME_RECOVERED);
    assert(spica_record_service_loop_stop(&test.loop) == SPICA_OK);
    file_text("ride.gpx", xml, sizeof(xml));
    assert(strstr(xml, "<trkpt ") != NULL);
    file_text("ride.summary", summary, sizeof(summary));
    assert(strstr(summary, "status=recovered\n") != NULL);
    assert(strstr(summary, "metrics=unavailable\n") != NULL);
    fixture_close();
}

static void test_readonly_refuses_start(void)
{
    fixture_open();
    test.sim.storage.read_only = true;
    start_loop();
    queue_key(SPICA_INPUT_CONFIRM);
    assert(spica_record_service_loop_step(&test.loop) == SPICA_ERR_UNAVAILABLE);
    assert(!test.loop.faulted && !test.flow.dispatched);
    assert(test.flow.runtime.state == SPICA_RUNTIME_AWAITING_CHOICE);
    assert(spica_record_service_loop_stop(&test.loop) == SPICA_OK);
    assert(faccessat(test.dirfd, "ride.srl", F_OK, AT_SYMLINK_NOFOLLOW) == -1);
    assert(errno == ENOENT);
    fixture_close();
}

/* The complete host path must not abandon an unfinished journal from a
 * held CONFIRM key. The old journal stays untouched; the new ride uses
 * distinct names after two independent press edges and explicit selection. */
static void test_abandon_requires_fresh_confirmation(void)
{
    spica_store_status_t scanned;
    spica_record_probe_t old_probe, new_probe;

    fixture_open();
    start_loop();
    begin_ride();
    position(1500u, INT64_C(1700000000000), 52.0);
    assert(spica_record_service_loop_interrupt(&test.loop) == SPICA_OK);
    assert(spica_record_service_loop_stop(&test.loop) == SPICA_OK);

    spica_record_flow_init(&test.flow);
    scanned = spica_record_flow_scan(&test.flow, test.dirfd, "ride.srl");
    assert(scanned.code == SPICA_STORE_OK);
    assert(test.flow.runtime.startup.kind == SPICA_STARTUP_CLEAN_UNFINISHED);
    assert(test.flow.option_count == 3u);
    test.request.new_journal_name = "fresh.srl";
    test.request.gpx_name = "fresh.gpx";
    test.request.summary_name = "fresh.summary";
    spica_sim_init(&test.sim);
    test.sim.monotonic_ms = 4000u;
    spica_sim_bind(&test.sim, &test.services);
    start_loop();

    queue_key(SPICA_INPUT_PAGE_NEXT);
    assert(spica_record_service_loop_step(&test.loop) == SPICA_ERR_AGAIN);
    release_key(SPICA_INPUT_PAGE_NEXT);
    assert(spica_record_service_loop_step(&test.loop) == SPICA_ERR_AGAIN);
    queue_key(SPICA_INPUT_PAGE_NEXT);
    assert(spica_record_service_loop_step(&test.loop) == SPICA_ERR_AGAIN);
    assert(test.flow.options[test.flow.selected] == SPICA_FLOW_NEW_RIDE);

    queue_key(SPICA_INPUT_CONFIRM);
    assert(spica_record_service_loop_step(&test.loop) == SPICA_ERR_AGAIN);
    assert(test.flow.confirm_abandon && !test.flow.dispatched);
    /* A stale queued release predating the warning press is not the
     * physical release required to abandon the existing SRL1 journal. */
    test.sim.monotonic_ms = 4100u;
    {
        spica_input_event_t stale_release = {
            SPICA_INPUT_CONFIRM, false, false, 3900u
        };
        assert(spica_sim_push_input(&test.sim, &stale_release) == SPICA_OK);
    }
    assert(spica_record_service_loop_step(&test.loop) == SPICA_ERR_AGAIN);
    assert(!test.flow.confirm_released && !test.flow.dispatched);
    assert(test.loop.key_held[SPICA_INPUT_CONFIRM]);
    /* A second pressed event without a release is not fresh consent. */
    queue_key(SPICA_INPUT_CONFIRM);
    assert(spica_record_service_loop_step(&test.loop) == SPICA_ERR_AGAIN);
    assert(test.flow.confirm_abandon && !test.flow.dispatched);
    assert(faccessat(test.dirfd, "fresh.srl", F_OK, AT_SYMLINK_NOFOLLOW) == -1);
    assert(errno == ENOENT);

    release_key(SPICA_INPUT_CONFIRM);
    assert(spica_record_service_loop_step(&test.loop) == SPICA_ERR_AGAIN);
    queue_key(SPICA_INPUT_CONFIRM);
    assert(spica_record_service_loop_step(&test.loop) == SPICA_OK);
    assert(test.flow.dispatched);
    assert(test.flow.runtime.state == SPICA_RUNTIME_RECORDING);
    position(5500u, INT64_C(1700000005500), 52.001);
    test.sim.monotonic_ms = 6000u;
    queue_key(SPICA_INPUT_START_STOP);
    assert(spica_record_service_loop_step(&test.loop) == SPICA_OK);
    assert(test.flow.runtime.state == SPICA_RUNTIME_COMPLETE);
    assert(spica_record_service_loop_stop(&test.loop) == SPICA_OK);

    assert(spica_record_probe(test.dirfd, "ride.srl", &old_probe).code ==
           SPICA_STORE_OK);
    assert(!old_probe.finished && old_probe.points == 1u);
    assert(spica_record_probe(test.dirfd, "fresh.srl", &new_probe).code ==
           SPICA_STORE_OK);
    assert(new_probe.finished && new_probe.points == 1u);
    assert(faccessat(test.dirfd, "ride.gpx", F_OK, AT_SYMLINK_NOFOLLOW) == -1);
    assert(errno == ENOENT);
    fixture_close();
}

/* Resuming a clean unfinished SRL1 stream is a different recording epoch.
 * The first journal stays intact until the explicitly resumed writer
 * finalizes it; a fresh segment and unknown whole-trip metrics are mandatory.
 * Exercise the real owner, flow, GPX and POSIX storage implementations. */
static void test_continue_real_services_preserves_metric_provenance(void)
{
    spica_store_status_t scanned;
    spica_record_probe_t probe;
    char xml[8192], summary[4096];

    fixture_open();
    start_loop();
    begin_ride();
    position(1500u, INT64_C(1700000000000), 52.0);
    assert(spica_record_service_loop_interrupt(&test.loop) == SPICA_OK);
    assert(test.flow.runtime.state == SPICA_RUNTIME_INTERRUPTED);
    assert(spica_record_service_loop_stop(&test.loop) == SPICA_OK);
    assert(spica_record_probe(test.dirfd, "ride.srl", &probe).code ==
           SPICA_STORE_OK);
    assert(!probe.finished && probe.points == 1u);
    assert(faccessat(test.dirfd, "ride.gpx", F_OK, AT_SYMLINK_NOFOLLOW) == -1);
    assert(errno == ENOENT);

    spica_record_flow_init(&test.flow);
    scanned = spica_record_flow_scan(&test.flow, test.dirfd, "ride.srl");
    assert(scanned.code == SPICA_STORE_OK);
    assert(test.flow.runtime.startup.kind == SPICA_STARTUP_CLEAN_UNFINISHED);
    assert(test.flow.options[0] == SPICA_FLOW_CONTINUE);

    /* A new service clock must not inherit the first session's monotonic
     * anchor. The persisted GPX time/point provenance is retained. */
    spica_sim_init(&test.sim);
    test.sim.monotonic_ms = 5000u;
    spica_sim_bind(&test.sim, &test.services);
    start_loop();
    queue_key(SPICA_INPUT_CONFIRM);
    assert(spica_record_service_loop_step(&test.loop) == SPICA_OK);
    assert(test.flow.runtime.state == SPICA_RUNTIME_RECORDING);
    assert(!spica_ride_owner_has_full_trip_metrics(
               &test.flow.runtime.owner));

    position(6500u, INT64_C(1700000005000), 52.00001);
    test.sim.monotonic_ms = 7500u;
    queue_key(SPICA_INPUT_START_STOP);
    assert(spica_record_service_loop_step(&test.loop) == SPICA_OK);
    assert(test.flow.runtime.state == SPICA_RUNTIME_COMPLETE);
    assert(spica_record_service_loop_stop(&test.loop) == SPICA_OK);

    assert(spica_record_probe(test.dirfd, "ride.srl", &probe).code ==
           SPICA_STORE_OK);
    assert(probe.finished && probe.points == 2u && probe.segments == 2u);
    file_text("ride.gpx", xml, sizeof(xml));
    assert(strstr(xml, "<trkpt ") != NULL);
    file_text("ride.summary", summary, sizeof(summary));
    assert(strstr(summary, "status=continued_after_restart\n") != NULL);
    assert(strstr(summary, "metrics=unavailable\n") != NULL);
    fixture_close();
}


/* A display adapter can start successfully but reject its first frame.
 * With no live writer all services must roll back cleanly and permit a
 * fresh start. An already-open real SRL1 journal instead remains explicitly
 * interruptible; losing the display is not consent to finalize/delete it. */
static spica_result_t reject_first_frame(void *ctx, const spica_frame_t *frame)
{
    assert(ctx == &test.sim);
    assert(frame != NULL && frame->pixels == pixels &&
           frame->width == 320u && frame->height == 480u);
    return SPICA_ERR_IO;
}

static void test_failed_first_frame_nonlive_restarts_cleanly(void)
{
    unsigned i;
    fixture_open();
    test.services.display.present = reject_first_frame;
    assert(spica_record_service_loop_start(&test.loop, &test.services,
        &test.flow, &test.canvas, &test.request) == SPICA_ERR_IO);
    assert(!test.loop.started && !test.loop.services_started &&
           !test.loop.faulted);
    for (i = 0u; i < (unsigned)SPICA_SIM_SERVICE_COUNT; ++i)
        assert(!test.sim.started[i]);
    assert(spica_record_service_loop_stop(&test.loop) ==
           SPICA_ERR_NOT_STARTED);
    assert(faccessat(test.dirfd, "ride.srl", F_OK, AT_SYMLINK_NOFOLLOW) == -1);
    assert(errno == ENOENT);
    spica_sim_bind(&test.sim, &test.services);
    start_loop();
    assert(test.sim.frames_presented == 1u);
    assert(spica_record_service_loop_stop(&test.loop) == SPICA_OK);
    fixture_close();
}

static void test_failed_first_frame_retains_live_real_journal(void)
{
    spica_input_event_t confirm = {
        SPICA_INPUT_CONFIRM, true, false, 1000u
    };
    spica_record_probe_t probe;
    unsigned i;
    fixture_open();
    assert(spica_record_flow_input(&test.flow, &confirm,
                                   &test.request) == SPICA_OK);
    assert(test.flow.runtime.state == SPICA_RUNTIME_RECORDING);
    test.services.display.present = reject_first_frame;
    assert(spica_record_service_loop_start(&test.loop, &test.services,
        &test.flow, &test.canvas, &test.request) == SPICA_ERR_IO);
    assert(test.loop.started && test.loop.services_started && test.loop.faulted);
    for (i = 0u; i < (unsigned)SPICA_SIM_SERVICE_COUNT; ++i)
        assert(test.sim.started[i]);
    assert(spica_record_service_loop_step(&test.loop) == SPICA_ERR_INVALID);
    assert(spica_record_service_loop_stop(&test.loop) == SPICA_ERR_UNAVAILABLE);
    /* The explicit close succeeds even when the error redraw also fails. */
    assert(spica_record_service_loop_interrupt(&test.loop) == SPICA_ERR_IO);
    assert(test.flow.runtime.state == SPICA_RUNTIME_INTERRUPTED);
    assert(spica_record_service_loop_interrupt(&test.loop) == SPICA_ERR_INVALID);
    assert(spica_record_service_loop_stop(&test.loop) == SPICA_OK);
    for (i = 0u; i < (unsigned)SPICA_SIM_SERVICE_COUNT; ++i)
        assert(!test.sim.started[i]);
    assert(spica_record_probe(test.dirfd, "ride.srl", &probe).code ==
           SPICA_STORE_OK);
    assert(!probe.finished && !probe.torn_tail && probe.points == 0u);
    assert(faccessat(test.dirfd, "ride.gpx", F_OK, AT_SYMLINK_NOFOLLOW) == -1);
    assert(errno == ENOENT);
    fixture_close();
}

/* The GPX writer may already be open before a host loop is attached.
 * A GPS service-start failure must not strand that journal when the
 * common services contract rolls back partially started adapters. */
static void test_live_service_start_rollback_preserves_journal(void)
{
    spica_input_event_t confirm = {
        SPICA_INPUT_CONFIRM, true, false, 1000u
    };
    spica_record_probe_t probe;

    fixture_open();
    assert(spica_record_flow_input(&test.flow, &confirm,
                                   &test.request) == SPICA_OK);
    assert(test.flow.runtime.state == SPICA_RUNTIME_RECORDING);
    spica_sim_set_available(&test.sim, SPICA_SIM_GPS, false);
    assert(spica_record_service_loop_start(&test.loop, &test.services,
        &test.flow, &test.canvas, &test.request) == SPICA_ERR_UNAVAILABLE);
    assert(test.loop.started && test.loop.faulted &&
           !test.loop.services_started);
    assert(!test.sim.started[SPICA_SIM_CLOCK] &&
           !test.sim.started[SPICA_SIM_STORAGE] &&
           !test.sim.started[SPICA_SIM_DISPLAY]);
    assert(spica_record_service_loop_step(&test.loop) == SPICA_ERR_INVALID);
    assert(spica_record_service_loop_stop(&test.loop) ==
           SPICA_ERR_UNAVAILABLE);
    assert(spica_record_service_loop_interrupt(&test.loop) == SPICA_OK);
    assert(test.flow.runtime.state == SPICA_RUNTIME_INTERRUPTED);
    assert(spica_record_service_loop_stop(&test.loop) == SPICA_OK);
    assert(spica_record_probe(test.dirfd, "ride.srl", &probe).code ==
           SPICA_STORE_OK);
    assert(!probe.finished && !probe.torn_tail && probe.points == 0u);
    assert(faccessat(test.dirfd, "ride.gpx", F_OK, AT_SYMLINK_NOFOLLOW) == -1);
    assert(errno == ENOENT);
    fixture_close();
}

/* A valid GPS fix can follow a silence longer than the ride-engine
 * stale threshold but shorter than the GPX codec's max gap. Neither a
 * clock tick nor the arriving fix may bridge that missing GPS interval. */
static void test_stale_gps_silence_splits_real_gpx(void)
{
    unsigned with_idle_tick;
    for (with_idle_tick = 0u; with_idle_tick < 2u; ++with_idle_tick) {
        spica_record_probe_t probe;
        char xml[8192];
        fixture_open();
        start_loop();
        begin_ride();
        position(1500u, INT64_C(1700000000000), 52.0);
        assert(test.flow.runtime.owner.ride.metrics.gps_fresh);
        assert(!test.flow.runtime.owner.recorder.codec.segment_break);
        if (with_idle_tick) {
            test.sim.monotonic_ms = 4500u; /* Exactly stale_after_ms. */
            assert(spica_record_service_loop_step(&test.loop) == SPICA_OK);
            assert(test.flow.runtime.owner.ride.metrics.gps_fresh);
            assert(!test.flow.runtime.owner.recorder.codec.segment_break);
            test.sim.monotonic_ms = 4501u;
            assert(spica_record_service_loop_step(&test.loop) == SPICA_OK);
            assert(!test.flow.runtime.owner.ride.metrics.gps_fresh);
            assert(test.flow.runtime.owner.recorder.codec.segment_break);
        }
        /* 4s <= default GPX max_gap_ms (10s), yet the ride fix expired
         * after 3s: this must generate a new <trkseg>. */
        position(5500u, INT64_C(1700000004000), 52.00001);
        assert(!test.flow.runtime.owner.recorder.codec.segment_break);
        test.sim.monotonic_ms = 6000u;
        queue_key(SPICA_INPUT_START_STOP);
        assert(spica_record_service_loop_step(&test.loop) == SPICA_OK);
        assert(spica_record_service_loop_stop(&test.loop) == SPICA_OK);
        assert(spica_record_probe(test.dirfd, "ride.srl", &probe).code ==
               SPICA_STORE_OK);
        assert(probe.finished && probe.points == 2u && probe.segments == 2u);
        file_text("ride.gpx", xml, sizeof(xml));
        assert(strstr(xml, "</trkseg>\n<trkseg>\n") != NULL);
        fixture_close();
    }
}

/* Periodic durability cannot rely on new GPS fixes. The real adapter
 * checkpoints a pending point when only the service clock advances, skips
 * repeated fsync with no new point, and retains the original SRL1 file
 * for explicit recovery if the ride is interrupted. */
static void test_idle_gps_clock_checkpoints_real_journal(void)
{
    spica_recorder_t *recorder;
    spica_record_probe_t probe;
    fixture_open();
    start_loop();
    begin_ride();
    recorder = &test.flow.runtime.owner.recorder;
    assert(!recorder->pending_checkpoint);
    position(1500u, INT64_C(1700000000000), 52.0);
    assert(recorder->pending_checkpoint && recorder->last_checkpoint_ms == 1000u);
    test.sim.monotonic_ms = 2000u;
    assert(spica_record_service_loop_step(&test.loop) == SPICA_OK);
    assert(!recorder->pending_checkpoint && recorder->last_checkpoint_ms == 2000u);
    test.sim.monotonic_ms = 3000u;
    assert(spica_record_service_loop_step(&test.loop) == SPICA_OK);
    assert(!recorder->pending_checkpoint && recorder->last_checkpoint_ms == 2000u);
    assert(spica_record_service_loop_interrupt(&test.loop) == SPICA_OK);
    assert(spica_record_service_loop_stop(&test.loop) == SPICA_OK);
    assert(spica_record_probe(test.dirfd, "ride.srl", &probe).code ==
           SPICA_STORE_OK);
    assert(!probe.finished && probe.points == 1u);
    assert(faccessat(test.dirfd, "ride.gpx", F_OK, AT_SYMLINK_NOFOLLOW) == -1);
    assert(errno == ENOENT);
    fixture_close();
}

/* WP-1-04: the real POSIX journal, recorder owner, normalized key bridge
 * and dashboard share ONE service-loop consumer. This is host replay, not
 * physical GT-I5700 key, screen, battery or microSD evidence. */
static void test_guarded_key_dashboard_with_real_recorder(void)
{
    spica_record_probe_t probe;
    fixture_open();
    start_loop();
    assert(spica_record_service_loop_enable_keys(&test.loop) == SPICA_OK);
    assert(test.loop.key_bridge_enabled);
    begin_ride();
    assert(spica_record_service_loop_enable_keys(&test.loop) ==
           SPICA_ERR_INVALID);
    test.sim.monotonic_ms = 1100u;
    release_key(SPICA_INPUT_CONFIRM); /* Unmatched to new live key owner. */
    assert(spica_record_service_loop_step(&test.loop) == SPICA_OK);
    position(1500u, INT64_C(1700000000000), 52.0);
    test.sim.monotonic_ms = 1600u;
    queue_key(SPICA_INPUT_PAGE_NEXT);
    assert(spica_record_service_loop_step(&test.loop) == SPICA_OK);
    assert(test.loop.key_owner.keys.data_page == 1u);
    assert(test.sim.frames_presented >= 3u);
    test.sim.monotonic_ms = 1601u;
    release_key(SPICA_INPUT_PAGE_NEXT);
    assert(spica_record_service_loop_step(&test.loop) == SPICA_OK);

    test.sim.monotonic_ms = 1700u;
    queue_key(SPICA_INPUT_START_STOP);
    assert(spica_record_service_loop_step(&test.loop) == SPICA_OK);
    assert(test.flow.runtime.state == SPICA_RUNTIME_RECORDING);
    assert(test.flow.runtime.owner.ride.metrics.state == SPICA_RIDE_PAUSED);
    test.sim.monotonic_ms = 1750u;
    release_key(SPICA_INPUT_START_STOP);
    assert(spica_record_service_loop_step(&test.loop) == SPICA_OK);
    test.sim.monotonic_ms = 1800u;
    queue_key(SPICA_INPUT_START_STOP);
    assert(spica_record_service_loop_step(&test.loop) == SPICA_OK);
    assert(test.flow.runtime.owner.ride.metrics.state == SPICA_RIDE_RECORDING);
    test.sim.monotonic_ms = 1850u;
    release_key(SPICA_INPUT_START_STOP);
    assert(spica_record_service_loop_step(&test.loop) == SPICA_OK);

    test.sim.monotonic_ms = 1900u;
    queue_key(SPICA_INPUT_BACK);
    assert(spica_record_service_loop_step(&test.loop) == SPICA_OK);
    assert(spica_keys_owner_stop_pending(&test.loop.key_owner,
                                         &test.flow.runtime));
    /* STOP warning covers the current data page, not a background screen. */
    assert(pixels[350u * 320u + 9u] == UINT16_C(0xfd20));
    test.sim.monotonic_ms = 1910u;
    queue_key(SPICA_INPUT_CONFIRM);
    assert(spica_record_service_loop_step(&test.loop) == SPICA_OK);
    assert(test.flow.runtime.state == SPICA_RUNTIME_RECORDING);
    test.sim.monotonic_ms = 1920u;
    release_key(SPICA_INPUT_CONFIRM);
    assert(spica_record_service_loop_step(&test.loop) == SPICA_OK);
    test.sim.monotonic_ms = 1930u;
    release_key(SPICA_INPUT_BACK);
    assert(spica_record_service_loop_step(&test.loop) == SPICA_OK);
    assert(test.flow.runtime.state == SPICA_RUNTIME_RECORDING);
    test.sim.monotonic_ms = 1940u;
    queue_key(SPICA_INPUT_CONFIRM);
    assert(spica_record_service_loop_step(&test.loop) == SPICA_OK);
    assert(test.flow.runtime.state == SPICA_RUNTIME_COMPLETE);
    assert(spica_record_service_loop_stop(&test.loop) == SPICA_OK);
    assert(spica_record_probe(test.dirfd, "ride.srl", &probe).code ==
           SPICA_STORE_OK);
    assert(probe.finished && probe.points == 1u);
    fixture_close();
}


/* WP-1-04: on the real recorder a paused ride is still active. A page
 * change cancels STOP consent, CONFIRM without consent cannot publish,
 * and STOP requires a fresh BACK release after re-arming. */
static void test_guarded_paused_stop_cancel_and_confirm(void)
{
    spica_record_probe_t probe;
    char summary[4096];

    fixture_open();
    start_loop();
    assert(spica_record_service_loop_enable_keys(&test.loop) == SPICA_OK);
    begin_ride();
    test.sim.monotonic_ms = 1100u;
    release_key(SPICA_INPUT_CONFIRM);
    assert(spica_record_service_loop_step(&test.loop) == SPICA_OK);
    position(1500u, INT64_C(1700000000000), 52.0);

    test.sim.monotonic_ms = 1700u;
    queue_key(SPICA_INPUT_START_STOP);
    assert(spica_record_service_loop_step(&test.loop) == SPICA_OK);
    assert(test.flow.runtime.state == SPICA_RUNTIME_RECORDING);
    assert(test.flow.runtime.owner.ride.metrics.state == SPICA_RIDE_PAUSED);
    test.sim.monotonic_ms = 1710u;
    release_key(SPICA_INPUT_START_STOP);
    assert(spica_record_service_loop_step(&test.loop) == SPICA_OK);

    test.sim.monotonic_ms = 1720u;
    queue_key(SPICA_INPUT_BACK);
    assert(spica_record_service_loop_step(&test.loop) == SPICA_OK);
    assert(spica_keys_owner_stop_pending(&test.loop.key_owner,
                                         &test.flow.runtime));
    test.sim.monotonic_ms = 1730u;
    queue_key(SPICA_INPUT_PAGE_NEXT);
    assert(spica_record_service_loop_step(&test.loop) == SPICA_OK);
    assert(!spica_keys_owner_stop_pending(&test.loop.key_owner,
                                          &test.flow.runtime));
    assert(test.loop.key_owner.keys.data_page == 1u);
    test.sim.monotonic_ms = 1740u;
    release_key(SPICA_INPUT_PAGE_NEXT);
    assert(spica_record_service_loop_step(&test.loop) == SPICA_OK);
    test.sim.monotonic_ms = 1750u;
    release_key(SPICA_INPUT_BACK);
    assert(spica_record_service_loop_step(&test.loop) == SPICA_OK);

    test.sim.monotonic_ms = 1760u;
    queue_key(SPICA_INPUT_CONFIRM);
    assert(spica_record_service_loop_step(&test.loop) == SPICA_OK);
    assert(test.flow.runtime.state == SPICA_RUNTIME_RECORDING);
    assert(test.flow.runtime.owner.ride.metrics.state == SPICA_RIDE_PAUSED);
    test.sim.monotonic_ms = 1770u;
    release_key(SPICA_INPUT_CONFIRM);
    assert(spica_record_service_loop_step(&test.loop) == SPICA_OK);

    test.sim.monotonic_ms = 1780u;
    queue_key(SPICA_INPUT_BACK);
    assert(spica_record_service_loop_step(&test.loop) == SPICA_OK);
    test.sim.monotonic_ms = 1790u;
    queue_key(SPICA_INPUT_CONFIRM); /* BACK is still held: deny STOP. */
    assert(spica_record_service_loop_step(&test.loop) == SPICA_OK);
    assert(test.flow.runtime.state == SPICA_RUNTIME_RECORDING);
    test.sim.monotonic_ms = 1800u;
    release_key(SPICA_INPUT_CONFIRM);
    assert(spica_record_service_loop_step(&test.loop) == SPICA_OK);
    test.sim.monotonic_ms = 1810u;
    release_key(SPICA_INPUT_BACK);
    assert(spica_record_service_loop_step(&test.loop) == SPICA_OK);
    test.sim.monotonic_ms = 1820u;
    queue_key(SPICA_INPUT_CONFIRM);
    assert(spica_record_service_loop_step(&test.loop) == SPICA_OK);
    assert(test.flow.runtime.state == SPICA_RUNTIME_COMPLETE);
    assert(spica_record_service_loop_stop(&test.loop) == SPICA_OK);
    assert(spica_record_probe(test.dirfd, "ride.srl", &probe).code ==
           SPICA_STORE_OK);
    assert(probe.finished && probe.points == 1u);
    file_text("ride.summary", summary, sizeof(summary));
    assert(strstr(summary, "status=finished\n") != NULL);
    fixture_close();
}

int main(void)
{
    test_guarded_key_dashboard_with_real_recorder();
    test_guarded_paused_stop_cancel_and_confirm();
    test_stale_gps_silence_splits_real_gpx();
    test_idle_gps_clock_checkpoints_real_journal();
    test_finish_with_real_recording();
    test_service_fault_explicit_interrupt_and_recovery();
    test_readonly_refuses_start();
    test_abandon_requires_fresh_confirmation();
    test_continue_real_services_preserves_metric_provenance();
    test_live_service_start_rollback_preserves_journal();
    test_failed_first_frame_nonlive_restarts_cleanly();
    test_failed_first_frame_retains_live_real_journal();
    puts("SpicaBike real-source service-loop integration: PASS");
    return 0;
}
