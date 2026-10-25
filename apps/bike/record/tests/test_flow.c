#include "spica_record_flow.h"

#include <assert.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>

static spica_record_startup_kind_t kind;
static spica_store_code_t scan_result, recovery_result;
static spica_result_t owner_result;
static unsigned scans, new_calls, continue_calls, recover_calls;
static bool last_leave_approval;

static spica_store_status_t store(spica_store_code_t code)
{
    spica_store_status_t s = {code, 0};
    return s;
}

void spica_record_runtime_init(spica_record_runtime_t *runtime)
{
    memset(runtime, 0, sizeof(*runtime));
    runtime->state = SPICA_RUNTIME_UNSCANNED;
}

spica_store_status_t spica_record_runtime_scan(spica_record_runtime_t *runtime,
                                                int dirfd, const char *journal)
{
    assert(dirfd == 12 && journal && !strcmp(journal, "old.srl"));
    ++scans;
    runtime->startup.kind = kind;
    runtime->state = scan_result == SPICA_STORE_CORRUPT ||
                     scan_result == SPICA_STORE_INVALID ? SPICA_RUNTIME_FAILED :
                      SPICA_RUNTIME_AWAITING_CHOICE;
    return store(scan_result);
}

spica_owner_result_t spica_record_runtime_new_ride(
    spica_record_runtime_t *runtime, const char *new_journal, const char *gpx,
    const char *summary, bool approved_leave_previous,
    const spica_ride_config_t *ride, const spica_gpx_config_t *codec,
    uint32_t checkpoint_ms, uint64_t now_ms)
{
    spica_owner_result_t r = {owner_result, {SPICA_STORE_OK, 0}};
    assert(runtime && new_journal && !strcmp(new_journal, "new.srl"));
    assert(gpx && !strcmp(gpx, "out.gpx"));
    assert(summary && !strcmp(summary, "out.summary"));
    assert(ride && codec && checkpoint_ms == 1000u && now_ms == 2500u);
    ++new_calls;
    last_leave_approval = approved_leave_previous;
    if (owner_result == SPICA_ERR_IO) r.storage = store(SPICA_STORE_BUSY);
    runtime->state = owner_result == SPICA_OK ? SPICA_RUNTIME_RECORDING : SPICA_RUNTIME_FAILED;
    return r;
}

spica_owner_result_t spica_record_runtime_continue(
    spica_record_runtime_t *runtime, const char *gpx, const char *summary,
    bool approved, const spica_ride_config_t *ride,
    const spica_gpx_config_t *codec, uint32_t checkpoint_ms, uint64_t now_ms)
{
    spica_owner_result_t r = {owner_result, {SPICA_STORE_OK, 0}};
    assert(runtime && gpx && summary && approved && ride && codec);
    assert(checkpoint_ms == 1000u && now_ms == 2500u);
    ++continue_calls;
    runtime->state = owner_result == SPICA_OK ? SPICA_RUNTIME_RECORDING : SPICA_RUNTIME_FAILED;
    return r;
}

spica_store_status_t spica_record_runtime_recover(
    spica_record_runtime_t *runtime, const char *gpx, const char *summary,
    bool approved)
{
    assert(runtime && gpx && summary && approved);
    ++recover_calls;
    runtime->state = recovery_result == SPICA_STORE_OK ? SPICA_RUNTIME_RECOVERED : SPICA_RUNTIME_FAILED;
    return store(recovery_result);
}

static const spica_ride_config_t ride_config = {0};
static const spica_gpx_config_t gpx_config = {0};
static const spica_record_flow_request_t req = {
    "new.srl", "out.gpx", "out.summary", &ride_config, &gpx_config, 1000u
};
static spica_input_event_t event(spica_input_action_t action, bool pressed, bool repeated)
{
    spica_input_event_t r = {action, pressed, repeated, 2500u};
    return r;
}
static spica_result_t feed(spica_record_flow_t *flow, spica_input_action_t action,
                           bool pressed, bool repeated)
{
    spica_input_event_t e = event(action, pressed, repeated);
    return spica_record_flow_input(flow, &e, &req);
}
static void reset(spica_record_startup_kind_t k, spica_store_code_t result)
{
    kind = k;
    scan_result = result;
    recovery_result = SPICA_STORE_OK;
    owner_result = SPICA_OK;
    scans = new_calls = continue_calls = recover_calls = 0u;
    last_leave_approval = false;
}
static void open_flow(spica_record_flow_t *f)
{
    spica_record_flow_init(f);
    assert(spica_record_flow_scan(f, 12, "old.srl").code == scan_result);
    assert(scans == 1u);
}
static void assert_choice(spica_record_flow_t *f, spica_record_flow_choice_t c)
{
    spica_record_flow_choice_t got = SPICA_FLOW_NEW_RIDE;
    assert(spica_record_flow_selected(f, &got) == SPICA_OK);
    assert(got == c);
}

