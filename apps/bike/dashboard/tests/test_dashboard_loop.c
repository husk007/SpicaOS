#include "spica_dashboard_loop.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static spica_dashboard_data_t sample;
static spica_dashboard_config_t last_config;
static unsigned rendered, presented, snapshots;
static bool bad_snapshot, bad_render;
static spica_result_t present_result;

bool spica_dashboard_from_runtime(const spica_record_runtime_t *runtime,
                                  const spica_power_state_t *power,
                                  spica_dashboard_data_t *out)
{
    assert(runtime && out);
    (void)power;
    ++snapshots;
    if (bad_snapshot) return false;
    *out = sample;
    return true;
}

bool spica_dashboard_render(spica_canvas_t *canvas,
                            const spica_dashboard_data_t *data,
                            const spica_dashboard_config_t *config)
{
    assert(canvas && data && config);
    ++rendered;
    last_config = *config;
    return !bad_render;
}

spica_frame_t spica_canvas_frame(const spica_canvas_t *canvas)
{
    spica_frame_t frame = {0};
    if (canvas) {
        frame.pixels = canvas->pixels;
        frame.width = canvas->width;
        frame.height = canvas->height;
        frame.stride_bytes = canvas->stride_pixels * (uint32_t)sizeof(uint16_t);
        frame.format = SPICA_PIXEL_RGB565;
    }
    return frame;
}

static spica_result_t present(void *ctx, const spica_frame_t *frame)
{
    assert(ctx && frame && frame->pixels && frame->width == 320u);
    ++presented;
    return present_result;
}

static spica_input_event_t key(spica_input_action_t action, bool pressed,
                                bool repeated, uint64_t when)
{
    spica_input_event_t e = {action, pressed, repeated, when};
    return e;
}

static spica_result_t input(spica_dashboard_loop_t *l, spica_input_action_t action,
                            bool pressed, bool repeated, uint64_t when,
                            uint64_t now)
{
    spica_input_event_t e = key(action, pressed, repeated, when);
    return spica_dashboard_loop_input(l, &e, now);
}

