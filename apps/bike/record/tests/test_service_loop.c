#include "spica_record_service_loop.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static uint16_t pixels[320u * 480u];
static unsigned frames, navigation, confirmations, confirm_releases, stops, fixes, ticks, calls, service_starts, service_stops;
static bool writable, display_works, gps_ready;
static bool gps_fails, runtime_fail_on_fix, interrupt_fails, unavailable_on_dispatch;
static bool startup_fails, runtime_fail_on_tick, runtime_fail_on_stop;
static unsigned interruptions, bridged_inputs;
static spica_result_t next_fix_result, next_tick_result, next_stop_result;
static uint64_t now_ms;
static spica_input_event_t events[32];
static unsigned event_count, event_index;
static spica_services_t services;
static spica_canvas_t canvas = {pixels, 320u * 480u, 320u, 320u, 480u};
static spica_record_flow_t flow;
static spica_record_flow_request_t request;
static spica_record_service_loop_t loop;

spica_frame_t spica_canvas_frame(const spica_canvas_t *c)
{
    spica_frame_t f = {NULL,0,0,0,SPICA_PIXEL_RGB565};
    if (c && c->pixels && c->capacity_pixels >= 320u * 480u &&
        c->stride_pixels == 320u) {
        f = (spica_frame_t){c->pixels,c->width,c->height,640u,SPICA_PIXEL_RGB565};
    }
    return f;
}

bool spica_record_screen_render(spica_canvas_t *c,const spica_record_flow_t *f)
{
    return c && f && f->option_count <= 3u &&
        (f->option_count == 0u || f->selected < f->option_count);
}

/* The legacy service-loop mock deliberately stubs the key bridge and
 * dashboard. The separately linked live integration exercises REAL modules. */
void spica_keys_owner_init(spica_keys_owner_t *b)
{
    memset(b, 0, sizeof(*b));
    b->keys.initialized = true;
}
spica_result_t spica_keys_owner_input(spica_keys_owner_t *b,
    spica_record_runtime_t *r, const spica_input_event_t *e,
    uint64_t now, spica_keys_intent_t *intent)
{
    (void)b; (void)r; (void)e; (void)now;
    ++bridged_inputs;
    *intent = SPICA_KEYS_NONE;
    return SPICA_ERR_AGAIN;
}
bool spica_keys_owner_stop_pending(const spica_keys_owner_t *b,
                                   const spica_record_runtime_t *r)
{
    (void)b; (void)r;
    return false;
}
bool spica_keys_owner_draw_stop(const spica_keys_owner_t *b,
    const spica_record_runtime_t *r, spica_canvas_t *c)
{
    (void)b; (void)r;
    return c != NULL;
}
bool spica_dashboard_from_runtime(const spica_record_runtime_t *r,
    const spica_power_state_t *power, spica_dashboard_data_t *data)
{
    (void)r; (void)power;
    memset(data, 0, sizeof(*data));
    data->state = SPICA_DASH_RECORDING;
    return true;
}
bool spica_dashboard_render(spica_canvas_t *c,
    const spica_dashboard_data_t *data, const spica_dashboard_config_t *cfg)
{
    (void)data; (void)cfg;
    return c != NULL;
}

spica_result_t spica_record_flow_input(spica_record_flow_t *f,
    const spica_input_event_t *e,const spica_record_flow_request_t *r)
{
    assert(r == &request);
    /* A delayed input may be queued, but the recorder starts at clock time. */
    assert(e->monotonic_ms == now_ms);
    if (!e->pressed) {
        if (e->action == SPICA_INPUT_CONFIRM) ++confirm_releases;
        return SPICA_ERR_AGAIN;
    }
    if (e->repeated) return SPICA_ERR_AGAIN;
    if (f->dispatched || f->runtime.state != SPICA_RUNTIME_AWAITING_CHOICE)
        return SPICA_ERR_INVALID;
    if (e->action == SPICA_INPUT_PAGE_NEXT) {
        f->selected = (f->selected + 1u) % f->option_count;
        ++navigation;
        return SPICA_ERR_AGAIN;
    }
    if (e->action == SPICA_INPUT_BACK) {
        f->confirm_abandon = false;
        return SPICA_ERR_AGAIN;
    }
    if (e->action == SPICA_INPUT_CONFIRM) {
        ++confirmations;
        if (!f->confirm_abandon) {
            f->confirm_abandon = true;
            return SPICA_ERR_AGAIN;
        }
        f->dispatched = true;
        f->runtime.state = unavailable_on_dispatch ?
            SPICA_RUNTIME_FAILED : SPICA_RUNTIME_RECORDING;
        return unavailable_on_dispatch ? SPICA_ERR_UNAVAILABLE : SPICA_OK;
    }
    return SPICA_ERR_AGAIN;
}

spica_owner_result_t spica_record_runtime_stop(spica_record_runtime_t *r,uint64_t t)
{
    assert(t == now_ms);
    ++stops;
    r->state = runtime_fail_on_stop ? SPICA_RUNTIME_FAILED :
                                      SPICA_RUNTIME_COMPLETE;
    return (spica_owner_result_t){.code=next_stop_result};
}
spica_owner_result_t spica_record_runtime_fix(spica_record_runtime_t *r,
    const spica_gps_fix_t *f,uint64_t t)
{
    assert(r->state == SPICA_RUNTIME_RECORDING && f->valid && t == now_ms);
    ++fixes;
    if (runtime_fail_on_fix) {
        r->state = SPICA_RUNTIME_FAILED;
        return (spica_owner_result_t){.code=next_fix_result == SPICA_OK ?
                                      SPICA_ERR_INVALID : next_fix_result};
    }
    return (spica_owner_result_t){.code=next_fix_result};
}
spica_owner_result_t spica_record_runtime_tick(spica_record_runtime_t *r,uint64_t t)
{
    assert(r->state == SPICA_RUNTIME_RECORDING && t == now_ms);
    ++ticks;
    if (runtime_fail_on_tick) r->state = SPICA_RUNTIME_FAILED;
    return (spica_owner_result_t){.code=next_tick_result};
}

