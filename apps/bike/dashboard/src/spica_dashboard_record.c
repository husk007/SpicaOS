#include "spica_dashboard_record.h"

#include <string.h>

bool spica_dashboard_from_runtime(const spica_record_runtime_t *runtime,
                                  const spica_power_state_t *power,
                                  spica_dashboard_data_t *out)
{
    spica_record_metrics_snapshot_t snapshot;
    spica_dash_state_t view_state;
    if (!out) return false;
    memset(out, 0, sizeof(*out));
    out->state = SPICA_DASH_FAILED;
    if (!runtime) return false;

    switch (runtime->state) {
    case SPICA_RUNTIME_UNSCANNED:
    case SPICA_RUNTIME_AWAITING_CHOICE:
        view_state = SPICA_DASH_READY;
        break;
    case SPICA_RUNTIME_RECORDING:
    case SPICA_RUNTIME_COMPLETE:
        if (!spica_record_runtime_metrics_snapshot(runtime, &snapshot))
            return false;
        if (runtime->state == SPICA_RUNTIME_COMPLETE) {
            if (!snapshot.published || snapshot.metrics.state != SPICA_RIDE_STOPPED)
                return false;
            view_state = SPICA_DASH_STOPPED;
        } else {
            if (snapshot.published ||
                (snapshot.metrics.state != SPICA_RIDE_RECORDING &&
                 snapshot.metrics.state != SPICA_RIDE_PAUSED))
                return false;
            view_state = snapshot.metrics.state == SPICA_RIDE_PAUSED ?
                         SPICA_DASH_PAUSED : SPICA_DASH_RECORDING;
        }
        if (snapshot.metrics.gps_fresh && !runtime->owner.ride.have_last_fix)
            return false;
        out->metrics_available = true;
        out->gps_fix_available = runtime->owner.ride.have_last_fix;
        out->gps_stale = out->gps_fix_available && !snapshot.metrics.gps_fresh;
        out->full_trip_metrics = snapshot.full_trip_metrics;
        out->current_speed_mps = snapshot.metrics.current_speed_mps;
        out->average_speed_mps = snapshot.metrics.average_speed_mps;
        out->max_speed_mps = snapshot.metrics.max_speed_mps;
        out->distance_m = snapshot.metrics.distance_m;
        out->elapsed_ms = snapshot.metrics.elapsed_ms;
        out->moving_ms = snapshot.metrics.moving_ms;
        break;
    case SPICA_RUNTIME_RECOVERED:
        view_state = SPICA_DASH_RECOVERED;
        break;
    case SPICA_RUNTIME_INTERRUPTED:
        view_state = SPICA_DASH_INTERRUPTED;
        break;
    case SPICA_RUNTIME_FAILED:
        view_state = SPICA_DASH_FAILED;
        break;
    default:
        return false;
    }
    out->state = view_state;
    if (power && power->available && !power->stale && power->percent <= 100u) {
        out->battery_percent_available = true;
        out->battery_percent = power->percent;
        out->charging = power->charging;
    }
    return true;
}
