#ifndef SPICA_RECORD_FLOW_H
#define SPICA_RECORD_FLOW_H

#include "spica_record_runtime.h"

/* Device-neutral selection driven only by logical input events. No storage
 * path discovery, filesystem cleanup, phone key codes or automatic consent. */
typedef enum {
    SPICA_FLOW_NEW_RIDE = 0,
    SPICA_FLOW_CONTINUE,
    SPICA_FLOW_RECOVER
} spica_record_flow_choice_t;

typedef struct {
    const char *new_journal_name;
    const char *gpx_name;
    const char *summary_name;
    const spica_ride_config_t *ride_config;
    const spica_gpx_config_t *gpx_config;
    uint32_t checkpoint_interval_ms;
} spica_record_flow_request_t;

typedef struct {
    spica_record_runtime_t runtime;
    spica_record_flow_choice_t options[3];
    unsigned option_count;
    unsigned selected;
    bool confirm_abandon;
    bool confirm_released; /* Explicit CONFIRM key-up since the warning. */
    bool dispatched;
    spica_owner_result_t owner_result;
    spica_store_status_t storage_result;
} spica_record_flow_t;

void spica_record_flow_init(spica_record_flow_t *flow);

/* Read-only inspection. MISSING is a valid result and exposes NEW_RIDE.
 * Corrupt/IO results never expose an actionable option. */
spica_store_status_t spica_record_flow_scan(spica_record_flow_t *flow,
                                             int dirfd, const char *journal_name);

/* Returns the offered choice or INVALID if selection is not yet available. */
spica_result_t spica_record_flow_selected(const spica_record_flow_t *flow,
                                          spica_record_flow_choice_t *choice);

/* Only fresh, non-repeated CONFIRM presses can mutate persistent state.
 * Leaving an unfinished journal requires a separate second confirmation.
 * PAGE_NEXT/PREV navigate; BACK cancels a pending abandon confirmation.
 * On NEW with an unfinished journal, the warning requires a later explicit
 * CONFIRM release and fresh non-repeated press; two press calls alone cannot
 * approve leaving the old journal. The service adapter must forward key-up
 * events to this flow. Rejected, navigation and ignored events return AGAIN.
 * Dispatch is one-shot;
 * storage errors remain visible in owner_result/storage_result and are never
 * automatically retried. The request is borrowed for the duration of call. */
spica_result_t spica_record_flow_input(spica_record_flow_t *flow,
    const spica_input_event_t *event, const spica_record_flow_request_t *request);

#endif