spica_owner_result_t spica_record_runtime_interrupt(spica_record_runtime_t *r)
{
    ++interruptions;
    if (interrupt_fails) {
        r->state = SPICA_RUNTIME_FAILED;
        return (spica_owner_result_t){.code=SPICA_ERR_IO};
    }
    r->state = SPICA_RUNTIME_INTERRUPTED;
    return (spica_owner_result_t){.code=SPICA_OK};
}

static spica_result_t mock_start_all(spica_services_t *s)
{
    assert(s == &services);
    service_starts++;
    return startup_fails ? SPICA_ERR_UNAVAILABLE : SPICA_OK;
}
static void mock_stop_all(spica_services_t *s)
{
    assert(s == &services);
    service_stops++;
}
/* Service lifecycle is mocked; vtable signatures match the service contract.
 * No on-device GPS/display or real GPX filesystem code runs in this fixture. */
spica_result_t spica_services_start_all(spica_services_t *s) { return mock_start_all(s); }
void spica_services_stop_all(spica_services_t *s) { mock_stop_all(s); }
static spica_result_t clock_read(void *ctx,uint64_t *value)
{
    assert(ctx == &flow);
    *value = now_ms;
    return SPICA_OK;
}
static spica_result_t display_present(void *ctx,const spica_frame_t *frame)
{
    assert(ctx == &flow);
    assert(frame->pixels == pixels && frame->width == 320u && frame->height == 480u);
    if (!display_works) return SPICA_ERR_IO;
    ++frames;
    return SPICA_OK;
}
static spica_result_t storage_info(void *ctx,spica_storage_info_t *info)
{
    assert(ctx == &flow);
    *info = (spica_storage_info_t){true,!writable,1024u,768u};
    return SPICA_OK;
}
static spica_result_t input_poll(void *ctx,spica_input_event_t *event)
{
    assert(ctx == &flow);
    ++calls;
    if (event_index == event_count) return SPICA_ERR_AGAIN;
    *event = events[event_index++];
    return SPICA_OK;
}
static spica_result_t gps_next(void *ctx,spica_gps_fix_t *fix)
{
    assert(ctx == &flow);
    if (gps_fails) return SPICA_ERR_IO;
    if (!gps_ready) return SPICA_ERR_END;
    gps_ready = false;
    memset(fix,0,sizeof(*fix));
    fix->valid = true;
    return SPICA_OK;
}
static void enqueue(spica_input_action_t action,bool pressed,bool repeated)
{
    assert(event_count < 32u);
    events[event_count++] = (spica_input_event_t){action,pressed,repeated,now_ms};
}
/* Tests may finish in RECORDING or in a latched service fault. Never
 * clear their services without an explicit one-shot journal interruption. */
static void stop_safely(void)
{
    if (!loop.started) return;
    if (flow.runtime.state == SPICA_RUNTIME_RECORDING) {
        assert(spica_record_service_loop_stop(&loop) == SPICA_ERR_UNAVAILABLE);
        assert(spica_record_service_loop_interrupt(&loop) == SPICA_OK);
    }
    assert(spica_record_service_loop_stop(&loop) == SPICA_OK);
}

static void initialize(void)
{
    stop_safely();
    memset(&loop,0,sizeof(loop));
    memset(&flow,0,sizeof(flow));
    /* The real recorder initializer uses -1 for closed SRL1 handles.
     * Zero-initialized mock fields must not pretend to own fd 0. */
    flow.runtime.owner.recorder.journal.fd = -1;
    flow.runtime.owner.recorder.journal.dirfd = -1;
    memset(&services,0,sizeof(services));
    frames = navigation = confirmations = confirm_releases = stops = fixes = ticks = calls = 0u;
    event_count = event_index = 0u;
    service_starts = service_stops = 0u;
    writable = display_works = true;
    gps_ready = gps_fails = runtime_fail_on_fix = interrupt_fails = false;
    interruptions = bridged_inputs = 0u;
    unavailable_on_dispatch = false;
    startup_fails = runtime_fail_on_tick = runtime_fail_on_stop = false;
    next_fix_result = next_tick_result = next_stop_result = SPICA_OK;
    now_ms = 1000u;
    services.clock.ctx = &flow;
    services.clock.monotonic_ms = clock_read;
    services.input.ctx = &flow;
    services.input.poll = input_poll;
    services.storage.ctx = &flow;
    services.storage.get_info = storage_info;
    services.display.ctx = &flow;
    services.display.present = display_present;
    services.gps.ctx = &flow;
    services.gps.next_fix = gps_next;
    flow.runtime.state = SPICA_RUNTIME_AWAITING_CHOICE;
    flow.option_count = 3u;
}
static void consume(void)
{
    spica_result_t r = spica_record_service_loop_step(&loop);
    assert(r == SPICA_OK || r == SPICA_ERR_AGAIN);
}
static void test_choice_and_ride(void)
{
    initialize();
    assert(spica_record_service_loop_start(&loop,&services,&flow,&canvas,&request)==SPICA_OK);
    assert(frames==1u && service_starts==1u);
    consume(); /* no input */
    assert(frames==1u && confirmations==0u);
    enqueue(SPICA_INPUT_PAGE_NEXT,true,false);
    enqueue(SPICA_INPUT_PAGE_NEXT,true,true);
    enqueue(SPICA_INPUT_PAGE_NEXT,false,false);
    enqueue(SPICA_INPUT_CONFIRM,true,false);
    enqueue(SPICA_INPUT_CONFIRM,true,false); /* held: ignored */
    enqueue(SPICA_INPUT_CONFIRM,false,false);
    enqueue(SPICA_INPUT_CONFIRM,true,false);
    consume(); assert(navigation==1u && frames==2u);
    consume(); assert(navigation==1u && frames==2u);
    consume();
    consume(); assert(confirmations==1u && flow.confirm_abandon && frames==3u);
    consume(); assert(confirmations==1u);
    consume(); assert(confirm_releases==1u);
    consume(); assert(confirmations==2u && frames==4u && flow.dispatched);
    assert(flow.runtime.state==SPICA_RUNTIME_RECORDING);
    gps_ready=true;
    consume(); assert(fixes==1u && ticks==2u && frames==4u);
    enqueue(SPICA_INPUT_START_STOP,true,false);
    consume(); assert(stops==1u && frames==5u);
    assert(flow.runtime.state==SPICA_RUNTIME_COMPLETE);
    enqueue(SPICA_INPUT_START_STOP,false,false);
    consume(); assert(stops==1u);
    stop_safely();
    assert(service_stops==1u);
}
static void test_readonly_clock_and_canvas(void)
{
    initialize();
    canvas.width=319u;
    assert(spica_record_service_loop_start(&loop,&services,&flow,&canvas,&request)==SPICA_ERR_INVALID);
    assert(service_starts==0u);
    canvas.width=320u;
    assert(spica_record_service_loop_start(&loop,&services,&flow,&canvas,&request)==SPICA_OK);
    writable=false;
    enqueue(SPICA_INPUT_CONFIRM,true,false);
    assert(spica_record_service_loop_step(&loop)==SPICA_ERR_UNAVAILABLE);
    assert(confirmations==0u && !flow.dispatched && !loop.faulted);
    event_index=event_count=0u;
    now_ms=999u;
    assert(spica_record_service_loop_step(&loop)==SPICA_ERR_INVALID);
    assert(confirmations==0u && loop.faulted);
    now_ms=1500u;
    assert(spica_record_service_loop_step(&loop)==SPICA_ERR_INVALID);
    assert(confirmations==0u);
    stop_safely();
}
/* A first-frame failure on an already live GPX journal cannot unwind
 * its services. The caller must still have a way to close the journal. */
