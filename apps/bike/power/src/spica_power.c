#include "spica_power.h"
#include <string.h>

static bool presence_valid(spica_power_presence_t value)
{
    return value == SPICA_POWER_UNKNOWN || value == SPICA_POWER_ABSENT ||
           value == SPICA_POWER_PRESENT;
}

static bool charge_valid(spica_charge_state_t value)
{
    return value >= SPICA_CHARGE_UNKNOWN && value <= SPICA_CHARGE_NOT_CHARGING;
}

static bool sample_valid(const spica_power_sample_t *sample)
{
    if (!sample || !presence_valid(sample->battery) ||
        !presence_valid(sample->external_power) ||
        !charge_valid(sample->charge) ||
        (sample->percent_valid && sample->percent > 100)) return false;
    if (sample->battery != SPICA_POWER_PRESENT &&
        (sample->percent_valid || sample->charge != SPICA_CHARGE_UNKNOWN))
        return false;
    return sample->battery != SPICA_POWER_UNKNOWN ||
           sample->external_power != SPICA_POWER_UNKNOWN;
}

bool spica_power_monitor_init(spica_power_monitor_t *monitor, uint64_t max_age_ms)
{
    if (!monitor || max_age_ms == 0) return false;
    memset(monitor, 0, sizeof(*monitor));
    monitor->max_age_ms = max_age_ms;
    return true;
}

bool spica_power_monitor_update(spica_power_monitor_t *monitor,
                                const spica_power_sample_t *sample,
                                uint64_t now_ms)
{
    if (!monitor || !monitor->max_age_ms || !sample_valid(sample) ||
        (monitor->observed && now_ms < monitor->observed_ms)) return false;
    monitor->last = *sample;
    if (!sample->percent_valid) monitor->last.percent = 0;
    monitor->observed_ms = now_ms;
    monitor->observed = true;
    monitor->adapter_unavailable = false;
    return true;
}

void spica_power_monitor_unavailable(spica_power_monitor_t *monitor)
{
    if (monitor) monitor->adapter_unavailable = true;
}

spica_power_snapshot_t spica_power_monitor_read(const spica_power_monitor_t *monitor,
                                                uint64_t now_ms)
{
    spica_power_snapshot_t out;
    memset(&out, 0, sizeof(out));
    if (!monitor || !monitor->observed) return out;
    out.sampled_ms = monitor->observed_ms;
    if (monitor->adapter_unavailable || now_ms < monitor->observed_ms ||
        now_ms - monitor->observed_ms > monitor->max_age_ms) {
        out.stale = true;
        return out;
    }
    out.available = true;
    out.sample = monitor->last;
    return out;
}

spica_power_policy_t spica_power_policy_default(void)
{
    spica_power_policy_t p = {30000, 120000, false, 15};
    return p;
}

bool spica_power_policy_evaluate(const spica_power_snapshot_t *snapshot,
                                 const spica_power_policy_t *policy,
                                 uint64_t now_ms, uint64_t last_activity_ms,
                                 bool keep_awake,
                                 spica_power_policy_result_t *result)
{
    spica_power_policy_result_t next;
    uint64_t idle_ms;
    if (!snapshot || !policy || !result || policy->dim_after_ms == 0 ||
        policy->low_battery_percent > 100 ||
        (policy->allow_blank && policy->blank_after_ms <= policy->dim_after_ms))
        return false;
    next.display = SPICA_DISPLAY_KEEP;
    next.sensor_reliable = snapshot->available && !snapshot->stale;
    next.low_battery_warning = next.sensor_reliable &&
        snapshot->sample.battery == SPICA_POWER_PRESENT &&
        snapshot->sample.percent_valid &&
        snapshot->sample.percent <= policy->low_battery_percent &&
        snapshot->sample.external_power != SPICA_POWER_PRESENT;
    if (!keep_awake && now_ms >= last_activity_ms) {
        idle_ms = now_ms - last_activity_ms;
        if (policy->allow_blank && idle_ms >= policy->blank_after_ms)
            next.display = SPICA_DISPLAY_BLANK;
        else if (idle_ms >= policy->dim_after_ms)
            next.display = SPICA_DISPLAY_DIM;
    }
    *result = next;
    return true;
}
