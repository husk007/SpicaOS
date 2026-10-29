#include "spica_dashboard.h"

#include <math.h>
#include <stdio.h>

#define DARK UINT16_C(0x0821)
#define LIGHT UINT16_C(0xffff)
#define PANEL UINT16_C(0x2104)
#define MUTED UINT16_C(0xbdf7)
#define GREEN UINT16_C(0x07e0)
#define AMBER UINT16_C(0xfd20)
#define RED UINT16_C(0xf800)

static bool field_valid(spica_dash_field_t f)
{
    return f >= SPICA_DASH_AVG_SPEED && f <= SPICA_DASH_ELAPSED_TIME;
}

static void label(spica_canvas_t *c, int32_t x, int32_t y,
                  const char *value, uint8_t scale, uint16_t color)
{
    (void)spica_canvas_text(c, x, y, value, 24u, scale, color);
}

/* m/s -> 0.1 km/h, without locale-dependent printf float formatting.
 * Reject nonfinite/negative and impossible values before integer casting. */
static bool speed_tenths(float mps, unsigned *tenths)
{
    if (!isfinite(mps) || mps < 0.0f || mps > 100.0f) return false;
    *tenths = (unsigned)floor((double)mps * 36.0 + 0.5);
    return true;
}

static void fmt_speed(float mps, char out[24])
{
    unsigned v;
    if (!speed_tenths(mps, &v)) {
        (void)snprintf(out, 24, "--.-");
        return;
    }
    (void)snprintf(out, 24, "%u.%u", v / 10u, v % 10u);
}

static void fmt_distance(double meters, char out[24])
{
    unsigned long v;
    if (!isfinite(meters) || meters < 0.0 || meters > 9999999.0) {
        (void)snprintf(out, 24, "--.-");
        return;
    }
    v = (unsigned long)floor(meters / 100.0 + 0.5);
    (void)snprintf(out, 24, "%lu.%lu", v / 10ul, v % 10ul);
}

static void fmt_time(uint64_t ms, char out[24])
{
    uint64_t minutes = ms / UINT64_C(60000);
    if (minutes / UINT64_C(60) > UINT64_C(999)) {
        (void)snprintf(out, 24, "999+");
        return;
    }
    (void)snprintf(out, 24, "%u:%02u", (unsigned)(minutes / 60u),
                   (unsigned)(minutes % 60u));
}

static const char *state_label(spica_dash_state_t state)
{
    switch (state) {
    case SPICA_DASH_READY: return "READY";
    case SPICA_DASH_RECORDING: return "REC";
    case SPICA_DASH_PAUSED: return "PAUSE";
    case SPICA_DASH_STOPPED: return "STOP";
    case SPICA_DASH_FAILED: return "ERROR";
    case SPICA_DASH_RECOVERED: return "SAVED";
    case SPICA_DASH_INTERRUPTED: return "HALT";
    default: return "INVALID";
    }
}

static void draw_metric(spica_canvas_t *c, int top, spica_dash_field_t field,
                        const spica_dashboard_data_t *data, bool sunlight,
                        uint16_t fg, uint16_t accent)
{
    char value[24];
    const char *title;
    uint16_t background = sunlight ? LIGHT : PANEL;
    spica_canvas_rect(c, 12, top, 296, 82, background);
    switch (field) {
    case SPICA_DASH_AVG_SPEED:
        title = "AVG KM/H";
        fmt_speed(data->average_speed_mps, value);
        break;
    case SPICA_DASH_DISTANCE:
        title = data->full_trip_metrics ? "TRIP KM" : "SESSION KM";
        fmt_distance(data->distance_m, value);
        break;
    case SPICA_DASH_MOVING_TIME:
        title = "MOVING H:MM";
        fmt_time(data->moving_ms, value);
        break;
    case SPICA_DASH_MAX_SPEED:
        title = "MAX KM/H";
        fmt_speed(data->max_speed_mps, value);
        break;
    case SPICA_DASH_ELAPSED_TIME:
        title = "ELAPSED H:MM";
        fmt_time(data->elapsed_ms, value);
        break;
    default:
        return; /* Validated before drawing. */
    }
    if (!data->metrics_available)
        (void)snprintf(value, sizeof(value), "%s",
                       field == SPICA_DASH_MOVING_TIME ||
                       field == SPICA_DASH_ELAPSED_TIME ? "--:--" : "--.-");
    label(c, 22, top + 8, title, 2u, accent);
    label(c, 22, top + 35, value, 3u, fg);
}