static void test_live_start_display_fault_keeps_services(void)
{
    initialize();
    flow.runtime.state = SPICA_RUNTIME_RECORDING;
    display_works = false;
    assert(spica_record_service_loop_start(&loop, &services, &flow,
        &canvas, &request) == SPICA_ERR_IO);
    assert(loop.started && loop.faulted && service_starts == 1u &&
           service_stops == 0u && interruptions == 0u);
    assert(flow.runtime.state == SPICA_RUNTIME_RECORDING);
    assert(spica_record_service_loop_step(&loop) == SPICA_ERR_INVALID);
    assert(spica_record_service_loop_stop(&loop) == SPICA_ERR_UNAVAILABLE);
    assert(service_stops == 0u);
    /* A second failed display must not undo a completed interruption. */
    assert(spica_record_service_loop_interrupt(&loop) == SPICA_ERR_IO);
    assert(flow.runtime.state == SPICA_RUNTIME_INTERRUPTED &&
           interruptions == 1u && loop.faulted);
    assert(spica_record_service_loop_interrupt(&loop) == SPICA_ERR_INVALID);
    assert(spica_record_service_loop_stop(&loop) == SPICA_OK);
    assert(!loop.started && service_stops == 1u);

    initialize();
    flow.runtime.state = SPICA_RUNTIME_RECORDING;
    display_works = false;
    assert(spica_record_service_loop_start(&loop, &services, &flow,
        &canvas, &request) == SPICA_ERR_IO);
    assert(loop.started && loop.faulted && service_stops == 0u);
    display_works = true;
    assert(spica_record_service_loop_interrupt(&loop) == SPICA_OK);
    assert(flow.runtime.state == SPICA_RUNTIME_INTERRUPTED);
    assert(spica_record_service_loop_stop(&loop) == SPICA_OK);
    assert(service_stops == 1u);
}


/* UNAVAILABLE before dispatch means no write was attempted, so the user
 * may try a new key edge when storage becomes writable. After dispatch
 * the SAME code is terminal: the owner may have touched a journal, and
 * subsequent input must be refused even when the error screen fails. */
static void test_terminal_unavailable_after_dispatch(void)
{
    initialize();
    assert(spica_record_service_loop_start(&loop, &services, &flow,
        &canvas, &request) == SPICA_OK);
    enqueue(SPICA_INPUT_CONFIRM, true, false);
    consume();
    enqueue(SPICA_INPUT_CONFIRM, false, false);
    consume();
    unavailable_on_dispatch = true;
    enqueue(SPICA_INPUT_CONFIRM, true, false);
    assert(spica_record_service_loop_step(&loop) == SPICA_ERR_UNAVAILABLE);
    assert(flow.dispatched && flow.runtime.state == SPICA_RUNTIME_FAILED);
    assert(loop.faulted && confirmations == 2u && frames == 3u);
    assert(spica_record_service_loop_step(&loop) == SPICA_ERR_INVALID);
    assert(confirmations == 2u);
    assert(spica_record_service_loop_stop(&loop) == SPICA_OK);

    initialize();
    assert(spica_record_service_loop_start(&loop, &services, &flow,
        &canvas, &request) == SPICA_OK);
    enqueue(SPICA_INPUT_CONFIRM, true, false);
    consume();
    enqueue(SPICA_INPUT_CONFIRM, false, false);
    consume();
    unavailable_on_dispatch = true;
    display_works = false; /* Terminal-state redraw now fails as well. */
    enqueue(SPICA_INPUT_CONFIRM, true, false);
    assert(spica_record_service_loop_step(&loop) == SPICA_ERR_UNAVAILABLE);
    assert(flow.dispatched && flow.runtime.state == SPICA_RUNTIME_FAILED);
    assert(loop.faulted && confirmations == 2u);
    assert(spica_record_service_loop_step(&loop) == SPICA_ERR_INVALID);
    assert(spica_record_service_loop_stop(&loop) == SPICA_OK);
}

