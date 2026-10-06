#include "spica_nmea.h"

#include <assert.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    const uint8_t *data;
    size_t length;
    size_t offset;
    bool end_when_empty;
} replay_source_t;

typedef struct {
    uint64_t monotonic_ms;
    bool started;
} test_clock_t;

static spica_result_t replay_read_byte(void *ctx, uint8_t *byte)
{
    replay_source_t *source = ctx;
    if (source == NULL || byte == NULL) return SPICA_ERR_INVALID;
    if (source->offset >= source->length) return source->end_when_empty ? SPICA_ERR_END : SPICA_ERR_AGAIN;
    *byte = source->data[source->offset++];
    return SPICA_OK;
}

static spica_result_t clock_start(void *ctx)
{
    test_clock_t *clock = ctx;
    if (clock == NULL) return SPICA_ERR_INVALID;
    clock->started = true;
    return SPICA_OK;
}

static spica_result_t clock_stop(void *ctx)
{
    test_clock_t *clock = ctx;
    if (clock == NULL) return SPICA_ERR_INVALID;
    clock->started = false;
    return SPICA_OK;
}

static spica_result_t clock_monotonic(void *ctx, uint64_t *value)
{
    test_clock_t *clock = ctx;
    if (clock == NULL || value == NULL) return SPICA_ERR_INVALID;
    if (!clock->started) return SPICA_ERR_NOT_STARTED;
    *value = clock->monotonic_ms;
    return SPICA_OK;
}

static spica_result_t clock_unix(void *ctx, int64_t *value)
{
    (void)ctx;
    if (value == NULL) return SPICA_ERR_INVALID;
    *value = 0;
    return SPICA_OK;
}

static uint8_t *load_fixture(const char *path, size_t *length)
{
    FILE *file;
    long size;
    uint8_t *data;

    file = fopen(path, "rb");
    assert(file != NULL);
    assert(fseek(file, 0, SEEK_END) == 0);
    size = ftell(file);
    assert(size >= 0);
    assert(fseek(file, 0, SEEK_SET) == 0);
    data = malloc((size_t)size);
    assert(data != NULL);
    assert(fread(data, 1u, (size_t)size, file) == (size_t)size);
    fclose(file);
    *length = (size_t)size;
    return data;
}

static void assert_near(double actual, double expected, double tolerance)
{
    assert(fabs(actual - expected) <= tolerance);
}

static void test_replay_and_field_fusion(void)
{
    size_t length = 0u;
    uint8_t *fixture = load_fixture("tests/fixtures/ride.nmea", &length);
    replay_source_t source = {fixture, length, 0u, true};
    test_clock_t clock_ctx = {1000u, true};
    spica_clock_service_t clock = {&clock_ctx, clock_start, clock_stop, clock_monotonic, clock_unix};
    spica_nmea_gps_t gps;
    spica_gps_service_t service;
    spica_gps_fix_t fix;

    spica_nmea_gps_init(&gps, (spica_nmea_source_t){&source, replay_read_byte}, &clock, 2000u);
    spica_nmea_gps_bind(&gps, &service);
    assert(service.next_fix(service.ctx, &fix) == SPICA_ERR_NOT_STARTED);
    assert(service.start(service.ctx) == SPICA_OK);

    assert(service.next_fix(service.ctx, &fix) == SPICA_OK);
    assert(fix.valid && !fix.stale);
    assert_near(fix.latitude_deg, 48.1173, 0.000001);
    assert_near(fix.longitude_deg, 11.5166666667, 0.000001);
    assert_near(fix.speed_mps, 11.5235456, 0.0001);
    assert_near(fix.heading_deg, 84.4, 0.0001);
    assert(fix.utc_ms == 764426119000LL);

    clock_ctx.monotonic_ms = 1100u;
    assert(service.next_fix(service.ctx, &fix) == SPICA_OK);
    assert(fix.valid && fix.fix_quality == 1u);
    assert_near(fix.altitude_m, 545.4, 0.001);

    clock_ctx.monotonic_ms = 1200u;
    assert(service.next_fix(service.ctx, &fix) == SPICA_OK);
    assert(!fix.valid && !fix.stale);

    clock_ctx.monotonic_ms = 1300u;
    assert(service.next_fix(service.ctx, &fix) == SPICA_OK);
    assert(fix.valid && fix.fix_quality == 1u);
    assert_near(fix.latitude_deg, 48.1175, 0.000001);
    assert_near(fix.longitude_deg, 11.517, 0.000001);
    assert_near(fix.speed_mps, 5.14444, 0.0001);
    assert_near(fix.heading_deg, 90.0, 0.0001);
    assert(fix.utc_ms == 764426121500LL);

    clock_ctx.monotonic_ms = 1400u;
    assert(service.next_fix(service.ctx, &fix) == SPICA_OK);
    assert(fix.valid && fix.fix_quality == 2u);
    assert_near(fix.altitude_m, 546.2, 0.001);
    assert(service.next_fix(service.ctx, &fix) == SPICA_ERR_END);
    assert(service.stop(service.ctx) == SPICA_OK);
    free(fixture);
}

