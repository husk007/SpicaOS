#ifndef SPICA_DASHBOARD_LOOP_H
#define SPICA_DASHBOARD_LOOP_H

#include "spica_dashboard_record.h"

#define SPICA_DASHBOARD_LOOP_PAGES 3u
#define SPICA_DASHBOARD_LOOP_REFRESH_MS UINT64_C(500)

/* Device-neutral, read-only presenter for the ride data pages. The caller
 * owns the runtime, normalized logical input, 320x480 canvas and already
 * started display service. No GPS/storage polling or recording operations. */
typedef struct {
    bool initialized;
    bool faulted;
    bool next_held;
    bool prev_held;
    bool sunlight_mode;
    unsigned page;
    bool have_clock;
    uint64_t last_monotonic_ms;
    bool have_input_timestamp;
    uint64_t last_input_timestamp_ms;
    bool have_frame;
    uint64_t last_present_ms;
    unsigned rendered_page;
    bool rendered_sunlight;
    spica_dashboard_data_t rendered_data;
} spica_dashboard_loop_t;

void spica_dashboard_loop_init(spica_dashboard_loop_t *loop);

/* Only fresh PAGE_NEXT/PAGE_PREV pressed edges change the selected page.
 * Releases clear key latches; repeated/held presses and unrelated actions
 * return AGAIN so that the owning ride controller retains START/STOP etc.
 * Events older than the last processed input timestamp are ignored without
 * changing page/key latches (AGAIN); a service-clock rollback or future-dated
 * event faults this presenter. */
spica_result_t spica_dashboard_loop_input(spica_dashboard_loop_t *loop,
                                           const spica_input_event_t *event,
                                           uint64_t now_ms);

spica_result_t spica_dashboard_loop_sunlight(spica_dashboard_loop_t *loop,
                                              bool enabled);

/* Compare genuine read-only runtime metrics and power snapshots; refresh
 * telemetry at most twice per second, but show state/GPS/battery warnings
 * and page/theme changes immediately. Identical views are not repainted.
 * Commit the last-presented snapshot ONLY after display.present returns OK.
 * Display/clock/render failures are sticky (no implicit display retry).
 * Returns OK on actual present, AGAIN if unchanged/throttled, or an error. */
spica_result_t spica_dashboard_loop_step(spica_dashboard_loop_t *loop,
                                          const spica_record_runtime_t *runtime,
                                          const spica_power_state_t *power,
                                          spica_canvas_t *canvas,
                                          const spica_display_service_t *display,
                                          uint64_t now_ms);

#endif
