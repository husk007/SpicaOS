#include "spica_record_screen.h"

#include <assert.h>
#include <inttypes.h>
#include <stdio.h>
#include <string.h>

#define WIDTH 320u
#define HEIGHT 480u
#define PIXELS (WIDTH * HEIGHT)
#define GREEN UINT16_C(0x07e0)
#define AMBER UINT16_C(0xfd20)

static uint16_t pixels[PIXELS + 8u];
static spica_canvas_t screen;
static spica_record_startup_kind_t journal_kind;
static spica_store_code_t scan_result;
static spica_result_t action_result;
static unsigned scan_calls, new_calls, continue_calls, recovery_calls;
static bool approved_leave;
static const spica_ride_config_t ride_config = {0};
static const spica_gpx_config_t gpx_config = {0};
static const spica_record_flow_request_t request = {
    "fresh.srl", "output.gpx", "output.summary", &ride_config, &gpx_config, 1000u
};

static spica_store_status_t status(spica_store_code_t code)
{
    spica_store_status_t r = {code, 0};
    return r;
}

void spica_record_runtime_init(spica_record_runtime_t *r)
{
    memset(r, 0, sizeof(*r));
    r->state = SPICA_RUNTIME_UNSCANNED;
}

spica_store_status_t spica_record_runtime_scan(spica_record_runtime_t *r,
                                               int dirfd, const char *name)
{
    assert(dirfd == 12 && name && strcmp(name, "previous.srl") == 0);
    ++scan_calls;
    r->startup.kind = journal_kind;
    r->state = scan_result == SPICA_STORE_CORRUPT ? SPICA_RUNTIME_FAILED :
               SPICA_RUNTIME_AWAITING_CHOICE;
    return status(scan_result);
}

spica_owner_result_t spica_record_runtime_new_ride(spica_record_runtime_t *r,
    const char *new_journal, const char *gpx, const char *summary,
    bool approved, const spica_ride_config_t *ride,
    const spica_gpx_config_t *codec, uint32_t checkpoint, uint64_t now)
{
    spica_owner_result_t out = {action_result, {SPICA_STORE_OK, 0}};
    assert(new_journal && strcmp(new_journal, "fresh.srl") == 0);
    assert(gpx && summary && ride && codec && checkpoint == 1000u && now == 2500u);
    ++new_calls;
    approved_leave = approved;
    r->owner.full_trip_metrics = true;
    r->state = action_result == SPICA_OK ? SPICA_RUNTIME_RECORDING : SPICA_RUNTIME_FAILED;
    if (action_result != SPICA_OK) out.storage = status(SPICA_STORE_BUSY);
    return out;
}

spica_owner_result_t spica_record_runtime_continue(spica_record_runtime_t *r,
    const char *gpx, const char *summary, bool approved,
    const spica_ride_config_t *ride, const spica_gpx_config_t *codec,
    uint32_t checkpoint, uint64_t now)
{
    spica_owner_result_t out = {action_result, {SPICA_STORE_OK, 0}};
    assert(gpx && summary && approved && ride && codec && checkpoint == 1000u && now == 2500u);
    ++continue_calls;
    r->owner.full_trip_metrics = false;
    r->state = action_result == SPICA_OK ? SPICA_RUNTIME_RECORDING : SPICA_RUNTIME_FAILED;
    return out;
}

spica_store_status_t spica_record_runtime_recover(spica_record_runtime_t *r,
    const char *gpx, const char *summary, bool approved)
{
    assert(gpx && summary && approved);
    ++recovery_calls;
    r->state = SPICA_RUNTIME_RECOVERED;
    return status(SPICA_STORE_OK);
}

static spica_input_event_t event(spica_input_action_t action, bool pressed,
                                  bool repeated)
{
    spica_input_event_t e = {action, pressed, repeated, 2500u};
    return e;
}

static spica_result_t step(spica_record_flow_t *flow, spica_input_action_t action,
                           bool pressed, bool repeated)
{
    spica_input_event_t e = event(action, pressed, repeated);
    return spica_record_screen_step(&screen, flow, &e, &request);
}