static void verify_frames(spica_dashboard_loop_t *l,
                           spica_record_runtime_t *runtime,
                           spica_canvas_t *canvas,
                           spica_display_service_t *display)
{
    assert(spica_dashboard_loop_step(l, runtime, NULL, canvas, display, 1000u)
           == SPICA_OK);
    assert(rendered == 1u && presented == 1u);
    assert(last_config.upper_field == SPICA_DASH_DISTANCE);
    assert(last_config.lower_field == SPICA_DASH_MOVING_TIME);
    assert(spica_dashboard_loop_step(l, runtime, NULL, canvas, display, 1001u)
           == SPICA_ERR_AGAIN);
    assert(rendered == 1u && presented == 1u);

    sample.current_speed_mps = 7.5f;
    sample.distance_m = 150.0;
    assert(spica_dashboard_loop_step(l, runtime, NULL, canvas, display, 1200u)
           == SPICA_ERR_AGAIN);
    assert(spica_dashboard_loop_step(l, runtime, NULL, canvas, display, 1499u)
           == SPICA_ERR_AGAIN);
    assert(spica_dashboard_loop_step(l, runtime, NULL, canvas, display, 1500u)
           == SPICA_OK);
    assert(rendered == 2u && presented == 2u);
    sample.gps_stale = true;
    assert(spica_dashboard_loop_step(l, runtime, NULL, canvas, display, 1501u)
           == SPICA_OK); /* urgent safety indicator, no throttle */
    sample.state = SPICA_DASH_FAILED;
    sample.metrics_available = false;
    assert(spica_dashboard_loop_step(l, runtime, NULL, canvas, display, 1502u)
           == SPICA_OK);
    assert(sample.distance_m == 150.0); /* presenter never mutates model */
    sample.state = SPICA_DASH_RECORDING;
    sample.metrics_available = true;
    sample.gps_stale = false;
    sample.full_trip_metrics = false;
    assert(spica_dashboard_loop_step(l, runtime, NULL, canvas, display, 1503u)
           == SPICA_OK); /* provenance changes shown immediately */

    assert(input(l, SPICA_INPUT_START_STOP, true, false, 1503u, 1503u)
           == SPICA_ERR_AGAIN);
    assert(l->page == 0u); /* ride action not consumed */
    assert(input(l, SPICA_INPUT_PAGE_NEXT, true, false, 1504u, 1504u)
           == SPICA_OK);
    assert(l->page == 1u);
    assert(spica_dashboard_loop_step(l, runtime, NULL, canvas, display, 1504u)
           == SPICA_OK);
    assert(last_config.upper_field == SPICA_DASH_AVG_SPEED);
    assert(last_config.lower_field == SPICA_DASH_MAX_SPEED);
    /* Two input edges may share a millisecond without faulting. */
    assert(input(l, SPICA_INPUT_PAGE_NEXT, true, false, 1504u, 1505u)
           == SPICA_ERR_AGAIN);
    assert(!l->faulted && l->page == 1u);
    /* Out-of-order release must not rearm the held page key. */
    assert(input(l, SPICA_INPUT_PAGE_NEXT, false, false, 1503u, 1505u)
           == SPICA_ERR_AGAIN);
    assert(l->next_held && l->page == 1u);
    assert(input(l, SPICA_INPUT_PAGE_NEXT, true, false, 1505u, 1505u)
           == SPICA_ERR_AGAIN);
    assert(input(l, SPICA_INPUT_PAGE_NEXT, true, true, 1506u, 1506u)
           == SPICA_ERR_AGAIN);
    assert(l->page == 1u);
    assert(input(l, SPICA_INPUT_PAGE_NEXT, false, false, 1507u, 1507u)
           == SPICA_ERR_AGAIN);
    assert(input(l, SPICA_INPUT_PAGE_NEXT, true, false, 1508u, 1508u)
           == SPICA_OK);
    assert(l->page == 2u);
    assert(spica_dashboard_loop_step(l, runtime, NULL, canvas, display, 1508u)
           == SPICA_OK);
    assert(last_config.upper_field == SPICA_DASH_ELAPSED_TIME);
    assert(last_config.lower_field == SPICA_DASH_DISTANCE);
    /* An old press cannot jump to another page. */
    assert(input(l, SPICA_INPUT_PAGE_PREV, true, false, 1507u, 1509u)
           == SPICA_ERR_AGAIN);
    assert(l->page == 2u && !l->prev_held);
    assert(input(l, SPICA_INPUT_PAGE_PREV, true, false, 1509u, 1509u)
           == SPICA_OK && l->page == 1u);
    assert(input(l, SPICA_INPUT_PAGE_PREV, false, false, 1510u, 1510u)
           == SPICA_ERR_AGAIN);
    assert(input(l, SPICA_INPUT_PAGE_PREV, true, false, 1511u, 1511u)
           == SPICA_OK && l->page == 0u);
    assert(spica_dashboard_loop_sunlight(l, true) == SPICA_OK);
    assert(spica_dashboard_loop_step(l, runtime, NULL, canvas, display, 1511u)
           == SPICA_OK);
    assert(last_config.sunlight_mode);
    assert(spica_dashboard_loop_sunlight(l, true) == SPICA_ERR_AGAIN);
    assert(spica_dashboard_loop_step(l, runtime, NULL, canvas, display, 1512u)
           == SPICA_ERR_AGAIN);
}

static void low_battery_warning_refresh(spica_record_runtime_t *runtime,
                                         spica_canvas_t *canvas,
                                         spica_display_service_t *display)
{
    spica_dashboard_loop_t loop;
    unsigned before;
    spica_dashboard_loop_init(&loop);
    sample.battery_percent_available = true;
    sample.battery_percent = 16u;
    sample.charging = false;
    assert(spica_dashboard_loop_step(&loop, runtime, NULL, canvas, display,
                                     2000u) == SPICA_OK);
    before = presented;
    sample.battery_percent = 15u;
    assert(spica_dashboard_loop_step(&loop, runtime, NULL, canvas, display,
                                     2001u) == SPICA_OK);
    assert(presented == before + 1u); /* Threshold is urgent. */
    before = presented;
    sample.battery_percent = 14u;
    assert(spica_dashboard_loop_step(&loop, runtime, NULL, canvas, display,
                                     2002u) == SPICA_ERR_AGAIN);
    assert(presented == before); /* Ordinary percentage change throttled. */
    assert(spica_dashboard_loop_step(&loop, runtime, NULL, canvas, display,
                                     2501u) == SPICA_OK);
    sample.charging = true;
    before = presented;
    assert(spica_dashboard_loop_step(&loop, runtime, NULL, canvas, display,
                                     2502u) == SPICA_OK);
    assert(presented == before + 1u); /* Warning clears immediately. */
    sample.charging = false;
    before = presented;
    assert(spica_dashboard_loop_step(&loop, runtime, NULL, canvas, display,
                                     2503u) == SPICA_OK);
    assert(presented == before + 1u); /* Warning returns immediately. */
}

