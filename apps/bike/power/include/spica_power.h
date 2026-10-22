#ifndef SPICA_POWER_H
#define SPICA_POWER_H

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    SPICA_POWER_UNKNOWN = 0,
    SPICA_POWER_ABSENT,
    SPICA_POWER_PRESENT
} spica_power_presence_t;

typedef enum {
    SPICA_CHARGE_UNKNOWN = 0,
    SPICA_CHARGE_CHARGING,
    SPICA_CHARGE_DISCHARGING,
    SPICA_CHARGE_FULL,
    SPICA_CHARGE_NOT_CHARGING
} spica_charge_state_t;

/* Adapter-supplied facts: never infer "discharging" from false "charging". */
typedef struct {
    spica_power_presence_t battery;
    bool percent_valid;
    uint8_t percent;
    spica_charge_state_t charge;
    spica_power_presence_t external_power;
} spica_power_sample_t;

typedef struct {
    bool observed;
    bool adapter_unavailable;
    uint64_t observed_ms;
    uint64_t max_age_ms;
    spica_power_sample_t last;
} spica_power_monitor_t;

typedef struct {
    bool available; /* Fresh sensor evidence exists. */
    bool stale;     /* Earlier evidence exists but is no longer trustworthy. */
    uint64_t sampled_ms;
    spica_power_sample_t sample; /* Unknown fields if unavailable/stale. */
} spica_power_snapshot_t;

typedef enum {
    SPICA_DISPLAY_KEEP = 0,
    SPICA_DISPLAY_DIM,
    SPICA_DISPLAY_BLANK
} spica_display_advice_t;

typedef struct {
    uint64_t dim_after_ms;
    uint64_t blank_after_ms;
    bool allow_blank;
    uint8_t low_battery_percent;
} spica_power_policy_t;

typedef struct {
    spica_display_advice_t display;
    bool low_battery_warning;
    bool sensor_reliable;
} spica_power_policy_result_t;

/* Caller owns monotonic timestamps. No polling, allocation or device I/O. */
bool spica_power_monitor_init(spica_power_monitor_t *monitor, uint64_t max_age_ms);
bool spica_power_monitor_update(spica_power_monitor_t *monitor,
                                const spica_power_sample_t *sample,
                                uint64_t now_ms);
void spica_power_monitor_unavailable(spica_power_monitor_t *monitor);
spica_power_snapshot_t spica_power_monitor_read(const spica_power_monitor_t *monitor,
                                                uint64_t now_ms);
spica_power_policy_t spica_power_policy_default(void);
/* Recommendations only: no automatic brightness, blank or suspend I/O. */
bool spica_power_policy_evaluate(const spica_power_snapshot_t *snapshot,
                                 const spica_power_policy_t *policy,
                                 uint64_t now_ms, uint64_t last_activity_ms,
                                 bool keep_awake,
                                 spica_power_policy_result_t *result);

#endif
