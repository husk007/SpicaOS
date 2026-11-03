#include "spica_record_service_loop.h"

#include <string.h>

static bool valid_canvas(const spica_canvas_t *canvas)
{
    spica_frame_t frame;
    if (canvas == NULL) return false;
    frame = spica_canvas_frame(canvas);
    return frame.pixels != NULL && frame.width == 320u &&
           frame.height == 480u && frame.format == SPICA_PIXEL_RGB565 &&
           frame.stride_bytes >= 640u;
}

/* A failed public runtime is not proof that the underlying writer closed.
 * Preserve an unresolved owner/descriptor across partial service startup,
 * failed first-frame presentation and later service teardown. */
static bool has_unresolved_journal(const spica_record_flow_t *flow)
{
    /* The only closed descriptor sentinel is -1. Even a different negative
     * value is an inconsistent state, never permission to tear down services
     * or forget a possibly unresolved journal after FAILED. */
    return flow->runtime.state == SPICA_RUNTIME_RECORDING ||
           flow->runtime.owner.state == SPICA_OWNER_ACTIVE ||
           flow->runtime.owner.recorder.open ||
           flow->runtime.owner.recorder.journal.fd != -1 ||
           flow->runtime.owner.recorder.journal.dirfd != -1;
}

static spica_result_t show(spica_record_service_loop_t *loop)
{
    spica_frame_t frame;
    spica_result_t status;
    const spica_record_flow_t *flow = loop->flow;
    if (!valid_canvas(loop->canvas)) return SPICA_ERR_INVALID;
    if (loop->key_bridge_enabled &&
        flow->runtime.state == SPICA_RUNTIME_RECORDING) {
        spica_dashboard_data_t data;
        spica_dashboard_config_t cfg = {
            SPICA_DASH_DISTANCE, SPICA_DASH_MOVING_TIME, false
        };
        switch (loop->key_owner.keys.data_page) {
        case 1u:
            cfg.upper_field = SPICA_DASH_AVG_SPEED;
            cfg.lower_field = SPICA_DASH_MAX_SPEED;
            break;
        case 2u:
            cfg.upper_field = SPICA_DASH_ELAPSED_TIME;
            cfg.lower_field = SPICA_DASH_DISTANCE;
            break;
        default:
            break;
        }
        /* No invented battery path: unavailable power is shown as BAT --. */
        if (!spica_dashboard_from_runtime(&flow->runtime, NULL, &data) ||
            !spica_dashboard_render(loop->canvas, &data, &cfg) ||
            !spica_keys_owner_draw_stop(&loop->key_owner, &flow->runtime,
                                       loop->canvas))
            return SPICA_ERR_INVALID;
    } else if (!spica_record_screen_render(loop->canvas, flow)) {
        return SPICA_ERR_INVALID;
    }
    frame = spica_canvas_frame(loop->canvas);
    status = loop->services->display.present(loop->services->display.ctx,
                                             &frame);
    if (status != SPICA_OK) return status;
    loop->rendered = true;
    loop->rendered_state = flow->runtime.state;
    loop->rendered_selected = flow->selected;
    loop->rendered_confirmation = flow->confirm_abandon;
    loop->rendered_data_page = loop->key_owner.keys.data_page;
    loop->rendered_stop_pending = loop->key_bridge_enabled &&
        spica_keys_owner_stop_pending(&loop->key_owner, &flow->runtime);
    loop->last_present_ms = loop->last_monotonic_ms;
    return SPICA_OK;
}

static spica_result_t show_if_changed(spica_record_service_loop_t *loop)
{
    bool live = loop->key_bridge_enabled &&
                loop->flow->runtime.state == SPICA_RUNTIME_RECORDING;
    bool pending = live && spica_keys_owner_stop_pending(
        &loop->key_owner, &loop->flow->runtime);
    if (!loop->rendered || loop->rendered_state != loop->flow->runtime.state ||
        loop->rendered_selected != loop->flow->selected ||
        loop->rendered_confirmation != loop->flow->confirm_abandon ||
        (live && (loop->rendered_data_page != loop->key_owner.keys.data_page ||
                  loop->rendered_stop_pending != pending ||
                  (loop->have_clock &&
                   loop->last_monotonic_ms - loop->last_present_ms >= 500u))))
        return show(loop);
    return SPICA_OK;
}

