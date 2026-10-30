#include "spica_gpx.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#define START_UTC INT64_C(1792746000123) /* 2026-10-23T09:00:00.123Z */

static spica_gps_fix_t fixture(double lat, double lon, int64_t utc)
{
    spica_gps_fix_t f;
    memset(&f, 0, sizeof(f));
    f.valid = true;
    f.latitude_deg = lat;
    f.longitude_deg = lon;
    f.utc_ms = utc;
    f.speed_mps = 5.0f;
    f.fix_quality = 1u;
    f.altitude_m = 103.7f;
    return f;
}

static void test_basics(void)
{
    char xml[512];
    size_t len;
    spica_gpx_writer_t w;
    spica_gpx_config_t cfg = spica_gpx_default_config();
    spica_gps_fix_t fix = fixture(52.0000000, 21.0000000, START_UTC);
    assert(spica_gpx_init(&w, &cfg) == SPICA_OK);
    assert(spica_gpx_header(xml, sizeof(xml), &len) == SPICA_OK);
    assert(strstr(xml, "xmlns=\"http://www.topografix.com/GPX/1/1\"") != NULL);
    assert(spica_gpx_header(xml, 1u, &len) == SPICA_ERR_AGAIN && len == 0u);
    assert(spica_gpx_encode(&w, &fix, true, 1000u, xml, sizeof(xml), &len) == SPICA_OK);
    assert(w.points == 1u && w.segments == 1u);
    assert(strstr(xml, "lat=\"52.0000000\" lon=\"21.0000000\"") != NULL);
    assert(strstr(xml, "2026-10-23T09:00:00.123Z") != NULL);
    assert(strstr(xml, "<ele>103.7</ele>") != NULL);
    fix.latitude_deg += 0.00002;
    fix.utc_ms += 1000;
    assert(spica_gpx_encode(&w, &fix, true, 2000u, xml, sizeof(xml), &len) == SPICA_OK);
    assert(w.points == 2u && w.segments == 1u);
    assert(strstr(xml, "</trkseg>") == NULL);
    spica_gpx_break_segment(&w);
    fix.latitude_deg += 0.00002;
    fix.utc_ms += 1000;
    assert(spica_gpx_encode(&w, &fix, true, 3000u, xml, 4u, &len) == SPICA_ERR_AGAIN);
    assert(w.points == 2u && w.segment_break);
    assert(spica_gpx_encode(&w, &fix, true, 3000u, xml, sizeof(xml), &len) == SPICA_OK);
    assert(strstr(xml, "</trkseg>\n<trkseg>\n") == xml);
    assert(w.points == 3u && w.segments == 2u);
    assert(spica_gpx_footer(xml, sizeof(xml), &len) == SPICA_OK);
    assert(strcmp(xml, "</trkseg></trk></gpx>\n") == 0);
}