static void test_runtime_io_halts_and_no_retry(void)
{
    initialize();
    flow.runtime.state=SPICA_RUNTIME_RECORDING;
    assert(spica_record_service_loop_start(&loop,&services,&flow,&canvas,&request)==SPICA_OK);
    gps_fails=true;
    assert(spica_record_service_loop_step(&loop)==SPICA_ERR_IO);
    assert(loop.faulted && fixes==0u && ticks==0u && stops==0u);
    enqueue(SPICA_INPUT_START_STOP,true,false);
    gps_fails=false;
    assert(spica_record_service_loop_step(&loop)==SPICA_ERR_INVALID);
    assert(stops==0u);
    stop_safely();
}
static void test_no_mutation_on_display_fault(void)
{
    initialize();
    display_works=false;
    assert(spica_record_service_loop_start(&loop,&services,&flow,&canvas,&request)==SPICA_ERR_IO);
    assert(!loop.started && service_stops==1u && confirmations==0u);
}

/* An old queued release must not unlock a newer held CONFIRM. Unmatched
 * releases must not count as fresh approval either. Event time orders keys,
 * while the service clock remains the time of any permitted write. */
static void test_stale_release_cannot_confirm(void)
{
    initialize();
    assert(spica_record_service_loop_start(&loop, &services, &flow,
                                           &canvas, &request) == SPICA_OK);
    enqueue(SPICA_INPUT_CONFIRM, false, false); /* Unmatched release. */
    consume();
    assert(confirm_releases == 0u && !loop.key_held[SPICA_INPUT_CONFIRM]);
    enqueue(SPICA_INPUT_CONFIRM, true, false);
    consume();
    assert(confirmations == 1u && flow.confirm_abandon && !flow.dispatched);
    assert(loop.key_held[SPICA_INPUT_CONFIRM]);

    now_ms = 2000u;
    enqueue(SPICA_INPUT_CONFIRM, false, false);
    events[event_count - 1u].monotonic_ms = 999u; /* Older than press. */
    consume();
    assert(confirm_releases == 0u && loop.key_held[SPICA_INPUT_CONFIRM]);
    enqueue(SPICA_INPUT_CONFIRM, true, false); /* Still the same hold. */
    consume();
    assert(confirmations == 1u && !flow.dispatched);

    enqueue(SPICA_INPUT_CONFIRM, false, false); /* Real later release. */
    consume();
    assert(confirm_releases == 1u && !loop.key_held[SPICA_INPUT_CONFIRM]);
    enqueue(SPICA_INPUT_CONFIRM, true, false);
    now_ms = 2100u;
    consume();
    assert(confirmations == 2u && flow.dispatched);
    assert(flow.runtime.state == SPICA_RUNTIME_RECORDING);
    stop_safely();
}

/* Old buffered keys do not backdate the first checkpoint. The service clock
 * (not the input queue timestamp) is authoritative for a new ride. */
static void test_queued_input_uses_service_clock(void)
{
    initialize();
    assert(spica_record_service_loop_start(&loop,&services,&flow,&canvas,&request)==SPICA_OK);
    enqueue(SPICA_INPUT_CONFIRM,true,false);
    now_ms = 2000u;
    consume(); assert(confirmations==1u && !flow.dispatched);
    enqueue(SPICA_INPUT_CONFIRM,false,false);
    consume();
    enqueue(SPICA_INPUT_CONFIRM,true,false);
    now_ms = 3000u;
    consume();
    assert(confirmations==2u && flow.dispatched);
    assert(flow.runtime.state==SPICA_RUNTIME_RECORDING);
    stop_safely();

    initialize();
    assert(spica_record_service_loop_start(&loop,&services,&flow,&canvas,&request)==SPICA_OK);
    enqueue(SPICA_INPUT_CONFIRM,true,false);
    events[0].monotonic_ms = now_ms + 1u;
    assert(spica_record_service_loop_step(&loop)==SPICA_ERR_INVALID);
    assert(loop.faulted && confirmations==0u && !flow.dispatched);
    stop_safely();
}

/* Non-I/O owner failures must not be silently reported as success. A GPX
 * validation rejection alone remains nonfatal, but a FAILED runtime is not. */
static void test_fix_error_is_not_masked(void)
{
    initialize();
    flow.runtime.state=SPICA_RUNTIME_RECORDING;
    assert(spica_record_service_loop_start(&loop,&services,&flow,&canvas,&request)==SPICA_OK);
    gps_ready=true;
    next_fix_result=SPICA_ERR_UNAVAILABLE;
    assert(spica_record_service_loop_step(&loop)==SPICA_ERR_UNAVAILABLE);
    assert(loop.faulted && fixes==1u && ticks==0u);
    assert(spica_record_service_loop_step(&loop)==SPICA_ERR_INVALID);
    assert(fixes==1u);
    stop_safely();

    initialize();
    flow.runtime.state=SPICA_RUNTIME_RECORDING;
    assert(spica_record_service_loop_start(&loop,&services,&flow,&canvas,&request)==SPICA_OK);
    gps_ready=true;
    runtime_fail_on_fix=true;
    assert(spica_record_service_loop_step(&loop)==SPICA_ERR_INVALID);
    assert(loop.faulted && flow.runtime.state==SPICA_RUNTIME_FAILED);
    assert(frames==2u && fixes==1u && ticks==0u);
    assert(spica_record_service_loop_step(&loop)==SPICA_ERR_INVALID);
    assert(fixes==1u);
    stop_safely();

    initialize();
    flow.runtime.state=SPICA_RUNTIME_RECORDING;
    assert(spica_record_service_loop_start(&loop,&services,&flow,&canvas,&request)==SPICA_OK);
    gps_ready=true;
    next_fix_result=SPICA_ERR_INVALID;
    consume();
    assert(!loop.faulted && flow.runtime.state==SPICA_RUNTIME_RECORDING);
    assert(fixes==1u && ticks==1u);
    stop_safely();

    initialize();
    flow.runtime.state=SPICA_RUNTIME_RECORDING;
    assert(spica_record_service_loop_start(&loop,&services,&flow,&canvas,&request)==SPICA_OK);
    gps_ready=true;
    runtime_fail_on_fix=true;
    next_fix_result=SPICA_ERR_AGAIN;
    assert(spica_record_service_loop_step(&loop)==SPICA_ERR_IO);
    assert(loop.faulted && flow.runtime.state==SPICA_RUNTIME_FAILED);
    assert(ticks==0u);
    stop_safely();
}

