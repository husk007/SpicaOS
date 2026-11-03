#ifndef SPICA_KEYS_OWNER_H
#define SPICA_KEYS_OWNER_H

#include "spica_keys.h"
#include "spica_record_runtime.h"
#include "spica_render.h"

/* WP-1-04: opt-in, hardware-neutral adapter for an ALREADY active ride.
 * Startup selection remains the job of spica_record_flow; this code never
 * creates or recovers a journal. The caller owns the runtime and canvas. */
typedef struct {
    spica_keys_t keys;
    bool faulted; /* No second write after an uncertain delegated result. */
} spica_keys_owner_t;

void spica_keys_owner_init(spica_keys_owner_t *adapter);

/* Dispatch a validated logical key to the actual recording runtime.
 * PAUSE/RESUME/STOP are one-shot calls stamped with the service clock.
 * PAGE/BACK/CONFIRM without STOP only change in-memory navigation/consent.
 * An owner error faults this adapter until explicit reinitialization after
 * inspecting journal state; it must not be retried automatically.
 * The returned intent is NONE on every failure. Never call this concurrently
 * with another controller that also owns the live ride or its key queue. */
spica_result_t spica_keys_owner_input(spica_keys_owner_t *adapter,
    spica_record_runtime_t *runtime, const spica_input_event_t *event,
    uint64_t now_ms, spica_keys_intent_t *intent);

/* Read-only UI state for the host dashboard renderer. MAP is disabled until
 * an actual map provider exists; the live caller can read keys.data_page.
 * Overlay must be drawn AFTER the regular dashboard and BEFORE present().
 * It does not perform a display call, handle storage, or imply consent. */
bool spica_keys_owner_stop_pending(const spica_keys_owner_t *adapter,
                                   const spica_record_runtime_t *runtime);
bool spica_keys_owner_draw_stop(const spica_keys_owner_t *adapter,
                                const spica_record_runtime_t *runtime,
                                spica_canvas_t *canvas);

#endif