spica_dashboard_config_t spica_dashboard_default_config(void)
{
    spica_dashboard_config_t cfg = {
        SPICA_DASH_DISTANCE, SPICA_DASH_MOVING_TIME, false
    };
    return cfg;
}

bool spica_dashboard_render(spica_canvas_t *canvas,
                            const spica_dashboard_data_t *data,
                            const spica_dashboard_config_t *cfg)
{
    spica_frame_t frame;
    char speed[24];
    char battery[24];
    uint16_t background, foreground, accent, warning;
    bool low_battery;
    if (!canvas || !data || !cfg || !field_valid(cfg->upper_field) ||
        !field_valid(cfg->lower_field) ||
        data->state < SPICA_DASH_READY || data->state > SPICA_DASH_INTERRUPTED)
        return false;
    frame = spica_canvas_frame(canvas);
    if (!frame.pixels || frame.width != 320u || frame.height != 480u ||
        frame.format != SPICA_PIXEL_RGB565 || frame.stride_bytes < 640u)
        return false;
    background = cfg->sunlight_mode ? LIGHT : DARK;
    foreground = cfg->sunlight_mode ? DARK : LIGHT;
    accent = cfg->sunlight_mode ? DARK : GREEN;
    warning = cfg->sunlight_mode ? DARK : AMBER;
    spica_canvas_clear(canvas, background);
    spica_canvas_rect(canvas, 0, 0, 320, 50, foreground);
    label(canvas, 12, 13, "SPICABIKE", 2u, background);
    label(canvas, 230, 17, state_label(data->state), 1u, background);
    label(canvas, 14, 63,
          !data->gps_fix_available ? "GPS NO FIX" :
          data->gps_stale ? "GPS STALE" : "GPS OK", 2u,
          data->gps_fix_available && !data->gps_stale ? accent : warning);
    low_battery = data->battery_percent_available &&
                  data->battery_percent <= SPICA_DASHBOARD_LOW_BATTERY_PERCENT &&
                  !data->charging;
    if (!data->battery_percent_available || data->battery_percent > 100u)
        (void)snprintf(battery, sizeof(battery), "BAT --");
    else if (low_battery)
        (void)snprintf(battery, sizeof(battery), "LOW BAT %u%%",
                       (unsigned)data->battery_percent);
    else
        (void)snprintf(battery, sizeof(battery), "BAT %u%%",
                       (unsigned)data->battery_percent);
    label(canvas, 224, 87, battery, 1u, low_battery ? warning : foreground);
    if (data->charging) label(canvas, 224, 102, "CHG", 1u, foreground);
    label(canvas, 14, 111, "SPEED", 2u, accent);
    if (data->metrics_available && data->gps_fix_available && !data->gps_stale)
        fmt_speed(data->current_speed_mps, speed);
    else
        (void)snprintf(speed, sizeof(speed), "--.-");
    label(canvas, 22, 143, speed, 4u, foreground);
    label(canvas, 215, 166, "KM/H", 2u, foreground);
    spica_canvas_rect(canvas, 12, 203, 296, 3, accent);
    draw_metric(canvas, 216, cfg->upper_field, data,
                cfg->sunlight_mode, foreground, accent);
    draw_metric(canvas, 306, cfg->lower_field, data,
                cfg->sunlight_mode, foreground, accent);
    label(canvas, 15, 411, !data->metrics_available ? "NO RIDE METRICS" :
          (data->full_trip_metrics ? "TRIP METRICS" : "SESSION ONLY"), 2u,
          data->metrics_available && data->full_trip_metrics ? foreground : warning);
    label(canvas, 15, 454,
          data->state == SPICA_DASH_FAILED ? "CHECK RIDE FILES" :
          data->state == SPICA_DASH_RECOVERED ? "GPX RECOVERED" :
          data->state == SPICA_DASH_INTERRUPTED ? "JOURNAL KEPT" :
          data->state == SPICA_DASH_STOPPED ? "RIDE SAVED" :
          "OFFLINE RIDE DATA", 1u,
          data->state == SPICA_DASH_FAILED ? (cfg->sunlight_mode ? DARK : RED) :
                                            foreground);
    return true;
}