static void test_rejections_and_gaps(void)
{
    char xml[512];
    size_t len;
    spica_gpx_writer_t w;
    spica_gpx_config_t cfg = spica_gpx_default_config();
    spica_gps_fix_t f = fixture(-0.0000001, -21.9876543, START_UTC);
    assert(spica_gpx_init(&w, &cfg) == SPICA_OK);
    assert(spica_gpx_encode(&w, &f, true, 1000u, xml, sizeof(xml), &len) == SPICA_OK);
    assert(strstr(xml, "lat=\"-0.0000001\" lon=\"-21.9876543\"") != NULL);
    f.latitude_deg = 85;
    f.utc_ms += 1000;
    assert(spica_gpx_encode(&w, &f, true, 2000u, xml, sizeof(xml), &len) == SPICA_ERR_AGAIN);
    assert(w.points == 1u);
    f.latitude_deg = 0.0;
    f.valid = false;
    assert(spica_gpx_encode(&w, &f, true, 2000u, xml, sizeof(xml), &len) == SPICA_ERR_INVALID);
    f.valid = true;
    f.stale = true;
    assert(spica_gpx_encode(&w, &f, true, 2000u, xml, sizeof(xml), &len) == SPICA_ERR_INVALID);
    f.stale = false;
    f.utc_ms += 1000;
    assert(spica_gpx_encode(&w, &f, false, 3000u, xml, sizeof(xml), &len) == SPICA_ERR_AGAIN);
    assert(w.segment_break);
    /* Same-timestamp GPS after an accepted pause is stale, not a point.
     * This legacy assertion must agree with the newer pause-cutoff policy. */
    assert(spica_gpx_encode(&w, &f, true, 3000u, xml, sizeof(xml), &len) == SPICA_ERR_INVALID);
    assert(w.points == 1u && w.segments == 1u && w.segment_break);
    assert(spica_gpx_encode(&w, &f, true, 4000u, xml, sizeof(xml), &len) == SPICA_OK);
    assert(w.segments == 2u);
    assert(spica_gpx_encode(&w, &f, true, 4000u, xml, sizeof(xml), &len) == SPICA_ERR_INVALID);
    f.utc_ms += 11000;
    f.altitude_m = NAN;
    assert(spica_gpx_encode(&w, &f, true, 14000u, xml, sizeof(xml), &len) == SPICA_OK);
    assert(w.segments == 3u);
    assert(strstr(xml, "<ele>") == NULL);
    f.utc_ms += 1000;
    f.fix_quality = 0u;
    f.altitude_m = 0.0f;
    assert(spica_gpx_encode(&w, &f, true, 15000u, xml, sizeof(xml), &len) == SPICA_OK);
    assert(strstr(xml, "<ele>") == NULL);
    f.utc_ms = START_UTC;
    assert(spica_gpx_encode(&w, &f, true, 15000u, xml, sizeof(xml), &len) == SPICA_ERR_INVALID);
    f.speed_mps = 999.0f;
    f.utc_ms = START_UTC + 15000;
    assert(spica_gpx_encode(&w, &f, true, 15000u, xml, sizeof(xml), &len) == SPICA_ERR_INVALID);
    f.speed_mps = 5.0f;
    f.utc_ms = INT64_C(4102444800000);
    assert(spica_gpx_encode(&w, &f, true, 15000u, xml, sizeof(xml), &len) == SPICA_ERR_INVALID);
}

static void test_edge_cases(void)
{
    char xml[512];
    size_t len = 777;
    spica_gpx_writer_t w;
    spica_gpx_config_t cfg = spica_gpx_default_config();
    spica_gps_fix_t f = fixture(51.0, 21.0, START_UTC);
    cfg.max_gap_ms = 0;
    assert(spica_gpx_init(&w, &cfg) == SPICA_ERR_INVALID);
    cfg.max_gap_ms = 10000;
    cfg.max_step_speed_mps = NAN;
    assert(spica_gpx_init(&w, &cfg) == SPICA_ERR_INVALID);
    cfg.max_step_speed_mps = 65;
    assert(spica_gpx_init(&w, &cfg) == SPICA_OK);
    assert(spica_gpx_encode(&w, &f, true, 0, xml, 1, &len) == SPICA_ERR_AGAIN);
    assert(len == 0u && w.points == 0u);
    f.latitude_deg = NAN;
    assert(spica_gpx_encode(&w, &f, true, 1000, xml, sizeof(xml), &len) == SPICA_ERR_INVALID);
    f.latitude_deg = 51.0;
    assert(spica_gpx_encode(&w, &f, true, 1000, xml, sizeof(xml), &len) == SPICA_OK);
    f.utc_ms += 500;
    assert(spica_gpx_encode(&w, &f, true, 1500, xml, sizeof(xml), &len) == SPICA_ERR_AGAIN);
    assert(w.points == 1u);
    f.utc_ms += 500;
    assert(spica_gpx_encode(&w, &f, true, 2000, xml, sizeof(xml), &len) == SPICA_OK);
}

