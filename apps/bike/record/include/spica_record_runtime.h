#ifndef SPICA_RECORD_RUNTIME_H
#define SPICA_RECORD_RUNTIME_H

#include "spica_record_startup.h"

#include <stdbool.h>

/* Host-testable SpicaBike startup hand-off. Caller owns directory and UI;
 * inspection never starts a ride or repairs a journal. One decision per
 * instance prevents retry after an output or durability-uncertain error. */
typedef enum {
    SPICA_RUNTIME_UNSCANNED = 0,
    SPICA_RUNTIME_AWAITING_CHOICE,
    SPICA_RUNTIME_RECORDING,
    SPICA_RUNTIME_RECOVERED,
    SPICA_RUNTIME_FAILED,
    SPICA_RUNTIME_COMPLETE,
    SPICA_RUNTIME_INTERRUPTED
} spica_record_runtime_state_t;

typedef struct {
    spica_record_startup_t startup;
    spica_ride_owner_t owner;
    spica_record_publish_info_t publication;
    spica_record_runtime_state_t state;
} spica_record_runtime_t;

void spica_record_runtime_init(spica_record_runtime_t *runtime);

/* Read-only, device-neutral metrics hand-off for a live or fully published
 * ride. These are in-memory measurements, NOT storage durability evidence.
 * After continuation full_trip_metrics is false: earlier odometry is UNKNOWN.
 * False clears the output and forbids reuse of metrics from failed/recovered/
 * interrupted or internally inconsistent runtime states. A live snapshot
 * requires an open, unfinished, healthy recorder; a published COMPLETE
 * snapshot requires a finished, closed, healthy recorder. No filesystem
 * operation or device durability claim is made by this observer. */
typedef struct {
    spica_ride_metrics_t metrics;
    bool full_trip_metrics;
    bool published; /* GPX + summary saved, only after successful STOP. */
} spica_record_metrics_snapshot_t;

bool spica_record_runtime_metrics_snapshot(
    const spica_record_runtime_t *runtime, spica_record_metrics_snapshot_t *out);

/* One caller-selected journal, read-only. On corruption/IO fail closed.
 * An absent journal is a valid state; existing data is never discarded. */
spica_store_status_t spica_record_runtime_scan(spica_record_runtime_t *runtime,
                                                 int dirfd, const char *journal);

/* Both launch actions expose a live owner for fix/tick/pause/resume/stop
 * only after code OK, owner ACTIVE and storage OK agree. A contradictory
 * success or benign/retryable reply from an ACTIVE/FAILED owner or storage
 * fault becomes IO and latches FAILED with original storage diagnostics.
 * Never auto-retry a possibly mutated journal.
 * Old trip metrics after continuation remain unknown. */
spica_owner_result_t spica_record_runtime_new_ride(
    spica_record_runtime_t *runtime, const char *new_journal,
    const char *gpx, const char *summary, bool approved_leave_previous,
    const spica_ride_config_t *ride, const spica_gpx_config_t *codec,
    uint32_t checkpoint_ms, uint64_t now_ms);

spica_owner_result_t spica_record_runtime_continue(
    spica_record_runtime_t *runtime, const char *gpx, const char *summary,
    bool approved, const spica_ride_config_t *ride,
    const spica_gpx_config_t *codec, uint32_t checkpoint_ms, uint64_t now_ms);

/* Recovery exports GPX and metrics-unavailable summary, but never starts a
 * live ride. On failure outputs may exist: inspect, never auto-retry. */
spica_store_status_t spica_record_runtime_recover(
    spica_record_runtime_t *runtime, const char *gpx, const char *summary,
    bool approved);

/* A host-supplied event loop drives a live owner through this single runtime.
 * Non-persistence validation/filtering errors leave the session active.
 * Storage/IO errors fail closed: a FAILED owner or actual storage fault
 * always returns IO, even when the apparent event result is AGAIN, END,
 * UNAVAILABLE or INVALID. Only rejected GPS INVALID/INVALID is nonterminal.
 * Original storage status/errno evidence is preserved.
 * A successful result also requires OK storage and the expected owner:
 * ACTIVE for FIX/TICK/PAUSE/RESUME, COMPLETE for STOP, INTERRUPTED for
 * INTERRUPT. An unexpected reset of the owner to NEW also fails closed
 * even with a benign delegated result. Terminal conflicts yield IO; original
 * storage diagnostics survive. No automatic retry is introduced. */
spica_owner_result_t spica_record_runtime_tick(
    spica_record_runtime_t *runtime, uint64_t now_ms);
spica_owner_result_t spica_record_runtime_fix(
    spica_record_runtime_t *runtime, const spica_gps_fix_t *fix,
    uint64_t now_ms);
spica_owner_result_t spica_record_runtime_pause(
    spica_record_runtime_t *runtime, uint64_t now_ms);
spica_owner_result_t spica_record_runtime_resume(
    spica_record_runtime_t *runtime, uint64_t now_ms);
spica_owner_result_t spica_record_runtime_stop(
    spica_record_runtime_t *runtime, uint64_t now_ms);
spica_owner_result_t spica_record_runtime_interrupt(
    spica_record_runtime_t *runtime);

#endif