static void absent_and_finished(void)
{
    spica_record_flow_t f;
    reset(SPICA_STARTUP_ABSENT, SPICA_STORE_MISSING);
    open_flow(&f);
    assert(f.option_count == 1u);
    assert_choice(&f, SPICA_FLOW_NEW_RIDE);
    assert(feed(&f, SPICA_INPUT_START_STOP, true, false) == SPICA_ERR_AGAIN);
    assert(feed(&f, SPICA_INPUT_CONFIRM, true, true) == SPICA_ERR_AGAIN);
    assert(feed(&f, SPICA_INPUT_CONFIRM, false, false) == SPICA_ERR_AGAIN);
    assert(new_calls == 0u);
    assert(feed(&f, SPICA_INPUT_CONFIRM, true, false) == SPICA_OK);
    assert(new_calls == 1u && !last_leave_approval);
    assert(f.runtime.state == SPICA_RUNTIME_RECORDING);
    assert(feed(&f, SPICA_INPUT_CONFIRM, true, false) == SPICA_ERR_INVALID);
    assert(spica_record_flow_scan(&f, 12, "old.srl").code == SPICA_STORE_INVALID);
    assert(scans == 1u);

    reset(SPICA_STARTUP_FINISHED, SPICA_STORE_OK);
    open_flow(&f);
    assert(f.option_count == 1u);
    assert(feed(&f, SPICA_INPUT_CONFIRM, true, false) == SPICA_OK);
    assert(new_calls == 1u && !last_leave_approval);
}

static void clean_continuation_and_recovery(void)
{
    spica_record_flow_t f;
    reset(SPICA_STARTUP_CLEAN_UNFINISHED, SPICA_STORE_OK);
    open_flow(&f);
    assert(f.option_count == 3u);
    assert_choice(&f, SPICA_FLOW_CONTINUE);
    assert(feed(&f, SPICA_INPUT_CONFIRM, true, false) == SPICA_OK);
    assert(continue_calls == 1u && new_calls == 0u && recover_calls == 0u);

    reset(SPICA_STARTUP_CLEAN_UNFINISHED, SPICA_STORE_OK);
    open_flow(&f);
    assert(feed(&f, SPICA_INPUT_PAGE_NEXT, true, false) == SPICA_ERR_AGAIN);
    assert_choice(&f, SPICA_FLOW_RECOVER);
    assert(feed(&f, SPICA_INPUT_CONFIRM, true, false) == SPICA_OK);
    assert(recover_calls == 1u && continue_calls == 0u);
    assert(f.runtime.state == SPICA_RUNTIME_RECOVERED);
}

static void abandon_requires_separate_consent(void)
{
    spica_record_flow_t f;
    reset(SPICA_STARTUP_CLEAN_UNFINISHED, SPICA_STORE_OK);
    open_flow(&f);
    assert(feed(&f, SPICA_INPUT_PAGE_PREV, true, false) == SPICA_ERR_AGAIN);
    assert_choice(&f, SPICA_FLOW_NEW_RIDE);
    assert(feed(&f, SPICA_INPUT_CONFIRM, false, false) == SPICA_ERR_AGAIN);
    assert(feed(&f, SPICA_INPUT_CONFIRM, true, false) == SPICA_ERR_AGAIN);
    assert(f.confirm_abandon && !f.confirm_released &&
           !f.dispatched && new_calls == 0u);
    assert(feed(&f, SPICA_INPUT_CONFIRM, true, false) == SPICA_ERR_AGAIN);
    assert(feed(&f, SPICA_INPUT_PAGE_NEXT, false, false) == SPICA_ERR_AGAIN);
    assert(new_calls == 0u && !f.confirm_released);
    assert(feed(&f, SPICA_INPUT_CONFIRM, true, true) == SPICA_ERR_AGAIN);
    assert(feed(&f, SPICA_INPUT_BACK, true, false) == SPICA_ERR_AGAIN);
    assert(!f.confirm_abandon);
    assert(feed(&f, SPICA_INPUT_CONFIRM, true, false) == SPICA_ERR_AGAIN);
    assert(feed(&f, SPICA_INPUT_PAGE_NEXT, true, false) == SPICA_ERR_AGAIN);
    assert(!f.confirm_abandon);
    assert_choice(&f, SPICA_FLOW_CONTINUE);
    assert(feed(&f, SPICA_INPUT_PAGE_PREV, true, false) == SPICA_ERR_AGAIN);
    assert(feed(&f, SPICA_INPUT_CONFIRM, true, false) == SPICA_ERR_AGAIN);
    assert(new_calls == 0u);
    assert(feed(&f, SPICA_INPUT_CONFIRM, true, false) == SPICA_ERR_AGAIN);
    assert(feed(&f, SPICA_INPUT_CONFIRM, false, true) == SPICA_ERR_AGAIN);
    assert(!f.confirm_released && new_calls == 0u);
    assert(feed(&f, SPICA_INPUT_CONFIRM, true, false) == SPICA_ERR_AGAIN);
    assert(feed(&f, SPICA_INPUT_CONFIRM, false, false) == SPICA_ERR_AGAIN);
    assert(f.confirm_released);
    assert(feed(&f, SPICA_INPUT_CONFIRM, true, false) == SPICA_OK);
    assert(new_calls == 1u && last_leave_approval);

    reset(SPICA_STARTUP_TORN_UNFINISHED, SPICA_STORE_TORN_TAIL);
    open_flow(&f);
    assert(f.option_count == 2u);
    assert_choice(&f, SPICA_FLOW_RECOVER);
    assert(feed(&f, SPICA_INPUT_PAGE_NEXT, true, false) == SPICA_ERR_AGAIN);
    assert_choice(&f, SPICA_FLOW_NEW_RIDE);
    assert(feed(&f, SPICA_INPUT_CONFIRM, true, false) == SPICA_ERR_AGAIN);
    assert(feed(&f, SPICA_INPUT_CONFIRM, true, false) == SPICA_ERR_AGAIN);
    assert(new_calls == 0u);
    assert(feed(&f, SPICA_INPUT_CONFIRM, false, false) == SPICA_ERR_AGAIN);
    assert(feed(&f, SPICA_INPUT_CONFIRM, true, false) == SPICA_OK);
    assert(new_calls == 1u && last_leave_approval);
}

