#include "spica_record_runtime.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static spica_record_startup_kind_t next_kind;
static spica_store_code_t next_scan_code;
static spica_store_code_t next_recovery_code;
static spica_result_t next_owner_code;
static bool force_failed_owner;
static bool bad_start_owner, bad_start_storage, force_start_active;
static spica_store_code_t event_storage_code;
static unsigned bad_start_recorder, bad_event_recorder;
static bool override_event_state;
static spica_owner_state_t forced_event_state;
static unsigned scans, fresh, continuations, recoveries;
static unsigned ticks, fixes, pauses, resumes, stops, interruptions;

static spica_store_status_t stored(spica_store_code_t code)
{
    spica_store_status_t result = {code, 0};
    return result;
}

static spica_owner_result_t owned(spica_result_t code)
{
    spica_owner_result_t result = {code, {SPICA_STORE_OK, 0}};
    return result;
}

/* Simulate a contradictory journal lifecycle without touching a file. */
static void corrupt_recorder(spica_ride_owner_t *owner, unsigned mode)
{
    if (mode == 1u) owner->recorder.open = false;
    else if (mode == 2u) owner->recorder.finished = true;
    else if (mode == 3u) owner->recorder.failed = true;
    else if (mode == 4u) owner->recorder.open = true;
    else if (mode == 5u) owner->recorder.journal.fd = -1;
    else if (mode == 6u) owner->recorder.journal.dirfd = -1;
    else if (mode == 7u) owner->recorder.journal.failed = true;
    else if (mode == 8u) owner->recorder.journal.fd = 77;
    else if (mode == 9u) owner->recorder.journal.dirfd = 12;
    else if (mode == 10u) owner->recorder.journal.failed = true;
}

/* Mock a delegated start with conflicting signals, e.g. success plus a
 * durability warning or success without an active recording owner. */
static spica_owner_result_t start_owned(spica_ride_owner_t *owner)
{
    spica_owner_result_t result = owned(next_owner_code);
    if (next_owner_code == SPICA_OK && !bad_start_owner) {
        owner->state = SPICA_OWNER_ACTIVE;
        owner->recorder.open = true; /* Mock successful journal creation. */
        owner->recorder.finished = false;
        owner->recorder.failed = false;
        owner->recorder.journal.fd = 77;
        owner->recorder.journal.dirfd = 12;
        owner->recorder.journal.failed = false;
    }
    if (bad_start_storage) {
        result.storage.code = SPICA_STORE_DURABILITY_UNKNOWN;
        result.storage.sys_errno = 5;
    }
    if (force_start_active) owner->state = SPICA_OWNER_ACTIVE;
    if (force_failed_owner) owner->state = SPICA_OWNER_FAILED;
    corrupt_recorder(owner, bad_start_recorder);
    return result;
}

void spica_ride_owner_init(spica_ride_owner_t *owner)
{
    memset(owner, 0, sizeof(*owner));
    owner->state = SPICA_OWNER_NEW;
    owner->recorder.journal.fd = -1;
    owner->recorder.journal.dirfd = -1;
}

static spica_owner_result_t event_result(spica_ride_owner_t *owner,
                                          spica_owner_state_t successful_state)
{
    assert(owner && owner->state == SPICA_OWNER_ACTIVE);
    spica_owner_result_t result;
    if (next_owner_code == SPICA_OK) {
        owner->state = successful_state;
        if (successful_state == SPICA_OWNER_COMPLETE ||
            successful_state == SPICA_OWNER_INTERRUPTED) {
            /* A real terminal owner closes the journal before returning. */
            owner->recorder.open = false;
            owner->recorder.finished = successful_state == SPICA_OWNER_COMPLETE;
            owner->recorder.journal.fd = -1;
            owner->recorder.journal.dirfd = -1;
            owner->recorder.journal.failed = false;
        }
    }
    if (next_owner_code == SPICA_ERR_IO || force_failed_owner)
        owner->state = SPICA_OWNER_FAILED;
    if (override_event_state) owner->state = forced_event_state;
    corrupt_recorder(owner, bad_event_recorder);
    result = owned(next_owner_code);
    result.storage.code = event_storage_code;
    return result;
}

spica_owner_result_t spica_ride_owner_tick(spica_ride_owner_t *owner, uint64_t now)
{
    assert(now == 2100u);
    ++ticks;
    return event_result(owner, SPICA_OWNER_ACTIVE);
}

spica_owner_result_t spica_ride_owner_fix(spica_ride_owner_t *owner,
                                           const spica_gps_fix_t *fix,
                                           uint64_t now)
{
    assert(fix && now == 2100u);
    ++fixes;
    return event_result(owner, SPICA_OWNER_ACTIVE);
}

spica_owner_result_t spica_ride_owner_pause(spica_ride_owner_t *owner, uint64_t now)
{
    assert(now == 2100u);
    ++pauses;
    return event_result(owner, SPICA_OWNER_ACTIVE);
}

spica_owner_result_t spica_ride_owner_resume(spica_ride_owner_t *owner,
                                              uint64_t now)
{
    assert(now == 2100u);
    ++resumes;
    return event_result(owner, SPICA_OWNER_ACTIVE);
}

spica_owner_result_t spica_ride_owner_stop(spica_ride_owner_t *owner, uint64_t now)
{
    assert(now == 3000u);
    ++stops;
    return event_result(owner, SPICA_OWNER_COMPLETE);
}

spica_owner_result_t spica_ride_owner_interrupt(spica_ride_owner_t *owner)
{
    ++interruptions;
    return event_result(owner, SPICA_OWNER_INTERRUPTED);
}

spica_store_status_t spica_record_startup_scan(int dirfd, const char *name,
                                                spica_record_startup_t *startup)
{
    assert(dirfd == 12 && name && strcmp(name, "old.srl") == 0);
    ++scans;
    startup->scanned = next_scan_code == SPICA_STORE_OK ||
                       next_scan_code == SPICA_STORE_MISSING ||
                       next_scan_code == SPICA_STORE_TORN_TAIL;
    startup->dirfd = dirfd;
    startup->kind = next_kind;
    return stored(next_scan_code);
}

spica_owner_result_t spica_record_startup_new_ride(
    const spica_record_startup_t *startup, spica_ride_owner_t *owner,
    const char *name, const char *gpx, const char *summary,
    bool approved, const spica_ride_config_t *ride,
    const spica_gpx_config_t *codec, uint32_t interval, uint64_t now)
{
    assert(startup->scanned && owner && name && gpx && summary);
    assert(ride && codec && interval == 1000u && now == 2000u);
    if (startup->kind == SPICA_STARTUP_CLEAN_UNFINISHED ||
        startup->kind == SPICA_STARTUP_TORN_UNFINISHED) assert(approved);
    ++fresh;
    return start_owned(owner);
}

spica_owner_result_t spica_record_startup_continue(
    const spica_record_startup_t *startup, spica_ride_owner_t *owner,
    const char *gpx, const char *summary, bool approved,
    const spica_ride_config_t *ride, const spica_gpx_config_t *codec,
    uint32_t interval, uint64_t now)
{
    assert(startup->scanned && owner && gpx && summary && approved);
    assert(ride && codec && interval == 1000u && now == 2000u);
    ++continuations;
    return start_owned(owner);
}