/* Even if a delegated stop/tick unexpectedly reports OK or AGAIN while
 * transitioning to FAILED, the service loop must latch the terminal state.
 * Otherwise a fault could be reported as a successful stop or healthy tick. */
static void test_tick_stop_terminal_state_cannot_be_masked(void)
{
    initialize();
    flow.runtime.state = SPICA_RUNTIME_RECORDING;
    assert(spica_record_service_loop_start(&loop, &services, &flow,
        &canvas, &request) == SPICA_OK);
    runtime_fail_on_tick = true;
    next_tick_result = SPICA_OK;
    assert(spica_record_service_loop_step(&loop) == SPICA_ERR_IO);
    assert(loop.faulted && flow.runtime.state == SPICA_RUNTIME_FAILED &&
           ticks == 1u && fixes == 0u);
    assert(spica_record_service_loop_step(&loop) == SPICA_ERR_INVALID);
    assert(ticks == 1u);
    stop_safely();

    initialize();
    flow.runtime.state = SPICA_RUNTIME_RECORDING;
    assert(spica_record_service_loop_start(&loop, &services, &flow,
        &canvas, &request) == SPICA_OK);
    runtime_fail_on_tick = true;
    next_tick_result = SPICA_ERR_AGAIN;
    assert(spica_record_service_loop_step(&loop) == SPICA_ERR_IO);
    assert(loop.faulted && flow.runtime.state == SPICA_RUNTIME_FAILED &&
           ticks == 1u);
    stop_safely();

    initialize();
    flow.runtime.state = SPICA_RUNTIME_RECORDING;
    assert(spica_record_service_loop_start(&loop, &services, &flow,
        &canvas, &request) == SPICA_OK);
    runtime_fail_on_stop = true;
    next_stop_result = SPICA_OK;
    enqueue(SPICA_INPUT_START_STOP, true, false);
    assert(spica_record_service_loop_step(&loop) == SPICA_ERR_IO);
    assert(loop.faulted && flow.runtime.state == SPICA_RUNTIME_FAILED &&
           stops == 1u && ticks == 0u);
    assert(spica_record_service_loop_step(&loop) == SPICA_ERR_INVALID);
    assert(stops == 1u);
    stop_safely();

    initialize();
    flow.runtime.state = SPICA_RUNTIME_RECORDING;
    assert(spica_record_service_loop_start(&loop, &services, &flow,
        &canvas, &request) == SPICA_OK);
    runtime_fail_on_stop = true;
    next_stop_result = SPICA_ERR_AGAIN;
    enqueue(SPICA_INPUT_START_STOP, true, false);
    assert(spica_record_service_loop_step(&loop) == SPICA_ERR_IO);
    assert(loop.faulted && flow.runtime.state == SPICA_RUNTIME_FAILED &&
           stops == 1u);
    stop_safely();
}

/* A service fault must not force an abandoned live journal. The caller may
 * explicitly close it once, without a footer or a surprise retry. A failed
 * close and a post-close display failure remain distinguishable by state. */
static void test_explicit_interrupt_after_service_fault(void)
{
    initialize();
    flow.runtime.state = SPICA_RUNTIME_RECORDING;
    assert(spica_record_service_loop_start(&loop,&services,&flow,&canvas,&request)==SPICA_OK);
    gps_fails = true;
    assert(spica_record_service_loop_step(&loop) == SPICA_ERR_IO);
    assert(loop.faulted && flow.runtime.state == SPICA_RUNTIME_RECORDING);
    assert(spica_record_service_loop_interrupt(&loop) == SPICA_OK);
    assert(flow.runtime.state == SPICA_RUNTIME_INTERRUPTED);
    assert(interruptions == 1u && frames == 2u);
    assert(spica_record_service_loop_interrupt(&loop) == SPICA_ERR_INVALID);
    assert(interruptions == 1u);
    assert(spica_record_service_loop_step(&loop) == SPICA_ERR_INVALID);
    stop_safely();

    initialize();
    assert(spica_record_service_loop_start(&loop,&services,&flow,&canvas,&request)==SPICA_OK);
    assert(spica_record_service_loop_interrupt(&loop) == SPICA_ERR_INVALID);
    assert(interruptions == 0u);
    stop_safely();

    initialize();
    flow.runtime.state = SPICA_RUNTIME_RECORDING;
    assert(spica_record_service_loop_start(&loop,&services,&flow,&canvas,&request)==SPICA_OK);
    interrupt_fails = true;
    assert(spica_record_service_loop_interrupt(&loop) == SPICA_ERR_IO);
    assert(loop.faulted && flow.runtime.state == SPICA_RUNTIME_FAILED);
    assert(interruptions == 1u);
    assert(spica_record_service_loop_interrupt(&loop) == SPICA_ERR_INVALID);
    assert(interruptions == 1u);
    stop_safely();

    initialize();
    flow.runtime.state = SPICA_RUNTIME_RECORDING;
    assert(spica_record_service_loop_start(&loop,&services,&flow,&canvas,&request)==SPICA_OK);
    display_works = false;
    assert(spica_record_service_loop_interrupt(&loop) == SPICA_ERR_IO);
    assert(flow.runtime.state == SPICA_RUNTIME_INTERRUPTED);
    assert(loop.faulted && interruptions == 1u);
    assert(spica_record_service_loop_interrupt(&loop) == SPICA_ERR_INVALID);
    assert(interruptions == 1u);
    stop_safely();
}

/* A live journal must prevent service teardown, including after a
 * service fault. It is the owner who chooses a separate journal interrupt. */
