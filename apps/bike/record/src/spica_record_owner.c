#include "spica_record_owner.h"

#include <string.h>

static spica_owner_result_t outcome(spica_result_t code, spica_store_status_t storage)
{
    spica_owner_result_t r = {code, storage};
    return r;
}

static spica_owner_result_t plain(spica_result_t code)
{
    spica_store_status_t storage = {SPICA_STORE_OK, 0};
    return outcome(code, storage);
}

static spica_owner_result_t from_record(spica_record_result_t r)
{
    return outcome(r.code, r.storage);
}

static spica_owner_result_t from_store(spica_store_status_t s)
{
    return outcome(s.code == SPICA_STORE_OK ? SPICA_OK : SPICA_ERR_IO, s);
}

/* Once persistence has been attempted, an error is terminal for this owner.
 * Even a failed close must not conceal the original error or unlink a log. */
static spica_owner_result_t failed(spica_ride_owner_t *owner,
                                   spica_owner_result_t error)
{
    owner->state = SPICA_OWNER_FAILED;
    if (owner->recorder.open)
        (void)spica_record_close(&owner->recorder);
    return error;
}

static bool valid_name(const char *name, const char *suffix)
{
    size_t i, len, tail;
    if (!name) return false;
    for (i = 0u; i <= SPICA_STORE_MAX_NAME; ++i) {
        char c = name[i];
        if (!c) break;
        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
              (c >= '0' && c <= '9') || c == '.' || c == '_' || c == '-'))
            return false;
    }
    if (i == 0u || i > SPICA_STORE_MAX_NAME ||
        (i == 1u && name[0] == '.') ||
        (i == 2u && name[0] == '.' && name[1] == '.')) return false;
    len = i;
    tail = strlen(suffix);
    return tail == 0u || (len > tail && strcmp(name + len - tail, suffix) == 0);
}

void spica_ride_owner_init(spica_ride_owner_t *owner)
{
    if (!owner) return;
    memset(owner, 0, sizeof(*owner));
    owner->dirfd = -1;
    owner->state = SPICA_OWNER_NEW;
    spica_record_init(&owner->recorder);
}

spica_owner_result_t spica_ride_owner_begin(
    spica_ride_owner_t *owner, int dirfd, const char *journal_name,
    const char *gpx_name, const char *summary_name,
    const spica_ride_config_t *ride_config,
    const spica_gpx_config_t *gpx_config,
    uint32_t checkpoint_interval_ms, uint64_t now_ms)
{
    spica_record_result_t r;
    if (!owner || owner->state != SPICA_OWNER_NEW || dirfd < 0 ||
        !valid_name(journal_name, "") || !valid_name(gpx_name, ".gpx") ||
        !valid_name(summary_name, ".summary") ||
        strcmp(journal_name, gpx_name) == 0 ||
        strcmp(journal_name, summary_name) == 0 ||
        strcmp(gpx_name, summary_name) == 0 ||
        !ride_config || !gpx_config || checkpoint_interval_ms == 0u ||
        checkpoint_interval_ms > 600000u ||
        spica_ride_init(&owner->ride, ride_config) != SPICA_OK ||
        spica_ride_prepare(&owner->ride, now_ms) != SPICA_OK)
        return plain(SPICA_ERR_INVALID);

    owner->dirfd = dirfd;
    memcpy(owner->journal_name, journal_name, strlen(journal_name) + 1u);
    memcpy(owner->gpx_name, gpx_name, strlen(gpx_name) + 1u);
    memcpy(owner->summary_name, summary_name, strlen(summary_name) + 1u);
    r = spica_record_begin(&owner->recorder, dirfd, owner->journal_name,
                           gpx_config, checkpoint_interval_ms, now_ms);
    if (r.code != SPICA_OK) return failed(owner, from_record(r));
    if (spica_ride_start(&owner->ride, now_ms) != SPICA_OK)
        return failed(owner, plain(SPICA_ERR_INVALID));
    owner->full_trip_metrics = true;
    owner->state = SPICA_OWNER_ACTIVE;
    return plain(SPICA_OK);
}

/* Resume never reuses a previous monotonic clock or odometry. It appends to
 * the validated GPX journal, while the ride engine starts a new time epoch. */