static void test_golden_document(void)
{
    char doc[1024], expected[1024];
    size_t n = 0, used = 0, got;
    FILE *fp;
    spica_gpx_writer_t w;
    spica_gpx_config_t cfg = spica_gpx_default_config();
    spica_gps_fix_t f = fixture(52.0, 21.0, START_UTC);
    assert(spica_gpx_init(&w, &cfg) == SPICA_OK);
    assert(spica_gpx_header(doc, sizeof(doc), &n) == SPICA_OK);
    used += n;
    assert(spica_gpx_encode(&w, &f, true, 1000, doc + used, sizeof(doc) - used, &n) == SPICA_OK);
    used += n;
    f.latitude_deg += 0.00002;
    f.utc_ms += 1000;
    assert(spica_gpx_encode(&w, &f, true, 2000, doc + used, sizeof(doc) - used, &n) == SPICA_OK);
    used += n;
    assert(spica_gpx_footer(doc + used, sizeof(doc) - used, &n) == SPICA_OK);
    used += n;
    fp = fopen("tests/fixtures/two_points.gpx", "rb");
    assert(fp != NULL);
    got = fread(expected, 1, sizeof(expected), fp);
    assert(ferror(fp) == 0 && feof(fp));
    assert(fclose(fp) == 0);
    assert(used == got && memcmp(doc, expected, got) == 0);
}

static void test_post_2038_utc(void)
{
    char xml[512];
    size_t n;
    spica_gpx_writer_t w;
    spica_gpx_config_t cfg = spica_gpx_default_config();
    spica_gps_fix_t f = fixture(52.0, 21.0, INT64_C(2208988800001));
    assert(spica_gpx_init(&w, &cfg) == SPICA_OK);
    assert(spica_gpx_encode(&w, &f, true, 1000, xml, sizeof(xml), &n) == SPICA_OK);
    assert(strstr(xml, "2040-01-01T00:00:00.001Z") != NULL);
}

static void test_config_alias_reinit(void)
{
    char xml[512];
    size_t written;
    spica_gpx_writer_t w;
    spica_gpx_config_t cfg = spica_gpx_default_config();
    spica_gps_fix_t f = fixture(52.0, 21.0, START_UTC);
    assert(spica_gpx_init(&w, &cfg) == SPICA_OK);
    assert(spica_gpx_encode(&w, &f, true, 1000u, xml,
                            sizeof(xml), &written) == SPICA_OK);
    assert(w.have_point && w.points == 1u);
    /* Reinitializing from our own stored configuration must not erase it. */
    assert(spica_gpx_init(&w, &w.config) == SPICA_OK);
    assert(w.config.min_sample_ms == cfg.min_sample_ms);
    assert(w.config.max_gap_ms == cfg.max_gap_ms);
    assert(w.config.max_step_speed_mps == cfg.max_step_speed_mps);
    assert(!w.have_point && w.points == 0u && w.segments == 0u);
    assert(spica_gpx_encode(&w, &f, true, 2000u, xml,
                            sizeof(xml), &written) == SPICA_OK);
}

/* An invalid call after a successful encode must not return its old length.
 * This applies to both literal fragments and the stateful point encoder. */
static void test_invalid_arguments_clear_written(void)
{
    char xml[512];
    size_t written;
    spica_gpx_writer_t w;
    spica_gpx_config_t cfg = spica_gpx_default_config();
    spica_gps_fix_t f = fixture(52.0, 21.0, START_UTC);

    assert(spica_gpx_init(&w, &cfg) == SPICA_OK);
    written = 777u;
    assert(spica_gpx_header(NULL, sizeof(xml), &written) == SPICA_ERR_INVALID);
    assert(written == 0u);
    written = 777u;
    assert(spica_gpx_header(xml, 0u, &written) == SPICA_ERR_INVALID);
    assert(written == 0u);
    written = 777u;
    assert(spica_gpx_footer(NULL, sizeof(xml), &written) == SPICA_ERR_INVALID);
    assert(written == 0u);
    written = 777u;
    assert(spica_gpx_footer(xml, 0u, &written) == SPICA_ERR_INVALID);
    assert(written == 0u);
    written = 777u;
    assert(spica_gpx_encode(NULL, &f, true, 1000u,
                            xml, sizeof(xml), &written) == SPICA_ERR_INVALID);
    assert(written == 0u);
    written = 777u;
    assert(spica_gpx_encode(&w, &f, true, 1000u,
                            NULL, sizeof(xml), &written) == SPICA_ERR_INVALID);
    assert(written == 0u);
    written = 777u;
    assert(spica_gpx_encode(&w, &f, true, 1000u,
                            xml, 0u, &written) == SPICA_ERR_INVALID);
    assert(written == 0u && w.points == 0u && !w.have_point);
    assert(spica_gpx_encode(&w, &f, true, 1000u,
                            xml, sizeof(xml), NULL) == SPICA_ERR_INVALID);
    assert(w.points == 0u && !w.have_point);
    written = 777u;
    assert(spica_gpx_encode(&w, &f, true, 1000u,
                            xml, sizeof(xml), &written) == SPICA_OK);
    assert(written > 0u && w.points == 1u);
}