static void test_stale_transition(void)
{
    static const uint8_t sentence[] =
        "$GPRMC,123519.000,A,4807.038,N,01131.000,E,022.4,084.4,230394,,,A*62\r\n";
    replay_source_t source = {sentence, sizeof(sentence) - 1u, 0u, false};
    test_clock_t clock_ctx = {100u, true};
    spica_clock_service_t clock = {&clock_ctx, clock_start, clock_stop, clock_monotonic, clock_unix};
    spica_nmea_gps_t gps;
    spica_gps_service_t service;
    spica_gps_fix_t fix;

    spica_nmea_gps_init(&gps, (spica_nmea_source_t){&source, replay_read_byte}, &clock, 1000u);
    spica_nmea_gps_bind(&gps, &service);
    assert(service.start(service.ctx) == SPICA_OK);
    assert(service.next_fix(service.ctx, &fix) == SPICA_OK && fix.valid && !fix.stale);
    clock_ctx.monotonic_ms = 1000u;
    assert(service.next_fix(service.ctx, &fix) == SPICA_ERR_AGAIN);
    clock_ctx.monotonic_ms = 1101u;
    assert(service.next_fix(service.ctx, &fix) == SPICA_OK && fix.valid && fix.stale);
    assert(service.next_fix(service.ctx, &fix) == SPICA_ERR_AGAIN);
}

static void test_bad_checksum_and_overlong_frame(void)
{
    static const uint8_t bad_checksum[] =
        "$GPRMC,123519.000,A,4807.038,N,01131.000,E,022.4,084.4,230394,,,A*00\n";
    static uint8_t overlong[SPICA_NMEA_SENTENCE_CAPACITY + 8u];
    replay_source_t source;
    test_clock_t clock_ctx = {0u, true};
    spica_clock_service_t clock = {&clock_ctx, clock_start, clock_stop, clock_monotonic, clock_unix};
    spica_nmea_gps_t gps;
    spica_gps_service_t service;
    spica_gps_fix_t fix;

    source = (replay_source_t){bad_checksum, sizeof(bad_checksum) - 1u, 0u, true};
    spica_nmea_gps_init(&gps, (spica_nmea_source_t){&source, replay_read_byte}, &clock, 1000u);
    spica_nmea_gps_bind(&gps, &service);
    assert(service.start(service.ctx) == SPICA_OK);
    assert(service.next_fix(service.ctx, &fix) == SPICA_ERR_INVALID);

    memset(overlong, '1', sizeof(overlong));
    overlong[0] = '$';
    overlong[sizeof(overlong) - 1u] = '\n';
    source = (replay_source_t){overlong, sizeof(overlong), 0u, true};
    spica_nmea_gps_init(&gps, (spica_nmea_source_t){&source, replay_read_byte}, &clock, 1000u);
    spica_nmea_gps_bind(&gps, &service);
    assert(service.start(service.ctx) == SPICA_OK);
    assert(service.next_fix(service.ctx, &fix) == SPICA_ERR_INVALID);
}

int main(void)
{
    test_replay_and_field_fusion();
    test_stale_transition();
    test_bad_checksum_and_overlong_frame();
    puts("Spica NMEA GPS host tests: OK");
    return 0;
}
