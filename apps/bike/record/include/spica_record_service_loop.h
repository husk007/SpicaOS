#ifndef SPICA_RECORD_SERVICE_LOOP_H
#define SPICA_RECORD_SERVICE_LOOP_H

#include "spica_record_screen.h"
#include "spica_services.h"
#include "spica_keys_owner.h"
#include "spica_dashboard_record.h"

/* Synchronous, bounded host/service adapter. The caller owns the already
 * scanned flow, journal directory, choice request, RGB565 pixels and service
 * adapters. Queued input is checked against the service clock; explicit
 * actions use that validated clock (not an older key-event timestamp).
 * Terminal runtime/GPS faults remain one-shot. No hardware paths or
 * automatic journal recovery are inferred. */
typedef struct {
    spica_services_t *services;
    spica_record_flow_t *flow;
    spica_canvas_t *canvas;
    const spica_record_flow_request_t *request;
    bool started;
    bool services_started; /* False if start_all already rolled back. */
    bool faulted; /* Sticky: require a fresh inspected flow after service fault. */
    bool key_bridge_enabled; /* Opt-in, mutually exclusive live key consumer. */
    spica_keys_owner_t key_owner; /* Does not own journal or services. */
    bool key_held[5];
    /* Each logical key has its own event-time watermark. Equal timestamps
     * remain legal; older queued events may not alter held/consent state. */
    bool have_key_timestamp[5];
    uint64_t last_key_timestamp_ms[5];
    bool have_clock;
    uint64_t last_monotonic_ms;
    bool rendered;
    spica_record_runtime_state_t rendered_state;
    unsigned rendered_selected;
    bool rendered_confirmation;
    bool rendered_stop_pending;
    unsigned rendered_data_page;
    uint64_t last_present_ms;
} spica_record_service_loop_t;

/* Caller must zero-initialize the loop before first use. Reentrant start
 * returns UNAVAILABLE with no changes to the existing loop, recorder or
 * services. A stopped loop may be started again after explicit close.
 * Starts the supplied services, not the ride recorder. The guarded stop
 * refuses service teardown while runtime is RECORDING, the owner is ACTIVE,
 * recorder.open is true, or the inner SRL1 file/directory descriptor
 * is not the exact closed sentinel (-1), including malformed negative
 * descriptor values, even after runtime FAILED. The caller must
 * explicitly inspect/close the journal before shutdown; FAILED does not
 * authorize a retry. Stop never closes, repairs, publishes or discards it.
 * A first-frame failure with runtime RECORDING, owner ACTIVE or recorder
 * still open preserves started=true and faulted=true, with services running
 * until explicit inspected closure. On service-start rollback, adapters are
 * already stopped but the started/faulted latch is retained in those states
 * to prevent a retry that forgets a live writer. The runtime RECORDING state
 * supports one explicit interruption; an inconsistent FAILED runtime with
 * live owner/fd instead requires external inspection (no blind retry).
 * Failures with no live-journal evidence remain retryable. */
spica_result_t spica_record_service_loop_start(
    spica_record_service_loop_t *loop, spica_services_t *services,
    spica_record_flow_t *flow, spica_canvas_t *canvas,
    const spica_record_flow_request_t *request);

/* Enable the guarded key owner BEFORE starting a ride, while the inspected
 * startup choice is still open. Cannot be toggled during a live journal.
 * Once enabled, the service loop is the sole consumer of live key events:
 * START_STOP pauses/resumes; BACK release followed by a fresh CONFIRM stops.
 * Default legacy mode is retained for existing callers until migrated;
 * callers opting in must not also poll keys or drive a dashboard presenter.
 * This only changes in-memory policy, never writes to storage. */
spica_result_t spica_record_service_loop_enable_keys(
    spica_record_service_loop_t *loop);

/* One bounded poll, clock tick, optional GPS fix and redraw when view changes.
 * Only fresh rising input edges can authorize a write; two confirmations
 * require a release in between. Storage must report writable for CONFIRM.
 * AGAIN/END from a service is not a fake GPS sample or key press.
 * A pre-dispatch missing/read-only storage denial remains nonterminal;
 * an unavailable error after dispatch latches a terminal fault. A failed
 * error-state redraw also latches the loop. No mutation retries. */
spica_result_t spica_record_service_loop_step(
    spica_record_service_loop_t *loop);

/* Explicit owner action, also permitted after a sticky service fault while
 * runtime is still RECORDING. Closes the unfinished journal without a GPX
 * footer/publication or destructive device access. Does NOT stop services.
 * A failed close is terminal; do not retry blindly. Display failure after
 * a successful close can return an error even though state is INTERRUPTED.
 * A rolled-back service start permits interruption without an attempted
 * display redraw. */
spica_result_t spica_record_service_loop_interrupt(
    spica_record_service_loop_t *loop);

/* Returns UNAVAILABLE without side effects while runtime is RECORDING,
 * owner is ACTIVE, recorder.open is true, or SRL1 fd/dirfd differs
 * from the exact closed sentinel -1 (including FAILED runtime with
 * a stale outer OPEN flag or malformed negative descriptor value).
 * OK after stopping services or releasing a rolled-back start latch;
 * NOT_STARTED if already stopped, INVALID for invalid input. A FAILED
 * runtime with live evidence requires external inspection and closure. */
spica_result_t spica_record_service_loop_stop(spica_record_service_loop_t *loop);

#endif
