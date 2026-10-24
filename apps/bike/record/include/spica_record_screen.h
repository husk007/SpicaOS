#ifndef SPICA_RECORD_SCREEN_H
#define SPICA_RECORD_SCREEN_H

#include "spica_record_flow.h"
#include "spica_render.h"

/* Host-testable, read-only 320x480 RGB565 startup/ride-status page.
 * The caller owns the surface, selected journal and all filesystem paths.
 * No physical display/input binding, storage scan or file mutation occurs. */
bool spica_record_screen_render(spica_canvas_t *canvas,
                                 const spica_record_flow_t *flow);

/* Tiny simulated UI-loop boundary: one optional normalized input event,
 * followed by a complete redraw. A missing event redraws without action.
 * Validates the canvas BEFORE dispatch so a bad screen cannot authorize a
 * persistent operation. Delegated failures remain one-shot in the flow. */
spica_result_t spica_record_screen_step(spica_canvas_t *canvas,
    spica_record_flow_t *flow, const spica_input_event_t *event,
    const spica_record_flow_request_t *request);

#endif
