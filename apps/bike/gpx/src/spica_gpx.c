#include "spica_gpx.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#define SPICA_GPX_MIN_UTC INT64_C(946684800000) /* 2000-01-01 */
#define SPICA_GPX_MAX_UTC INT64_C(4102444800000) /* 2100-01-01 */
#define SPICA_GPX_R 6371000.0

static spica_result_t literal(const char *value, char *out, size_t cap,
                              size_t *written)
{
    size_t len;
    /* Never expose the size of an earlier successful fragment on error. */
    if (written) *written = 0;
    if (!out || !written || cap == 0) return SPICA_ERR_INVALID;
    len = strlen(value);
    if (len >= cap) return SPICA_ERR_AGAIN;
    memcpy(out, value, len + 1);
    *written = len;
    return SPICA_OK;
}

spica_gpx_config_t spica_gpx_default_config(void)
{
    spica_gpx_config_t config = {1000u, 10000u, 40.0f};
    return config;
}

spica_result_t spica_gpx_init(spica_gpx_writer_t *writer,
                              const spica_gpx_config_t *config)
{
    spica_gpx_config_t checked;
    if (!writer || !config || config->max_gap_ms == 0u ||
        !isfinite(config->max_step_speed_mps) ||
        config->max_step_speed_mps <= 0.0f ||
        config->max_step_speed_mps > 100.0f)
        return SPICA_ERR_INVALID;
    /* The caller may reuse writer->config when resetting an existing writer.
     * Snapshot it before clearing the writer, or the reset zeroes its input. */
    checked = *config;
    memset(writer, 0, sizeof(*writer));
    writer->config = checked;
    return SPICA_OK;
}

spica_result_t spica_gpx_header(char *out, size_t cap, size_t *written)
{
    return literal("<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
                   "<gpx version=\"1.1\" creator=\"SpicaBike\" "
                   "xmlns=\"http://www.topografix.com/GPX/1/1\">\n"
                   "<trk><name>SpicaBike</name><trkseg>\n", out, cap, written);
}

spica_result_t spica_gpx_footer(char *out, size_t cap, size_t *written)
{
    return literal("</trkseg></trk></gpx>\n", out, cap, written);
}

void spica_gpx_break_segment(spica_gpx_writer_t *writer)
{
    if (writer && writer->have_point) writer->segment_break = true;
}

/* Converts UNIX days to UTC Gregorian date without 32-bit time_t/2038 limits. */
static void civil_from_days(int64_t days, int *year, unsigned *month,
                            unsigned *day)
{
    int64_t z = days + INT64_C(719468);
    int64_t era = (z >= 0 ? z : z - 146096) / 146097;
    unsigned doe = (unsigned)(z - era * 146097);
    unsigned yoe = (doe - doe / 1460u + doe / 36524u - doe / 146096u) / 365u;
    int y = (int)yoe + (int)era * 400;
    unsigned doy = doe - (365u * yoe + yoe / 4u - yoe / 100u);
    unsigned mp = (5u * doy + 2u) / 153u;
    *day = doy - (153u * mp + 2u) / 5u + 1u;
    *month = (unsigned)((int)mp + (mp < 10u ? 3 : -9));
    *year = y + (*month <= 2u);
}

static void coord(char *dest, size_t cap, double value)
{
    long long scaled = (long long)llround(value * 10000000.0);
    unsigned long long abs_scaled = scaled < 0 ? (unsigned long long)(-scaled)
                                                : (unsigned long long)scaled;
    (void)snprintf(dest, cap, "%s%llu.%07llu", scaled < 0 ? "-" : "",
                   abs_scaled / 10000000u, abs_scaled % 10000000u);
}

static double distance_m(double a_lat, double a_lon, double b_lat, double b_lon)
{
    double lat1 = a_lat * (3.14159265358979323846 / 180.0);
    double lat2 = b_lat * (3.14159265358979323846 / 180.0);
    double dlat = lat2 - lat1;
    double dlon = (b_lon - a_lon) * (3.14159265358979323846 / 180.0);
    double h = sin(dlat / 2.0) * sin(dlat / 2.0) +
               cos(lat1) * cos(lat2) * sin(dlon / 2.0) * sin(dlon / 2.0);
    if (h > 1.0) h = 1.0;
    return 2.0 * SPICA_GPX_R * atan2(sqrt(h), sqrt(1.0 - h));
}

