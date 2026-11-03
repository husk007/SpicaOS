#include "spica_keys.h"

#include <assert.h>
#include <stdio.h>

static spica_keys_t keys;
static spica_keys_intent_t intent;
static uint64_t now;

static spica_result_t send_key(spica_input_action_t action, bool down,
                               bool repeat, uint64_t timestamp,
                               spica_ride_state_t state)
{
    spica_input_event_t e = {action, down, repeat, timestamp};
    return spica_keys_input(&keys, &e, now, state, &intent);
}

static void edge(spica_input_action_t action, spica_ride_state_t state,
                 spica_keys_intent_t expected)
{
    assert(send_key(action, true, false, now, state) == SPICA_OK);
    assert(intent == expected);
    assert(send_key(action, false, false, now, state) == SPICA_ERR_AGAIN);
    assert(intent == SPICA_KEYS_NONE);
    ++now;
}

int main(void)
{
    spica_keys_init(&keys, false);
    now = 1000u;
    edge(SPICA_INPUT_START_STOP, SPICA_RIDE_READY, SPICA_KEYS_START);
    edge(SPICA_INPUT_START_STOP, SPICA_RIDE_RECORDING, SPICA_KEYS_PAUSE);
    edge(SPICA_INPUT_START_STOP, SPICA_RIDE_PAUSED, SPICA_KEYS_RESUME);
    assert(!keys.stop_pending);
    edge(SPICA_INPUT_PAGE_NEXT, SPICA_RIDE_RECORDING, SPICA_KEYS_VIEW_CHANGED);
    assert(keys.data_page == 1u && keys.view == SPICA_KEYS_DATA);
    edge(SPICA_INPUT_PAGE_NEXT, SPICA_RIDE_RECORDING, SPICA_KEYS_VIEW_CHANGED);
    edge(SPICA_INPUT_PAGE_NEXT, SPICA_RIDE_RECORDING, SPICA_KEYS_VIEW_CHANGED);
    assert(keys.data_page == 0u && keys.view == SPICA_KEYS_DATA);
    edge(SPICA_INPUT_PAGE_PREV, SPICA_RIDE_RECORDING, SPICA_KEYS_VIEW_CHANGED);
    assert(keys.data_page == 2u);
    assert(spica_keys_map_available(&keys, true) == SPICA_OK);
    edge(SPICA_INPUT_PAGE_NEXT, SPICA_RIDE_RECORDING, SPICA_KEYS_VIEW_CHANGED);
    assert(keys.view == SPICA_KEYS_MAP);
    edge(SPICA_INPUT_BACK, SPICA_RIDE_RECORDING, SPICA_KEYS_VIEW_CHANGED);
    assert(keys.view == SPICA_KEYS_DATA && !keys.stop_pending);
    edge(SPICA_INPUT_BACK, SPICA_RIDE_RECORDING, SPICA_KEYS_STOP_ARMED);
    assert(keys.stop_pending && keys.back_released);
    /* A held/repeated CONFIRM is not a second confirmation. */
    assert(send_key(SPICA_INPUT_CONFIRM, true, true, now, SPICA_RIDE_RECORDING)
           == SPICA_ERR_AGAIN);
    assert(intent == SPICA_KEYS_NONE);
    edge(SPICA_INPUT_CONFIRM, SPICA_RIDE_RECORDING, SPICA_KEYS_STOP);
    assert(!keys.stop_pending);
    edge(SPICA_INPUT_BACK, SPICA_RIDE_PAUSED, SPICA_KEYS_STOP_ARMED);
    edge(SPICA_INPUT_PAGE_PREV, SPICA_RIDE_PAUSED, SPICA_KEYS_VIEW_CHANGED);
    assert(!keys.stop_pending);
    edge(SPICA_INPUT_BACK, SPICA_RIDE_RECORDING, SPICA_KEYS_STOP_ARMED);
    edge(SPICA_INPUT_BACK, SPICA_RIDE_RECORDING, SPICA_KEYS_STOP_CANCELED);
    assert(!keys.stop_pending);
    /* A held BACK cannot authorize STOP before an actual paired release. */
    assert(send_key(SPICA_INPUT_BACK, true, false, now, SPICA_RIDE_RECORDING)
           == SPICA_OK);
    assert(intent == SPICA_KEYS_STOP_ARMED);
    assert(send_key(SPICA_INPUT_CONFIRM, true, false, now, SPICA_RIDE_RECORDING)
           == SPICA_ERR_AGAIN);
    assert(send_key(SPICA_INPUT_CONFIRM, false, false, now, SPICA_RIDE_RECORDING)
           == SPICA_ERR_AGAIN);
    assert(send_key(SPICA_INPUT_BACK, false, false, now, SPICA_RIDE_RECORDING)
           == SPICA_ERR_AGAIN);
    ++now;
    edge(SPICA_INPUT_CONFIRM, SPICA_RIDE_RECORDING, SPICA_KEYS_STOP);
    /* A delayed release cannot clear a fresh held key. */
    assert(send_key(SPICA_INPUT_PAGE_NEXT, true, false, now, SPICA_RIDE_RECORDING)
           == SPICA_OK);
    assert(send_key(SPICA_INPUT_PAGE_NEXT, false, false, now-1u,
                    SPICA_RIDE_RECORDING) == SPICA_ERR_AGAIN);
    assert(keys.held[SPICA_INPUT_PAGE_NEXT]);
    assert(send_key(SPICA_INPUT_PAGE_NEXT, true, false, now,
                    SPICA_RIDE_RECORDING) == SPICA_ERR_AGAIN);
    assert(send_key(SPICA_INPUT_PAGE_NEXT, false, false, now,
                    SPICA_RIDE_RECORDING) == SPICA_ERR_AGAIN);
    assert(spica_keys_map_available(&keys, false) == SPICA_OK);
    assert(keys.view == SPICA_KEYS_DATA);
    /* A stopped ride cannot retain a consent warning. */
    edge(SPICA_INPUT_BACK, SPICA_RIDE_RECORDING, SPICA_KEYS_STOP_ARMED);
    assert(send_key(SPICA_INPUT_CONFIRM, false, false, now,
                    SPICA_RIDE_STOPPED) == SPICA_ERR_AGAIN);
    assert(!keys.stop_pending);
    /* Stale clock and future input fail closed, with no mutation intent. */
    assert(send_key(SPICA_INPUT_PAGE_NEXT, true, false, now+1u,
                    SPICA_RIDE_STOPPED) == SPICA_ERR_INVALID);
    assert(keys.faulted && intent == SPICA_KEYS_NONE);
    spica_keys_init(&keys, false);
    now = 2000u;
    edge(SPICA_INPUT_PAGE_NEXT, SPICA_RIDE_RECORDING, SPICA_KEYS_VIEW_CHANGED);
    now -= 2u;
    assert(send_key(SPICA_INPUT_PAGE_NEXT, true, false, now,
                    SPICA_RIDE_RECORDING) == SPICA_ERR_INVALID);
    puts("SpicaBike key navigation intent tests: PASS");
    return 0;
}
