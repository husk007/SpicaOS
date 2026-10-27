#include "spica_record_runtime.h"

#include <string.h>

static spica_store_status_t invalid_store(void)
{
    spica_store_status_t r = {SPICA_STORE_INVALID, 0};
    return r;
}

static spica_owner_result_t invalid_owner(void)
{
    spica_owner_result_t r = {SPICA_ERR_INVALID, {SPICA_STORE_INVALID, 0}};
    return r;
}

/* Match logical owner, recorder flags, and the actual storage handle.
 * An outer OPEN flag cannot authorize writes with a missing/failed journal;
 * a terminal owner cannot claim a released writer while its handle remains.
 * These are in-memory checks, NOT proof of microSD persistence. */
static bool recorder_matches_owner(const spica_ride_owner_t *owner)
{
    if (owner->recorder.failed || owner->recorder.journal.failed)
        return false;
    switch (owner->state) {
    case SPICA_OWNER_ACTIVE:
        return owner->recorder.open && !owner->recorder.finished &&
               owner->recorder.journal.fd >= 0 &&
               owner->recorder.journal.dirfd >= 0;
    case SPICA_OWNER_COMPLETE:
        return !owner->recorder.open && owner->recorder.finished &&
               owner->recorder.journal.fd == -1 &&
               owner->recorder.journal.dirfd == -1;
    case SPICA_OWNER_INTERRUPTED:
        return !owner->recorder.open && !owner->recorder.finished &&
               owner->recorder.journal.fd == -1 &&
               owner->recorder.journal.dirfd == -1;
    default:
        return false;
    }
}

/* A corrupt live lifecycle may already have touched persistence. Fail
 * closed, leave the journal untouched, and require explicit inspection. */
static spica_owner_result_t inconsistent_live_recorder(
    spica_record_runtime_t *runtime)
{
    spica_owner_result_t result = {
        SPICA_ERR_IO, {SPICA_STORE_DURABILITY_UNKNOWN, 0}
    };
    runtime->state = SPICA_RUNTIME_FAILED;
    return result;
}

/* A real storage fault cannot be disguised as a benign event. A rejected
 * GPS sample's INVALID/INVALID pair is the sole nonterminal exception. */
static bool storage_fault(spica_owner_result_t result)
{
    return result.storage.code != SPICA_STORE_OK &&
           !(result.code == SPICA_ERR_INVALID &&
             result.storage.code == SPICA_STORE_INVALID);
}

/* A successful delegated start is safe to expose as RECORDING only if the
 * owner is actually ACTIVE and its storage result is unambiguously OK.
 * An inconsistent status may follow a journal mutation; do not retry or
 * silently allow the service loop to operate on an inactive owner. */
static spica_owner_result_t startup_live_result(
    spica_record_runtime_t *runtime, spica_owner_result_t result)
{
    if ((result.code == SPICA_OK &&
         (runtime->owner.state != SPICA_OWNER_ACTIVE ||
          !recorder_matches_owner(&runtime->owner) ||
          result.storage.code != SPICA_STORE_OK)) ||
        (result.code != SPICA_OK && result.code != SPICA_ERR_IO &&
         (runtime->owner.state == SPICA_OWNER_ACTIVE ||
          runtime->owner.state == SPICA_OWNER_FAILED ||
          storage_fault(result))))
        result.code = SPICA_ERR_IO;
    runtime->state = result.code == SPICA_OK ? SPICA_RUNTIME_RECORDING :
                                           SPICA_RUNTIME_FAILED;
    return result;
}

void spica_record_runtime_init(spica_record_runtime_t *runtime)
{
    if (!runtime) return;
    memset(runtime, 0, sizeof(*runtime));
    runtime->startup.dirfd = -1;
    spica_ride_owner_init(&runtime->owner);
}

/* Read-only hand-off to a future SpicaBike data page. A failed runtime or
 * repaired GPX has no safely attributable ride-engine odometry, and a live
 * instance is not evidence of a durable summary. Do not invent old-session
 * statistics after explicit journal continuation. */
bool spica_record_runtime_metrics_snapshot(
    const spica_record_runtime_t *runtime, spica_record_metrics_snapshot_t *out)
{
    const spica_ride_metrics_t *metrics;
    bool complete;
    if (!out) return false;
    memset(out, 0, sizeof(*out));
    if (!runtime) return false;
    complete = runtime->state == SPICA_RUNTIME_COMPLETE;
    if (complete) {
        if (runtime->owner.state != SPICA_OWNER_COMPLETE) return false;
    } else if (runtime->state != SPICA_RUNTIME_RECORDING ||
               runtime->owner.state != SPICA_OWNER_ACTIVE) {
        return false;
    }
    /* Observation and event dispatch enforce the same writer lifecycle. */
    if (!recorder_matches_owner(&runtime->owner)) return false;
    metrics = &runtime->owner.ride.metrics;
    if (complete ? metrics->state != SPICA_RIDE_STOPPED :
                   (metrics->state != SPICA_RIDE_RECORDING &&
                    metrics->state != SPICA_RIDE_PAUSED))
        return false;
    out->metrics = *metrics;
    out->full_trip_metrics = runtime->owner.full_trip_metrics;
    out->published = complete;
    return true;
}

