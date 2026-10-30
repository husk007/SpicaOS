#ifndef SPICA_GPX_H
#define SPICA_GPX_H

#include "spica_services.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* WP-1-02 codec: bounded, allocation-free GPX 1.1 output. No storage I/O. */
typedef struct {
    uint32_t min_sample_ms;     /* Zero means no sampling throttle. */
    uint32_t max_gap_ms;        /* Monotonic or GPS UTC gap starts a new segment. */
    float max_step_speed_mps;   /* Discard physically impossible jumps. */
} spica_gpx_config_t;

typedef struct {
    spica_gpx_config_t config;
    uint64_t last_monotonic_ms;
    int64_t last_utc_ms;
    double last_latitude_deg;
    double last_longitude_deg;
    uint32_t points;
    uint32_t segments;
    bool have_point;
    bool segment_break;
} spica_gpx_writer_t;

spica_gpx_config_t spica_gpx_default_config(void);
spica_result_t spica_gpx_init(spica_gpx_writer_t *writer,
                              const spica_gpx_config_t *config);
/* Header/footer must be emitted exactly once by the owning persistence layer.
 * All functions accepting written set *written=0 on failure when non-NULL;
 * rejected output must never be treated as a GPX fragment. */
spica_result_t spica_gpx_header(char *out, size_t cap, size_t *written);
spica_result_t spica_gpx_footer(char *out, size_t cap, size_t *written);
/* Call on explicit manual/automatic pause; the next point starts a segment. */
void spica_gpx_break_segment(spica_gpx_writer_t *writer);
/* Called only after the ride engine has processed this fix. Not-recording
 * marks a segment break unless its clock precedes the last accepted point;
 * such a delayed pause is INVALID and does not change the segment state.
 * Rejected samples produce no bytes and do not change the accepted anchor.
 * AGAIN = filtered sample, INVALID = bad arguments, malformed fix or time
 * rollback; buffer errors are AGAIN. On a continuous segment, movement
 * plausibility uses the shorter of positive monotonic and GNSS UTC intervals;
 * a large gap in either clock already starts a new segment. */
spica_result_t spica_gpx_encode(spica_gpx_writer_t *writer,
                                const spica_gps_fix_t *fix, bool recording,
                                uint64_t now_ms, char *out, size_t cap,
                                size_t *written);

#endif