static void test_guarded_service_teardown(void)
{
    initialize();
    flow.runtime.state = SPICA_RUNTIME_RECORDING;
    assert(spica_record_service_loop_start(&loop,&services,&flow,&canvas,&request)==SPICA_OK);
    assert(spica_record_service_loop_stop(&loop) == SPICA_ERR_UNAVAILABLE);
    assert(loop.started && service_stops == 0u && interruptions == 0u);
    assert(spica_record_service_loop_interrupt(&loop) == SPICA_OK);
    assert(spica_record_service_loop_stop(&loop) == SPICA_OK);
    assert(!loop.started && service_stops == 1u);
    assert(spica_record_service_loop_stop(&loop) == SPICA_ERR_NOT_STARTED);

    initialize();
    flow.runtime.state = SPICA_RUNTIME_RECORDING;
    assert(spica_record_service_loop_start(&loop,&services,&flow,&canvas,&request)==SPICA_OK);
    gps_fails = true;
    assert(spica_record_service_loop_step(&loop) == SPICA_ERR_IO);
    assert(loop.faulted);
    assert(spica_record_service_loop_stop(&loop) == SPICA_ERR_UNAVAILABLE);
    assert(loop.started && service_stops == 0u);
    assert(spica_record_service_loop_interrupt(&loop) == SPICA_OK);
    assert(spica_record_service_loop_stop(&loop) == SPICA_OK);
    assert(!loop.started && service_stops == 1u);
}

/* Re-entering start cannot memset a live GPX owner or restart services.
 * A failed first presentation with a live journal is also an active loop.
 * Only a genuinely stopped/non-live failed start may be retried. */
static void test_reentrant_start_preserves_owner(void)
{
    initialize();
    flow.runtime.state = SPICA_RUNTIME_RECORDING;
    assert(spica_record_service_loop_start(&loop, &services, &flow,
        &canvas, &request) == SPICA_OK);
    assert(spica_record_service_loop_start(&loop, &services, &flow,
        &canvas, &request) == SPICA_ERR_UNAVAILABLE);
    assert(loop.started && !loop.faulted && service_starts == 1u &&
           service_stops == 0u && frames == 1u);
    assert(flow.runtime.state == SPICA_RUNTIME_RECORDING);
    assert(spica_record_service_loop_stop(&loop) == SPICA_ERR_UNAVAILABLE);
    assert(spica_record_service_loop_interrupt(&loop) == SPICA_OK);
    assert(spica_record_service_loop_stop(&loop) == SPICA_OK);
    assert(service_stops == 1u);

    initialize();
    flow.runtime.state = SPICA_RUNTIME_RECORDING;
    display_works = false;
    assert(spica_record_service_loop_start(&loop, &services, &flow,
        &canvas, &request) == SPICA_ERR_IO);
    assert(loop.started && loop.faulted);
    display_works = true;
    assert(spica_record_service_loop_start(&loop, &services, &flow,
        &canvas, &request) == SPICA_ERR_UNAVAILABLE);
    assert(loop.started && loop.faulted && service_starts == 1u &&
           service_stops == 0u);
    assert(flow.runtime.state == SPICA_RUNTIME_RECORDING);
    assert(spica_record_service_loop_interrupt(&loop) == SPICA_OK);
    assert(spica_record_service_loop_stop(&loop) == SPICA_OK);

    initialize();
    display_works = false;
    assert(spica_record_service_loop_start(&loop, &services, &flow,
        &canvas, &request) == SPICA_ERR_IO);
    assert(!loop.started && !loop.services_started && service_stops == 1u);
    display_works = true;
    assert(spica_record_service_loop_start(&loop, &services, &flow,
        &canvas, &request) == SPICA_OK);
    assert(service_starts == 2u && loop.started);
    assert(spica_record_service_loop_stop(&loop) == SPICA_OK);
    assert(service_stops == 2u);
}


/* An already-open journal must remain explicitly closable even when one of
 * the service adapters cannot start and start_all rolls back. Do not retry
 * the service start, draw through stopped adapters or call stop_all twice. */
static void test_live_failed_service_start_retains_close_path(void)
{
    initialize();
    flow.runtime.state = SPICA_RUNTIME_RECORDING;
    startup_fails = true;
    assert(spica_record_service_loop_start(&loop, &services, &flow,
        &canvas, &request) == SPICA_ERR_UNAVAILABLE);
    assert(loop.started && loop.faulted && !loop.services_started);
    assert(service_starts == 1u && service_stops == 0u && frames == 0u);
    assert(spica_record_service_loop_start(&loop, &services, &flow,
        &canvas, &request) == SPICA_ERR_UNAVAILABLE);
    assert(service_starts == 1u);
    assert(spica_record_service_loop_step(&loop) == SPICA_ERR_INVALID);
    assert(spica_record_service_loop_stop(&loop) == SPICA_ERR_UNAVAILABLE);
    assert(spica_record_service_loop_interrupt(&loop) == SPICA_OK);
    assert(flow.runtime.state == SPICA_RUNTIME_INTERRUPTED);
    assert(interruptions == 1u && frames == 0u);
    assert(spica_record_service_loop_interrupt(&loop) == SPICA_ERR_INVALID);
    assert(spica_record_service_loop_stop(&loop) == SPICA_OK);
    assert(!loop.started && service_stops == 0u);

    /* No live recorder: failed service start remains safely retryable. */
    initialize();
    startup_fails = true;
    assert(spica_record_service_loop_start(&loop, &services, &flow,
        &canvas, &request) == SPICA_ERR_UNAVAILABLE);
    assert(!loop.started && !loop.services_started);
    startup_fails = false;
    assert(spica_record_service_loop_start(&loop, &services, &flow,
        &canvas, &request) == SPICA_OK);
    assert(loop.services_started && service_starts == 2u && frames == 1u);
    assert(spica_record_service_loop_stop(&loop) == SPICA_OK);
    assert(service_stops == 1u);
}

/* An apparent terminal runtime failure does not prove that the writer
 * closed: mocked delegated failures may leave the owner and fd live. */