spica_store_status_t spica_record_startup_recover(
    const spica_record_startup_t *startup, const char *gpx,
    const char *summary, bool approved,
    spica_record_publish_info_t *publication)
{
    assert(startup->scanned && gpx && summary && approved && publication);
    ++recoveries;
    if (next_recovery_code == SPICA_STORE_OK) publication->recovered = true;
    return stored(next_recovery_code);
}

static void reset(spica_record_startup_kind_t kind, spica_store_code_t code)
{
    next_kind = kind;
    next_scan_code = code;
    next_owner_code = SPICA_OK;
    next_recovery_code = SPICA_STORE_OK;
    force_failed_owner = false;
    bad_start_owner = bad_start_storage = force_start_active = false;
    event_storage_code = SPICA_STORE_OK;
    bad_start_recorder = bad_event_recorder = 0u;
    override_event_state = false;
    forced_event_state = SPICA_OWNER_NEW;
    scans = fresh = continuations = recoveries = 0u;
    ticks = fixes = pauses = resumes = stops = interruptions = 0u;
}

static void startup_matrix(void)
{
    spica_record_runtime_t r;
    spica_ride_config_t ride = {0};
    spica_gpx_config_t codec = {0};
    reset(SPICA_STARTUP_CLEAN_UNFINISHED, SPICA_STORE_OK);
    spica_record_runtime_init(&r);
    assert(r.state == SPICA_RUNTIME_UNSCANNED);
    assert(spica_record_runtime_continue(&r, "ride.gpx", "ride.summary", true,
        &ride, &codec, 1000u, 2000u).code == SPICA_ERR_INVALID);
    assert(spica_record_runtime_scan(&r, 12, "old.srl").code == SPICA_STORE_OK);
    assert(r.state == SPICA_RUNTIME_AWAITING_CHOICE && scans == 1u);
    assert(spica_record_runtime_scan(&r, 12, "old.srl").code == SPICA_STORE_INVALID);
    assert(scans == 1u);
    assert(spica_record_runtime_continue(&r, "ride.gpx", "ride.summary", false,
        &ride, &codec, 1000u, 2000u).code == SPICA_ERR_INVALID);
    assert(spica_record_runtime_new_ride(&r, "new.srl", "ride.gpx",
        "ride.summary", false, &ride, &codec, 1000u, 2000u).code == SPICA_ERR_INVALID);
    assert(spica_record_runtime_recover(&r, "ride.gpx", "ride.summary",
        false).code == SPICA_STORE_INVALID);
    assert(continuations == 0u && fresh == 0u && recoveries == 0u);
    assert(r.state == SPICA_RUNTIME_AWAITING_CHOICE);
    assert(spica_record_runtime_continue(&r, "ride.gpx", "ride.summary", true,
        &ride, &codec, 1000u, 2000u).code == SPICA_OK);
    assert(r.state == SPICA_RUNTIME_RECORDING && r.owner.state == SPICA_OWNER_ACTIVE);
    assert(continuations == 1u);
    assert(spica_record_runtime_recover(&r, "ride.gpx", "ride.summary",
        true).code == SPICA_STORE_INVALID);
    assert(spica_record_runtime_new_ride(&r, "new.srl", "ride.gpx",
        "ride.summary", true, &ride, &codec, 1000u, 2000u).code == SPICA_ERR_INVALID);
    assert(fresh == 0u && recoveries == 0u);
}

static void recovered_and_torn(void)
{
    spica_record_runtime_t r;
    spica_ride_config_t ride = {0};
    spica_gpx_config_t codec = {0};
    reset(SPICA_STARTUP_TORN_UNFINISHED, SPICA_STORE_TORN_TAIL);
    spica_record_runtime_init(&r);
    assert(spica_record_runtime_scan(&r, 12, "old.srl").code == SPICA_STORE_TORN_TAIL);
    assert(spica_record_runtime_continue(&r, "x.gpx", "x.summary", true,
        &ride, &codec, 1000u, 2000u).code == SPICA_ERR_INVALID);
    assert(continuations == 0u);
    assert(spica_record_runtime_recover(&r, "x.gpx", "x.summary", true).code == SPICA_STORE_OK);
    assert(r.state == SPICA_RUNTIME_RECOVERED && r.publication.recovered);
    assert(recoveries == 1u);
    assert(spica_record_runtime_recover(&r, "y.gpx", "y.summary", true).code == SPICA_STORE_INVALID);
    assert(recoveries == 1u);
}

static void fresh_and_failures(void)
{
    spica_record_runtime_t r;
    spica_ride_config_t ride = {0};
    spica_gpx_config_t codec = {0};
    reset(SPICA_STARTUP_ABSENT, SPICA_STORE_MISSING);
    spica_record_runtime_init(&r);
    assert(spica_record_runtime_scan(&r, 12, "old.srl").code == SPICA_STORE_MISSING);
    assert(spica_record_runtime_new_ride(&r, "new.srl", "new.gpx",
        "new.summary", false, &ride, &codec, 1000u, 2000u).code == SPICA_OK);
    assert(r.state == SPICA_RUNTIME_RECORDING && fresh == 1u);

    reset(SPICA_STARTUP_FINISHED, SPICA_STORE_OK);
    spica_record_runtime_init(&r);
    assert(spica_record_runtime_scan(&r, 12, "old.srl").code == SPICA_STORE_OK);
    assert(spica_record_runtime_recover(&r, "x.gpx", "x.summary", true).code == SPICA_STORE_INVALID);
    assert(spica_record_runtime_new_ride(&r, "new.srl", "new.gpx",
        "new.summary", false, &ride, &codec, 1000u, 2000u).code == SPICA_OK);

    reset(SPICA_STARTUP_UNSAFE, SPICA_STORE_CORRUPT);
    spica_record_runtime_init(&r);
    assert(spica_record_runtime_scan(&r, 12, "old.srl").code == SPICA_STORE_CORRUPT);
    assert(r.state == SPICA_RUNTIME_FAILED);
    assert(spica_record_runtime_new_ride(&r, "new.srl", "new.gpx",
        "new.summary", true, &ride, &codec, 1000u, 2000u).code == SPICA_ERR_INVALID);
    assert(fresh == 0u);

    reset(SPICA_STARTUP_CLEAN_UNFINISHED, SPICA_STORE_OK);
    spica_record_runtime_init(&r);
    assert(spica_record_runtime_scan(&r, 12, "old.srl").code == SPICA_STORE_OK);
    next_owner_code = SPICA_ERR_IO;
    assert(spica_record_runtime_continue(&r, "x.gpx", "x.summary", true,
        &ride, &codec, 1000u, 2000u).code == SPICA_ERR_IO);
    assert(r.state == SPICA_RUNTIME_FAILED && continuations == 1u);
    assert(spica_record_runtime_continue(&r, "x.gpx", "x.summary", true,
        &ride, &codec, 1000u, 2000u).code == SPICA_ERR_INVALID);
    assert(continuations == 1u);

    reset(SPICA_STARTUP_TORN_UNFINISHED, SPICA_STORE_TORN_TAIL);
    spica_record_runtime_init(&r);
    assert(spica_record_runtime_scan(&r, 12, "old.srl").code == SPICA_STORE_TORN_TAIL);
    next_recovery_code = SPICA_STORE_DURABILITY_UNKNOWN;
    assert(spica_record_runtime_recover(&r, "x.gpx", "x.summary", true).code == SPICA_STORE_DURABILITY_UNKNOWN);
    assert(r.state == SPICA_RUNTIME_FAILED);
    assert(spica_record_runtime_recover(&r, "x.gpx", "x.summary", true).code == SPICA_STORE_INVALID);
    assert(recoveries == 1u);
}