spica_store_status_t spica_record_runtime_scan(spica_record_runtime_t *runtime,
                                                 int dirfd, const char *journal)
{
    spica_store_status_t r;
    if (!runtime || runtime->state != SPICA_RUNTIME_UNSCANNED)
        return invalid_store();
    r = spica_record_startup_scan(dirfd, journal, &runtime->startup);
    if (runtime->startup.scanned &&
        (r.code == SPICA_STORE_OK || r.code == SPICA_STORE_MISSING ||
         r.code == SPICA_STORE_TORN_TAIL))
        runtime->state = SPICA_RUNTIME_AWAITING_CHOICE;
    else
        runtime->state = SPICA_RUNTIME_FAILED;
    return r;
}

spica_owner_result_t spica_record_runtime_new_ride(
    spica_record_runtime_t *runtime, const char *new_journal,
    const char *gpx, const char *summary, bool approved_leave_previous,
    const spica_ride_config_t *ride, const spica_gpx_config_t *codec,
    uint32_t checkpoint_ms, uint64_t now_ms)
{
    spica_owner_result_t r;
    if (!runtime || runtime->state != SPICA_RUNTIME_AWAITING_CHOICE ||
        ((runtime->startup.kind == SPICA_STARTUP_CLEAN_UNFINISHED ||
          runtime->startup.kind == SPICA_STARTUP_TORN_UNFINISHED) &&
         !approved_leave_previous))
        return invalid_owner();
    r = spica_record_startup_new_ride(&runtime->startup, &runtime->owner,
        new_journal, gpx, summary, approved_leave_previous, ride, codec,
        checkpoint_ms, now_ms);
    return startup_live_result(runtime, r);
}

spica_owner_result_t spica_record_runtime_continue(
    spica_record_runtime_t *runtime, const char *gpx, const char *summary,
    bool approved, const spica_ride_config_t *ride,
    const spica_gpx_config_t *codec, uint32_t checkpoint_ms, uint64_t now_ms)
{
    spica_owner_result_t r;
    if (!runtime || runtime->state != SPICA_RUNTIME_AWAITING_CHOICE ||
        runtime->startup.kind != SPICA_STARTUP_CLEAN_UNFINISHED || !approved)
        return invalid_owner();
    r = spica_record_startup_continue(&runtime->startup, &runtime->owner,
        gpx, summary, true, ride, codec, checkpoint_ms, now_ms);
    return startup_live_result(runtime, r);
}

spica_store_status_t spica_record_runtime_recover(
    spica_record_runtime_t *runtime, const char *gpx, const char *summary,
    bool approved)
{
    spica_store_status_t r;
    if (!runtime || runtime->state != SPICA_RUNTIME_AWAITING_CHOICE ||
        (runtime->startup.kind != SPICA_STARTUP_CLEAN_UNFINISHED &&
         runtime->startup.kind != SPICA_STARTUP_TORN_UNFINISHED) || !approved)
        return invalid_store();
    r = spica_record_startup_recover(&runtime->startup, gpx, summary, true,
                                     &runtime->publication);
    runtime->state = r.code == SPICA_STORE_OK ? SPICA_RUNTIME_RECOVERED :
                                                 SPICA_RUNTIME_FAILED;
    return r;
}

/* A device-neutral UI/replay driver can handle a live ride through this
 * boundary without bypassing one-shot runtime state or hiding IO failures. */
