#ifndef SPICA_NMEA_H
#define SPICA_NMEA_H

#include "spica_services.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define SPICA_NMEA_SENTENCE_CAPACITY 96u
#define SPICA_NMEA_DEFAULT_STALE_MS 5000u

typedef struct {
    void *ctx;
    spica_result_t (*read_byte)(void *ctx, uint8_t *byte);
} spica_nmea_source_t;

typedef struct {
    spica_nmea_source_t source;
    spica_clock_service_t *clock;
    uint32_t stale_after_ms;
    char sentence[SPICA_NMEA_SENTENCE_CAPACITY];
    size_t sentence_len;
    bool collecting;
    bool started;
    bool have_fix;
    bool have_position;
    bool have_rmc_status;
    bool rmc_active;
    bool have_gga_quality;
    bool have_date;
    bool stale_reported;
    unsigned int date_year;
    unsigned int date_month;
    unsigned int date_day;
    uint64_t last_update_monotonic_ms;
    spica_gps_fix_t fix;
} spica_nmea_gps_t;

void spica_nmea_gps_init(spica_nmea_gps_t *gps,
                         spica_nmea_source_t source,
                         spica_clock_service_t *clock,
                         uint32_t stale_after_ms);
void spica_nmea_gps_bind(spica_nmea_gps_t *gps, spica_gps_service_t *service);

#endif
