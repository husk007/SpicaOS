#ifndef SPICA_RIDE_H
#define SPICA_RIDE_H

#include "spica_services.h"

/* The engine consumes normalized GPS fixes and a caller-supplied monotonic clock.
 * No device I/O, heap allocation, background worker or persistence is performed. */
typedef enum {
    SPICA_RIDE_IDLE = 0,
    SPICA_RIDE_READY,
    SPICA_RIDE_RECORDING,
    SPICA_RIDE_PAUSED,
    SPICA_RIDE_STOPPED
} spica_ride_state_t;

typedef struct {
    float moving_speed_mps;       /* GPS ground-speed threshold for moving time. */
    float resume_speed_mps;       /* Hysteresis threshold for automatic resume. */
    float max_step_speed_mps;     /* Reject implausible GPS position jumps. */
    uint32_t auto_pause_after_ms; /* Zero disables auto pause and auto resume. */
    uint32_t auto_resume_after_ms;
    uint32_t stale_after_ms;
    uint32_t max_fix_gap_ms;      /* Never bridge a gap this long. */
} spica_ride_config_t;

typedef struct {
    spica_ride_state_t state;
    bool auto_paused;
    bool gps_fresh;
    bool moving;
    float current_speed_mps;
    float average_speed_mps; /* Trip distance / moving time; zero until moving. */
    float max_speed_mps;
    double distance_m;
    uint64_t elapsed_ms;     /* Includes pauses, stops at STOPPED. */
    uint64_t moving_ms;      /* Counts only known-fresh moving intervals. */
} spica_ride_metrics_t;

typedef struct {
    spica_ride_config_t config;
    spica_ride_metrics_t metrics;
    uint64_t last_clock_ms;
    uint64_t last_fix_ms;
    uint64_t low_since_ms;
    uint64_t high_since_ms;
    double anchor_lat_deg;
    double anchor_lon_deg;
    bool clock_initialized;
    bool have_last_fix;
    bool have_anchor;
    bool low_candidate;
    bool high_candidate;
} spica_ride_t;

spica_ride_config_t spica_ride_default_config(void);
spica_result_t spica_ride_init(spica_ride_t *ride, const spica_ride_config_t *config);
spica_result_t spica_ride_prepare(spica_ride_t *ride, uint64_t now_ms);
spica_result_t spica_ride_start(spica_ride_t *ride, uint64_t now_ms);
spica_result_t spica_ride_pause(spica_ride_t *ride, uint64_t now_ms);
spica_result_t spica_ride_resume(spica_ride_t *ride, uint64_t now_ms);
spica_result_t spica_ride_stop(spica_ride_t *ride, uint64_t now_ms);
spica_result_t spica_ride_reset(spica_ride_t *ride, uint64_t now_ms);
spica_result_t spica_ride_tick(spica_ride_t *ride, uint64_t now_ms);
spica_result_t spica_ride_on_fix(spica_ride_t *ride, const spica_gps_fix_t *fix,
                                 uint64_t now_ms);
const spica_ride_metrics_t *spica_ride_metrics(const spica_ride_t *ride);

#endif
