#include "spica_record_screen.h"

#define C_BG UINT16_C(0x0821)
#define C_PANEL UINT16_C(0x1925)
#define C_WHITE UINT16_C(0xffff)
#define C_MUTED UINT16_C(0xbdf7)
#define C_GREEN UINT16_C(0x07e0)
#define C_AMBER UINT16_C(0xfd20)
#define C_RED UINT16_C(0xf800)

static bool screen_ready(const spica_canvas_t *canvas)
{
    spica_frame_t f;
    if (canvas == NULL) return false;
    f = spica_canvas_frame(canvas);
    return f.pixels != NULL && f.width == 320u && f.height == 480u &&
           f.format == SPICA_PIXEL_RGB565;
}

static bool view_ready(const spica_record_flow_t *flow)
{
    return flow != NULL && flow->option_count <= 3u &&
           (flow->option_count == 0u || flow->selected < flow->option_count);
}

static void label(spica_canvas_t *canvas, int32_t x, int32_t y,
                  const char *text, uint8_t scale, uint16_t color)
{
    (void)spica_canvas_text(canvas, x, y, text, 32u, scale, color);
}

static const char *journal_label(spica_record_startup_kind_t kind)
{
    switch (kind) {
    case SPICA_STARTUP_ABSENT: return "NO SAVED JOURNAL";
    case SPICA_STARTUP_FINISHED: return "RIDE FINISHED";
    case SPICA_STARTUP_CLEAN_UNFINISHED: return "RIDE UNFINISHED";
    case SPICA_STARTUP_TORN_UNFINISHED: return "TORN FINAL RECORD";
    case SPICA_STARTUP_UNSAFE: return "JOURNAL UNSAFE";
    default: return "UNKNOWN JOURNAL";
    }
}

static const char *action_label(spica_record_flow_choice_t choice)
{
    switch (choice) {
    case SPICA_FLOW_NEW_RIDE: return "START NEW RIDE";
    case SPICA_FLOW_CONTINUE: return "CONTINUE RIDE";
    case SPICA_FLOW_RECOVER: return "RECOVER GPX";
    default: return "INVALID CHOICE";
    }
}

static void center_message(spica_canvas_t *canvas, const char *title,
                           const char *detail, const char *footer,
                           uint16_t accent)
{
    spica_canvas_rect(canvas, 14, 100, 292, 4, accent);
    label(canvas, 20, 136, title, 2u, C_WHITE);
    label(canvas, 20, 201, detail, 2u, accent);
    label(canvas, 20, 266, footer, 2u, C_MUTED);
}

bool spica_record_screen_render(spica_canvas_t *canvas,
                                 const spica_record_flow_t *flow)
{
    unsigned i;
    if (!screen_ready(canvas) || !view_ready(flow)) return false;
    spica_canvas_clear(canvas, C_BG);
    spica_canvas_rect(canvas, 0, 0, 320, 52, C_GREEN);
    label(canvas, 16, 13, "SPICABIKE", 2u, C_BG);
    label(canvas, 247, 22, "RIDE", 1u, C_BG);

    switch (flow->runtime.state) {
    case SPICA_RUNTIME_AWAITING_CHOICE:
        label(canvas, 16, 72, "STARTUP CHOICE", 2u, C_WHITE);
        label(canvas, 16, 111, journal_label(flow->runtime.startup.kind),
              2u, C_MUTED);
        for (i = 0; i < flow->option_count; ++i) {
            const int32_t top = 155 + (int32_t)i * 62;
            const bool selected = i == flow->selected;
            spica_canvas_rect(canvas, 14, top, 292, 49,
                              selected ? C_GREEN : C_PANEL);
            label(canvas, 24, top + 13, action_label(flow->options[i]),
                  2u, selected ? C_BG : C_WHITE);
        }
        if (flow->option_count == 0u) {
            label(canvas, 18, 177, "NO SAFE ACTION", 2u, C_RED);
        }
        if (flow->confirm_abandon) {
            spica_canvas_rect(canvas, 14, 359, 292, 66, C_AMBER);
            label(canvas, 24, 369, "CONFIRM AGAIN", 2u, C_BG);
            label(canvas, 24, 397, "OLD RIDE STAYS", 1u, C_BG);
        } else {
            label(canvas, 20, 365, "NO FILES DELETED", 2u, C_AMBER);
            label(canvas, 20, 394, "PAGE KEYS SELECT", 1u, C_MUTED);
        }
        label(canvas, 18, 450, "CONFIRM OR BACK", 2u, C_WHITE);
        break;
    case SPICA_RUNTIME_RECORDING:
        center_message(canvas, "RIDE RECORDING",
            flow->runtime.owner.full_trip_metrics ? "NEW RIDE" :
            "SESSION DATA ONLY",
            flow->runtime.owner.full_trip_metrics ? "GPX JOURNAL OPEN" :
            "OLD METRICS UNKNOWN", C_GREEN);
        break;
    case SPICA_RUNTIME_RECOVERED:
        center_message(canvas, "GPX RECOVERED", "METRICS UNKNOWN",
                       "ORIGINAL KEPT", C_GREEN);
        break;
    case SPICA_RUNTIME_COMPLETE:
        center_message(canvas, "RIDE FINISHED", "GPX SAVED",
                       flow->runtime.owner.full_trip_metrics ?
                       "SUMMARY SAVED" : "TRIP METRICS UNKNOWN", C_GREEN);
        break;
    case SPICA_RUNTIME_INTERRUPTED:
        center_message(canvas, "RIDE INTERRUPTED", "JOURNAL KEPT",
                       "RECOVER NEXT START", C_AMBER);
        break;
    case SPICA_RUNTIME_FAILED:
        center_message(canvas,
            flow->dispatched ? "OPERATION FAILED" : "INSPECTION FAILED",
            "CHECK RIDE FILES", "DO NOT RETRY BLINDLY", C_RED);
        break;
    case SPICA_RUNTIME_UNSCANNED:
        center_message(canvas, "NO JOURNAL SCAN", "NO ACTION TAKEN",
                       "SELECT FILE FIRST", C_AMBER);
        break;
    default:
        /* Never imply that an unknown runtime state is safe. */
        center_message(canvas, "UNKNOWN STATE", "NO SAFE ACTION",
                       "STOP AND INSPECT", C_RED);
        break;
    }
    return true;
}

spica_result_t spica_record_screen_step(spica_canvas_t *canvas,
    spica_record_flow_t *flow, const spica_input_event_t *event,
    const spica_record_flow_request_t *request)
{
    spica_result_t result = SPICA_OK;
    if (!screen_ready(canvas) || !view_ready(flow)) return SPICA_ERR_INVALID;
    if (event != NULL)
        result = spica_record_flow_input(flow, event, request);
    if (!spica_record_screen_render(canvas, flow)) return SPICA_ERR_INVALID;
    return result;
}