static spica_owner_result_t live_result(spica_record_runtime_t *runtime,
                                       spica_owner_result_t result,
                                       spica_owner_state_t expected_owner,
                                       bool allow_again, bool allow_invalid)
{
    bool terminal = runtime->owner.state == SPICA_OWNER_COMPLETE ||
                    runtime->owner.state == SPICA_OWNER_INTERRUPTED;
    /* END/UNAVAILABLE/NOT_STARTED are not valid results from a live
     * owner, even while it still reports ACTIVE. Do not treat these as
     * queue exhaustion or permission to dispatch another journal action. */
    /* AGAIN is benign only for FIX. INVALID is also a valid precondition
     * rejection for PAUSE/RESUME and a bad GPS sample, but a surprising
     * clock/terminal INVALID can mask an inconsistent live owner. */
    if ((result.code != SPICA_OK &&
         !(result.code == SPICA_ERR_AGAIN && allow_again) &&
         !(result.code == SPICA_ERR_INVALID && allow_invalid)) ||
        storage_fault(result) ||
        /* A successful delegated call may have silently closed, failed or
         * finalized the recorder; never accept that as a live outcome. */
        !recorder_matches_owner(&runtime->owner) ||
        runtime->owner.state == SPICA_OWNER_FAILED ||
        /* A delegated operation cannot silently reset ownership. A benign
         * INVALID/AGAIN with owner NEW is not a live ride or safe retry. */
        (runtime->owner.state != expected_owner &&
         runtime->owner.state != SPICA_OWNER_ACTIVE) ||
        /* No operation may claim OK with an inconsistent owner/storage. */
        (result.code == SPICA_OK &&
         (result.storage.code != SPICA_STORE_OK ||
          runtime->owner.state != expected_owner)) ||
        /* A terminal owner with a conflicting return is not a safe END. */
        (terminal &&
         (result.code != SPICA_OK ||
          result.storage.code != SPICA_STORE_OK ||
          runtime->owner.state != expected_owner))) {
        runtime->state = SPICA_RUNTIME_FAILED;
        /* Any terminal owner or uncertain persistence outcome is an I/O
         * failure, including END/UNAVAILABLE. Never expose a benign queue
         * status that could be mistaken for completed, retryable work.
         * Preserve the original storage code and errno for diagnostics. */
        if (result.code != SPICA_ERR_IO)
            result.code = SPICA_ERR_IO;
    } else if (runtime->owner.state == SPICA_OWNER_COMPLETE)
        runtime->state = SPICA_RUNTIME_COMPLETE;
    else if (runtime->owner.state == SPICA_OWNER_INTERRUPTED)
        runtime->state = SPICA_RUNTIME_INTERRUPTED;
    return result;
}

spica_owner_result_t spica_record_runtime_tick(
    spica_record_runtime_t *runtime, uint64_t now_ms)
{
    if (!runtime || runtime->state != SPICA_RUNTIME_RECORDING)
        return invalid_owner();
    if (!recorder_matches_owner(&runtime->owner))
        return inconsistent_live_recorder(runtime);
    return live_result(runtime, spica_ride_owner_tick(&runtime->owner, now_ms),
                       SPICA_OWNER_ACTIVE, false, false);
}

spica_owner_result_t spica_record_runtime_fix(
    spica_record_runtime_t *runtime, const spica_gps_fix_t *fix,
    uint64_t now_ms)
{
    if (!runtime || runtime->state != SPICA_RUNTIME_RECORDING || !fix)
        return invalid_owner();
    if (!recorder_matches_owner(&runtime->owner))
        return inconsistent_live_recorder(runtime);
    return live_result(runtime, spica_ride_owner_fix(&runtime->owner, fix,
                                                     now_ms),
                       SPICA_OWNER_ACTIVE, true, true);
}

spica_owner_result_t spica_record_runtime_pause(
    spica_record_runtime_t *runtime, uint64_t now_ms)
{
    if (!runtime || runtime->state != SPICA_RUNTIME_RECORDING)
        return invalid_owner();
    if (!recorder_matches_owner(&runtime->owner))
        return inconsistent_live_recorder(runtime);
    return live_result(runtime, spica_ride_owner_pause(&runtime->owner, now_ms),
                       SPICA_OWNER_ACTIVE, false, true);
}

spica_owner_result_t spica_record_runtime_resume(
    spica_record_runtime_t *runtime, uint64_t now_ms)
{
    if (!runtime || runtime->state != SPICA_RUNTIME_RECORDING)
        return invalid_owner();
    if (!recorder_matches_owner(&runtime->owner))
        return inconsistent_live_recorder(runtime);
    return live_result(runtime, spica_ride_owner_resume(&runtime->owner,
                                                        now_ms),
                       SPICA_OWNER_ACTIVE, false, true);
}

spica_owner_result_t spica_record_runtime_stop(
    spica_record_runtime_t *runtime, uint64_t now_ms)
{
    if (!runtime || runtime->state != SPICA_RUNTIME_RECORDING)
        return invalid_owner();
    if (!recorder_matches_owner(&runtime->owner))
        return inconsistent_live_recorder(runtime);
    return live_result(runtime, spica_ride_owner_stop(&runtime->owner, now_ms),
                       SPICA_OWNER_COMPLETE, false, false);
}

spica_owner_result_t spica_record_runtime_interrupt(
    spica_record_runtime_t *runtime)
{
    if (!runtime || runtime->state != SPICA_RUNTIME_RECORDING)
        return invalid_owner();
    if (!recorder_matches_owner(&runtime->owner))
        return inconsistent_live_recorder(runtime);
    return live_result(runtime, spica_ride_owner_interrupt(&runtime->owner),
                       SPICA_OWNER_INTERRUPTED, false, false);
}
