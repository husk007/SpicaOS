#ifndef SPICA_KEYS_H
#define SPICA_KEYS_H

#include "spica_ride.h"

/* WP-1-04: bounded, allocation-free logical-key policy. An intent is not a
 * storage operation: the owning ride controller must validate and dispatch it.
 * All timestamps are monotonic milliseconds, not hardware event codes. */
#define SPICA_KEYS_DATA_PAGES 3u

typedef enum {
    SPICA_KEYS_NONE = 0,
    SPICA_KEYS_START,
    SPICA_KEYS_PAUSE,
    SPICA_KEYS_RESUME,
    SPICA_KEYS_STOP,
    SPICA_KEYS_VIEW_CHANGED,
    SPICA_KEYS_STOP_ARMED,
    SPICA_KEYS_STOP_CANCELED
} spica_keys_intent_t;

typedef enum {
    SPICA_KEYS_DATA = 0,
    SPICA_KEYS_MAP
} spica_keys_view_t;

typedef struct {
    bool initialized;
    bool faulted;
    bool map_available;
    spica_keys_view_t view;
    unsigned data_page; /* 0..SPICA_KEYS_DATA_PAGES-1 */
    bool stop_pending;
    bool back_released; /* Only a paired BACK release provides consent. */
    bool held[5];
    bool have_event_ms[5];
    uint64_t last_event_ms[5];
    bool have_clock;
    uint64_t last_clock_ms;
} spica_keys_t;

void spica_keys_init(spica_keys_t *keys, bool map_available);

/* Map view is unavailable until a real map provider is attached. Disabling
 * it while displayed returns to the most recently selected data page. */
spica_result_t spica_keys_map_available(spica_keys_t *keys, bool available);

/* One normalized logical input event. Repeats and held-key presses cannot
 * authorize storage-changing intents. In a live ride, START_STOP toggles
 * manual pause/resume, not destructive/final stop. BACK arms STOP; only a
 * paired BACK release followed by a fresh CONFIRM press produces STOP.
 * BACK again cancels, and page changes cancel the warning. The caller must
 * explicitly render pending confirmation and dispatch intents; this layer
 * never creates, modifies, publishes, repairs or deletes ride files.
 * A future event or clock rollback latches faulted, without an intent. */
spica_result_t spica_keys_input(spica_keys_t *keys,
                                const spica_input_event_t *event,
                                uint64_t now_ms, spica_ride_state_t state,
                                spica_keys_intent_t *intent);

#endif