/* GNSS UTC can jump forward even when the host monotonic clock does not.
 * A missing UTC interval must not be drawn as a continuous track segment. */
static void test_utc_gap_separates_track(void)
{
    char xml[512];
    size_t written;
    spica_gpx_writer_t w;
    spica_gpx_config_t cfg = spica_gpx_default_config();
    spica_gps_fix_t f = fixture(52.0, 21.0, START_UTC);

    assert(spica_gpx_init(&w, &cfg) == SPICA_OK);
    assert(spica_gpx_encode(&w, &f, true, 1000u, xml,
                            sizeof(xml), &written) == SPICA_OK);
    assert(w.points == 1u && w.segments == 1u);
    f.latitude_deg += 0.00001;
    f.utc_ms += (int64_t)cfg.max_gap_ms; /* Exactly the threshold: no split. */
    assert(spica_gpx_encode(&w, &f, true, 2000u, xml,
                            sizeof(xml), &written) == SPICA_OK);
    assert(w.points == 2u && w.segments == 1u);
    assert(strstr(xml, "</trkseg>") == NULL);

    f.latitude_deg += 0.00001;
    f.utc_ms += (int64_t)cfg.max_gap_ms + 1;
    assert(spica_gpx_encode(&w, &f, true, 3000u, xml,
                            sizeof(xml), &written) == SPICA_OK);
    assert(w.points == 3u && w.segments == 2u);
    assert(strncmp(xml, "</trkseg>\n<trkseg>\n", 19u) == 0);

    f.latitude_deg += 0.00001;
    f.utc_ms += 1000;
    assert(spica_gpx_encode(&w, &f, true, 4000u, xml,
                            sizeof(xml), &written) == SPICA_OK);
    assert(w.points == 4u && w.segments == 2u);
    assert(strstr(xml, "</trkseg>") == NULL);
}

/* An out-of-order pause can arrive after a newer accepted GPS point.
 * It must not introduce a phantom break in an otherwise continuous track. */
static void test_stale_pause_does_not_split_track(void)
{
    char xml[512];
    size_t written;
    spica_gpx_writer_t w;
    spica_gpx_config_t cfg = spica_gpx_default_config();
    spica_gps_fix_t f = fixture(52.0, 21.0, START_UTC);

    assert(spica_gpx_init(&w, &cfg) == SPICA_OK);
    written = 99u;
    assert(spica_gpx_encode(&w, NULL, false, 0u, xml,
                            sizeof(xml), &written) == SPICA_ERR_AGAIN);
    assert(written == 0u && !w.have_point && !w.segment_break);
    assert(spica_gpx_encode(&w, &f, true, 1000u, xml,
                            sizeof(xml), &written) == SPICA_OK);
    f.latitude_deg += 0.00001;
    f.utc_ms += 1000;
    assert(spica_gpx_encode(&w, &f, true, 2000u, xml,
                            sizeof(xml), &written) == SPICA_OK);
    assert(w.points == 2u && w.segments == 1u && !w.segment_break);

    strcpy(xml, "UNCHANGED");
    written = 99u;
    assert(spica_gpx_encode(&w, NULL, false, 1500u, xml,
                            sizeof(xml), &written) == SPICA_ERR_INVALID);
    assert(written == 0u && strcmp(xml, "UNCHANGED") == 0);
    assert(w.last_monotonic_ms == 2000u && w.points == 2u);
    assert(w.segments == 1u && !w.segment_break);

    f.latitude_deg += 0.00001;
    f.utc_ms += 1000;
    assert(spica_gpx_encode(&w, &f, true, 3000u, xml,
                            sizeof(xml), &written) == SPICA_OK);
    assert(w.segments == 1u && strstr(xml, "</trkseg>") == NULL);

    /* A valid same-timestamp pause still breaks the next segment. */
    assert(spica_gpx_encode(&w, NULL, false, 3000u, xml,
                            sizeof(xml), &written) == SPICA_ERR_AGAIN);
    assert(written == 0u && w.segment_break);
    f.latitude_deg += 0.00001;
    f.utc_ms += 1000;
    assert(spica_gpx_encode(&w, &f, true, 4000u, xml,
                            sizeof(xml), &written) == SPICA_OK);
    assert(w.segments == 2u && strstr(xml, "</trkseg>\n<trkseg>\n") == xml);
}