/* An internally inconsistent start may already have created/opened a ride
 * journal. Even with code OK, neither new-ride nor continuation may
 * advertise a live session or permit blind retry. No real storage is used. */
static void startup_owner_storage_contract(void)
{
    spica_record_runtime_t runtime;
    spica_ride_config_t ride = {0};
    spica_gpx_config_t codec = {0};
    spica_owner_result_t outcome;
    unsigned i;
    for (i = 0u; i < 4u; ++i) {
        bool continuing = i >= 2u;
        bool bad_owner = (i % 2u) == 0u;
        reset(continuing ? SPICA_STARTUP_CLEAN_UNFINISHED :
                           SPICA_STARTUP_ABSENT,
              continuing ? SPICA_STORE_OK : SPICA_STORE_MISSING);
        spica_record_runtime_init(&runtime);
        assert(spica_record_runtime_scan(&runtime, 12, "old.srl").code ==
               (continuing ? SPICA_STORE_OK : SPICA_STORE_MISSING));
        bad_start_owner = bad_owner;
        bad_start_storage = !bad_owner;
        if (continuing)
            outcome = spica_record_runtime_continue(&runtime, "ride.gpx",
                "ride.summary", true, &ride, &codec, 1000u, 2000u);
        else
            outcome = spica_record_runtime_new_ride(&runtime, "new.srl",
                "ride.gpx", "ride.summary", false, &ride, &codec,
                1000u, 2000u);
        assert(outcome.code == SPICA_ERR_IO);
        assert(outcome.storage.code == (bad_owner ? SPICA_STORE_OK :
                                                  SPICA_STORE_DURABILITY_UNKNOWN));
        assert(outcome.storage.sys_errno == (bad_owner ? 0 : 5));
        assert(runtime.state == SPICA_RUNTIME_FAILED);
        assert(runtime.owner.state == (bad_owner ? SPICA_OWNER_NEW :
                                                  SPICA_OWNER_ACTIVE));
        assert(spica_record_runtime_tick(&runtime, 2100u).code ==
               SPICA_ERR_INVALID);
        if (continuing)
            assert(spica_record_runtime_continue(&runtime, "ride.gpx",
                "ride.summary", true, &ride, &codec, 1000u, 2000u).code ==
                   SPICA_ERR_INVALID);
        else
            assert(spica_record_runtime_new_ride(&runtime, "another.srl",
                "ride.gpx", "ride.summary", false, &ride, &codec,
                1000u, 2000u).code == SPICA_ERR_INVALID);
        assert(continuing ? (continuations == 1u && fresh == 0u) :
                            (fresh == 1u && continuations == 0u));
        assert(ticks == 0u);
    }
}

static void live_ride_events(void)
{
    spica_record_runtime_t r;
    spica_ride_config_t ride = {0};
    spica_gpx_config_t codec = {0};
    spica_gps_fix_t fix = {0};

    reset(SPICA_STARTUP_ABSENT, SPICA_STORE_MISSING);
    spica_record_runtime_init(&r);
    assert(spica_record_runtime_tick(&r, 2100u).code == SPICA_ERR_INVALID);
    assert(spica_record_runtime_scan(&r, 12, "old.srl").code == SPICA_STORE_MISSING);
    assert(spica_record_runtime_new_ride(&r, "new.srl", "new.gpx",
        "new.summary", false, &ride, &codec, 1000u, 2000u).code == SPICA_OK);
    assert(spica_record_runtime_tick(&r, 2100u).code == SPICA_OK);
    next_owner_code = SPICA_ERR_AGAIN;
    assert(spica_record_runtime_fix(&r, &fix, 2100u).code == SPICA_ERR_AGAIN);
    assert(r.state == SPICA_RUNTIME_RECORDING && r.owner.state == SPICA_OWNER_ACTIVE);
    next_owner_code = SPICA_OK;
    assert(spica_record_runtime_fix(&r, NULL, 2100u).code == SPICA_ERR_INVALID);
    assert(spica_record_runtime_pause(&r, 2100u).code == SPICA_OK);
    assert(spica_record_runtime_resume(&r, 2100u).code == SPICA_OK);
    assert(spica_record_runtime_stop(&r, 3000u).code == SPICA_OK);
    assert(r.state == SPICA_RUNTIME_COMPLETE);
    assert(spica_record_runtime_stop(&r, 3000u).code == SPICA_ERR_INVALID);
    assert(spica_record_runtime_interrupt(&r).code == SPICA_ERR_INVALID);
    assert(ticks == 1u && fixes == 1u && pauses == 1u &&
           resumes == 1u && stops == 1u && interruptions == 0u);

    reset(SPICA_STARTUP_ABSENT, SPICA_STORE_MISSING);
    spica_record_runtime_init(&r);
    assert(spica_record_runtime_scan(&r, 12, "old.srl").code == SPICA_STORE_MISSING);
    assert(spica_record_runtime_new_ride(&r, "new.srl", "new.gpx",
        "new.summary", false, &ride, &codec, 1000u, 2000u).code == SPICA_OK);
    next_owner_code = SPICA_ERR_IO;
    assert(spica_record_runtime_fix(&r, &fix, 2100u).code == SPICA_ERR_IO);
    assert(r.state == SPICA_RUNTIME_FAILED);
    assert(spica_record_runtime_stop(&r, 3000u).code == SPICA_ERR_INVALID);
    assert(fixes == 1u && stops == 0u);

    reset(SPICA_STARTUP_ABSENT, SPICA_STORE_MISSING);
    spica_record_runtime_init(&r);
    assert(spica_record_runtime_scan(&r, 12, "old.srl").code == SPICA_STORE_MISSING);
    assert(spica_record_runtime_new_ride(&r, "new.srl", "new.gpx",
        "new.summary", false, &ride, &codec, 1000u, 2000u).code == SPICA_OK);
    assert(spica_record_runtime_interrupt(&r).code == SPICA_OK);
    assert(r.state == SPICA_RUNTIME_INTERRUPTED);
    assert(spica_record_runtime_fix(&r, &fix, 2100u).code == SPICA_ERR_INVALID);
    assert(interruptions == 1u && fixes == 0u);
}

