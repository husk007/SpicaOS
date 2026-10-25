#include "spica_record_flow.h"

#include <string.h>

static spica_store_status_t invalid_store(void)
{
    spica_store_status_t r = {SPICA_STORE_INVALID, 0};
    return r;
}

/* A stale or malformed UI selection must never index past the bounded
 * choices or authorize a write. The flow is caller-owned and mutable. */
static bool valid_selection(const spica_record_flow_t *flow)
{
    return flow && flow->option_count > 0u &&
           flow->option_count <= sizeof(flow->options) / sizeof(flow->options[0]) &&
           flow->selected < flow->option_count;
}

void spica_record_flow_init(spica_record_flow_t *flow)
{
    if (!flow) return;
    memset(flow, 0, sizeof(*flow));
    flow->storage_result = invalid_store();
    spica_record_runtime_init(&flow->runtime);
}

spica_store_status_t spica_record_flow_scan(spica_record_flow_t *flow,
                                             int dirfd, const char *journal_name)
{
    spica_store_status_t r;
    if (!flow || !journal_name || flow->option_count || flow->dispatched)
        return invalid_store();
    r = spica_record_runtime_scan(&flow->runtime, dirfd, journal_name);
    flow->storage_result = r;
    if (flow->runtime.state != SPICA_RUNTIME_AWAITING_CHOICE)
        return r;
    switch (flow->runtime.startup.kind) {
    case SPICA_STARTUP_ABSENT:
    case SPICA_STARTUP_FINISHED:
        flow->options[flow->option_count++] = SPICA_FLOW_NEW_RIDE;
        break;
    case SPICA_STARTUP_CLEAN_UNFINISHED:
        flow->options[flow->option_count++] = SPICA_FLOW_CONTINUE;
        flow->options[flow->option_count++] = SPICA_FLOW_RECOVER;
        flow->options[flow->option_count++] = SPICA_FLOW_NEW_RIDE;
        break;
    case SPICA_STARTUP_TORN_UNFINISHED:
        flow->options[flow->option_count++] = SPICA_FLOW_RECOVER;
        flow->options[flow->option_count++] = SPICA_FLOW_NEW_RIDE;
        break;
    case SPICA_STARTUP_UNSAFE:
    default:
        break;
    }
    return r;
}

spica_result_t spica_record_flow_selected(const spica_record_flow_t *flow,
                                          spica_record_flow_choice_t *choice)
{
    if (!choice || !valid_selection(flow) || flow->dispatched ||
        flow->runtime.state != SPICA_RUNTIME_AWAITING_CHOICE)
        return SPICA_ERR_INVALID;
    *choice = flow->options[flow->selected];
    return SPICA_OK;
}

spica_result_t spica_record_flow_input(spica_record_flow_t *flow,
    const spica_input_event_t *event, const spica_record_flow_request_t *request)
{
    spica_record_flow_choice_t choice;
    bool incomplete;
    if (!event || !valid_selection(flow) || flow->dispatched ||
        flow->runtime.state != SPICA_RUNTIME_AWAITING_CHOICE)
        return SPICA_ERR_INVALID;
    if (!event->pressed) {
        /* A physical release *after* the first warning is necessary before
         * a fresh press may authorize leaving an unfinished GPX journal. */
        if (event->action == SPICA_INPUT_CONFIRM && !event->repeated &&
            flow->confirm_abandon)
            flow->confirm_released = true;
        return SPICA_ERR_AGAIN;
    }
    if (event->repeated) return SPICA_ERR_AGAIN;

    switch (event->action) {
    case SPICA_INPUT_PAGE_NEXT:
        flow->selected = (flow->selected + 1u) % flow->option_count;
        flow->confirm_abandon = false;
        flow->confirm_released = false;
        return SPICA_ERR_AGAIN;
    case SPICA_INPUT_PAGE_PREV:
        flow->selected = (flow->selected + flow->option_count - 1u) %
                         flow->option_count;
        flow->confirm_abandon = false;
        flow->confirm_released = false;
        return SPICA_ERR_AGAIN;
    case SPICA_INPUT_BACK:
        flow->confirm_abandon = false;
        flow->confirm_released = false;
        return SPICA_ERR_AGAIN;
    case SPICA_INPUT_CONFIRM:
        break;
    default:
        return SPICA_ERR_AGAIN;
    }
    if (!request || !request->gpx_name || !request->summary_name)
        return SPICA_ERR_INVALID;
    choice = flow->options[flow->selected];
    incomplete = flow->runtime.startup.kind == SPICA_STARTUP_CLEAN_UNFINISHED ||
                 flow->runtime.startup.kind == SPICA_STARTUP_TORN_UNFINISHED;
    if (choice == SPICA_FLOW_NEW_RIDE && incomplete) {
        if (!flow->confirm_abandon) {
            flow->confirm_abandon = true;
            flow->confirm_released = false;
            return SPICA_ERR_AGAIN;
        }
        /* Two calls with pressed=true, even if neither is marked repeated,
         * are NOT evidence of two physical presses. */
        if (!flow->confirm_released) return SPICA_ERR_AGAIN;
    }
    if (choice != SPICA_FLOW_RECOVER &&
        (!request->ride_config || !request->gpx_config ||
         (choice == SPICA_FLOW_NEW_RIDE && !request->new_journal_name)))
        return SPICA_ERR_INVALID;
    /* From this point a delegated call may have touched persistent storage.
     * Never attempt it again on this flow, even on an error. */
    flow->dispatched = true;
    switch (choice) {
    case SPICA_FLOW_NEW_RIDE:
        flow->owner_result = spica_record_runtime_new_ride(&flow->runtime,
            request->new_journal_name, request->gpx_name, request->summary_name,
            incomplete, request->ride_config, request->gpx_config,
            request->checkpoint_interval_ms, event->monotonic_ms);
        flow->storage_result = flow->owner_result.storage;
        return flow->owner_result.code;
    case SPICA_FLOW_CONTINUE:
        flow->owner_result = spica_record_runtime_continue(&flow->runtime,
            request->gpx_name, request->summary_name, true,
            request->ride_config, request->gpx_config,
            request->checkpoint_interval_ms, event->monotonic_ms);
        flow->storage_result = flow->owner_result.storage;
        return flow->owner_result.code;
    case SPICA_FLOW_RECOVER:
        flow->storage_result = spica_record_runtime_recover(&flow->runtime,
            request->gpx_name, request->summary_name, true);
        return flow->storage_result.code == SPICA_STORE_OK ? SPICA_OK : SPICA_ERR_IO;
    default:
        return SPICA_ERR_INVALID;
    }
}