static void errors_and_non_retry(void)
{
    spica_record_flow_t f;
    spica_record_flow_request_t missing = req;
    spica_input_event_t confirm = event(SPICA_INPUT_CONFIRM, true, false);
    reset(SPICA_STARTUP_UNSAFE, SPICA_STORE_CORRUPT);
    open_flow(&f);
    assert(f.option_count == 0u);
    assert(feed(&f, SPICA_INPUT_CONFIRM, true, false) == SPICA_ERR_INVALID);
    assert(new_calls == 0u && continue_calls == 0u && recover_calls == 0u);

    reset(SPICA_STARTUP_ABSENT, SPICA_STORE_MISSING);
    open_flow(&f);
    missing.gpx_config = NULL;
    assert(spica_record_flow_input(&f, &confirm, &missing) == SPICA_ERR_INVALID);
    assert(!f.dispatched && new_calls == 0u);
    owner_result = SPICA_ERR_IO;
    assert(feed(&f, SPICA_INPUT_CONFIRM, true, false) == SPICA_ERR_IO);
    assert(f.owner_result.storage.code == SPICA_STORE_BUSY);
    assert(feed(&f, SPICA_INPUT_CONFIRM, true, false) == SPICA_ERR_INVALID);
    assert(new_calls == 1u);

    reset(SPICA_STARTUP_TORN_UNFINISHED, SPICA_STORE_TORN_TAIL);
    open_flow(&f);
    recovery_result = SPICA_STORE_BUSY;
    assert(feed(&f, SPICA_INPUT_CONFIRM, true, false) == SPICA_ERR_IO);
    assert(f.storage_result.code == SPICA_STORE_BUSY);
    assert(feed(&f, SPICA_INPUT_CONFIRM, true, false) == SPICA_ERR_INVALID);
    assert(recover_calls == 1u);
}

/* Reject stale/out-of-range caller-owned choice state before reading the
 * choices array, changing consent or dispatching a persistent operation. */
static void malformed_selection_fails_closed(void)
{
    spica_record_flow_t f;
    spica_record_flow_choice_t choice = SPICA_FLOW_NEW_RIDE;
    reset(SPICA_STARTUP_ABSENT, SPICA_STORE_MISSING);
    open_flow(&f);
    assert(f.option_count == 1u);
    f.selected = 1u;
    assert(spica_record_flow_selected(&f, &choice) == SPICA_ERR_INVALID);
    assert(feed(&f, SPICA_INPUT_CONFIRM, true, false) == SPICA_ERR_INVALID);
    assert(feed(&f, SPICA_INPUT_PAGE_NEXT, true, false) == SPICA_ERR_INVALID);
    assert(!f.dispatched && !f.confirm_abandon && new_calls == 0u);

    f.selected = 0u;
    f.option_count = 4u;
    assert(spica_record_flow_selected(&f, &choice) == SPICA_ERR_INVALID);
    assert(feed(&f, SPICA_INPUT_CONFIRM, true, false) == SPICA_ERR_INVALID);
    assert(!f.dispatched && new_calls == 0u);

    f.option_count = UINT_MAX;
    assert(feed(&f, SPICA_INPUT_PAGE_NEXT, true, false) == SPICA_ERR_INVALID);
    assert(!f.dispatched && new_calls == 0u);

    f.option_count = 1u;
    assert(spica_record_flow_selected(&f, &choice) == SPICA_OK);
    assert(choice == SPICA_FLOW_NEW_RIDE);
    assert(feed(&f, SPICA_INPUT_CONFIRM, true, false) == SPICA_OK);
    assert(new_calls == 1u);
}

int main(void)
{
    absent_and_finished();
    clean_continuation_and_recovery();
    abandon_requires_separate_consent();
    errors_and_non_retry();
    malformed_selection_fails_closed();
    puts("SpicaBike host startup-choice flow: PASS");
    return 0;
}