spica_owner_result_t spica_ride_owner_continue(
    spica_ride_owner_t *owner, int dirfd, const char *journal_name,
    const char *gpx_name, const char *summary_name, bool approved,
    const spica_ride_config_t *ride_config,
    const spica_gpx_config_t *gpx_config,
    uint32_t checkpoint_interval_ms, uint64_t now_ms)
{
    spica_record_result_t r;
    if (!approved || !owner || owner->state != SPICA_OWNER_NEW || dirfd < 0 ||
        !valid_name(journal_name, "") || !valid_name(gpx_name, ".gpx") ||
        !valid_name(summary_name, ".summary") ||
        strcmp(journal_name, gpx_name) == 0 ||
        strcmp(journal_name, summary_name) == 0 ||
        strcmp(gpx_name, summary_name) == 0 ||
        !ride_config || !gpx_config || checkpoint_interval_ms == 0u ||
        checkpoint_interval_ms > 600000u ||
        spica_ride_init(&owner->ride, ride_config) != SPICA_OK ||
        spica_ride_prepare(&owner->ride, now_ms) != SPICA_OK)
        return plain(SPICA_ERR_INVALID);

    owner->dirfd = dirfd;
    memcpy(owner->journal_name, journal_name, strlen(journal_name) + 1u);
    memcpy(owner->gpx_name, gpx_name, strlen(gpx_name) + 1u);
    memcpy(owner->summary_name, summary_name, strlen(summary_name) + 1u);
    r = spica_record_resume(&owner->recorder, dirfd, journal_name, gpx_config,
                            checkpoint_interval_ms, now_ms);
    if (r.code != SPICA_OK) return failed(owner, from_record(r));
    if (spica_ride_start(&owner->ride, now_ms) != SPICA_OK)
        return failed(owner, plain(SPICA_ERR_INVALID));
    owner->full_trip_metrics = false;
    owner->state = SPICA_OWNER_ACTIVE;
    return plain(SPICA_OK);
}

spica_owner_result_t spica_ride_owner_tick(spica_ride_owner_t *owner,
                                            uint64_t now_ms)
{
    spica_result_t code;
    spica_record_result_t checkpoint;
    bool was_fresh;
    if (!owner || owner->state != SPICA_OWNER_ACTIVE)
        return plain(SPICA_ERR_INVALID);
    was_fresh = owner->ride.metrics.gps_fresh;
    code = spica_ride_tick(&owner->ride, now_ms);
    if (code != SPICA_OK) return plain(code);
    /* GPS freshness can expire on clock ticks even with no invalid NMEA
     * sample. Never join a later accepted point across that signal gap. */
    if (was_fresh && !owner->ride.metrics.gps_fresh)
        spica_gpx_break_segment(&owner->recorder.codec);
    /* A quiet GPS interval must not leave appended GPX points unsynced.
     * Avoid repeated fsync when the journal has not changed since last sync. */
    if (!owner->recorder.pending_checkpoint)
        return plain(SPICA_OK);
    if (now_ms < owner->recorder.last_checkpoint_ms)
        return plain(SPICA_ERR_INVALID);
    if (now_ms - owner->recorder.last_checkpoint_ms <
        owner->recorder.checkpoint_interval_ms)
        return plain(SPICA_OK);
    checkpoint = spica_record_checkpoint(&owner->recorder, now_ms);
    if (checkpoint.code != SPICA_OK)
        return failed(owner, from_record(checkpoint));
    return plain(SPICA_OK);
}

spica_owner_result_t spica_ride_owner_fix(spica_ride_owner_t *owner,
                                           const spica_gps_fix_t *fix,
                                           uint64_t now_ms)
{
    spica_ride_state_t before, after;
    spica_record_result_t r;
    spica_result_t code;
    bool expired_before_fix;
    if (!owner || owner->state != SPICA_OWNER_ACTIVE || !fix)
        return plain(SPICA_ERR_INVALID);
    before = owner->ride.metrics.state;
    /* The next valid fix may itself be the first clock observation after
     * GPS staleness; ride_on_fix restores freshness before returning. */
    expired_before_fix = owner->ride.metrics.gps_fresh &&
        owner->ride.have_last_fix && now_ms > owner->ride.last_fix_ms &&
        now_ms - owner->ride.last_fix_ms > owner->ride.config.stale_after_ms;
    code = spica_ride_on_fix(&owner->ride, fix, now_ms);
    if (code != SPICA_OK) {
        /* A rejected GPS sample invalidates the ride position anchor.
         * Do not draw a continuous GPX segment across that lost fix,
         * even if the next accepted sample arrives before max_gap_ms.
         * A clock rollback leaves gps_fresh unchanged and is not a
         * reason to mutate the recorder's in-memory segment boundary. */
        if (code == SPICA_ERR_INVALID && !owner->ride.metrics.gps_fresh)
            spica_gpx_break_segment(&owner->recorder.codec);
        /* The ride rejects invalid fixes before the GPX recorder sees them.
         * Forward only the current clock tick through its invalid-fix path:
         * NULL is never a track point, but accepted pending G1P records can
         * still reach their durability deadline. Recorder time guards refuse
         * stale ticks; a failed checkpoint is a terminal storage error. */
        if (code == SPICA_ERR_INVALID && before == SPICA_RIDE_RECORDING) {
            spica_record_result_t observed =
                spica_record_fix(&owner->recorder, NULL, true, now_ms);
            if (observed.code != SPICA_ERR_INVALID)
                return failed(owner, from_record(observed));
        }
        return plain(code);
    }
    after = owner->ride.metrics.state;
    if (expired_before_fix)
        spica_gpx_break_segment(&owner->recorder.codec);
    r = spica_record_fix(&owner->recorder, fix,
                         after == SPICA_RIDE_RECORDING, now_ms);
    if (r.code == SPICA_ERR_IO)
        return failed(owner, from_record(r));
    if (r.code != SPICA_OK && r.code != SPICA_ERR_AGAIN) {
        /* Ride metrics can accept a fix whose GPS UTC the GPX codec rejects.
         * Do not connect a later valid point through that omitted sample. */
        if (r.code == SPICA_ERR_INVALID)
            spica_gpx_break_segment(&owner->recorder.codec);
        return from_record(r); /* Keep journal open, but split next segment. */
    }
    if (before == SPICA_RIDE_RECORDING && after == SPICA_RIDE_PAUSED) {
        spica_record_result_t synced =
            spica_record_checkpoint(&owner->recorder, now_ms);
        if (synced.code != SPICA_OK)
            return failed(owner, from_record(synced));
    }
    return from_record(r);
}

