#ifndef SPICA_RECORD_OWNER_H
#define SPICA_RECORD_OWNER_H

#include "spica_record.h"
#include "spica_record_summary.h"
#include "spica_ride.h"

/* New-ride owner, one-shot; directory fd is borrowed and remains open for
 * the entire session. This layer never resumes, repairs or deletes journals. */
typedef enum {
    SPICA_OWNER_NEW = 0,
    SPICA_OWNER_ACTIVE,
    SPICA_OWNER_COMPLETE,
    SPICA_OWNER_INTERRUPTED,
    SPICA_OWNER_FAILED
} spica_owner_state_t;

typedef struct {
    spica_result_t code;
    spica_store_status_t storage;
} spica_owner_result_t;

typedef struct {
    spica_ride_t ride;
    spica_recorder_t recorder;
    int dirfd;
    char journal_name[SPICA_STORE_MAX_NAME + 1u];
    char gpx_name[SPICA_STORE_MAX_NAME + 1u];
    char summary_name[SPICA_STORE_MAX_NAME + 1u];
    spica_owner_state_t state;
    bool full_trip_metrics; /* false after restart: metrics are session-only. */
} spica_ride_owner_t;

void spica_ride_owner_init(spica_ride_owner_t *owner);

/* All three names must be unused simple components within dirfd. Start
 * reserves and checkpoints the new journal BEFORE entering RECORDING. */
spica_owner_result_t spica_ride_owner_begin(
    spica_ride_owner_t *owner, int dirfd, const char *journal_name,
    const char *gpx_name, const char *summary_name,
    const spica_ride_config_t *ride_config,
    const spica_gpx_config_t *gpx_config,
    uint32_t checkpoint_interval_ms, uint64_t now_ms);

/* Explicit continuation of an existing CLEAN, unfinished journal after its
 * previous writer has stopped. Only post-restart ride metrics are known.
 * No torn-tail repair, file creation or implicit consent is performed. */
spica_owner_result_t spica_ride_owner_continue(
    spica_ride_owner_t *owner, int dirfd, const char *journal_name,
    const char *gpx_name, const char *summary_name, bool approved,
    const spica_ride_config_t *ride_config,
    const spica_gpx_config_t *gpx_config,
    uint32_t checkpoint_interval_ms, uint64_t now_ms);

spica_owner_result_t spica_ride_owner_tick(spica_ride_owner_t *owner,
                                            uint64_t now_ms);
spica_owner_result_t spica_ride_owner_fix(spica_ride_owner_t *owner,
                                           const spica_gps_fix_t *fix,
                                           uint64_t now_ms);
spica_owner_result_t spica_ride_owner_pause(spica_ride_owner_t *owner,
                                             uint64_t now_ms);
spica_owner_result_t spica_ride_owner_resume(spica_ride_owner_t *owner,
                                              uint64_t now_ms);

/* Stop closes the writer, publishes a new GPX, then a new summary. Failure
 * is fail-closed and NEVER retries potentially published files. A successful
 * GPX publication with contradictory metadata is reported as IO plus
 * DURABILITY_UNKNOWN: inspect existing output; do not write its sidecar. */
spica_owner_result_t spica_ride_owner_stop(spica_ride_owner_t *owner,
                                            uint64_t now_ms);

/* For intentional interruption: closes without a footer or publication.
 * Journal remains for separate explicit read-only probe/recovery. */
spica_owner_result_t spica_ride_owner_interrupt(spica_ride_owner_t *owner);

/* Values from spica_ride_owner_metrics cover the whole ride only if this is
 * true. After continuation, they cover ONLY the post-restart session. */
bool spica_ride_owner_has_full_trip_metrics(const spica_ride_owner_t *owner);
const spica_ride_metrics_t *spica_ride_owner_metrics(const spica_ride_owner_t *owner);

#endif