static void test_failed_runtime_keeps_open_recorder_services(void)
{
    initialize();
    flow.runtime.state = SPICA_RUNTIME_RECORDING;
    flow.runtime.owner.state = SPICA_OWNER_ACTIVE;
    flow.runtime.owner.recorder.open = true;
    assert(spica_record_service_loop_start(&loop, &services, &flow,
        &canvas, &request) == SPICA_OK);
    gps_ready = true;
    runtime_fail_on_fix = true;
    next_fix_result = SPICA_ERR_IO;
    assert(spica_record_service_loop_step(&loop) == SPICA_ERR_IO);
    assert(loop.faulted && flow.runtime.state == SPICA_RUNTIME_FAILED);
    assert(flow.runtime.owner.state == SPICA_OWNER_ACTIVE &&
           flow.runtime.owner.recorder.open);
    assert(spica_record_service_loop_stop(&loop) == SPICA_ERR_UNAVAILABLE);
    assert(loop.started && service_stops == 0u);
    /* A FAILED runtime cannot blindly retry the normal interrupt API. */
    assert(spica_record_service_loop_interrupt(&loop) == SPICA_ERR_INVALID);
    assert(interruptions == 0u);

    /* The mock simulates independent post-inspection closure. The stop
     * contract checks BOTH flags; no real journal is modified here. */
    flow.runtime.owner.state = SPICA_OWNER_FAILED;
    assert(spica_record_service_loop_stop(&loop) == SPICA_ERR_UNAVAILABLE);
    assert(loop.started && service_stops == 0u);
    flow.runtime.owner.recorder.open = false;
    assert(spica_record_service_loop_stop(&loop) == SPICA_OK);
    assert(!loop.started && service_stops == 1u);

    initialize();
    flow.runtime.state = SPICA_RUNTIME_COMPLETE;
    flow.runtime.owner.state = SPICA_OWNER_ACTIVE;
    assert(spica_record_service_loop_start(&loop, &services, &flow,
        &canvas, &request) == SPICA_OK);
    assert(spica_record_service_loop_stop(&loop) == SPICA_ERR_UNAVAILABLE);
    assert(service_stops == 0u);
    flow.runtime.owner.state = SPICA_OWNER_COMPLETE;
    assert(spica_record_service_loop_stop(&loop) == SPICA_OK);
    assert(service_stops == 1u);
}

/* Startup failures must not orphan an open journal simply because the
 * public runtime is already FAILED/COMPLETE. No mock case closes a real fd:
 * the external-owner changes below simulate independent inspected closure. */
static void test_unresolved_owner_survives_startup_failures(void)
{
    initialize();
    flow.runtime.state = SPICA_RUNTIME_FAILED;
    flow.runtime.owner.state = SPICA_OWNER_ACTIVE;
    flow.runtime.owner.recorder.open = true;
    startup_fails = true;
    assert(spica_record_service_loop_start(&loop, &services, &flow,
        &canvas, &request) == SPICA_ERR_UNAVAILABLE);
    assert(loop.started && loop.faulted && !loop.services_started);
    assert(service_starts == 1u && service_stops == 0u && frames == 0u);
    assert(spica_record_service_loop_start(&loop, &services, &flow,
        &canvas, &request) == SPICA_ERR_UNAVAILABLE);
    assert(service_starts == 1u);
    assert(spica_record_service_loop_stop(&loop) == SPICA_ERR_UNAVAILABLE);
    assert(spica_record_service_loop_interrupt(&loop) == SPICA_ERR_INVALID);
    assert(interruptions == 0u);
    flow.runtime.owner.state = SPICA_OWNER_FAILED;
    assert(spica_record_service_loop_stop(&loop) == SPICA_ERR_UNAVAILABLE);
    flow.runtime.owner.recorder.open = false;
    assert(spica_record_service_loop_stop(&loop) == SPICA_OK);
    assert(!loop.started && service_stops == 0u);

    initialize();
    flow.runtime.state = SPICA_RUNTIME_FAILED;
    flow.runtime.owner.state = SPICA_OWNER_ACTIVE;
    flow.runtime.owner.recorder.open = true;
    display_works = false;
    assert(spica_record_service_loop_start(&loop, &services, &flow,
        &canvas, &request) == SPICA_ERR_IO);
    assert(loop.started && loop.faulted && loop.services_started);
    assert(service_starts == 1u && service_stops == 0u);
    display_works = true;
    assert(spica_record_service_loop_start(&loop, &services, &flow,
        &canvas, &request) == SPICA_ERR_UNAVAILABLE);
    assert(service_starts == 1u);
    assert(spica_record_service_loop_stop(&loop) == SPICA_ERR_UNAVAILABLE);
    flow.runtime.owner.state = SPICA_OWNER_FAILED;
    flow.runtime.owner.recorder.open = false;
    assert(spica_record_service_loop_stop(&loop) == SPICA_OK);
    assert(!loop.started && service_stops == 1u);

    /* Owner ACTIVE alone is evidence, even without a live runtime/fd. */
    initialize();
    flow.runtime.state = SPICA_RUNTIME_COMPLETE;
    flow.runtime.owner.state = SPICA_OWNER_ACTIVE;
    startup_fails = true;
    assert(spica_record_service_loop_start(&loop, &services, &flow,
        &canvas, &request) == SPICA_ERR_UNAVAILABLE);
    assert(loop.started && loop.faulted && !loop.services_started);
    assert(spica_record_service_loop_stop(&loop) == SPICA_ERR_UNAVAILABLE);
    flow.runtime.owner.state = SPICA_OWNER_COMPLETE;
    assert(spica_record_service_loop_stop(&loop) == SPICA_OK);
    assert(service_stops == 0u);

    /* An open writer remains evidence even after owner changes to FAILED. */
    initialize();
    flow.runtime.state = SPICA_RUNTIME_FAILED;
    flow.runtime.owner.state = SPICA_OWNER_FAILED;
    flow.runtime.owner.recorder.open = true;
    display_works = false;
    assert(spica_record_service_loop_start(&loop, &services, &flow,
        &canvas, &request) == SPICA_ERR_IO);
    assert(loop.started && loop.faulted && loop.services_started);
    assert(spica_record_service_loop_stop(&loop) == SPICA_ERR_UNAVAILABLE);
    flow.runtime.owner.recorder.open = false;
    assert(spica_record_service_loop_stop(&loop) == SPICA_OK);
    assert(service_stops == 1u);
}

