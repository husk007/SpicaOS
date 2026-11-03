#include "spica_keys.h"

#include <string.h>

static bool live(spica_ride_state_t state)
{
    return state == SPICA_RIDE_RECORDING || state == SPICA_RIDE_PAUSED;
}

void spica_keys_init(spica_keys_t *keys, bool map_available)
{
    if (!keys) return;
    memset(keys, 0, sizeof(*keys));
    keys->initialized = true;
    keys->map_available = map_available;
}

spica_result_t spica_keys_map_available(spica_keys_t *keys, bool available)
{
    if (!keys || !keys->initialized || keys->faulted) return SPICA_ERR_INVALID;
    if (keys->map_available == available) return SPICA_ERR_AGAIN;
    keys->map_available = available;
    if (!available) keys->view = SPICA_KEYS_DATA;
    return SPICA_OK;
}

static void move_page(spica_keys_t *keys, bool next)
{
    /* The map slot is intentionally absent until a map provider exists.
     * Page order: DATA 0, DATA 1, DATA 2, optionally MAP. */
    unsigned count = SPICA_KEYS_DATA_PAGES + (keys->map_available ? 1u : 0u);
    unsigned index = keys->view == SPICA_KEYS_MAP ? SPICA_KEYS_DATA_PAGES :
                     keys->data_page;
    index = next ? (index + 1u) % count : (index + count - 1u) % count;
    if (index == SPICA_KEYS_DATA_PAGES) keys->view = SPICA_KEYS_MAP;
    else {
        keys->view = SPICA_KEYS_DATA;
        keys->data_page = index;
    }
}

spica_result_t spica_keys_input(spica_keys_t *keys,
                                const spica_input_event_t *event,
                                uint64_t now_ms, spica_ride_state_t state,
                                spica_keys_intent_t *intent)
{
    unsigned action;
    bool was_held;
    if (intent) *intent = SPICA_KEYS_NONE;
    if (!keys || !intent || !event || !keys->initialized || keys->faulted ||
        state < SPICA_RIDE_IDLE || state > SPICA_RIDE_STOPPED ||
        event->action < SPICA_INPUT_START_STOP ||
        event->action > SPICA_INPUT_PAGE_PREV) return SPICA_ERR_INVALID;
    if ((keys->have_clock && now_ms < keys->last_clock_ms) ||
        event->monotonic_ms > now_ms) {
        keys->faulted = true;
        return SPICA_ERR_INVALID;
    }
    keys->have_clock = true;
    keys->last_clock_ms = now_ms;
    if (!live(state)) {
        keys->stop_pending = false;
        keys->back_released = false;
    }
    action = (unsigned)event->action;
    if (keys->have_event_ms[action] &&
        event->monotonic_ms < keys->last_event_ms[action])
        return SPICA_ERR_AGAIN;
    keys->have_event_ms[action] = true;
    keys->last_event_ms[action] = event->monotonic_ms;
    was_held = keys->held[action];
    if (!event->pressed) {
        keys->held[action] = false;
        if (event->action == SPICA_INPUT_BACK && was_held &&
            keys->stop_pending && !event->repeated)
            keys->back_released = true;
        return SPICA_ERR_AGAIN;
    }
    if (event->repeated || was_held) return SPICA_ERR_AGAIN;
    keys->held[action] = true;
    switch (event->action) {
    case SPICA_INPUT_PAGE_NEXT:
    case SPICA_INPUT_PAGE_PREV:
        keys->stop_pending = false;
        keys->back_released = false;
        move_page(keys, event->action == SPICA_INPUT_PAGE_NEXT);
        *intent = SPICA_KEYS_VIEW_CHANGED;
        return SPICA_OK;
    case SPICA_INPUT_BACK:
        if (keys->stop_pending) {
            keys->stop_pending = false;
            keys->back_released = false;
            *intent = SPICA_KEYS_STOP_CANCELED;
            return SPICA_OK;
        }
        if (keys->view == SPICA_KEYS_MAP) {
            keys->view = SPICA_KEYS_DATA;
            *intent = SPICA_KEYS_VIEW_CHANGED;
            return SPICA_OK;
        }
        if (live(state)) {
            keys->stop_pending = true;
            keys->back_released = false;
            *intent = SPICA_KEYS_STOP_ARMED;
            return SPICA_OK;
        }
        return SPICA_ERR_AGAIN;
    case SPICA_INPUT_CONFIRM:
        if (!keys->stop_pending || !keys->back_released || !live(state))
            return SPICA_ERR_AGAIN;
        keys->stop_pending = false;
        keys->back_released = false;
        *intent = SPICA_KEYS_STOP;
        return SPICA_OK;
    case SPICA_INPUT_START_STOP:
        if (keys->stop_pending) return SPICA_ERR_AGAIN;
        if (state == SPICA_RIDE_READY) *intent = SPICA_KEYS_START;
        else if (state == SPICA_RIDE_RECORDING) *intent = SPICA_KEYS_PAUSE;
        else if (state == SPICA_RIDE_PAUSED) *intent = SPICA_KEYS_RESUME;
        else return SPICA_ERR_AGAIN;
        return SPICA_OK;
    default:
        return SPICA_ERR_INVALID;
    }
}