spica_owner_result_t spica_ride_owner_pause(spica_ride_owner_t *owner,
                                             uint64_t now_ms)
{
    spica_record_result_t r;
    if (!owner || owner->state != SPICA_OWNER_ACTIVE ||
        spica_ride_pause(&owner->ride, now_ms) != SPICA_OK)
        return plain(SPICA_ERR_INVALID);
    /* A non-recording fix explicitly breaks the next GPX segment. */
    r = spica_record_fix(&owner->recorder, NULL, false, now_ms);
    if (r.code != SPICA_ERR_AGAIN)
        return failed(owner, from_record(r));
    r = spica_record_checkpoint(&owner->recorder, now_ms);
    if (r.code != SPICA_OK) return failed(owner, from_record(r));
    return plain(SPICA_OK);
}

spica_owner_result_t spica_ride_owner_resume(spica_ride_owner_t *owner,
                                              uint64_t now_ms)
{
    if (!owner || owner->state != SPICA_OWNER_ACTIVE)
        return plain(SPICA_ERR_INVALID);
    return plain(spica_ride_resume(&owner->ride, now_ms));
}

spica_owner_result_t spica_ride_owner_stop(spica_ride_owner_t *owner,
                                            uint64_t now_ms)
{
    spica_record_publish_info_t publication;
    spica_record_result_t rec;
    spica_store_status_t store;
    if (!owner || owner->state != SPICA_OWNER_ACTIVE ||
        spica_ride_stop(&owner->ride, now_ms) != SPICA_OK)
        return plain(SPICA_ERR_INVALID);
    rec = spica_record_finish(&owner->recorder, now_ms);
    if (rec.code != SPICA_OK) return failed(owner, from_record(rec));
    rec = spica_record_close(&owner->recorder);
    if (rec.code != SPICA_OK) return failed(owner, from_record(rec));
    store = spica_record_publish(owner->dirfd, owner->journal_name,
                                 owner->gpx_name, false, &publication);
    if (store.code != SPICA_STORE_OK)
        return failed(owner, from_store(store));
    if (publication.recovered || !publication.source.finished) {
        /* The GPX may already be visible. Inconsistent publisher metadata
         * is a terminal, inspection-required post-publication outcome,
         * never an INVALID argument with apparently successful storage. */
        store.code = SPICA_STORE_DURABILITY_UNKNOWN;
        store.sys_errno = 0;
        return failed(owner, from_store(store));
    }
    if (owner->full_trip_metrics)
        store = spica_record_summary_save(owner->dirfd, owner->gpx_name,
                                          owner->summary_name, &publication,
                                          spica_ride_metrics(&owner->ride));
    else
        store = spica_record_summary_save_continued(owner->dirfd,
                                                    owner->gpx_name,
                                                    owner->summary_name,
                                                    &publication);
    if (store.code != SPICA_STORE_OK)
        return failed(owner, from_store(store));
    owner->state = SPICA_OWNER_COMPLETE;
    return plain(SPICA_OK);
}

spica_owner_result_t spica_ride_owner_interrupt(spica_ride_owner_t *owner)
{
    spica_record_result_t r;
    if (!owner || owner->state != SPICA_OWNER_ACTIVE)
        return plain(SPICA_ERR_INVALID);
    /* A controlled interruption needs no fresh clock service, but its
     * checkpoint timestamp must not precede the last accepted GPX point.
     * The last checkpoint clock can lag a pending journal append. */
    if (owner->recorder.pending_checkpoint) {
        uint64_t checkpoint_now = owner->recorder.last_checkpoint_ms;
        if (owner->recorder.codec.have_point &&
            owner->recorder.codec.last_monotonic_ms > checkpoint_now)
            checkpoint_now = owner->recorder.codec.last_monotonic_ms;
        r = spica_record_checkpoint(&owner->recorder, checkpoint_now);
        if (r.code != SPICA_OK) return failed(owner, from_record(r));
    }
    r = spica_record_close(&owner->recorder);
    if (r.code != SPICA_OK) return failed(owner, from_record(r));
    owner->state = SPICA_OWNER_INTERRUPTED;
    return plain(SPICA_OK);
}

bool spica_ride_owner_has_full_trip_metrics(const spica_ride_owner_t *owner)
{
    return owner && owner->state != SPICA_OWNER_NEW &&
           owner->state != SPICA_OWNER_FAILED && owner->full_trip_metrics;
}

const spica_ride_metrics_t *spica_ride_owner_metrics(const spica_ride_owner_t *owner)
{
    return owner ? spica_ride_metrics(&owner->ride) : NULL;
}
