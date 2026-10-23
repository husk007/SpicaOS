#include "spica_ride.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static spica_gps_fix_t fix_at(double lat, double lon, float speed)
{
    spica_gps_fix_t f;
    memset(&f, 0, sizeof(f));
    f.valid = true;
    f.latitude_deg = lat;
    f.longitude_deg = lon;
    f.speed_mps = speed;
    return f;
}

static spica_ride_t new_ride(uint32_t pause_ms, uint32_t resume_ms)
{
    spica_ride_t ride;
    spica_ride_config_t c = spica_ride_default_config();
    c.auto_pause_after_ms = pause_ms;
    c.auto_resume_after_ms = resume_ms;
    c.stale_after_ms = 2000u;
    c.max_fix_gap_ms = 5000u;
    assert(spica_ride_init(&ride, &c) == SPICA_OK);
    return ride;
}

static void test_replay(void)
{
    spica_ride_t ride = new_ride(2000u, 1000u);
    FILE *fp = fopen("tests/fixtures/ride.replay", "r");
    char line[256];
    unsigned long long ms;
    int valid;
    int stale;
    float speed;
    double lat;
    double lon;
    char state[32];
    spica_ride_state_t expected;
    int rows = 0;

    assert(fp != NULL);
    assert(spica_ride_prepare(&ride, 0u) == SPICA_OK);
    assert(spica_ride_start(&ride, 0u) == SPICA_OK);
    while (fgets(line, sizeof(line), fp) != NULL) {
        spica_gps_fix_t fix;
        if (line[0] == '#') continue;
        assert(sscanf(line, "%llu %d %d %f %lf %lf %31s",
                      &ms, &valid, &stale, &speed, &lat, &lon, state) == 7);
        if (strcmp(state, "RECORDING") == 0) expected = SPICA_RIDE_RECORDING;
        else if (strcmp(state, "PAUSED") == 0) expected = SPICA_RIDE_PAUSED;
        else assert(0 && "unknown fixture state");
        fix = fix_at(lat, lon, speed);
        fix.valid = valid != 0;
        fix.stale = stale != 0;
        assert(spica_ride_on_fix(&ride, &fix, (uint64_t)ms) ==
               ((valid && !stale) ? SPICA_OK : SPICA_ERR_INVALID));
        assert(ride.metrics.state == expected);
        rows++;
    }
    fclose(fp);
    assert(rows == 11);
    assert(ride.metrics.distance_m > 9.0 && ride.metrics.distance_m < 11.0);
    assert(ride.metrics.moving_ms > 0u);
    assert(ride.metrics.moving_ms < ride.metrics.elapsed_ms);
    assert(ride.metrics.current_speed_mps == 5.0f);
    assert(ride.metrics.max_speed_mps == 5.0f);
    assert(ride.metrics.average_speed_mps > 0.0f);
    assert(spica_ride_stop(&ride, 12000u) == SPICA_OK);
    assert(ride.metrics.state == SPICA_RIDE_STOPPED);
    assert(ride.metrics.elapsed_ms == 12000u);
    assert(spica_ride_tick(&ride, 30000u) == SPICA_OK);
    assert(ride.metrics.elapsed_ms == 12000u);
    assert(spica_ride_prepare(&ride, 31000u) == SPICA_OK);
    assert(ride.metrics.distance_m == 0.0);
    assert(ride.metrics.elapsed_ms == 0u);
}

static void test_manual_states(void)
{
    spica_ride_t ride = new_ride(1000u, 1000u);
    spica_gps_fix_t f = fix_at(10.0, 20.0, 6.0f);
    assert(spica_ride_start(&ride, 0u) == SPICA_ERR_INVALID);
    assert(spica_ride_prepare(&ride, 100u) == SPICA_OK);
    assert(spica_ride_stop(&ride, 100u) == SPICA_ERR_INVALID);
    assert(spica_ride_start(&ride, 200u) == SPICA_OK);
    assert(spica_ride_on_fix(&ride, &f, 300u) == SPICA_OK);
    assert(spica_ride_pause(&ride, 400u) == SPICA_OK);
    assert(!ride.metrics.auto_paused);
    assert(spica_ride_on_fix(&ride, &f, 2000u) == SPICA_OK);
    assert(spica_ride_on_fix(&ride, &f, 3000u) == SPICA_OK);
    assert(ride.metrics.state == SPICA_RIDE_PAUSED); /* manual pause cannot auto-resume */
    assert(spica_ride_resume(&ride, 3500u) == SPICA_OK);
    assert(ride.metrics.state == SPICA_RIDE_RECORDING);
    assert(spica_ride_stop(&ride, 4000u) == SPICA_OK);
    assert(spica_ride_resume(&ride, 5000u) == SPICA_ERR_INVALID);
    assert(spica_ride_reset(&ride, 5000u) == SPICA_OK);
    assert(ride.metrics.state == SPICA_RIDE_IDLE);
}

