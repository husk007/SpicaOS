#include "spica_nmea.h"

#include <ctype.h>
#include <float.h>
#include <stdlib.h>
#include <string.h>

#define SPICA_NMEA_MAX_FIELDS 20u
#define SPICA_NMEA_SCAN_LIMIT (SPICA_NMEA_SENTENCE_CAPACITY * 4u)
#define KNOT_TO_MPS 0.514444f

typedef enum {
    NMEA_SENTENCE_UNSUPPORTED = 0,
    NMEA_SENTENCE_UPDATED,
    NMEA_SENTENCE_INVALID
} nmea_sentence_result_t;

static int hex_value(char c)
{
    if (c >= '0' && c <= '9') return c - '0';
    c = (char)toupper((unsigned char)c);
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

static bool parse_checksum(const char *sentence, char *payload, size_t payload_capacity)
{
    const char *star;
    size_t payload_len;
    unsigned int checksum = 0u;
    size_t i;
    int hi;
    int lo;

    if (sentence == NULL || payload == NULL || payload_capacity == 0u || sentence[0] != '$') {
        return false;
    }
    star = strchr(sentence, '*');
    if (star == NULL || star[1] == '\0' || star[2] == '\0' || star[3] != '\0') {
        return false;
    }
    payload_len = (size_t)(star - sentence - 1);
    if (payload_len == 0u || payload_len + 1u > payload_capacity) {
        return false;
    }
    hi = hex_value(star[1]);
    lo = hex_value(star[2]);
    if (hi < 0 || lo < 0) {
        return false;
    }
    for (i = 1u; sentence + i < star; i++) {
        checksum ^= (unsigned int)(unsigned char)sentence[i];
    }
    if (checksum != (unsigned int)((hi << 4) | lo)) {
        return false;
    }
    memcpy(payload, sentence + 1, payload_len);
    payload[payload_len] = '\0';
    return true;
}

static size_t split_fields(char *payload, char **fields, size_t capacity)
{
    size_t count = 0u;
    char *cursor = payload;

    if (payload == NULL || fields == NULL || capacity == 0u) return 0u;
    fields[count++] = cursor;
    while (*cursor != '\0' && count < capacity) {
        if (*cursor == ',') {
            *cursor = '\0';
            fields[count++] = cursor + 1;
        }
        cursor++;
    }
    return count;
}

static bool sentence_kind(const char *field, const char *kind)
{
    size_t len;
    if (field == NULL || kind == NULL) return false;
    len = strlen(field);
    return len == 5u && strcmp(field + 2, kind) == 0;
}

static bool parse_unsigned(const char *text, unsigned int *value)
{
    char *end = NULL;
    unsigned long parsed;
    if (text == NULL || *text == '\0' || value == NULL) return false;
    parsed = strtoul(text, &end, 10);
    if (end == NULL || *end != '\0') return false;
    *value = (unsigned int)parsed;
    return true;
}

static bool parse_double_field(const char *text, double *value)
{
    char *end = NULL;
    double parsed;
    if (text == NULL || *text == '\0' || value == NULL) return false;
    parsed = strtod(text, &end);
    if (end == NULL || *end != '\0' || parsed != parsed || parsed > DBL_MAX || parsed < -DBL_MAX) return false;
    *value = parsed;
    return true;
}

static bool parse_coordinate(const char *value_text, const char *hemisphere,
                             bool latitude, double *degrees_out)
{
    double raw;
    unsigned int degrees;
    double minutes;
    double value;
    char hemi;

    if (!parse_double_field(value_text, &raw) || hemisphere == NULL || hemisphere[0] == '\0' ||
        hemisphere[1] != '\0' || degrees_out == NULL || raw < 0.0 || raw > 18060.0) {
        return false;
    }
    degrees = (unsigned int)(raw / 100.0);
    minutes = raw - (double)degrees * 100.0;
    if (minutes < 0.0 || minutes >= 60.0) return false;
    value = (double)degrees + minutes / 60.0;
    hemi = hemisphere[0];
    if (latitude) {
        if (degrees > 90u || (degrees == 90u && minutes != 0.0)) return false;
        if (hemi == 'S') value = -value;
        else if (hemi != 'N') return false;
    } else {
        if (degrees > 180u || (degrees == 180u && minutes != 0.0)) return false;
        if (hemi == 'W') value = -value;
        else if (hemi != 'E') return false;
    }
    *degrees_out = value;
    return true;
}

static bool leap_year(unsigned int year)
{
    return (year % 4u == 0u && year % 100u != 0u) || year % 400u == 0u;
}

static unsigned int days_in_month(unsigned int year, unsigned int month)
{
    static const unsigned int days[] = {31u, 28u, 31u, 30u, 31u, 30u,
                                        31u, 31u, 30u, 31u, 30u, 31u};
    if (month < 1u || month > 12u) return 0u;
    if (month == 2u && leap_year(year)) return 29u;
    return days[month - 1u];
}

static int64_t days_before_year(unsigned int year)
{
    unsigned int y = year - 1u;
    unsigned int base = 1969u;
    unsigned int leap_to_y = y / 4u - y / 100u + y / 400u;
    unsigned int leap_to_base = base / 4u - base / 100u + base / 400u;
    return (int64_t)(year - 1970u) * 365LL + (int64_t)(leap_to_y - leap_to_base);
}

static bool utc_ms_from_fields(const char *time_text,
                               unsigned int year, unsigned int month, unsigned int day,
                               int64_t *utc_ms)
{
    unsigned int hour;
    unsigned int minute;
    unsigned int second;
    unsigned int millis = 0u;
    size_t len;
    size_t i;
    int64_t days;
    double seconds_value;

    if (time_text == NULL || utc_ms == NULL || year < 1970u || month < 1u || month > 12u ||
        day < 1u || day > days_in_month(year, month)) {
        return false;
    }
    len = strlen(time_text);
    if (len < 6u || !isdigit((unsigned char)time_text[0]) || !isdigit((unsigned char)time_text[1]) ||
        !isdigit((unsigned char)time_text[2]) || !isdigit((unsigned char)time_text[3]) ||
        !isdigit((unsigned char)time_text[4]) || !isdigit((unsigned char)time_text[5])) {
        return false;
    }
    hour = (unsigned int)(time_text[0] - '0') * 10u + (unsigned int)(time_text[1] - '0');
    minute = (unsigned int)(time_text[2] - '0') * 10u + (unsigned int)(time_text[3] - '0');
    if (!parse_double_field(time_text + 4, &seconds_value)) return false;
    second = (unsigned int)seconds_value;
    if (hour > 23u || minute > 59u || second > 60u || seconds_value < 0.0 || seconds_value >= 61.0) {
        return false;
    }
    if (seconds_value > (double)second) {
        double fraction = seconds_value - (double)second;
        millis = (unsigned int)(fraction * 1000.0 + 0.5);
        if (millis >= 1000u) {
            millis = 999u;
        }
    }
    for (i = 1u, days = days_before_year(year); i < month; i++) {
        days += (int64_t)days_in_month(year, (unsigned int)i);
    }
    days += (int64_t)(day - 1u);
    *utc_ms = (((days * 24LL + (int64_t)hour) * 60LL + (int64_t)minute) * 60LL +
               (int64_t)second) * 1000LL + (int64_t)millis;
    return true;
}

static bool parse_date(const char *text, unsigned int *year, unsigned int *month, unsigned int *day)
{
    unsigned int yy;
    if (text == NULL || strlen(text) != 6u || year == NULL || month == NULL || day == NULL) return false;
    if (!isdigit((unsigned char)text[0]) || !isdigit((unsigned char)text[1]) ||
        !isdigit((unsigned char)text[2]) || !isdigit((unsigned char)text[3]) ||
        !isdigit((unsigned char)text[4]) || !isdigit((unsigned char)text[5])) return false;
    *day = (unsigned int)(text[0] - '0') * 10u + (unsigned int)(text[1] - '0');
    *month = (unsigned int)(text[2] - '0') * 10u + (unsigned int)(text[3] - '0');
    yy = (unsigned int)(text[4] - '0') * 10u + (unsigned int)(text[5] - '0');
    *year = yy >= 80u ? 1900u + yy : 2000u + yy;
    return *month >= 1u && *month <= 12u && *day >= 1u && *day <= days_in_month(*year, *month);
}

static void refresh_validity(spica_nmea_gps_t *gps)
{
    bool valid = gps->have_position;
    if (gps->have_rmc_status) valid = valid && gps->rmc_active;
    if (gps->have_gga_quality) valid = valid && gps->fix.fix_quality > 0u;
    gps->fix.valid = valid;
}

static nmea_sentence_result_t parse_rmc(spica_nmea_gps_t *gps, char **fields, size_t count,
                                        uint64_t monotonic_ms)
{
    double latitude;
    double longitude;
    double speed_knots = 0.0;
    double heading = 0.0;
    int64_t utc_ms;
    unsigned int year;
    unsigned int month;
    unsigned int day;
    bool active;

    if (count < 10u || strlen(fields[2]) != 1u || (fields[2][0] != 'A' && fields[2][0] != 'V')) {
        return NMEA_SENTENCE_INVALID;
    }
    active = fields[2][0] == 'A';
    if (!parse_date(fields[9], &year, &month, &day) ||
        !utc_ms_from_fields(fields[1], year, month, day, &utc_ms)) {
        return NMEA_SENTENCE_INVALID;
    }
    if (active) {
        if (!parse_coordinate(fields[3], fields[4], true, &latitude) ||
            !parse_coordinate(fields[5], fields[6], false, &longitude)) {
            return NMEA_SENTENCE_INVALID;
        }
        if (*fields[7] != '\0' && !parse_double_field(fields[7], &speed_knots)) return NMEA_SENTENCE_INVALID;
        if (*fields[8] != '\0' && !parse_double_field(fields[8], &heading)) return NMEA_SENTENCE_INVALID;
        if (speed_knots < 0.0 || heading < 0.0 || heading > 360.0) return NMEA_SENTENCE_INVALID;
        gps->fix.latitude_deg = latitude;
        gps->fix.longitude_deg = longitude;
        gps->fix.speed_mps = (float)speed_knots * KNOT_TO_MPS;
        gps->fix.heading_deg = (float)heading;
        gps->have_position = true;
    }
    gps->have_date = true;
    gps->date_year = year;
    gps->date_month = month;
    gps->date_day = day;
    gps->fix.utc_ms = utc_ms;
    gps->have_rmc_status = true;
    gps->rmc_active = active;
    gps->fix.stale = false;
    gps->have_fix = true;
    gps->stale_reported = false;
    gps->last_update_monotonic_ms = monotonic_ms;
    refresh_validity(gps);
    return NMEA_SENTENCE_UPDATED;
}

static nmea_sentence_result_t parse_gga(spica_nmea_gps_t *gps, char **fields, size_t count,
                                        uint64_t monotonic_ms)
{
    unsigned int quality;
    double latitude;
    double longitude;
    double altitude;
    int64_t utc_ms;

    if (count < 11u || !parse_unsigned(fields[6], &quality) || quality > 8u) {
        return NMEA_SENTENCE_INVALID;
    }
    gps->have_gga_quality = true;
    gps->fix.fix_quality = (uint8_t)quality;
    if (quality > 0u) {
        if (!parse_coordinate(fields[2], fields[3], true, &latitude) ||
            !parse_coordinate(fields[4], fields[5], false, &longitude) ||
            !parse_double_field(fields[9], &altitude) || strcmp(fields[10], "M") != 0) {
            return NMEA_SENTENCE_INVALID;
        }
        gps->fix.latitude_deg = latitude;
        gps->fix.longitude_deg = longitude;
        gps->fix.altitude_m = (float)altitude;
        gps->have_position = true;
    }
    if (gps->have_date && utc_ms_from_fields(fields[1], gps->date_year, gps->date_month,
                                             gps->date_day, &utc_ms)) {
        gps->fix.utc_ms = utc_ms;
    }
    gps->fix.stale = false;
    gps->have_fix = true;
    gps->stale_reported = false;
    gps->last_update_monotonic_ms = monotonic_ms;
    refresh_validity(gps);
    return NMEA_SENTENCE_UPDATED;
}

static nmea_sentence_result_t parse_sentence(spica_nmea_gps_t *gps, const char *sentence,
                                             uint64_t monotonic_ms)
{
    char payload[SPICA_NMEA_SENTENCE_CAPACITY];
    char *fields[SPICA_NMEA_MAX_FIELDS];
    size_t count;

    if (!parse_checksum(sentence, payload, sizeof(payload))) return NMEA_SENTENCE_INVALID;
    count = split_fields(payload, fields, SPICA_NMEA_MAX_FIELDS);
    if (count == 0u) return NMEA_SENTENCE_INVALID;
    if (sentence_kind(fields[0], "RMC")) return parse_rmc(gps, fields, count, monotonic_ms);
    if (sentence_kind(fields[0], "GGA")) return parse_gga(gps, fields, count, monotonic_ms);
    return NMEA_SENTENCE_UNSUPPORTED;
}

static spica_result_t gps_start(void *ctx)
{
    spica_nmea_gps_t *gps = ctx;
    if (gps == NULL || gps->source.read_byte == NULL || gps->clock == NULL ||
        gps->clock->ctx == NULL || gps->clock->monotonic_ms == NULL) {
        return SPICA_ERR_INVALID;
    }
    gps->started = true;
    gps->sentence_len = 0u;
    gps->collecting = false;
    gps->have_fix = false;
    gps->have_position = false;
    gps->have_rmc_status = false;
    gps->rmc_active = false;
    gps->have_gga_quality = false;
    gps->have_date = false;
    gps->stale_reported = false;
    gps->last_update_monotonic_ms = 0u;
    memset(&gps->fix, 0, sizeof(gps->fix));
    return SPICA_OK;
}

static spica_result_t gps_stop(void *ctx)
{
    spica_nmea_gps_t *gps = ctx;
    if (gps == NULL) return SPICA_ERR_INVALID;
    gps->started = false;
    gps->collecting = false;
    gps->sentence_len = 0u;
    return SPICA_OK;
}

static spica_result_t current_time(spica_nmea_gps_t *gps, uint64_t *now_ms)
{
    if (gps == NULL || now_ms == NULL || gps->clock == NULL || gps->clock->monotonic_ms == NULL) {
        return SPICA_ERR_INVALID;
    }
    return gps->clock->monotonic_ms(gps->clock->ctx, now_ms);
}

static spica_result_t maybe_report_stale(spica_nmea_gps_t *gps, uint64_t now_ms, spica_gps_fix_t *fix)
{
    uint64_t age;
    if (!gps->have_fix || gps->stale_reported) return SPICA_ERR_AGAIN;
    age = now_ms >= gps->last_update_monotonic_ms ? now_ms - gps->last_update_monotonic_ms : 0u;
    if (age <= (uint64_t)gps->stale_after_ms) return SPICA_ERR_AGAIN;
    gps->fix.stale = true;
    gps->stale_reported = true;
    *fix = gps->fix;
    return SPICA_OK;
}

static spica_result_t gps_next_fix(void *ctx, spica_gps_fix_t *fix)
{
    spica_nmea_gps_t *gps = ctx;
    uint64_t now_ms;
    size_t scanned;
    spica_result_t result;

    if (gps == NULL || fix == NULL) return SPICA_ERR_INVALID;
    if (!gps->started) return SPICA_ERR_NOT_STARTED;
    result = current_time(gps, &now_ms);
    if (result != SPICA_OK) return result;

    for (scanned = 0u; scanned < SPICA_NMEA_SCAN_LIMIT; scanned++) {
        uint8_t byte = 0u;
        nmea_sentence_result_t parsed;
        result = gps->source.read_byte(gps->source.ctx, &byte);
        if (result != SPICA_OK) {
            if (result == SPICA_ERR_AGAIN || result == SPICA_ERR_END) {
                spica_result_t stale_result = maybe_report_stale(gps, now_ms, fix);
                if (stale_result == SPICA_OK) return stale_result;
            }
            return result;
        }
        if (byte == '$') {
            gps->collecting = true;
            gps->sentence_len = 0u;
            gps->sentence[gps->sentence_len++] = '$';
            continue;
        }
        if (!gps->collecting) continue;
        if (byte == '\r') continue;
        if (byte == '\n') {
            gps->sentence[gps->sentence_len] = '\0';
            gps->collecting = false;
            gps->sentence_len = 0u;
            parsed = parse_sentence(gps, gps->sentence, now_ms);
            if (parsed == NMEA_SENTENCE_UPDATED) {
                *fix = gps->fix;
                return SPICA_OK;
            }
            if (parsed == NMEA_SENTENCE_INVALID) return SPICA_ERR_INVALID;
            continue;
        }
        if (gps->sentence_len + 1u >= sizeof(gps->sentence)) {
            gps->collecting = false;
            gps->sentence_len = 0u;
            return SPICA_ERR_INVALID;
        }
        gps->sentence[gps->sentence_len++] = (char)byte;
    }
    result = maybe_report_stale(gps, now_ms, fix);
    return result == SPICA_OK ? SPICA_OK : SPICA_ERR_AGAIN;
}

void spica_nmea_gps_init(spica_nmea_gps_t *gps,
                         spica_nmea_source_t source,
                         spica_clock_service_t *clock,
                         uint32_t stale_after_ms)
{
    if (gps == NULL) return;
    memset(gps, 0, sizeof(*gps));
    gps->source = source;
    gps->clock = clock;
    gps->stale_after_ms = stale_after_ms == 0u ? SPICA_NMEA_DEFAULT_STALE_MS : stale_after_ms;
}

void spica_nmea_gps_bind(spica_nmea_gps_t *gps, spica_gps_service_t *service)
{
    if (gps == NULL || service == NULL) return;
    service->ctx = gps;
    service->start = gps_start;
    service->stop = gps_stop;
    service->next_fix = gps_next_fix;
}
