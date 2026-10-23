#include "spica_ride.h"

#include <math.h>
#include <string.h>
#include <stdint.h>

#define SPICA_RIDE_EARTH_RADIUS_M 6371000.0
#define SPICA_RIDE_RADIANS (3.14159265358979323846 / 180.0)
#define SPICA_RIDE_MIN_STEP_M 2.0

static bool config_valid(const spica_ride_config_t *c)
{
    return c != NULL && isfinite(c->moving_speed_mps) &&
           isfinite(c->resume_speed_mps) && isfinite(c->max_step_speed_mps) &&
           c->moving_speed_mps >= 0.1f && c->resume_speed_mps > c->moving_speed_mps &&
           c->max_step_speed_mps >= c->resume_speed_mps &&
           c->max_step_speed_mps <= 100.0f && c->stale_after_ms >= 100u &&
           c->max_fix_gap_ms >= c->stale_after_ms && c->max_fix_gap_ms <= 600000u;
}

static uint64_t saturating_add(uint64_t a, uint64_t b)
{
    return UINT64_MAX - a < b ? UINT64_MAX : a + b;
}

static void refresh_average(spica_ride_t *ride)
{
    ride->metrics.average_speed_mps = ride->metrics.moving_ms == 0u ? 0.0f :
        (float)(ride->metrics.distance_m * 1000.0 / (double)ride->metrics.moving_ms);
}

static void invalidate_gps(spica_ride_t *ride)
{
    ride->metrics.gps_fresh = false;
    ride->metrics.current_speed_mps = 0.0f;
    ride->metrics.moving = false;
    ride->have_anchor = false;
    ride->low_candidate = false;
    ride->high_candidate = false;
}

static bool valid_fix(const spica_gps_fix_t *fix, const spica_ride_t *ride)
{
    return fix != NULL && fix->valid && !fix->stale &&
           isfinite(fix->latitude_deg) && isfinite(fix->longitude_deg) &&
           fix->latitude_deg >= -90.0 && fix->latitude_deg <= 90.0 &&
           fix->longitude_deg >= -180.0 && fix->longitude_deg <= 180.0 &&
           isfinite(fix->speed_mps) && fix->speed_mps >= 0.0f &&
           fix->speed_mps <= ride->config.max_step_speed_mps;
}

static double step_m(double lat_a, double lon_a, double lat_b, double lon_b)
{
    double dlat = (lat_b - lat_a) * SPICA_RIDE_RADIANS;
    double dlon = (lon_b - lon_a) * SPICA_RIDE_RADIANS;
    double s1 = sin(dlat * 0.5);
    double s2 = sin(dlon * 0.5);
    double a = s1 * s1 + cos(lat_a * SPICA_RIDE_RADIANS) *
               cos(lat_b * SPICA_RIDE_RADIANS) * s2 * s2;
    if (a > 1.0) a = 1.0;
    return 2.0 * SPICA_RIDE_EARTH_RADIUS_M * asin(sqrt(a));
}

spica_ride_config_t spica_ride_default_config(void)
{
    spica_ride_config_t c = {0.8f, 1.5f, 40.0f, 5000u, 2000u, 3000u, 10000u};
    return c;
}

spica_result_t spica_ride_init(spica_ride_t *ride, const spica_ride_config_t *config)
{
    if (ride == NULL || !config_valid(config)) return SPICA_ERR_INVALID;
    memset(ride, 0, sizeof(*ride));
    ride->config = *config;
    ride->metrics.state = SPICA_RIDE_IDLE;
    return SPICA_OK;
}

