#include "spica_dashboard_loop.h"

#include <string.h>

static spica_result_t clock_step(spica_dashboard_loop_t *loop, uint64_t now_ms)
{
    if (loop->have_clock && now_ms < loop->last_monotonic_ms) {
        loop->faulted = true;
        return SPICA_ERR_INVALID;
    }
    loop->have_clock = true;
    loop->last_monotonic_ms = now_ms;
    return SPICA_OK;
}

void spica_dashboard_loop_init(spica_dashboard_loop_t *loop)
{
    if (!loop) return;
    memset(loop, 0, sizeof(*loop));
    loop->initialized = true;
}

spica_result_t spica_dashboard_loop_input(spica_dashboard_loop_t *loop,
                                           const spica_input_event_t *event,
                                           uint64_t now_ms)
{
    bool *held;
    if (!loop || !loop->initialized || loop->faulted || !event)
        return SPICA_ERR_INVALID;
    if (clock_step(loop, now_ms) != SPICA_OK) return SPICA_ERR_INVALID;
    if (event->monotonic_ms > now_ms) {
        loop->faulted = true;
        return SPICA_ERR_INVALID;
    }
    /* A delayed release must not rearm an already held page key; likewise
     * a delayed press must never navigate the current view backwards. */
    if (loop->have_input_timestamp &&
        event->monotonic_ms < loop->last_input_timestamp_ms)
        return SPICA_ERR_AGAIN;
    loop->have_input_timestamp = true;
    loop->last_input_timestamp_ms = event->monotonic_ms;
    if (event->action == SPICA_INPUT_PAGE_NEXT) held = &loop->next_held;
    else if (event->action == SPICA_INPUT_PAGE_PREV) held = &loop->prev_held;
    else return SPICA_ERR_AGAIN;
    if (!event->pressed) {
        *held = false;
        return SPICA_ERR_AGAIN;
    }
    if (event->repeated || *held) return SPICA_ERR_AGAIN;
    *held = true;
    if (event->action == SPICA_INPUT_PAGE_NEXT)
        loop->page = (loop->page + 1u) % SPICA_DASHBOARD_LOOP_PAGES;
    else
        loop->page = (loop->page + SPICA_DASHBOARD_LOOP_PAGES - 1u) %
                     SPICA_DASHBOARD_LOOP_PAGES;
    return SPICA_OK;
}

spica_result_t spica_dashboard_loop_sunlight(spica_dashboard_loop_t *loop,
                                              bool enabled)
{
    if (!loop || !loop->initialized || loop->faulted) return SPICA_ERR_INVALID;
    if (loop->sunlight_mode == enabled) return SPICA_ERR_AGAIN;
    loop->sunlight_mode = enabled;
    return SPICA_OK;
}

static bool same_data(const spica_dashboard_data_t *a,
                      const spica_dashboard_data_t *b)
{
    return a->state == b->state &&
           a->metrics_available == b->metrics_available &&
           a->gps_fix_available == b->gps_fix_available &&
           a->gps_stale == b->gps_stale &&
           a->battery_percent_available == b->battery_percent_available &&
           a->battery_percent == b->battery_percent &&
           a->charging == b->charging &&
           a->full_trip_metrics == b->full_trip_metrics &&
           a->current_speed_mps == b->current_speed_mps &&
           a->average_speed_mps == b->average_speed_mps &&
           a->max_speed_mps == b->max_speed_mps &&
           a->distance_m == b->distance_m &&
           a->elapsed_ms == b->elapsed_ms &&
           a->moving_ms == b->moving_ms;
}

/* Warn immediately when the normalized battery crosses the low threshold.
 * Charging suppresses the warning; a missing/stale percentage never triggers
 * it. Normal percentage updates still obey the telemetry throttle. */
static bool low_battery_warning(const spica_dashboard_data_t *data)
{
    return data->battery_percent_available &&
           data->battery_percent <= SPICA_DASHBOARD_LOW_BATTERY_PERCENT &&
           !data->charging;
}

/* A safety/availability indicator must not wait for the telemetry throttle. */
static bool urgent_change(const spica_dashboard_data_t *a,
                          const spica_dashboard_data_t *b)
{
    return a->state != b->state ||
           a->metrics_available != b->metrics_available ||
           a->gps_fix_available != b->gps_fix_available ||
           a->gps_stale != b->gps_stale ||
           a->battery_percent_available != b->battery_percent_available ||
           a->charging != b->charging ||
           a->full_trip_metrics != b->full_trip_metrics ||
           low_battery_warning(a) != low_battery_warning(b);
}

static spica_dashboard_config_t page_config(const spica_dashboard_loop_t *loop)
{
    spica_dashboard_config_t c;
    c.sunlight_mode = loop->sunlight_mode;
    switch (loop->page) {
    case 1u:
        c.upper_field = SPICA_DASH_AVG_SPEED;
        c.lower_field = SPICA_DASH_MAX_SPEED;
        break;
    case 2u:
        c.upper_field = SPICA_DASH_ELAPSED_TIME;
        c.lower_field = SPICA_DASH_DISTANCE;
        break;
    default:
        c.upper_field = SPICA_DASH_DISTANCE;
        c.lower_field = SPICA_DASH_MOVING_TIME;
        break;
    }
    return c;
}

spica_result_t spica_dashboard_loop_step(spica_dashboard_loop_t *loop,
                                          const spica_record_runtime_t *runtime,
                                          const spica_power_state_t *power,
                                          spica_canvas_t *canvas,
                                          const spica_display_service_t *display,
                                          uint64_t now_ms)
{
    spica_dashboard_data_t data;
    spica_dashboard_config_t config;
    spica_frame_t frame;
    spica_result_t result;
    bool page_changed;
    if (!loop || !loop->initialized || loop->faulted || !runtime ||
        !canvas || !display || !display->present) return SPICA_ERR_INVALID;
    if (clock_step(loop, now_ms) != SPICA_OK) return SPICA_ERR_INVALID;
    frame = spica_canvas_frame(canvas);
    if (!frame.pixels || frame.width != 320u || frame.height != 480u ||
        frame.format != SPICA_PIXEL_RGB565 || frame.stride_bytes < 640u) {
        loop->faulted = true;
        return SPICA_ERR_INVALID;
    }
    if (!spica_dashboard_from_runtime(runtime, power, &data)) {
        loop->faulted = true;
        return SPICA_ERR_INVALID;
    }
    page_changed = !loop->have_frame || loop->page != loop->rendered_page ||
                   loop->sunlight_mode != loop->rendered_sunlight;
    if (!page_changed && same_data(&data, &loop->rendered_data))
        return SPICA_ERR_AGAIN;
    if (!page_changed && !urgent_change(&data, &loop->rendered_data) &&
        now_ms - loop->last_present_ms < SPICA_DASHBOARD_LOOP_REFRESH_MS)
        return SPICA_ERR_AGAIN;
    config = page_config(loop);
    if (!spica_dashboard_render(canvas, &data, &config)) {
        loop->faulted = true;
        return SPICA_ERR_INVALID;
    }
    result = display->present(display->ctx, &frame);
    if (result != SPICA_OK) {
        loop->faulted = true;
        return result;
    }
    loop->rendered_data = data;
    loop->rendered_page = loop->page;
    loop->rendered_sunlight = loop->sunlight_mode;
    loop->last_present_ms = now_ms;
    loop->have_frame = true;
    return SPICA_OK;
}