static void failure_matrix(spica_record_runtime_t *runtime,
                            spica_canvas_t *canvas,
                            spica_display_service_t *display)
{
    spica_dashboard_loop_t l;
    unsigned before;
    spica_dashboard_loop_init(&l);
    assert(spica_dashboard_loop_step(&l, runtime, NULL, canvas, display, 900u)
           == SPICA_OK);
    before = presented;
    assert(input(&l, SPICA_INPUT_PAGE_NEXT, true, false, 902u, 901u)
           == SPICA_ERR_INVALID); /* future event: fail-closed */
    assert(l.faulted);
    assert(spica_dashboard_loop_step(&l, runtime, NULL, canvas, display, 903u)
           == SPICA_ERR_INVALID && presented == before);

    spica_dashboard_loop_init(&l);
    assert(spica_dashboard_loop_step(&l, runtime, NULL, canvas, display, 900u)
           == SPICA_OK);
    assert(spica_dashboard_loop_step(&l, runtime, NULL, canvas, display, 899u)
           == SPICA_ERR_INVALID && l.faulted); /* clock rollback */

    spica_dashboard_loop_init(&l);
    present_result = SPICA_ERR_IO;
    assert(spica_dashboard_loop_step(&l, runtime, NULL, canvas, display, 900u)
           == SPICA_ERR_IO);
    assert(!l.have_frame && l.faulted);
    before = presented;
    present_result = SPICA_OK;
    assert(spica_dashboard_loop_step(&l, runtime, NULL, canvas, display, 901u)
           == SPICA_ERR_INVALID && presented == before);

    spica_dashboard_loop_init(&l);
    bad_render = true;
    assert(spica_dashboard_loop_step(&l, runtime, NULL, canvas, display, 900u)
           == SPICA_ERR_INVALID && l.faulted && !l.have_frame);
    bad_render = false;

    spica_dashboard_loop_init(&l);
    bad_snapshot = true;
    before = rendered;
    assert(spica_dashboard_loop_step(&l, runtime, NULL, canvas, display, 900u)
           == SPICA_ERR_INVALID && l.faulted && rendered == before);
    bad_snapshot = false;

    spica_dashboard_loop_init(&l);
    canvas->width = 319u;
    assert(spica_dashboard_loop_step(&l, runtime, NULL, canvas, display, 900u)
           == SPICA_ERR_INVALID && l.faulted);
    canvas->width = 320u;
}

int main(void)
{
    static uint16_t pixels[320u * 480u];
    spica_dashboard_loop_t loop;
    spica_record_runtime_t runtime = {0};
    spica_canvas_t canvas = {pixels, 320u * 480u, 320u, 320u, 480u};
    spica_display_service_t display = {0};
    display.ctx = &runtime;
    display.present = present;
    sample.state = SPICA_DASH_READY;
    assert(spica_dashboard_loop_step(NULL, &runtime, NULL, &canvas,
                                     &display, 1000u) == SPICA_ERR_INVALID);
    spica_dashboard_loop_init(&loop);
    verify_frames(&loop, &runtime, &canvas, &display);
    low_battery_warning_refresh(&runtime, &canvas, &display);
    failure_matrix(&runtime, &canvas, &display);
    assert(snapshots >= 12u);
    puts("Spica dashboard logical pages and refresh presenter: PASS");
    return 0;
}