spica_result_t spica_ride_tick(spica_ride_t *ride, uint64_t now_ms)
{
    uint64_t from_ms;
    uint64_t credited_until;
    uint64_t expiration;
    uint64_t delta;

    if (ride == NULL) return SPICA_ERR_INVALID;
    if (!ride->clock_initialized) {
        ride->clock_initialized = true;
        ride->last_clock_ms = now_ms;
        return SPICA_OK;
    }
    if (now_ms < ride->last_clock_ms) return SPICA_ERR_INVALID;
    from_ms = ride->last_clock_ms;
    delta = now_ms - from_ms;
    ride->last_clock_ms = now_ms;
    if (ride->metrics.state != SPICA_RIDE_RECORDING && ride->metrics.state != SPICA_RIDE_PAUSED) {
        return SPICA_OK;
    }
    ride->metrics.elapsed_ms = saturating_add(ride->metrics.elapsed_ms, delta);
    if (ride->metrics.state == SPICA_RIDE_RECORDING && ride->metrics.moving &&
        ride->metrics.gps_fresh && ride->have_last_fix) {
        expiration = saturating_add(ride->last_fix_ms, ride->config.stale_after_ms);
        credited_until = now_ms < expiration ? now_ms : expiration;
        if (credited_until > from_ms) {
            ride->metrics.moving_ms = saturating_add(ride->metrics.moving_ms,
                                                     credited_until - from_ms);
        }
    }
    if (ride->have_last_fix && now_ms - ride->last_fix_ms > ride->config.stale_after_ms) {
        invalidate_gps(ride);
    }
    refresh_average(ride);
    return SPICA_OK;
}

spica_result_t spica_ride_prepare(spica_ride_t *ride, uint64_t now_ms)
{
    spica_result_t result;
    spica_ride_config_t c;
    if (ride == NULL) return SPICA_ERR_INVALID;
    if (ride->metrics.state != SPICA_RIDE_IDLE && ride->metrics.state != SPICA_RIDE_STOPPED)
        return SPICA_ERR_INVALID;
    c = ride->config;
    result = spica_ride_init(ride, &c);
    if (result != SPICA_OK) return result;
    ride->metrics.state = SPICA_RIDE_READY;
    return spica_ride_tick(ride, now_ms);
}

spica_result_t spica_ride_start(spica_ride_t *ride, uint64_t now_ms)
{
    if (ride == NULL || ride->metrics.state != SPICA_RIDE_READY) return SPICA_ERR_INVALID;
    if (spica_ride_tick(ride, now_ms) != SPICA_OK) return SPICA_ERR_INVALID;
    ride->metrics.state = SPICA_RIDE_RECORDING;
    return SPICA_OK;
}

spica_result_t spica_ride_pause(spica_ride_t *ride, uint64_t now_ms)
{
    if (ride == NULL || ride->metrics.state != SPICA_RIDE_RECORDING) return SPICA_ERR_INVALID;
    if (spica_ride_tick(ride, now_ms) != SPICA_OK) return SPICA_ERR_INVALID;
    ride->metrics.state = SPICA_RIDE_PAUSED;
    ride->metrics.auto_paused = false;
    ride->metrics.moving = false;
    ride->have_anchor = false;
    ride->low_candidate = false;
    ride->high_candidate = false;
    return SPICA_OK;
}

spica_result_t spica_ride_resume(spica_ride_t *ride, uint64_t now_ms)
{
    if (ride == NULL || ride->metrics.state != SPICA_RIDE_PAUSED) return SPICA_ERR_INVALID;
    if (spica_ride_tick(ride, now_ms) != SPICA_OK) return SPICA_ERR_INVALID;
    ride->metrics.state = SPICA_RIDE_RECORDING;
    ride->metrics.auto_paused = false;
    ride->metrics.moving = false;
    ride->have_anchor = false;
    ride->high_candidate = false;
    return SPICA_OK;
}

spica_result_t spica_ride_stop(spica_ride_t *ride, uint64_t now_ms)
{
    if (ride == NULL || (ride->metrics.state != SPICA_RIDE_RECORDING &&
                         ride->metrics.state != SPICA_RIDE_PAUSED)) return SPICA_ERR_INVALID;
    if (spica_ride_tick(ride, now_ms) != SPICA_OK) return SPICA_ERR_INVALID;
    ride->metrics.state = SPICA_RIDE_STOPPED;
    ride->metrics.moving = false;
    ride->metrics.current_speed_mps = 0.0f;
    ride->metrics.auto_paused = false;
    return SPICA_OK;
}

spica_result_t spica_ride_reset(spica_ride_t *ride, uint64_t now_ms)
{
    if (ride == NULL || (ride->metrics.state != SPICA_RIDE_READY &&
                         ride->metrics.state != SPICA_RIDE_STOPPED)) return SPICA_ERR_INVALID;
    if (spica_ride_tick(ride, now_ms) != SPICA_OK) return SPICA_ERR_INVALID;
    ride->metrics.state = SPICA_RIDE_IDLE;
    invalidate_gps(ride);
    return SPICA_OK;
}