/* No non-IO status (including END/UNAVAILABLE/NOT_STARTED) may escape
 * a failed owner: such values could look like an empty queue or retry hint.
 * A storage durability warning is equally terminal even with a live owner.
 * These are mock boundary failures; no on-device failure is claimed. */
static void terminal_owner_result_contract(void)
{
    spica_record_runtime_t runtime;
    spica_ride_config_t ride = {0};
    spica_gpx_config_t codec = {0};
    spica_gps_fix_t fix = {0};
    spica_owner_result_t outcome;
    const spica_result_t benign[] = {
        SPICA_OK, SPICA_ERR_AGAIN, SPICA_ERR_INVALID, SPICA_ERR_END,
        SPICA_ERR_UNAVAILABLE, SPICA_ERR_NOT_STARTED
    };
    unsigned i;

    for (i = 0u; i < sizeof(benign) / sizeof(benign[0]); ++i) {
        reset(SPICA_STARTUP_ABSENT, SPICA_STORE_MISSING);
        spica_record_runtime_init(&runtime);
        assert(spica_record_runtime_scan(&runtime, 12, "old.srl").code ==
               SPICA_STORE_MISSING);
        assert(spica_record_runtime_new_ride(&runtime, "new.srl", "ride.gpx",
            "ride.summary", false, &ride, &codec, 1000u, 2000u).code ==
               SPICA_OK);
        next_owner_code = benign[i];
        force_failed_owner = true;
        outcome = spica_record_runtime_fix(&runtime, &fix, 2100u);
        assert(outcome.code == SPICA_ERR_IO);
        assert(outcome.storage.code == SPICA_STORE_OK);
        assert(runtime.owner.state == SPICA_OWNER_FAILED);
        assert(runtime.state == SPICA_RUNTIME_FAILED);
        assert(spica_record_runtime_fix(&runtime, &fix, 2100u).code ==
               SPICA_ERR_INVALID);
        assert(fixes == 1u); /* No second owner mutation. */
    }

    reset(SPICA_STARTUP_ABSENT, SPICA_STORE_MISSING);
    spica_record_runtime_init(&runtime);
    assert(spica_record_runtime_scan(&runtime, 12, "old.srl").code ==
           SPICA_STORE_MISSING);
    assert(spica_record_runtime_new_ride(&runtime, "new.srl", "ride.gpx",
        "ride.summary", false, &ride, &codec, 1000u, 2000u).code == SPICA_OK);
    next_owner_code = SPICA_OK;
    event_storage_code = SPICA_STORE_DURABILITY_UNKNOWN;
    outcome = spica_record_runtime_tick(&runtime, 2100u);
    assert(outcome.code == SPICA_ERR_IO);
    assert(outcome.storage.code == SPICA_STORE_DURABILITY_UNKNOWN);
    assert(runtime.owner.state == SPICA_OWNER_ACTIVE);
    assert(runtime.state == SPICA_RUNTIME_FAILED);
    assert(spica_record_runtime_tick(&runtime, 2100u).code == SPICA_ERR_INVALID);
    assert(ticks == 1u);

    /* Even an END response from a still-active delegated owner cannot
     * downgrade a durable-state warning to a harmless queue exhaustion. */
    reset(SPICA_STARTUP_ABSENT, SPICA_STORE_MISSING);
    spica_record_runtime_init(&runtime);
    assert(spica_record_runtime_scan(&runtime, 12, "old.srl").code ==
           SPICA_STORE_MISSING);
    assert(spica_record_runtime_new_ride(&runtime, "new.srl", "ride.gpx",
        "ride.summary", false, &ride, &codec, 1000u, 2000u).code == SPICA_OK);
    next_owner_code = SPICA_ERR_END;
    event_storage_code = SPICA_STORE_DURABILITY_UNKNOWN;
    outcome = spica_record_runtime_tick(&runtime, 2100u);
    assert(outcome.code == SPICA_ERR_IO);
    assert(outcome.storage.code == SPICA_STORE_DURABILITY_UNKNOWN);
    assert(runtime.owner.state == SPICA_OWNER_ACTIVE);
    assert(runtime.state == SPICA_RUNTIME_FAILED);
    assert(spica_record_runtime_tick(&runtime, 2100u).code == SPICA_ERR_INVALID);
    assert(ticks == 1u);
}

/* Conflicting status/state signals must not advertise a published ride. */
static void ready_terminal_runtime(spica_record_runtime_t *r)
{
    spica_ride_config_t ride = {0};
    spica_gpx_config_t codec = {0};
    reset(SPICA_STARTUP_ABSENT, SPICA_STORE_MISSING);
    spica_record_runtime_init(r);
    assert(spica_record_runtime_scan(r, 12, "old.srl").code == SPICA_STORE_MISSING);
    assert(spica_record_runtime_new_ride(r, "new.srl", "new.gpx",
        "new.summary", false, &ride, &codec, 1000u, 2000u).code == SPICA_OK);
}

static void terminal_state_consensus(void)
{
    spica_record_runtime_t r;
    spica_record_metrics_snapshot_t metrics;
    spica_gps_fix_t fix = {0};
    spica_owner_result_t outcome;

    ready_terminal_runtime(&r);
    override_event_state = true;
    forced_event_state = SPICA_OWNER_ACTIVE;
    outcome = spica_record_runtime_stop(&r, 3000u);
    assert(outcome.code == SPICA_ERR_IO && r.state == SPICA_RUNTIME_FAILED);
    assert(!spica_record_runtime_metrics_snapshot(&r, &metrics));
    assert(spica_record_runtime_stop(&r, 3000u).code == SPICA_ERR_INVALID);
    assert(stops == 1u);

    ready_terminal_runtime(&r);
    override_event_state = true;
    forced_event_state = SPICA_OWNER_ACTIVE;
    outcome = spica_record_runtime_interrupt(&r);
    assert(outcome.code == SPICA_ERR_IO && r.state == SPICA_RUNTIME_FAILED);
    assert(spica_record_runtime_interrupt(&r).code == SPICA_ERR_INVALID);
    assert(interruptions == 1u);

    ready_terminal_runtime(&r);
    override_event_state = true;
    forced_event_state = SPICA_OWNER_INTERRUPTED;
    assert(spica_record_runtime_stop(&r, 3000u).code == SPICA_ERR_IO);
    assert(r.state == SPICA_RUNTIME_FAILED);

    ready_terminal_runtime(&r);
    override_event_state = true;
    forced_event_state = SPICA_OWNER_COMPLETE;
    assert(spica_record_runtime_fix(&r, &fix, 2100u).code == SPICA_ERR_IO);
    assert(r.state == SPICA_RUNTIME_FAILED);
    assert(!spica_record_runtime_metrics_snapshot(&r, &metrics));
    assert(fixes == 1u);

    ready_terminal_runtime(&r);
    override_event_state = true;
    forced_event_state = SPICA_OWNER_COMPLETE;
    next_owner_code = SPICA_ERR_AGAIN;
    assert(spica_record_runtime_tick(&r, 2100u).code == SPICA_ERR_IO);
    assert(r.state == SPICA_RUNTIME_FAILED);

    ready_terminal_runtime(&r);
    event_storage_code = SPICA_STORE_READ_ONLY;
    outcome = spica_record_runtime_tick(&r, 2100u);
    assert(outcome.code == SPICA_ERR_IO);
    assert(outcome.storage.code == SPICA_STORE_READ_ONLY);
    assert(r.state == SPICA_RUNTIME_FAILED);
    assert(spica_record_runtime_tick(&r, 2100u).code == SPICA_ERR_INVALID);
    assert(ticks == 1u);

    ready_terminal_runtime(&r);
    next_owner_code = SPICA_ERR_INVALID;
    event_storage_code = SPICA_STORE_INVALID;
    assert(spica_record_runtime_fix(&r, &fix, 2100u).code == SPICA_ERR_INVALID);
    assert(r.state == SPICA_RUNTIME_RECORDING); /* Rejected GPS is benign. */
    next_owner_code = SPICA_OK;
    event_storage_code = SPICA_STORE_OK;
    assert(spica_record_runtime_tick(&r, 2100u).code == SPICA_OK);
}