spica_result_t spica_record_service_loop_start(
    spica_record_service_loop_t *loop, spica_services_t *services,
    spica_record_flow_t *flow, spica_canvas_t *canvas,
    const spica_record_flow_request_t *request)
{
    spica_result_t status;
    if (loop == NULL || services == NULL || flow == NULL || request == NULL ||
        !valid_canvas(canvas)) return SPICA_ERR_INVALID;
    /* A second start must not forget the active journal or its services. */
    if (loop->started) return SPICA_ERR_UNAVAILABLE;
    memset(loop, 0, sizeof(*loop));
    /* The caller may already own a live GPX journal. Save the flow before
     * attempting services: a partial start rolls back its own adapters,
     * but must not make the journal impossible to interrupt explicitly. */
    loop->services = services;
    loop->flow = flow;
    loop->canvas = canvas;
    loop->request = request;
    status = spica_services_start_all(services);
    if (status != SPICA_OK) {
        if (has_unresolved_journal(flow)) {
            loop->started = true;
            loop->faulted = true;
        }
        return status;
    }
    loop->services_started = true;
    loop->started = true;
    status = show(loop);
    if (status != SPICA_OK) {
        /* A failed first frame must not orphan a live GPX journal: keep
         * services available for explicit interruption, and latch off
         * normal input/GPS polling so no mutation is retried. */
        if (has_unresolved_journal(flow)) {
            loop->faulted = true;
            return status;
        }
        /* No live journal: ordinary startup rollback remains safe. */
        spica_services_stop_all(services);
        /* Rollback is complete: a retry must not inherit a stale
         * services-started flag after the failed first presentation. */
        loop->services_started = false;
        loop->started = false;
        return status;
    }
    return SPICA_OK;
}

spica_result_t spica_record_service_loop_enable_keys(
    spica_record_service_loop_t *loop)
{
    if (!loop || !loop->started || !loop->services_started ||
        loop->faulted || !loop->flow ||
        loop->flow->runtime.state != SPICA_RUNTIME_AWAITING_CHOICE ||
        loop->flow->dispatched)
        return SPICA_ERR_INVALID;
    if (loop->key_bridge_enabled) return SPICA_ERR_AGAIN;
    spica_keys_owner_init(&loop->key_owner);
    loop->key_bridge_enabled = true;
    return SPICA_OK;
}