spica_result_t spica_ride_on_fix(spica_ride_t *ride, const spica_gps_fix_t *fix,
                                 uint64_t now_ms)
{
    double step = 0.0;
    uint64_t gap = 0u;
    bool eligible_step = false;
    bool previously_recording;
    if (ride == NULL || fix == NULL) return SPICA_ERR_INVALID;
    if (spica_ride_tick(ride, now_ms) != SPICA_OK) return SPICA_ERR_INVALID;
    if (ride->metrics.state != SPICA_RIDE_RECORDING &&
        ride->metrics.state != SPICA_RIDE_PAUSED) return SPICA_ERR_NOT_STARTED;
    if (!valid_fix(fix, ride)) {
        invalidate_gps(ride);
        return SPICA_ERR_INVALID;
    }
    if (ride->have_last_fix && now_ms <= ride->last_fix_ms) return SPICA_ERR_INVALID;
    if (ride->have_last_fix) gap = now_ms - ride->last_fix_ms;
    previously_recording = ride->metrics.state == SPICA_RIDE_RECORDING;
    if (previously_recording && ride->have_anchor && ride->have_last_fix &&
        gap <= ride->config.max_fix_gap_ms &&
        ride->metrics.gps_fresh && fix->speed_mps >= ride->config.moving_speed_mps) {
        step = step_m(ride->anchor_lat_deg, ride->anchor_lon_deg,
                      fix->latitude_deg, fix->longitude_deg);
        eligible_step = step <= (double)ride->config.max_step_speed_mps *
                                ((double)gap / 1000.0);
        if (eligible_step && step >= SPICA_RIDE_MIN_STEP_M) {
            ride->metrics.distance_m += step;
        }
    }
    /* An impossible jump is not a trustworthy new anchor. */
    if (!previously_recording || !ride->have_anchor || eligible_step ||
        fix->speed_mps < ride->config.moving_speed_mps ||
        gap > ride->config.max_fix_gap_ms) {
        ride->anchor_lat_deg = fix->latitude_deg;
        ride->anchor_lon_deg = fix->longitude_deg;
        ride->have_anchor = true;
    }
    ride->last_fix_ms = now_ms;
    ride->have_last_fix = true;
    ride->metrics.gps_fresh = true;
    ride->metrics.current_speed_mps = fix->speed_mps;
    if (fix->speed_mps > ride->metrics.max_speed_mps && previously_recording)
        ride->metrics.max_speed_mps = fix->speed_mps;

    if (ride->config.auto_pause_after_ms != 0u && previously_recording) {
        if (fix->speed_mps < ride->config.moving_speed_mps) {
            if (!ride->low_candidate) {
                ride->low_candidate = true;
                ride->low_since_ms = now_ms;
            }
            if (now_ms - ride->low_since_ms >= ride->config.auto_pause_after_ms) {
                ride->metrics.state = SPICA_RIDE_PAUSED;
                ride->metrics.auto_paused = true;
                ride->have_anchor = false;
                ride->high_candidate = false;
            }
        } else {
            ride->low_candidate = false;
        }
    } else if (ride->metrics.state == SPICA_RIDE_PAUSED && ride->metrics.auto_paused) {
        if (fix->speed_mps >= ride->config.resume_speed_mps) {
            if (!ride->high_candidate) {
                ride->high_candidate = true;
                ride->high_since_ms = now_ms;
            }
            if (now_ms - ride->high_since_ms >= ride->config.auto_resume_after_ms) {
                ride->metrics.state = SPICA_RIDE_RECORDING;
                ride->metrics.auto_paused = false;
                ride->have_anchor = false;
                ride->low_candidate = false;
            }
        } else {
            ride->high_candidate = false;
        }
    }
    ride->metrics.moving = ride->metrics.state == SPICA_RIDE_RECORDING &&
                           fix->speed_mps >= ride->config.moving_speed_mps;
    refresh_average(ride);
    return SPICA_OK;
}

const spica_ride_metrics_t *spica_ride_metrics(const spica_ride_t *ride)
{
    return ride == NULL ? NULL : &ride->metrics;
}
