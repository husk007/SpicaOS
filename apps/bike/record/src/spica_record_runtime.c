#include "spica_record_runtime.h"

#include <string.h>

static spica_store_status_t invalid_store(void)
{
    spica_store_status_t r = {SPICA_STORE_INVALID, 0};
    return r;
}

static spica_owner_result_t invalid_owner(void)
{
    spica_owner_result_t r = {SPICA_ERR_INVALID, {SPICA_STORE_INVALID, 0}};
    return r;
}

void spica_record_runtime_init(spica_record_runtime_t *runtime)
{
    if (!runtime) return;
    memset(runtime, 0, sizeof(*runtime));
    runtime->startup.dirfd = -1;
    spica_ride_owner_init(&runtime->owner);
}

spica_store_status_t spica_record_runtime_scan(spica_record_runtime_t *runtime,
                                                 int dirfd, const char *journal)
{
    spica_store_status_t r;
    if (!runtime || runtime->state != SPICA_RUNTIME_UNSCANNED)
        return invalid_store();
    r = spica_record_startup_scan(dirfd, journal, &runtime->startup);
    if (runtime->startup.scanned &&
        (r.code == SPICA_STORE_OK || r.code == SPICA_STORE_MISSING ||
         r.code == SPICA_STORE_TORN_TAIL))
        runtime->state = SPICA_RUNTIME_AWAITING_CHOICE;
    else
        runtime->state = SPICA_RUNTIME_FAILED;
    return r;
}

spica_owner_result_t spica_record_runtime_new_ride(
    spica_record_runtime_t *runtime, const char *new_journal,
    const char *gpx, const char *summary, bool approved_leave_previous,
    const spica_ride_config_t *ride, const spica_gpx_config_t *codec,
    uint32_t checkpoint_ms, uint64_t now_ms)
{
    spica_owner_result_t r;
    if (!runtime || runtime->state != SPICA_RUNTIME_AWAITING_CHOICE ||
        ((runtime->startup.kind == SPICA_STARTUP_CLEAN_UNFINISHED ||
          runtime->startup.kind == SPICA_STARTUP_TORN_UNFINISHED) &&
         !approved_leave_previous))
        return invalid_owner();
    r = spica_record_startup_new_ride(&runtime->startup, &runtime->owner,
        new_journal, gpx, summary, approved_leave_previous, ride, codec,
        checkpoint_ms, now_ms);
    runtime->state = r.code == SPICA_OK ? SPICA_RUNTIME_RECORDING :
                                           SPICA_RUNTIME_FAILED;
    return r;
}

spica_owner_result_t spica_record_runtime_continue(
    spica_record_runtime_t *runtime, const char *gpx, const char *summary,
    bool approved, const spica_ride_config_t *ride,
    const spica_gpx_config_t *codec, uint32_t checkpoint_ms, uint64_t now_ms)
{
    spica_owner_result_t r;
    if (!runtime || runtime->state != SPICA_RUNTIME_AWAITING_CHOICE ||
        runtime->startup.kind != SPICA_STARTUP_CLEAN_UNFINISHED || !approved)
        return invalid_owner();
    r = spica_record_startup_continue(&runtime->startup, &runtime->owner,
        gpx, summary, true, ride, codec, checkpoint_ms, now_ms);
    runtime->state = r.code == SPICA_OK ? SPICA_RUNTIME_RECORDING :
                                           SPICA_RUNTIME_FAILED;
    return r;
}

spica_store_status_t spica_record_runtime_recover(
    spica_record_runtime_t *runtime, const char *gpx, const char *summary,
    bool approved)
{
    spica_store_status_t r;
    if (!runtime || runtime->state != SPICA_RUNTIME_AWAITING_CHOICE ||
        (runtime->startup.kind != SPICA_STARTUP_CLEAN_UNFINISHED &&
         runtime->startup.kind != SPICA_STARTUP_TORN_UNFINISHED) || !approved)
        return invalid_store();
    r = spica_record_startup_recover(&runtime->startup, gpx, summary, true,
                                     &runtime->publication);
    runtime->state = r.code == SPICA_STORE_OK ? SPICA_RUNTIME_RECOVERED :
                                                 SPICA_RUNTIME_FAILED;
    return r;
}
