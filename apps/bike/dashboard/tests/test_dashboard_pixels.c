#include "spica_dashboard.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>

static uint16_t framebuffer[320u * 480u];
static uint16_t at(unsigned x, unsigned y)
{
    return framebuffer[y * 320u + x];
}
static uint64_t hash_frame(void)
{
    uint64_t h = UINT64_C(14695981039346656037);
    size_t i;
    for (i = 0; i < 320u * 480u; ++i) {
        h = (h ^ (framebuffer[i] & 255u)) * UINT64_C(1099511628211);
        h = (h ^ (framebuffer[i] >> 8)) * UINT64_C(1099511628211);
    }
    return h;
}
int main(void)
{
    spica_canvas_t c;
    spica_dashboard_config_t config = spica_dashboard_default_config();
    spica_dashboard_data_t sample = {0};
    uint64_t normal_hash, sunlight_hash;
    assert(spica_canvas_bind(&c, framebuffer, 320u * 480u, 320u, 480u, 320u));
    sample.state = SPICA_DASH_RECORDING;
    sample.metrics_available = true;
    sample.gps_fix_available = true;
    sample.battery_percent_available = true;
    sample.battery_percent = 83u;
    sample.full_trip_metrics = true;
    sample.current_speed_mps = 7.0f;
    sample.average_speed_mps = 5.0f;
    sample.distance_m = 1234.0;
    sample.elapsed_ms = 55000u;
    sample.moving_ms = 49000u;
    assert(spica_dashboard_render(&c, &sample, &config));
    normal_hash = hash_frame();
    assert(normal_hash == UINT64_C(0x39b8415ffc06bbd4));
    assert(at(0, 0) == UINT16_C(0xffff));
    assert(at(0, 50) == UINT16_C(0x0821));
    assert(at(12, 216) == UINT16_C(0x2104));
    assert(at(300, 203) == UINT16_C(0x07e0));
    assert(at(0, 479) == UINT16_C(0x0821));
    config.sunlight_mode = true;
    assert(spica_dashboard_render(&c, &sample, &config));
    sunlight_hash = hash_frame();
    assert(sunlight_hash == UINT64_C(0x20a5eceff78b6a92));
    assert(sunlight_hash != normal_hash);
    assert(at(0, 0) == UINT16_C(0x0821));
    assert(at(0, 50) == UINT16_C(0xffff));
    assert(at(12, 216) == UINT16_C(0xffff));
    assert(at(300, 203) == UINT16_C(0x0821));
    printf("Spica dashboard 320x480 pixel fixture: PASS (normal=%016llx sunlight=%016llx)\n",
           (unsigned long long)normal_hash,
           (unsigned long long)sunlight_hash);
    return 0;
}