/* The public recorder OPEN flag can become false while the real SRL1
 * file or directory descriptor is still owned. Neither half-closed state
 * permits service teardown or retry after a startup/presentation failure.
 * The mock assigns sentinel integers only; it never opens a device/file.
 * Only -1 denotes a closed descriptor. Other negative values are invalid
 * state and cannot permit teardown/retry. Setting both to -1 simulates
 * independently verified closure. */
static void test_inner_journal_descriptors_keep_services(void)
{
    unsigned mode;
    /* Positive retained fds and unexpected negative values are unresolved. */
    for (mode = 0u; mode < 4u; ++mode) {
        initialize();
        flow.runtime.state = SPICA_RUNTIME_FAILED;
        flow.runtime.owner.state = SPICA_OWNER_FAILED;
        flow.runtime.owner.recorder.open = false;
        if ((mode & 1u) == 0u)
            flow.runtime.owner.recorder.journal.fd = mode == 0u ? 17 : -2;
        else
            flow.runtime.owner.recorder.journal.dirfd = mode == 1u ? 18 : -2;
        assert(spica_record_service_loop_start(&loop, &services, &flow,
            &canvas, &request) == SPICA_OK);
        assert(loop.started && loop.services_started);
        assert(spica_record_service_loop_stop(&loop) == SPICA_ERR_UNAVAILABLE);
        assert(loop.started && service_stops == 0u);
        assert(spica_record_service_loop_interrupt(&loop) == SPICA_ERR_INVALID);
        assert(interruptions == 0u);
        flow.runtime.owner.recorder.journal.fd = -1;
        flow.runtime.owner.recorder.journal.dirfd = -1;
        assert(spica_record_service_loop_stop(&loop) == SPICA_OK);
        assert(!loop.started && service_stops == 1u);

        initialize();
        flow.runtime.state = SPICA_RUNTIME_FAILED;
        flow.runtime.owner.state = SPICA_OWNER_FAILED;
        if ((mode & 1u) == 0u)
            flow.runtime.owner.recorder.journal.fd = mode == 0u ? 17 : -2;
        else
            flow.runtime.owner.recorder.journal.dirfd = mode == 1u ? 18 : -2;
        startup_fails = true;
        assert(spica_record_service_loop_start(&loop, &services, &flow,
            &canvas, &request) == SPICA_ERR_UNAVAILABLE);
        assert(loop.started && loop.faulted && !loop.services_started);
        assert(service_starts == 1u && service_stops == 0u);
        assert(spica_record_service_loop_start(&loop, &services, &flow,
            &canvas, &request) == SPICA_ERR_UNAVAILABLE);
        assert(service_starts == 1u);
        assert(spica_record_service_loop_stop(&loop) == SPICA_ERR_UNAVAILABLE);
        flow.runtime.owner.recorder.journal.fd = -1;
        flow.runtime.owner.recorder.journal.dirfd = -1;
        assert(spica_record_service_loop_stop(&loop) == SPICA_OK);
        assert(!loop.started && service_stops == 0u);

        initialize();
        flow.runtime.state = SPICA_RUNTIME_FAILED;
        flow.runtime.owner.state = SPICA_OWNER_FAILED;
        if ((mode & 1u) == 0u)
            flow.runtime.owner.recorder.journal.fd = mode == 0u ? 17 : -2;
        else
            flow.runtime.owner.recorder.journal.dirfd = mode == 1u ? 18 : -2;
        display_works = false;
        assert(spica_record_service_loop_start(&loop, &services, &flow,
            &canvas, &request) == SPICA_ERR_IO);
        assert(loop.started && loop.faulted && loop.services_started);
        assert(service_starts == 1u && service_stops == 0u);
        assert(spica_record_service_loop_stop(&loop) == SPICA_ERR_UNAVAILABLE);
        flow.runtime.owner.recorder.journal.fd = -1;
        flow.runtime.owner.recorder.journal.dirfd = -1;
        assert(spica_record_service_loop_stop(&loop) == SPICA_OK);
        assert(!loop.started && service_stops == 1u);
    }
}

/* Enabling the new consumer changes routing ONLY after the inspected
 * startup choice. START_STOP must never reach the legacy direct STOP path. */
static void test_optin_exclusive_live_routing(void)
{
    initialize();
    assert(spica_record_service_loop_enable_keys(&loop) == SPICA_ERR_INVALID);
    assert(spica_record_service_loop_start(&loop, &services, &flow,
        &canvas, &request) == SPICA_OK);
    assert(spica_record_service_loop_enable_keys(&loop) == SPICA_OK);
    assert(spica_record_service_loop_enable_keys(&loop) == SPICA_ERR_AGAIN);
    enqueue(SPICA_INPUT_CONFIRM, true, false);
    consume();
    assert(flow.runtime.state == SPICA_RUNTIME_RECORDING);
    assert(spica_record_service_loop_enable_keys(&loop) == SPICA_ERR_INVALID);
    enqueue(SPICA_INPUT_START_STOP, true, false);
    consume();
    assert(bridged_inputs == 1u && stops == 0u);
    enqueue(SPICA_INPUT_BACK, true, false);
    consume();
    assert(bridged_inputs == 2u && stops == 0u);
    stop_safely();
}

int main(void)
{
    test_optin_exclusive_live_routing();
    test_choice_and_ride();
    test_readonly_clock_and_canvas();
    test_terminal_unavailable_after_dispatch();
    test_no_mutation_on_display_fault();
    test_live_start_display_fault_keeps_services();
    test_runtime_io_halts_and_no_retry();
    test_stale_release_cannot_confirm();
    test_queued_input_uses_service_clock();
    test_fix_error_is_not_masked();
    test_tick_stop_terminal_state_cannot_be_masked();
    test_explicit_interrupt_after_service_fault();
    test_guarded_service_teardown();
    test_reentrant_start_preserves_owner();
    test_live_failed_service_start_retains_close_path();
    test_failed_runtime_keeps_open_recorder_services();
    test_unresolved_owner_survives_startup_failures();
    test_inner_journal_descriptors_keep_services();
    puts("Service-backed SpicaBike host startup loop: PASS");
    return 0;
}
