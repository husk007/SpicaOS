#ifndef SPICA_RECORD_STARTUP_H
#define SPICA_RECORD_STARTUP_H

#include "spica_record_owner.h"
#include "spica_record_recovery.h"

/* A read-only decision boundary for one caller-selected journal. It is NOT
 * device discovery, a boot hook, or implicit resumption after a crash. */
typedef enum {
    SPICA_STARTUP_UNSAFE = 0,
    SPICA_STARTUP_ABSENT,
    SPICA_STARTUP_FINISHED,
    SPICA_STARTUP_CLEAN_UNFINISHED,
    SPICA_STARTUP_TORN_UNFINISHED
} spica_record_startup_kind_t;

typedef struct {
    spica_record_recovery_view_t observed;
    spica_store_status_t inspection;
    spica_record_startup_kind_t kind;
    int dirfd; /* Borrowed, must remain open and refer to the same directory. */
    char journal_name[SPICA_STORE_MAX_NAME + 1u];
    bool scanned;
} spica_record_startup_t;

/* Inspect one explicitly selected journal, without opening for writing.
 * MISSING is a normal discovery result: kind=ABSENT, scanned=true.
 * CLEAN/TORN must be offered as explicit choices rather than auto-fixed.
 * Corruption/IO leaves scanned=false, kind=UNSAFE. */
spica_store_status_t spica_record_startup_scan(int dirfd,
    const char *journal_name, spica_record_startup_t *startup);

/* Explicitly salvage a CLEAN/TORN unfinished journal after the previous
 * writer is closed/dead. Revalidation/no-clobber are delegated to the
 * recovery publisher. A failed publication can leave outputs; no retry. */
spica_store_status_t spica_record_startup_recover(
    const spica_record_startup_t *startup, const char *gpx_name,
    const char *summary_name, bool approved,
    spica_record_publish_info_t *publication);

/* Explicitly create an INDEPENDENT new ride, never replacing an existing
 * journal. Abandoning a still recoverable journal requires its own consent.
 * Owner must already be initialized via spica_ride_owner_init().
 * This does not continue a previous ride or claim complete trip metrics. */
spica_owner_result_t spica_record_startup_new_ride(
    const spica_record_startup_t *startup, spica_ride_owner_t *owner,
    const char *new_journal_name, const char *gpx_name,
    const char *summary_name, bool approved_leave_previous,
    const spica_ride_config_t *ride_config,
    const spica_gpx_config_t *gpx_config,
    uint32_t checkpoint_interval_ms, uint64_t now_ms);

/* Only an explicitly approved CLEAN unfinished journal can be continued.
 * Re-inspect the scan snapshot before the existing recorder's locked resume;
 * changed, torn, finished and unsafe journals are refused without repair.
 * Metrics after restart describe only the new session. */
spica_owner_result_t spica_record_startup_continue(
    const spica_record_startup_t *startup, spica_ride_owner_t *owner,
    const char *gpx_name, const char *summary_name, bool approved,
    const spica_ride_config_t *ride_config,
    const spica_gpx_config_t *gpx_config,
    uint32_t checkpoint_interval_ms, uint64_t now_ms);

#endif