static void test_stale_gap_jump_and_clock(void)
{
    spica_ride_t ride = new_ride(0u, 0u);
    spica_gps_fix_t f = fix_at(0.0, 0.0, 4.0f);
    uint64_t elapsed;
    assert(spica_ride_prepare(&ride, 0u) == SPICA_OK);
    assert(spica_ride_start(&ride, 0u) == SPICA_OK);
    assert(spica_ride_on_fix(&ride, &f, 1000u) == SPICA_OK);
    f.latitude_deg = 0.000045;
    assert(spica_ride_on_fix(&ride, &f, 2000u) == SPICA_OK);
    assert(ride.metrics.distance_m > 4.0 && ride.metrics.distance_m < 6.0);
    f.latitude_deg = 50.0; /* implausible teleport */
    assert(spica_ride_on_fix(&ride, &f, 3000u) == SPICA_OK);
    assert(ride.metrics.distance_m < 6.0);
    f.latitude_deg = 0.000090;
    assert(spica_ride_on_fix(&ride, &f, 4000u) == SPICA_OK);
    assert(ride.metrics.distance_m > 9.0 && ride.metrics.distance_m < 11.0);
    elapsed = ride.metrics.elapsed_ms;
    assert(spica_ride_tick(&ride, 3000u) == SPICA_ERR_INVALID);
    assert(ride.metrics.elapsed_ms == elapsed);
    assert(spica_ride_on_fix(&ride, &f, 4000u) == SPICA_ERR_INVALID); /* duplicate */
    assert(spica_ride_tick(&ride, 10000u) == SPICA_OK); /* stale */
    assert(!ride.metrics.gps_fresh);
    assert(!ride.metrics.moving);
    assert(ride.metrics.moving_ms <= 5000u); /* no phantom moving time */
    f.latitude_deg = 0.001;
    assert(spica_ride_on_fix(&ride, &f, 11000u) == SPICA_OK);
    assert(ride.metrics.distance_m < 11.0); /* no bridge over missing segment */
}

static void test_invalid_config_and_fixes(void)
{
    spica_ride_t ride;
    spica_ride_config_t c = spica_ride_default_config();
    spica_gps_fix_t f = fix_at(10.0, 10.0, 3.0f);
    c.resume_speed_mps = 0.1f;
    assert(spica_ride_init(&ride, &c) == SPICA_ERR_INVALID);
    c = spica_ride_default_config();
    assert(spica_ride_init(&ride, &c) == SPICA_OK);
    assert(spica_ride_prepare(&ride, 0u) == SPICA_OK);
    assert(spica_ride_start(&ride, 0u) == SPICA_OK);
    f.latitude_deg = NAN;
    assert(spica_ride_on_fix(&ride, &f, 1000u) == SPICA_ERR_INVALID);
    assert(!ride.metrics.gps_fresh);
    f.latitude_deg = 10.0;
    f.speed_mps = INFINITY;
    assert(spica_ride_on_fix(&ride, &f, 2000u) == SPICA_ERR_INVALID);
    assert(ride.metrics.distance_m == 0.0);
    f.speed_mps = 2.0f;
    assert(spica_ride_on_fix(&ride, &f, 3000u) == SPICA_OK);
    assert(ride.metrics.gps_fresh);
}

int main(void)
{
    test_replay();
    test_manual_states();
    test_stale_gap_jump_and_clock();
    test_invalid_config_and_fixes();
    puts("Spica ride host replay tests: OK");
    return 0;
}