/* Conflicting startup status can follow journal creation/opening. Returning
 * AGAIN/END/UNAVAILABLE/INVALID cannot authorize a second start. */
static void ambiguous_start_result_contract(void)
{
    static const spica_result_t benign[] = {
        SPICA_ERR_AGAIN, SPICA_ERR_END, SPICA_ERR_UNAVAILABLE,
        SPICA_ERR_INVALID
    };
    spica_record_runtime_t r;
    spica_ride_config_t ride = {0};
    spica_gpx_config_t codec = {0};
    spica_owner_result_t result;
    unsigned i, mode, continued;
    for (i = 0u; i < sizeof(benign) / sizeof(benign[0]); ++i) {
        for (mode = 0u; mode < 3u; ++mode) {
            for (continued = 0u; continued < 2u; ++continued) {
                reset(continued ? SPICA_STARTUP_CLEAN_UNFINISHED :
                                  SPICA_STARTUP_ABSENT,
                      continued ? SPICA_STORE_OK : SPICA_STORE_MISSING);
                spica_record_runtime_init(&r);
                assert(spica_record_runtime_scan(&r, 12, "old.srl").code ==
                       (continued ? SPICA_STORE_OK : SPICA_STORE_MISSING));
                next_owner_code = benign[i];
                force_start_active = mode == 0u;
                force_failed_owner = mode == 1u;
                bad_start_storage = mode == 2u;
                if (continued)
                    result = spica_record_runtime_continue(&r, "ride.gpx",
                        "ride.summary", true, &ride, &codec, 1000u, 2000u);
                else
                    result = spica_record_runtime_new_ride(&r, "new.srl",
                        "ride.gpx", "ride.summary", false, &ride, &codec,
                        1000u, 2000u);
                assert(result.code == SPICA_ERR_IO);
                assert(result.storage.code == (mode == 2u ?
                    SPICA_STORE_DURABILITY_UNKNOWN : SPICA_STORE_OK));
                assert(result.storage.sys_errno == (mode == 2u ? 5 : 0));
                assert(r.state == SPICA_RUNTIME_FAILED);
                assert(r.owner.state == (mode == 0u ? SPICA_OWNER_ACTIVE :
                                         mode == 1u ? SPICA_OWNER_FAILED :
                                                      SPICA_OWNER_NEW));
                assert(spica_record_runtime_tick(&r, 2100u).code ==
                       SPICA_ERR_INVALID);
                assert(continued ? continuations == 1u : fresh == 1u);
            }
        }
    }
}

/* Storage loss/corruption must not disappear behind benign live outcomes.
 * The pre-existing fixture keeps INVALID/INVALID GPS rejection nonterminal. */
static void live_storage_failure_contract(void)
{
    static const spica_store_code_t failures[] = {
        SPICA_STORE_MISSING, SPICA_STORE_READ_ONLY, SPICA_STORE_NO_SPACE,
        SPICA_STORE_UNAVAILABLE, SPICA_STORE_BUSY, SPICA_STORE_IO,
        SPICA_STORE_TORN_TAIL, SPICA_STORE_CORRUPT,
        SPICA_STORE_DURABILITY_UNKNOWN
    };
    static const spica_result_t benign[] = {
        SPICA_ERR_AGAIN, SPICA_ERR_END, SPICA_ERR_UNAVAILABLE,
        SPICA_ERR_INVALID
    };
    spica_record_runtime_t r;
    spica_owner_result_t result;
    unsigned i, j;
    for (i = 0u; i < sizeof(failures) / sizeof(failures[0]); ++i) {
        for (j = 0u; j < sizeof(benign) / sizeof(benign[0]); ++j) {
            ready_terminal_runtime(&r);
            next_owner_code = benign[j];
            event_storage_code = failures[i];
            result = spica_record_runtime_tick(&r, 2100u);
            assert(result.code == SPICA_ERR_IO);
            assert(result.storage.code == failures[i]);
            assert(r.owner.state == SPICA_OWNER_ACTIVE);
            assert(r.state == SPICA_RUNTIME_FAILED);
            assert(spica_record_runtime_tick(&r, 2100u).code ==
                   SPICA_ERR_INVALID);
            assert(ticks == 1u);
        }
    }
}

/* A delegated event can unexpectedly lose its live owner, yet reply
 * AGAIN/INVALID/END/etc. with no storage fault. Such replies cannot keep
 * the runtime RECORDING or authorize another event on an orphaned journal.
 * This fixture injects an inconsistent mock owner; no phone IO is used. */
static void lost_owner_benign_result_contract(void)
{
    static const spica_result_t benign[] = {
        SPICA_ERR_AGAIN, SPICA_ERR_INVALID, SPICA_ERR_END,
        SPICA_ERR_UNAVAILABLE, SPICA_ERR_NOT_STARTED
    };
    spica_record_runtime_t runtime;
    spica_record_metrics_snapshot_t snapshot;
    spica_owner_result_t result;
    spica_gps_fix_t fix = {0};
    unsigned event, code;
    for (event = 0u; event < 6u; ++event) {
        for (code = 0u; code < sizeof(benign) / sizeof(benign[0]); ++code) {
            ready_terminal_runtime(&runtime);
            next_owner_code = benign[code];
            override_event_state = true;
            forced_event_state = SPICA_OWNER_NEW;
            event_storage_code = benign[code] == SPICA_ERR_INVALID ?
                                 SPICA_STORE_INVALID : SPICA_STORE_OK;
            switch (event) {
                case 0u:
                    result = spica_record_runtime_tick(&runtime, 2100u);
                    break;
                case 1u:
                    result = spica_record_runtime_fix(&runtime, &fix, 2100u);
                    break;
                case 2u:
                    result = spica_record_runtime_pause(&runtime, 2100u);
                    break;
                case 3u:
                    result = spica_record_runtime_resume(&runtime, 2100u);
                    break;
                case 4u:
                    result = spica_record_runtime_stop(&runtime, 3000u);
                    break;
                default:
                    result = spica_record_runtime_interrupt(&runtime);
                    break;
            }
            assert(result.code == SPICA_ERR_IO);
            assert(result.storage.code == event_storage_code);
            assert(result.storage.sys_errno == 0);
            assert(runtime.owner.state == SPICA_OWNER_NEW);
            assert(runtime.state == SPICA_RUNTIME_FAILED);
            assert(!spica_record_runtime_metrics_snapshot(&runtime, &snapshot));
            assert(spica_record_runtime_tick(&runtime, 2100u).code ==
                   SPICA_ERR_INVALID); /* Never re-dispatch. */
            assert(ticks == (event == 0u ? 1u : 0u));
            assert(fixes == (event == 1u ? 1u : 0u));
            assert(pauses == (event == 2u ? 1u : 0u));
            assert(resumes == (event == 3u ? 1u : 0u));
            assert(stops == (event == 4u ? 1u : 0u));
            assert(interruptions == (event == 5u ? 1u : 0u));
        }
    }
}