static uint64_t snapshot_hash(void)
{
    uint64_t hash = UINT64_C(14695981039346656037);
    size_t i;
    for (i = 0; i < PIXELS; ++i) {
        hash = (hash ^ (uint8_t)pixels[i]) * UINT64_C(1099511628211);
        hash = (hash ^ (uint8_t)(pixels[i] >> 8)) * UINT64_C(1099511628211);
    }
    for (i = PIXELS; i < PIXELS + 8u; ++i)
        assert(pixels[i] == UINT16_C(0xfeed));
    return hash;
}

static void reset(spica_record_flow_t *flow,
                  spica_record_startup_kind_t kind, spica_store_code_t code)
{
    journal_kind = kind;
    scan_result = code;
    action_result = SPICA_OK;
    scan_calls = new_calls = continue_calls = recovery_calls = 0u;
    approved_leave = false;
    spica_record_flow_init(flow);
    assert(spica_record_flow_scan(flow, 12, "previous.srl").code == code);
    assert(scan_calls == 1u);
}

static void validate_states(void)
{
    spica_record_flow_t flow;
    uint64_t base, selected, warning, resumed, fresh;
    spica_canvas_t invalid;
    spica_input_event_t confirm = event(SPICA_INPUT_CONFIRM, true, false);
    size_t i;

    memset(pixels, 0x00, sizeof(pixels));
    for (i = PIXELS; i < PIXELS + 8u; ++i) pixels[i] = UINT16_C(0xfeed);
    assert(spica_canvas_bind(&screen, pixels, PIXELS, WIDTH, HEIGHT, WIDTH));
    spica_record_flow_init(&flow);
    assert(spica_record_screen_step(&screen, &flow, NULL, NULL) == SPICA_OK);
    base = snapshot_hash();
    assert(pixels[16u * WIDTH + 16u] == UINT16_C(0x0821));

    reset(&flow, SPICA_STARTUP_ABSENT, SPICA_STORE_MISSING);
    assert(flow.option_count == 1u);
    assert(spica_record_screen_render(&screen, &flow));
    assert(pixels[155u * WIDTH + 14u] == GREEN);
    assert(snapshot_hash() != base);
    assert(new_calls == 0u);
    assert(step(&flow, SPICA_INPUT_CONFIRM, false, false) == SPICA_ERR_AGAIN);
    assert(new_calls == 0u);
    assert(step(&flow, SPICA_INPUT_CONFIRM, true, false) == SPICA_OK);
    assert(new_calls == 1u && !approved_leave);
    fresh = snapshot_hash();
    assert(fresh == UINT64_C(0xab2c46d71b53e071));
    assert(flow.runtime.state == SPICA_RUNTIME_RECORDING);
    assert(step(&flow, SPICA_INPUT_CONFIRM, true, false) == SPICA_ERR_INVALID);
    assert(new_calls == 1u);

    reset(&flow, SPICA_STARTUP_CLEAN_UNFINISHED, SPICA_STORE_OK);
    assert(flow.option_count == 3u);
    assert(spica_record_screen_render(&screen, &flow));
    selected = snapshot_hash();
    assert(step(&flow, SPICA_INPUT_PAGE_NEXT, true, false) == SPICA_ERR_AGAIN);
    assert(flow.selected == 1u && snapshot_hash() != selected);
    selected = snapshot_hash();
    assert(step(&flow, SPICA_INPUT_PAGE_NEXT, true, true) == SPICA_ERR_AGAIN);
    assert(snapshot_hash() == selected && flow.selected == 1u);
    assert(step(&flow, SPICA_INPUT_PAGE_NEXT, true, false) == SPICA_ERR_AGAIN);
    assert(flow.selected == 2u);
    assert(step(&flow, SPICA_INPUT_CONFIRM, true, false) == SPICA_ERR_AGAIN);
    assert(flow.confirm_abandon && new_calls == 0u);
    assert(pixels[359u * WIDTH + 14u] == AMBER);
    warning = snapshot_hash();
    assert(step(&flow, SPICA_INPUT_BACK, true, false) == SPICA_ERR_AGAIN);
    assert(!flow.confirm_abandon && warning != snapshot_hash());
    assert(step(&flow, SPICA_INPUT_CONFIRM, true, false) == SPICA_ERR_AGAIN);
    assert(step(&flow, SPICA_INPUT_CONFIRM, true, true) == SPICA_ERR_AGAIN);
    assert(step(&flow, SPICA_INPUT_CONFIRM, true, false) == SPICA_ERR_AGAIN);
    assert(new_calls == 0u);
    assert(step(&flow, SPICA_INPUT_CONFIRM, false, false) == SPICA_ERR_AGAIN);
    assert(step(&flow, SPICA_INPUT_CONFIRM, true, false) == SPICA_OK);
    assert(new_calls == 1u && approved_leave);
    assert(snapshot_hash() == fresh);

    reset(&flow, SPICA_STARTUP_CLEAN_UNFINISHED, SPICA_STORE_OK);
    assert(step(&flow, SPICA_INPUT_CONFIRM, true, false) == SPICA_OK);
    assert(continue_calls == 1u);
    assert(flow.runtime.state == SPICA_RUNTIME_RECORDING);
    resumed = snapshot_hash();
    assert(resumed == UINT64_C(0xf90d1842d2f358b1));
    assert(resumed != fresh); /* No full-trip metrics implied after restart. */

    reset(&flow, SPICA_STARTUP_TORN_UNFINISHED, SPICA_STORE_TORN_TAIL);
    assert(flow.option_count == 2u && flow.options[0] == SPICA_FLOW_RECOVER);
    assert(step(&flow, SPICA_INPUT_CONFIRM, true, false) == SPICA_OK);
    assert(recovery_calls == 1u && continue_calls == 0u);
    assert(flow.runtime.state == SPICA_RUNTIME_RECOVERED);
    assert(snapshot_hash() != fresh && snapshot_hash() != resumed);

    reset(&flow, SPICA_STARTUP_UNSAFE, SPICA_STORE_CORRUPT);
    assert(flow.option_count == 0u);
    assert(spica_record_screen_render(&screen, &flow));
    assert(step(&flow, SPICA_INPUT_CONFIRM, true, false) == SPICA_ERR_INVALID);
    assert(new_calls == 0u && continue_calls == 0u && recovery_calls == 0u);

    reset(&flow, SPICA_STARTUP_ABSENT, SPICA_STORE_MISSING);
    action_result = SPICA_ERR_IO;
    assert(step(&flow, SPICA_INPUT_CONFIRM, true, false) == SPICA_ERR_IO);
    assert(flow.dispatched && flow.runtime.state == SPICA_RUNTIME_FAILED);
    selected = snapshot_hash();
    assert(step(&flow, SPICA_INPUT_CONFIRM, true, false) == SPICA_ERR_INVALID);
    assert(snapshot_hash() == selected && new_calls == 1u);

    reset(&flow, SPICA_STARTUP_ABSENT, SPICA_STORE_MISSING);
    assert(spica_canvas_bind(&invalid, pixels, PIXELS, 319, 480, WIDTH));
    assert(spica_record_screen_step(&invalid, &flow, &confirm, &request) == SPICA_ERR_INVALID);
    assert(new_calls == 0u && !flow.dispatched);
    assert(!spica_record_screen_render(&invalid, &flow));
    flow.option_count = 4u;
    assert(spica_record_screen_step(&screen, &flow, &confirm, &request) == SPICA_ERR_INVALID);
    assert(new_calls == 0u);

    printf("SpicaBike 320x480 startup screen replay: PASS (fresh %016" PRIx64
           ", resumed %016" PRIx64 ")\n", fresh, resumed);
}

int main(int argc, char **argv)
{
    if (argc == 2 && strcmp(argv[1], "--ppm") == 0) {
        spica_record_flow_t flow;
        size_t i;
        assert(spica_canvas_bind(&screen, pixels, PIXELS, WIDTH, HEIGHT, WIDTH));
        reset(&flow, SPICA_STARTUP_CLEAN_UNFINISHED, SPICA_STORE_OK);
        assert(spica_record_screen_render(&screen, &flow));
        assert(fprintf(stdout, "P6\n320 480\n255\n") > 0);
        for (i = 0; i < PIXELS; ++i) {
            const unsigned v = pixels[i];
            const unsigned char rgb[3] = {
                (unsigned char)(((v >> 11) & 31u) * 255u / 31u),
                (unsigned char)(((v >> 5) & 63u) * 255u / 63u),
                (unsigned char)((v & 31u) * 255u / 31u)
            };
            assert(fwrite(rgb, 1u, sizeof(rgb), stdout) == sizeof(rgb));
        }
        return 0;
    }
    assert(argc == 1);
    validate_states();
    return 0;
}