/* A later UTC fix can cover less time than the host monotonic clock.
 * Use the tighter interval to reject a physically impossible connected
 * displacement, without moving the accepted point or segment anchor. */
static void test_utc_compressed_motion_rejected(void)
{
    char xml[512];
    size_t written;
    spica_gpx_writer_t w;
    spica_gpx_config_t cfg = spica_gpx_default_config();
    spica_gps_fix_t f = fixture(52.0, 21.0, START_UTC);

    assert(spica_gpx_init(&w, &cfg) == SPICA_OK);
    assert(spica_gpx_encode(&w, &f, true, 1000u, xml,
                            sizeof(xml), &written) == SPICA_OK);

    /* 22 m in 100 ms GNSS time exceeds the 40 m/s plausibility cap.
     * The older monotonic-only check would incorrectly allow it. */
    f.latitude_deg += 0.0002;
    f.utc_ms += 100;
    written = 777u;
    assert(spica_gpx_encode(&w, &f, true, 2000u, xml,
                            sizeof(xml), &written) == SPICA_ERR_AGAIN);
    assert(written == 0u && w.points == 1u && w.segments == 1u);
    assert(w.last_monotonic_ms == 1000u && w.last_utc_ms == START_UTC);
    assert(w.last_latitude_deg == 52.0 && !w.segment_break);

    /* A consistent 1 s GNSS interval allows the same 22 m movement. */
    f.utc_ms = START_UTC + 1000;
    assert(spica_gpx_encode(&w, &f, true, 2000u, xml,
                            sizeof(xml), &written) == SPICA_OK);
    assert(w.points == 2u && w.segments == 1u);
    assert(strstr(xml, "</trkseg>") == NULL);

    /* A large UTC gap is already a new segment, not a connected jump. */
    f.latitude_deg = 52.1;
    f.utc_ms += (int64_t)cfg.max_gap_ms + 1;
    assert(spica_gpx_encode(&w, &f, true, 3000u, xml,
                            sizeof(xml), &written) == SPICA_OK);
    assert(w.points == 3u && w.segments == 2u);
    assert(strstr(xml, "</trkseg>\n<trkseg>\n") == xml);
}