/* A delegated call can report END/UNAVAILABLE/NOT_STARTED while the
 * owner still claims ACTIVE and storage reports OK. These are neither valid
 * GPS rejection nor safe retry; fail closed without repeating the call.
 * Six event boundaries, three unexpected statuses; no device I/O. */
static void active_owner_unexpected_code_contract(void)
{
    static const spica_result_t unexpected[] = {
        SPICA_ERR_END, SPICA_ERR_UNAVAILABLE, SPICA_ERR_NOT_STARTED
    };
    spica_record_runtime_t runtime;
    spica_record_metrics_snapshot_t snapshot;
    spica_owner_result_t result;
    spica_gps_fix_t fix = {0};
    unsigned event, code;
    for (event = 0u; event < 6u; ++event) {
        for (code = 0u; code < sizeof(unexpected) / sizeof(unexpected[0]); ++code) {
            ready_terminal_runtime(&runtime);
            next_owner_code = unexpected[code];
            event_storage_code = SPICA_STORE_OK;
            switch (event) {
            case 0u:
                result = spica_record_runtime_tick(&runtime, 2100u);
                break;
            case 1u:
                result = spica_record_runtime_fix(&runtime, &fix, 2100u);
                break;
            case 2u:
                result = spica_record_runtime_pause(&runtime, 2100u);
                break;
            case 3u:
                result = spica_record_runtime_resume(&runtime, 2100u);
                break;
            case 4u:
                result = spica_record_runtime_stop(&runtime, 3000u);
                break;
            default:
                result = spica_record_runtime_interrupt(&runtime);
                break;
            }
            assert(result.code == SPICA_ERR_IO);
            assert(result.storage.code == SPICA_STORE_OK);
            assert(result.storage.sys_errno == 0);
            assert(runtime.owner.state == SPICA_OWNER_ACTIVE);
            assert(runtime.state == SPICA_RUNTIME_FAILED);
            assert(!spica_record_runtime_metrics_snapshot(&runtime, &snapshot));
            assert(spica_record_runtime_tick(&runtime, 2100u).code ==
                   SPICA_ERR_INVALID);
            assert(ticks == (event == 0u ? 1u : 0u));
            assert(fixes == (event == 1u ? 1u : 0u));
            assert(pauses == (event == 2u ? 1u : 0u));
            assert(resumes == (event == 3u ? 1u : 0u));
            assert(stops == (event == 4u ? 1u : 0u));
            assert(interruptions == (event == 5u ? 1u : 0u));
        }
    }
}

/* GPS may reject a sample, and pause/resume may reject an invalid mode.
 * AGAIN is never valid for controls, while INVALID from tick/terminal
 * operations is not a safe live-ride retry. No unexpected redispatch. */
static void non_fix_noop_result_contract(void)
{
    static const spica_result_t unexpected[] = {
        SPICA_ERR_AGAIN, SPICA_ERR_INVALID
    };
    spica_record_runtime_t runtime;
    spica_record_metrics_snapshot_t snapshot;
    spica_owner_result_t result;
    spica_gps_fix_t fix = {0};
    unsigned event, code;
    for (event = 0u; event < 5u; ++event) {
        for (code = 0u; code < sizeof(unexpected) / sizeof(unexpected[0]); ++code) {
            ready_terminal_runtime(&runtime);
            next_owner_code = unexpected[code];
            event_storage_code = unexpected[code] == SPICA_ERR_INVALID ?
                                 SPICA_STORE_INVALID : SPICA_STORE_OK;
            switch (event) {
            case 0u:
                result = spica_record_runtime_tick(&runtime, 2100u);
                break;
            case 1u:
                result = spica_record_runtime_pause(&runtime, 2100u);
                break;
            case 2u:
                result = spica_record_runtime_resume(&runtime, 2100u);
                break;
            case 3u:
                result = spica_record_runtime_stop(&runtime, 3000u);
                break;
            default:
                result = spica_record_runtime_interrupt(&runtime);
                break;
            }
            /* A second PAUSE or RESUME may harmlessly report INVALID. */
            bool allowed_invalid = unexpected[code] == SPICA_ERR_INVALID &&
                                   (event == 1u || event == 2u);
            assert(result.code == (allowed_invalid ? SPICA_ERR_INVALID :
                                                      SPICA_ERR_IO));
            assert(result.storage.code == event_storage_code);
            assert(result.storage.sys_errno == 0);
            assert(runtime.owner.state == SPICA_OWNER_ACTIVE);
            assert(ticks == (event == 0u ? 1u : 0u));
            assert(fixes == 0u);
            assert(pauses == (event == 1u ? 1u : 0u));
            assert(resumes == (event == 2u ? 1u : 0u));
            assert(stops == (event == 3u ? 1u : 0u));
            assert(interruptions == (event == 4u ? 1u : 0u));
            if (allowed_invalid) {
                assert(runtime.state == SPICA_RUNTIME_RECORDING);
                next_owner_code = SPICA_OK;
                event_storage_code = SPICA_STORE_OK;
                assert(spica_record_runtime_tick(&runtime, 2100u).code ==
                       SPICA_OK); /* A harmless bad mode still allows riding. */
            } else {
                assert(runtime.state == SPICA_RUNTIME_FAILED);
                assert(!spica_record_runtime_metrics_snapshot(&runtime, &snapshot));
                assert(spica_record_runtime_tick(&runtime, 2100u).code ==
                       SPICA_ERR_INVALID); /* No retry or second dispatch. */
            }
        }
    }

    /* Keep actual GPS rejection and queue-empty FIX results nonterminal. */
    for (code = 0u; code < sizeof(unexpected) / sizeof(unexpected[0]); ++code) {
        ready_terminal_runtime(&runtime);
        next_owner_code = unexpected[code];
        event_storage_code = unexpected[code] == SPICA_ERR_INVALID ?
                             SPICA_STORE_INVALID : SPICA_STORE_OK;
        result = spica_record_runtime_fix(&runtime, &fix, 2100u);
        assert(result.code == unexpected[code]);
        assert(runtime.state == SPICA_RUNTIME_RECORDING);
        assert(runtime.owner.state == SPICA_OWNER_ACTIVE);
        next_owner_code = SPICA_OK;
        event_storage_code = SPICA_STORE_OK;
        assert(spica_record_runtime_tick(&runtime, 2100u).code == SPICA_OK);
    }
}