spica_result_t spica_gpx_encode(spica_gpx_writer_t *writer,
                                const spica_gps_fix_t *fix, bool recording,
                                uint64_t now_ms, char *out, size_t cap,
                                size_t *written)
{
    char lat[24], lon[24], timebuf[80], elevation[48] = "", line[320];
    const char *split = "";
    int year, n;
    unsigned month, day;
    int64_t days, day_ms;
    int hour, minute, second, millis;
    uint64_t gap = 0;
    bool new_segment;
    /* An invalid caller argument must not retain a stale payload length. */
    if (written) *written = 0;
    if (!writer || !out || !written || cap == 0u) return SPICA_ERR_INVALID;
    if (!recording) {
        /* Pause events must be ordered against both fixes and pauses. */
        if ((writer->have_point && now_ms < writer->last_monotonic_ms) ||
            (writer->have_pause && now_ms < writer->last_pause_monotonic_ms))
            return SPICA_ERR_INVALID;
        /* Keep a timestamped pause even before the first recorded point:
         * a queued pre-pause GPS fix must not become the first track point. */
        writer->last_pause_monotonic_ms = now_ms;
        writer->have_pause = true;
        spica_gpx_break_segment(writer);
        return SPICA_ERR_AGAIN;
    }
    /* A delayed fix arriving after a pause cannot predate or coincide with
     * that pause, even when it follows the last accepted track point. */
    if (writer->have_pause && now_ms <= writer->last_pause_monotonic_ms)
        return SPICA_ERR_INVALID;
    if (!fix || !fix->valid || fix->stale ||
        !isfinite(fix->latitude_deg) || !isfinite(fix->longitude_deg) ||
        !isfinite(fix->speed_mps) || fix->speed_mps < 0.0f ||
        fix->speed_mps > writer->config.max_step_speed_mps ||
        fix->latitude_deg < -90.0 || fix->latitude_deg > 90.0 ||
        fix->longitude_deg < -180.0 || fix->longitude_deg > 180.0 ||
        fix->utc_ms < SPICA_GPX_MIN_UTC || fix->utc_ms >= SPICA_GPX_MAX_UTC)
        return SPICA_ERR_INVALID;
    if (writer->have_point) {
        if (now_ms <= writer->last_monotonic_ms || fix->utc_ms <= writer->last_utc_ms)
            return SPICA_ERR_INVALID;
        gap = now_ms - writer->last_monotonic_ms;
        if (gap < writer->config.min_sample_ms) return SPICA_ERR_AGAIN;
    }
    /* GNSS UTC may skip an interval even while the host monotonic clock
     * advances normally. Do not bridge that missing time in one track segment. */
    new_segment = writer->have_point &&
                  (writer->segment_break || gap > writer->config.max_gap_ms ||
                   fix->utc_ms - writer->last_utc_ms >
                       (int64_t)writer->config.max_gap_ms);
    if (writer->have_point && !new_segment) {
        /* A slow or repeated GNSS clock must not authorize a large jump
         * merely because the host monotonic clock advanced further. */
        uint64_t movement_ms = gap;
        uint64_t utc_gap_ms = (uint64_t)(fix->utc_ms - writer->last_utc_ms);
        if (utc_gap_ms < movement_ms) movement_ms = utc_gap_ms;
        if (distance_m(writer->last_latitude_deg, writer->last_longitude_deg,
                       fix->latitude_deg, fix->longitude_deg) >
            (double)writer->config.max_step_speed_mps *
                ((double)movement_ms / 1000.0))
            return SPICA_ERR_AGAIN;
    }
    if (writer->points == UINT32_MAX ||
        (new_segment && writer->segments == UINT32_MAX))
        return SPICA_ERR_INVALID;
    if (new_segment) split = "</trkseg>\n<trkseg>\n";
    coord(lat, sizeof(lat), fix->latitude_deg);
    coord(lon, sizeof(lon), fix->longitude_deg);
    days = fix->utc_ms / INT64_C(86400000);
    day_ms = fix->utc_ms % INT64_C(86400000);
    civil_from_days(days, &year, &month, &day);
    hour = (int)(day_ms / INT64_C(3600000));
    minute = (int)((day_ms / INT64_C(60000)) % 60);
    second = (int)((day_ms / INT64_C(1000)) % 60);
    millis = (int)(day_ms % INT64_C(1000));
    (void)snprintf(timebuf, sizeof(timebuf),
                   "%04d-%02u-%02uT%02d:%02d:%02d.%03dZ", year, month, day,
                   hour, minute, second, millis);
    if (fix->fix_quality != 0u && isfinite(fix->altitude_m) &&
        fix->altitude_m > -10000.0f &&
        fix->altitude_m < 100000.0f) {
        long altitude_dm = lroundf(fix->altitude_m * 10.0f);
        unsigned long abs_alt = (unsigned long)(altitude_dm < 0 ? -altitude_dm : altitude_dm);
        (void)snprintf(elevation, sizeof(elevation), "<ele>%s%lu.%01lu</ele>",
                       altitude_dm < 0 ? "-" : "", abs_alt / 10u, abs_alt % 10u);
    }
    n = snprintf(line, sizeof(line), "%s<trkpt lat=\"%s\" lon=\"%s\">%s"
                 "<time>%s</time></trkpt>\n", split, lat, lon, elevation, timebuf);
    if (n < 0 || (size_t)n >= sizeof(line)) return SPICA_ERR_INVALID;
    if ((size_t)n >= cap) return SPICA_ERR_AGAIN;
    memcpy(out, line, (size_t)n + 1u);
    *written = (size_t)n;
    writer->last_latitude_deg = fix->latitude_deg;
    writer->last_longitude_deg = fix->longitude_deg;
    writer->last_monotonic_ms = now_ms;
    writer->last_utc_ms = fix->utc_ms;
    writer->points++;
    if (!writer->have_point || new_segment) writer->segments++;
    writer->have_point = true;
    writer->segment_break = false;
    writer->have_pause = false;
    return SPICA_OK;
}