/* A queued pre-pause GPS fix must not enter the post-pause GPX segment. */
static void test_pause_cutoff_rejects_late_fix(void)
{
    char xml[512];
    size_t written;
    spica_gpx_writer_t w;
    spica_gpx_config_t cfg = spica_gpx_default_config();
    spica_gps_fix_t f = fixture(52.0, 21.0, START_UTC);

    assert(spica_gpx_init(&w, &cfg) == SPICA_OK);
    assert(spica_gpx_encode(&w, &f, true, 1000u, xml,
                            sizeof(xml), &written) == SPICA_OK);
    assert(w.points == 1u && w.segments == 1u);
    assert(spica_gpx_encode(&w, NULL, false, 3000u, xml,
                            sizeof(xml), &written) == SPICA_ERR_AGAIN);
    assert(w.have_pause && w.last_pause_monotonic_ms == 3000u);
    assert(w.segment_break && written == 0u);

    f.latitude_deg += 0.00001;
    f.utc_ms += 1000;
    strcpy(xml, "UNCHANGED");
    written = 99u;
    assert(spica_gpx_encode(&w, &f, true, 2000u, xml,
                            sizeof(xml), &written) == SPICA_ERR_INVALID);
    assert(written == 0u && strcmp(xml, "UNCHANGED") == 0);
    assert(w.points == 1u && w.segments == 1u && w.segment_break);
    assert(w.last_monotonic_ms == 1000u && w.last_utc_ms == START_UTC);
    assert(spica_gpx_encode(&w, NULL, false, 2500u, xml,
                            sizeof(xml), &written) == SPICA_ERR_INVALID);
    assert(w.last_pause_monotonic_ms == 3000u);

    assert(spica_gpx_encode(&w, NULL, false, 4000u, xml,
                            sizeof(xml), &written) == SPICA_ERR_AGAIN);
    assert(spica_gpx_encode(&w, NULL, false, 3500u, xml,
                            sizeof(xml), &written) == SPICA_ERR_INVALID);
    assert(w.last_pause_monotonic_ms == 4000u && w.segment_break);
    assert(spica_gpx_encode(&w, &f, true, 4000u, xml,
                            sizeof(xml), &written) == SPICA_ERR_INVALID);
    assert(w.points == 1u);

    assert(spica_gpx_encode(&w, &f, true, 5000u, xml,
                            sizeof(xml), &written) == SPICA_OK);
    assert(w.points == 2u && w.segments == 2u);
    assert(!w.segment_break && !w.have_pause);
    assert(strstr(xml, "</trkseg>\n<trkseg>\n") == xml);
    f.latitude_deg += 0.00001;
    f.utc_ms += 1000;
    assert(spica_gpx_encode(&w, &f, true, 6000u, xml,
                            sizeof(xml), &written) == SPICA_OK);
    assert(w.points == 3u && w.segments == 2u);
    assert(spica_gpx_encode(&w, NULL, false, 5500u, xml,
                            sizeof(xml), &written) == SPICA_ERR_INVALID);
    assert(!w.segment_break);
}

/* A pause before GPS lock must also reject already queued GPS fixes. */
static void test_pause_before_first_point_rejects_queued_fix(void)
{
    char xml[512];
    size_t written = 77u;
    spica_gpx_writer_t w;
    spica_gpx_config_t cfg = spica_gpx_default_config();
    spica_gps_fix_t f = fixture(52.0, 21.0, START_UTC);

    assert(spica_gpx_init(&w, &cfg) == SPICA_OK);
    assert(spica_gpx_encode(&w, NULL, false, 3000u, xml,
                            sizeof(xml), &written) == SPICA_ERR_AGAIN);
    assert(written == 0u && !w.have_point && !w.segment_break);
    assert(w.have_pause && w.last_pause_monotonic_ms == 3000u);
    strcpy(xml, "UNCHANGED");
    written = 77u;
    assert(spica_gpx_encode(&w, &f, true, 2000u, xml,
                            sizeof(xml), &written) == SPICA_ERR_INVALID);
    assert(written == 0u && strcmp(xml, "UNCHANGED") == 0);
    assert(w.points == 0u && w.segments == 0u);
    assert(spica_gpx_encode(&w, NULL, false, 2500u, xml,
                            sizeof(xml), &written) == SPICA_ERR_INVALID);
    assert(w.last_pause_monotonic_ms == 3000u);
    assert(spica_gpx_encode(&w, &f, true, 3000u, xml,
                            sizeof(xml), &written) == SPICA_ERR_INVALID);
    assert(spica_gpx_encode(&w, &f, true, 4000u, xml,
                            sizeof(xml), &written) == SPICA_OK);
    assert(w.points == 1u && w.segments == 1u);
    assert(!w.have_pause && !w.segment_break);
}

int main(void)
{
    test_config_alias_reinit();
    test_invalid_arguments_clear_written();
    test_basics();
    test_rejections_and_gaps();
    test_edge_cases();
    test_golden_document();
    test_post_2038_utc();
    test_utc_gap_separates_track();
    test_utc_compressed_motion_rejected();
    test_stale_pause_does_not_split_track();
    test_pause_cutoff_rejects_late_fix();
    test_pause_before_first_point_rejects_queued_fix();
    puts("Spica GPX codec host tests: OK");
    return 0;
}