/* A live public runtime cannot delegate to a closed, already finalized,
 * failed, or no-longer-active owner. Even a delegated OK is not healthy if
 * the writer becomes inconsistent during the operation. These mock tests
 * assert no retry or further journal dispatch, not device durability. */
static spica_owner_result_t call_live_event(spica_record_runtime_t *r,
                                             unsigned action)
{
    spica_gps_fix_t fix = {0};
    switch (action) {
    case 0u: return spica_record_runtime_tick(r, 2100u);
    case 1u: return spica_record_runtime_fix(r, &fix, 2100u);
    case 2u: return spica_record_runtime_pause(r, 2100u);
    case 3u: return spica_record_runtime_resume(r, 2100u);
    case 4u: return spica_record_runtime_stop(r, 3000u);
    default: return spica_record_runtime_interrupt(r);
    }
}

static unsigned delegated_event_count(void)
{
    return ticks + fixes + pauses + resumes + stops + interruptions;
}

static void recorder_lifecycle_dispatch_contract(void)
{
    spica_record_runtime_t r;
    spica_record_metrics_snapshot_t snapshot;
    spica_ride_config_t ride = {0};
    spica_gpx_config_t codec = {0};
    spica_owner_result_t outcome;
    unsigned mode, action;

    /* On every six-event entrypoint, reject an already inconsistent writer
     * before the mock owner can read, append, sync or finalize anything. */
    for (mode = 1u; mode <= 7u; ++mode) {
        if (mode == 4u) continue; /* Open=true is a terminal-only fault. */
        for (action = 0u; action < 6u; ++action) {
            ready_terminal_runtime(&r);
            corrupt_recorder(&r.owner, mode);
            outcome = call_live_event(&r, action);
            assert(outcome.code == SPICA_ERR_IO);
            assert(outcome.storage.code == SPICA_STORE_DURABILITY_UNKNOWN);
            assert(outcome.storage.sys_errno == 0);
            assert(r.state == SPICA_RUNTIME_FAILED);
            assert(r.owner.state == SPICA_OWNER_ACTIVE);
            assert(delegated_event_count() == 0u);
            assert(!spica_record_runtime_metrics_snapshot(&r, &snapshot));
            assert(spica_record_runtime_tick(&r, 2100u).code == SPICA_ERR_INVALID);
            assert(delegated_event_count() == 0u);
        }
    }

    ready_terminal_runtime(&r);
    r.owner.state = SPICA_OWNER_NEW;
    outcome = spica_record_runtime_tick(&r, 2100u);
    assert(outcome.code == SPICA_ERR_IO && r.state == SPICA_RUNTIME_FAILED);
    assert(delegated_event_count() == 0u);

    /* Mock a successful live call that unexpectedly closes, finalizes or
     * fails the journal before returning. This is not a safe OK/AGAIN. */
    for (mode = 1u; mode <= 7u; ++mode) {
        if (mode == 4u) continue; /* Open=true is a terminal-only fault. */
        for (action = 0u; action < 4u; ++action) {
            ready_terminal_runtime(&r);
            bad_event_recorder = mode;
            outcome = call_live_event(&r, action);
            assert(outcome.code == SPICA_ERR_IO);
            assert(outcome.storage.code == SPICA_STORE_OK);
            assert(r.state == SPICA_RUNTIME_FAILED);
            assert(r.owner.state == SPICA_OWNER_ACTIVE);
            assert(delegated_event_count() == 1u);
            assert(!spica_record_runtime_metrics_snapshot(&r, &snapshot));
            assert(spica_record_runtime_tick(&r, 2100u).code == SPICA_ERR_INVALID);
            assert(delegated_event_count() == 1u);
        }
    }

    /* STOP must leave a closed, finished journal; INTERRUPT must leave a
     * closed, unfinished one. Both reject contradictory successful owners. */
    ready_terminal_runtime(&r);
    bad_event_recorder = 4u; /* STOP reports COMPLETE with an open writer. */
    outcome = spica_record_runtime_stop(&r, 3000u);
    assert(outcome.code == SPICA_ERR_IO && r.state == SPICA_RUNTIME_FAILED);
    assert(r.owner.state == SPICA_OWNER_COMPLETE && stops == 1u);

    ready_terminal_runtime(&r);
    bad_event_recorder = 2u; /* INTERRUPT falsely reports finalization. */
    outcome = spica_record_runtime_interrupt(&r);
    assert(outcome.code == SPICA_ERR_IO && r.state == SPICA_RUNTIME_FAILED);
    assert(r.owner.state == SPICA_OWNER_INTERRUPTED && interruptions == 1u);

    /* A terminal owner with an unclosed or failed low-level journal
     * must not expose successful completion or interruption. */
    for (mode = 8u; mode <= 10u; ++mode) {
        ready_terminal_runtime(&r);
        bad_event_recorder = mode;
        outcome = spica_record_runtime_stop(&r, 3000u);
        assert(outcome.code == SPICA_ERR_IO && r.state == SPICA_RUNTIME_FAILED);
        assert(r.owner.state == SPICA_OWNER_COMPLETE && stops == 1u);

        ready_terminal_runtime(&r);
        bad_event_recorder = mode;
        outcome = spica_record_runtime_interrupt(&r);
        assert(outcome.code == SPICA_ERR_IO && r.state == SPICA_RUNTIME_FAILED);
        assert(r.owner.state == SPICA_OWNER_INTERRUPTED && interruptions == 1u);
    }

    /* Even a nominally successful startup must not expose RECORDING when
     * its first journal is already missing, finalized or failed. */
    for (mode = 1u; mode <= 7u; ++mode) {
        if (mode == 4u) continue; /* Open=true is a terminal-only fault. */
        reset(SPICA_STARTUP_ABSENT, SPICA_STORE_MISSING);
        spica_record_runtime_init(&r);
        assert(spica_record_runtime_scan(&r, 12, "old.srl").code == SPICA_STORE_MISSING);
        bad_start_recorder = mode;
        outcome = spica_record_runtime_new_ride(&r, "new.srl", "new.gpx",
            "new.summary", false, &ride, &codec, 1000u, 2000u);
        assert(outcome.code == SPICA_ERR_IO && r.state == SPICA_RUNTIME_FAILED);
        assert(r.owner.state == SPICA_OWNER_ACTIVE && fresh == 1u);
        assert(spica_record_runtime_tick(&r, 2100u).code == SPICA_ERR_INVALID);
        assert(delegated_event_count() == 0u);
    }
}