static spica_result_t accept_input(spica_record_service_loop_t *loop,
                                   const spica_input_event_t *event,
                                   uint64_t now_ms)
{
    spica_record_runtime_state_t state = loop->flow->runtime.state;
    spica_result_t result;
    spica_storage_info_t info;
    spica_input_event_t clocked_event;
    unsigned action;

    if (event->action < SPICA_INPUT_START_STOP ||
        event->action > SPICA_INPUT_PAGE_PREV ||
        event->monotonic_ms > now_ms)
        return SPICA_ERR_INVALID;
    action = (unsigned)event->action;
    /* Preserve input-event order for each logical key. A late old release
     * cannot clear a newer press or authorize abandoning ride evidence.
     * The trusted service clock still timestamps any permitted write. */
    if (loop->have_key_timestamp[action] &&
        event->monotonic_ms < loop->last_key_timestamp_ms[action])
        return SPICA_ERR_AGAIN;
    loop->have_key_timestamp[action] = true;
    loop->last_key_timestamp_ms[action] = event->monotonic_ms;
    /* Exclusive live route: do not let the legacy START_STOP handler finish
     * a ride when the guarded key owner is active. Forward releases too:
     * BACK release is an indispensable part of STOP consent. */
    if (loop->key_bridge_enabled && state == SPICA_RUNTIME_RECORDING) {
        spica_keys_intent_t intent = SPICA_KEYS_NONE;
        return spica_keys_owner_input(&loop->key_owner,
            &loop->flow->runtime, event, now_ms, &intent);
    }
    if (!event->pressed) {
        bool was_held = loop->key_held[action];
        loop->key_held[action] = false;
        /* Only a release paired with an observed press may satisfy the
         * warning; an unmatched release after restart is not consent. */
        if (was_held && state == SPICA_RUNTIME_AWAITING_CHOICE &&
            event->action == SPICA_INPUT_CONFIRM &&
            loop->flow->confirm_abandon) {
            clocked_event = *event;
            clocked_event.monotonic_ms = now_ms;
            return spica_record_flow_input(loop->flow, &clocked_event,
                                           loop->request);
        }
        return SPICA_ERR_AGAIN;
    }
    if (event->repeated || loop->key_held[action]) return SPICA_ERR_AGAIN;
    loop->key_held[action] = true;
    if (state == SPICA_RUNTIME_AWAITING_CHOICE) {
        if (event->action == SPICA_INPUT_CONFIRM) {
            result = loop->services->storage.get_info(
                loop->services->storage.ctx, &info);
            if (result != SPICA_OK) return result;
            if (!info.available || info.read_only) return SPICA_ERR_UNAVAILABLE;
        }
        /* An input may have sat in a replay/driver queue. The ride journal
         * must begin at the validated service clock, not at queue time. */
        clocked_event = *event;
        clocked_event.monotonic_ms = now_ms;
        return spica_record_flow_input(loop->flow, &clocked_event,
                                       loop->request);
    }
    if (state == SPICA_RUNTIME_RECORDING &&
        event->action == SPICA_INPUT_START_STOP) {
        spica_owner_result_t owner = spica_record_runtime_stop(
            &loop->flow->runtime, now_ms);
        /* A terminal owner must never be mistaken for a harmless no-op
         * because it returned OK/AGAIN while entering FAILED. A prior GPX
         * mutation may have occurred: refuse further event dispatch. */
        if (loop->flow->runtime.state == SPICA_RUNTIME_FAILED &&
            (owner.code == SPICA_OK || owner.code == SPICA_ERR_AGAIN))
            return SPICA_ERR_IO;
        return owner.code;
    }
    return SPICA_ERR_AGAIN;
}

