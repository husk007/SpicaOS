#ifndef SPICA_DASHBOARD_H
#define SPICA_DASHBOARD_H

#include "spica_render.h"

#include <stdbool.h>
#include <stdint.h>

#define SPICA_DASHBOARD_LOW_BATTERY_PERCENT 15u /* Host default power warning threshold. */

/* Host-testable 320x480 ride display. All values are already normalized by
 * the caller; this renderer never opens a device, file or network service. */
typedef enum {
    SPICA_DASH_AVG_SPEED = 0,
    SPICA_DASH_DISTANCE,
    SPICA_DASH_MOVING_TIME,
    SPICA_DASH_MAX_SPEED,
    SPICA_DASH_ELAPSED_TIME
} spica_dash_field_t;

typedef enum {
    SPICA_DASH_READY = 0,
    SPICA_DASH_RECORDING,
    SPICA_DASH_PAUSED,
    SPICA_DASH_STOPPED,
    SPICA_DASH_FAILED,
    SPICA_DASH_RECOVERED,
    SPICA_DASH_INTERRUPTED
} spica_dash_state_t;

typedef struct {
    spica_dash_state_t state;
    bool metrics_available; /* False for ready, recovered, interrupted and failed. */
    bool gps_fix_available;
    bool gps_stale;
    bool battery_percent_available;
    uint8_t battery_percent;
    bool charging;
    bool full_trip_metrics; /* False after an unfinished-ride continuation. */
    float current_speed_mps;
    float average_speed_mps;
    float max_speed_mps;
    double distance_m;
    uint64_t elapsed_ms;
    uint64_t moving_ms;
} spica_dashboard_data_t;

typedef struct {
    spica_dash_field_t upper_field;
    spica_dash_field_t lower_field;
    bool sunlight_mode; /* Monochrome, still labeled indicators. */
} spica_dashboard_config_t;

spica_dashboard_config_t spica_dashboard_default_config(void);

/* Returns false without drawing for invalid canvas/configuration/state.
 * No heap allocations, POSIX APIs, hardware assumptions or unchecked
 * floating-to-integer conversions; unknown values render as dashes. */
bool spica_dashboard_render(spica_canvas_t *canvas,
                            const spica_dashboard_data_t *data,
                            const spica_dashboard_config_t *config);

#endif