/* A mock owner supplies deterministic metrics; no file or device is read. */
static void metrics_snapshot_contract(void)
{
    spica_record_runtime_t r, copy;
    spica_record_metrics_snapshot_t s;
    spica_ride_config_t ride = {0};
    spica_gpx_config_t codec = {0};

    reset(SPICA_STARTUP_ABSENT, SPICA_STORE_MISSING);
    spica_record_runtime_init(&r);
    memset(&s, 0xa5, sizeof(s));
    assert(!spica_record_runtime_metrics_snapshot(NULL, &s));
    assert(!s.published && !s.full_trip_metrics && s.metrics.distance_m == 0.0);
    assert(!spica_record_runtime_metrics_snapshot(&r, &s));
    assert(!spica_record_runtime_metrics_snapshot(&r, NULL));
    assert(spica_record_runtime_scan(&r, 12, "old.srl").code == SPICA_STORE_MISSING);
    assert(!spica_record_runtime_metrics_snapshot(&r, &s));
    assert(spica_record_runtime_new_ride(&r, "new.srl", "new.gpx",
        "new.summary", false, &ride, &codec, 1000u, 2000u).code == SPICA_OK);
    r.owner.ride.metrics.state = SPICA_RIDE_RECORDING;
    r.owner.ride.metrics.gps_fresh = true;
    r.owner.ride.metrics.distance_m = 123.4;
    r.owner.full_trip_metrics = true;
    copy = r;
    assert(spica_record_runtime_metrics_snapshot(&r, &s));
    assert(memcmp(&r, &copy, sizeof(r)) == 0); /* Observer only. */
    assert(s.metrics.distance_m == 123.4 && s.metrics.gps_fresh);
    assert(s.full_trip_metrics && !s.published);
    /* A live owner with no open journal, a failed writer or an already
     * finalized file must not produce a healthy telemetry snapshot. */
    r.owner.recorder.open = false;
    assert(!spica_record_runtime_metrics_snapshot(&r, &s));
    assert(!s.published && s.metrics.distance_m == 0.0);
    r.owner.recorder.open = true;
    r.owner.recorder.failed = true;
    assert(!spica_record_runtime_metrics_snapshot(&r, &s));
    r.owner.recorder.failed = false;
    r.owner.recorder.finished = true;
    assert(!spica_record_runtime_metrics_snapshot(&r, &s));
    r.owner.recorder.finished = false;
    /* The public open flag is insufficient when the storage handle is gone
     * or internally failed. No stale dashboard telemetry may escape. */
    r.owner.recorder.journal.fd = -1;
    assert(!spica_record_runtime_metrics_snapshot(&r, &s));
    r.owner.recorder.journal.fd = 77;
    r.owner.recorder.journal.dirfd = -1;
    assert(!spica_record_runtime_metrics_snapshot(&r, &s));
    r.owner.recorder.journal.dirfd = 12;
    r.owner.recorder.journal.failed = true;
    assert(!spica_record_runtime_metrics_snapshot(&r, &s));
    r.owner.recorder.journal.failed = false;
    r.owner.ride.metrics.state = SPICA_RIDE_PAUSED;
    assert(spica_record_runtime_metrics_snapshot(&r, &s));
    assert(s.metrics.state == SPICA_RIDE_PAUSED && !s.published);
    r.owner.ride.metrics.state = SPICA_RIDE_STOPPED; /* Inconsistent owner. */
    assert(!spica_record_runtime_metrics_snapshot(&r, &s));
    assert(s.metrics.distance_m == 0.0 && !s.full_trip_metrics);
    r.owner.ride.metrics.state = SPICA_RIDE_RECORDING;
    assert(spica_record_runtime_stop(&r, 3000u).code == SPICA_OK);
    r.owner.ride.metrics.state = SPICA_RIDE_STOPPED; /* Mock owner STOP. */
    assert(spica_record_runtime_metrics_snapshot(&r, &s));
    assert(s.published && s.full_trip_metrics && s.metrics.distance_m == 123.4);
    /* COMPLETE must be consistent with a finished, closed, healthy writer.
     * Never claim the summary is published while the handle remains open. */
    r.owner.recorder.open = true;
    assert(!spica_record_runtime_metrics_snapshot(&r, &s) && !s.published);
    r.owner.recorder.open = false;
    r.owner.recorder.finished = false;
    assert(!spica_record_runtime_metrics_snapshot(&r, &s) && !s.published);
    r.owner.recorder.finished = true;
    r.owner.recorder.failed = true;
    assert(!spica_record_runtime_metrics_snapshot(&r, &s) && !s.published);
    r.owner.recorder.failed = false;
    r.owner.recorder.journal.fd = 77;
    assert(!spica_record_runtime_metrics_snapshot(&r, &s) && !s.published);
    r.owner.recorder.journal.fd = -1;
    r.owner.recorder.journal.dirfd = 12;
    assert(!spica_record_runtime_metrics_snapshot(&r, &s) && !s.published);
    r.owner.recorder.journal.dirfd = -1;
    r.owner.recorder.journal.failed = true;
    assert(!spica_record_runtime_metrics_snapshot(&r, &s) && !s.published);
    r.owner.recorder.journal.failed = false;
    assert(spica_record_runtime_metrics_snapshot(&r, &s) && s.published);
    r.owner.ride.metrics.state = SPICA_RIDE_RECORDING;
    assert(!spica_record_runtime_metrics_snapshot(&r, &s));
    r.state = SPICA_RUNTIME_FAILED;
    r.owner.state = SPICA_OWNER_FAILED;
    assert(!spica_record_runtime_metrics_snapshot(&r, &s));
    assert(s.metrics.distance_m == 0.0 && !s.published);

    reset(SPICA_STARTUP_CLEAN_UNFINISHED, SPICA_STORE_OK);
    spica_record_runtime_init(&r);
    assert(spica_record_runtime_scan(&r, 12, "old.srl").code == SPICA_STORE_OK);
    assert(spica_record_runtime_continue(&r, "new.gpx", "new.summary",
        true, &ride, &codec, 1000u, 2000u).code == SPICA_OK);
    r.owner.ride.metrics.state = SPICA_RIDE_RECORDING;
    r.owner.ride.metrics.distance_m = 12.0;
    r.owner.full_trip_metrics = false; /* Real resumed owner provenance. */
    assert(spica_record_runtime_metrics_snapshot(&r, &s));
    assert(s.metrics.distance_m == 12.0 && !s.full_trip_metrics && !s.published);
    assert(spica_record_runtime_interrupt(&r).code == SPICA_OK);
    assert(!spica_record_runtime_metrics_snapshot(&r, &s));
    assert(s.metrics.distance_m == 0.0 && !s.published);
    r.state = SPICA_RUNTIME_RECOVERED;
    assert(!spica_record_runtime_metrics_snapshot(&r, &s));
}

int main(void)
{
    startup_matrix();
    recovered_and_torn();
    fresh_and_failures();
    startup_owner_storage_contract();
    live_ride_events();
    terminal_owner_result_contract();
    terminal_state_consensus();
    ambiguous_start_result_contract();
    live_storage_failure_contract();
    lost_owner_benign_result_contract();
    active_owner_unexpected_code_contract();
    non_fix_noop_result_contract();
    recorder_lifecycle_dispatch_contract();
    metrics_snapshot_contract();
    puts("SpicaBike runtime startup hand-off: PASS (mock dependencies)");
    return 0;
}