spica_result_t spica_record_service_loop_step(
    spica_record_service_loop_t *loop)
{
    uint64_t now_ms;
    spica_input_event_t event;
    spica_gps_fix_t fix;
    spica_result_t result, input_result;
    spica_owner_result_t owner;
    bool processed = false;
    if (loop == NULL || !loop->started || loop->faulted || !loop->services ||
        !loop->flow || !valid_canvas(loop->canvas)) return SPICA_ERR_INVALID;

    result = loop->services->clock.monotonic_ms(loop->services->clock.ctx,
                                                &now_ms);
    if (result != SPICA_OK) {
        loop->faulted = true;
        return result;
    }
    if (loop->have_clock && now_ms < loop->last_monotonic_ms) {
        loop->faulted = true;
        return SPICA_ERR_INVALID; /* Refuse clock rollback before any write. */
    }
    loop->have_clock = true;
    loop->last_monotonic_ms = now_ms;

    input_result = loop->services->input.poll(loop->services->input.ctx, &event);
    if (input_result == SPICA_OK) {
        result = accept_input(loop, &event, now_ms);
        if (result != SPICA_OK && result != SPICA_ERR_AGAIN) {
            /* A storage preflight denial has not dispatched any mutation
             * and may be retried after a new key edge. UNAVAILABLE from an
             * already dispatched/failed owner is terminal, even though it
             * uses the same result code. A failed error redraw also latches
             * the loop so we never authorize another unseen action. */
            spica_result_t redraw = show_if_changed(loop);
            if (result != SPICA_ERR_UNAVAILABLE ||
                loop->flow->dispatched ||
                loop->flow->runtime.state != SPICA_RUNTIME_AWAITING_CHOICE ||
                redraw != SPICA_OK)
                loop->faulted = true;
            return result;
        }
        processed = result == SPICA_OK;
    } else if (input_result != SPICA_ERR_AGAIN &&
               input_result != SPICA_ERR_END) {
        loop->faulted = true;
        return input_result;
    }

    if (loop->flow->runtime.state == SPICA_RUNTIME_RECORDING) {
        result = loop->services->gps.next_fix(loop->services->gps.ctx, &fix);
        if (result == SPICA_OK) {
            owner = spica_record_runtime_fix(&loop->flow->runtime, &fix,
                                              now_ms);
            /* INVALID can mean a rejected GPS sample. Other unexpected
             * errors, or a runtime that has entered FAILED, must be visible
             * to the caller and must never be retried by this loop. */
            if (loop->flow->runtime.state == SPICA_RUNTIME_FAILED ||
                (owner.code != SPICA_OK && owner.code != SPICA_ERR_AGAIN &&
                 owner.code != SPICA_ERR_INVALID)) {
                (void)show_if_changed(loop);
                loop->faulted = true;
                return (owner.code == SPICA_OK || owner.code == SPICA_ERR_AGAIN) ?
                       SPICA_ERR_IO : owner.code;
            }
            processed = owner.code == SPICA_OK;
        } else if (result != SPICA_ERR_AGAIN && result != SPICA_ERR_END) {
            loop->faulted = true;
            return result;
        }
        if (loop->flow->runtime.state == SPICA_RUNTIME_RECORDING) {
            owner = spica_record_runtime_tick(&loop->flow->runtime, now_ms);
            if (loop->flow->runtime.state == SPICA_RUNTIME_FAILED ||
                (owner.code != SPICA_OK && owner.code != SPICA_ERR_AGAIN)) {
                (void)show_if_changed(loop);
                loop->faulted = true;
                return (owner.code == SPICA_OK || owner.code == SPICA_ERR_AGAIN) ?
                       SPICA_ERR_IO : owner.code;
            }
            processed = true;
        }
    }
    result = show_if_changed(loop);
    if (result != SPICA_OK) {
        loop->faulted = true;
        return result;
    }
    return processed ? SPICA_OK : SPICA_ERR_AGAIN;
}

/* Explicit owner-requested safe stop after a service/clock/display fault.
 * The fault latch prevents normal event replay, but must not prevent the
 * caller from closing an unfinished journal without finalizing a GPX.
 * No automatic recovery/cleanup, and no second attempt after a close error. */
spica_result_t spica_record_service_loop_interrupt(spica_record_service_loop_t *loop)
{
    spica_owner_result_t owner;
    spica_result_t result;
    if (loop == NULL || !loop->started || loop->services == NULL ||
        loop->flow == NULL ||
        loop->flow->runtime.state != SPICA_RUNTIME_RECORDING)
        return SPICA_ERR_INVALID;
    owner = spica_record_runtime_interrupt(&loop->flow->runtime);
    if (owner.code != SPICA_OK ||
        loop->flow->runtime.state != SPICA_RUNTIME_INTERRUPTED) {
        loop->faulted = true;
        return owner.code == SPICA_OK ? SPICA_ERR_IO : owner.code;
    }
    /* A service-start rollback already stopped its adapters. The recorder
     * has been closed, but a display redraw is neither possible nor needed. */
    if (!loop->services_started) return SPICA_OK;
    result = show_if_changed(loop);
    if (result != SPICA_OK) loop->faulted = true;
    return result;
}

spica_result_t spica_record_service_loop_stop(spica_record_service_loop_t *loop)
{
    if (loop == NULL) return SPICA_ERR_INVALID;
    if (!loop->started) return SPICA_ERR_NOT_STARTED;
    if (loop->services == NULL || loop->flow == NULL)
        return SPICA_ERR_INVALID;
    /* A FAILED runtime may still have an ACTIVE owner or an open journal
     * after an inconsistent delegated result. Do not orphan its services. */
    if (has_unresolved_journal(loop->flow))
        return SPICA_ERR_UNAVAILABLE;
    if (loop->services_started)
        spica_services_stop_all(loop->services);
    loop->services_started = false;
    loop->started = false;
    return SPICA_OK;
}
