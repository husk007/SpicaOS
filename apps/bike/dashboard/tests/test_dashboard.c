#include "spica_dashboard.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static char labels[40][40];
static unsigned calls;
static unsigned rects;
static uint16_t canvas_pixels[320 * 480];

spica_frame_t spica_canvas_frame(const spica_canvas_t *c)
{
    spica_frame_t f = {NULL, 0, 0, 0, SPICA_PIXEL_RGB565};
    if (c && c->pixels && c->capacity_pixels >= (size_t)c->stride_pixels * c->height) {
        f.pixels = c->pixels;
        f.width = c->width;
        f.height = c->height;
        f.stride_bytes = 2u * c->stride_pixels;
    }
    return f;
}
void spica_canvas_rect(spica_canvas_t *c, int32_t x, int32_t y, int32_t w, int32_t h, uint16_t color)
{
    (void)c; (void)x; (void)y; (void)w; (void)h; (void)color;
    ++rects;
}
void spica_canvas_clear(spica_canvas_t *c, uint16_t color)
{
    (void)c; (void)color;
    ++rects;
}
size_t spica_canvas_text(spica_canvas_t *c, int32_t x, int32_t y,
                         const char *txt, size_t max_chars, uint8_t scale, uint16_t color)
{
    (void)c; (void)x; (void)y; (void)max_chars; (void)scale; (void)color;
    assert(calls < 40u);
    (void)snprintf(labels[calls++], sizeof(labels[0]), "%s", txt);
    return strlen(txt);
}
static bool has(const char *value)
{
    unsigned i;
    for (i = 0; i < calls; ++i) if (!strcmp(labels[i], value)) return true;
    return false;
}
static void reset(void)
{
    calls = 0; rects = 0;
}
int main(void)
{
    spica_canvas_t canvas = {canvas_pixels, 320u * 480u, 320u, 320u, 480u};
    spica_dashboard_config_t cfg = spica_dashboard_default_config();
    spica_dashboard_data_t s = {0};
    s.state = SPICA_DASH_RECORDING;
    s.metrics_available = true;
    s.gps_fix_available = true;
    s.full_trip_metrics = true;
    s.battery_percent_available = true;
    s.battery_percent = 75;
    s.current_speed_mps = 5.0f;
    s.average_speed_mps = 4.0f;
    s.distance_m = 12345.0;
    s.moving_ms = 3670000;
    assert(spica_dashboard_render(&canvas, &s, &cfg));
    assert(has("SPICABIKE") && has("GPS OK") && has("REC"));
    assert(has("18.0") && has("12.3") && has("1:01"));
    assert(has("TRIP KM") && has("TRIP METRICS") && has("BAT 75%"));
    assert(rects >= 5u);
    /* The low-battery threshold must be readable in monochrome as text. */
    reset();
    s.battery_percent = SPICA_DASHBOARD_LOW_BATTERY_PERCENT;
    assert(spica_dashboard_render(&canvas, &s, &cfg));
    assert(has("LOW BAT 15%") && !has("BAT 15%"));
    reset();
    s.charging = true;
    assert(spica_dashboard_render(&canvas, &s, &cfg));
    assert(has("BAT 15%") && has("CHG") && !has("LOW BAT 15%"));
    s.charging = false;
    s.battery_percent = 75u;
    reset();
    s.gps_stale = true;
    s.battery_percent = 250;
    s.full_trip_metrics = false;
    s.state = SPICA_DASH_PAUSED;
    cfg.sunlight_mode = true;
    assert(spica_dashboard_render(&canvas, &s, &cfg));
    assert(has("GPS STALE") && has("--.-") && has("BAT --"));
    assert(has("SESSION KM") && has("SESSION ONLY") && has("PAUSE"));
    reset();
    cfg.lower_field = SPICA_DASH_MAX_SPEED;
    s.gps_stale = false;
    s.max_speed_mps = NAN;
    assert(spica_dashboard_render(&canvas, &s, &cfg));
    assert(has("MAX KM/H") && has("--.-"));
    reset();
    cfg.upper_field = (spica_dash_field_t)99;
    assert(!spica_dashboard_render(&canvas, &s, &cfg));
    assert(calls == 0u && rects == 0u);
    cfg = spica_dashboard_default_config();
    canvas.width = 319;
    assert(!spica_dashboard_render(&canvas, &s, &cfg));
    canvas.width = 320;
    s.metrics_available = false;
    s.state = SPICA_DASH_RECOVERED;
    reset();
    assert(spica_dashboard_render(&canvas, &s, &cfg));
    assert(has("NO RIDE METRICS") && has("GPX RECOVERED") && has("SAVED"));
    assert(has("--.-") && has("--:--"));
    s.state = SPICA_DASH_INTERRUPTED;
    reset();
    assert(spica_dashboard_render(&canvas, &s, &cfg));
    assert(has("JOURNAL KEPT") && has("HALT") && has("NO RIDE METRICS"));
    s.state = SPICA_DASH_READY;
    reset();
    assert(spica_dashboard_render(&canvas, &s, &cfg));
    assert(has("READY") && has("NO RIDE METRICS"));
    s.state = SPICA_DASH_FAILED;
    reset();
    assert(spica_dashboard_render(&canvas, &s, &cfg));
    assert(has("CHECK RIDE FILES") && has("NO RIDE METRICS"));
    puts("Spica dashboard host contract fixture: PASS");
    return 0;
}
