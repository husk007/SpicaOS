#define _POSIX_C_SOURCE 200809L
#include "spica_record_flow.h"

#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

/* Real-module POSIX host integration. All writes stay in private mkdtemp
 * directories; no target path, mock service, hardware or flash operation. */
typedef struct {
    char path[sizeof("/tmp/spica-record-it-XXXXXX")];
    int fd;
} fixture_t;

static void fixture_open(fixture_t *f)
{
    memcpy(f->path, "/tmp/spica-record-it-XXXXXX", sizeof(f->path));
    assert(mkdtemp(f->path) != NULL);
    f->fd = open(f->path, O_RDONLY | O_DIRECTORY);
    assert(f->fd >= 0);
}

static void fixture_close(fixture_t *f)
{
    static const char *const names[] = {
        "ride.srl", "ride.gpx", "ride.summary", "salvage.gpx",
        "salvage.summary", ".ride.gpx.pending", ".ride.summary.pending",
        ".salvage.gpx.pending", ".salvage.summary.pending"
    };
    size_t i;
    for (i = 0u; i < sizeof(names) / sizeof(names[0]); ++i)
        assert(unlinkat(f->fd, names[i], 0) == 0 || errno == ENOENT);
    assert(close(f->fd) == 0);
    assert(rmdir(f->path) == 0);
}

static size_t file_text(int dirfd, const char *name, char *out, size_t cap)
{
    size_t total = 0u;
    ssize_t got;
    int fd = openat(dirfd, name, O_RDONLY | O_NOFOLLOW);
    assert(fd >= 0 && cap > 1u);
    while ((got = read(fd, out + total, cap - total - 1u)) > 0) {
        total += (size_t)got;
        assert(total < cap - 1u);
    }
    assert(got == 0);
    assert(close(fd) == 0);
    out[total] = '\0';
    return total;
}

static int exists(int dirfd, const char *name)
{
    struct stat st;
    if (fstatat(dirfd, name, &st, AT_SYMLINK_NOFOLLOW) == 0) return 1;
    assert(errno == ENOENT);
    return 0;
}

static size_t occurrences(const char *haystack, const char *needle)
{
    size_t count = 0u;
    size_t n = strlen(needle);
    const char *at = haystack;
    while ((at = strstr(at, needle)) != NULL) {
        ++count;
        at += n;
    }
    return count;
}

static spica_gps_fix_t fix_at(int64_t utc_ms, double latitude)
{
    spica_gps_fix_t f = {0};
    f.valid = true;
    f.fix_quality = 1u;
    f.latitude_deg = latitude;
    f.longitude_deg = 21.0;
    f.speed_mps = 5.0f;
    f.utc_ms = utc_ms;
    return f;
}

static void start(spica_ride_owner_t *owner, int dirfd)
{
    spica_ride_config_t ride = spica_ride_default_config();
    spica_gpx_config_t gpx = spica_gpx_default_config();
    spica_ride_owner_init(owner);
    assert(spica_ride_owner_begin(owner, dirfd, "ride.srl", "ride.gpx",
                                  "ride.summary", &ride, &gpx, 1000u,
                                  100u).code == SPICA_OK);
}

static void one_point(spica_ride_owner_t *owner)
{
    spica_gps_fix_t point = fix_at(INT64_C(1700000000000), 52.0);
    assert(spica_ride_owner_fix(owner, &point, 1500u).code == SPICA_OK);
}

static void append_torn(int dirfd)
{
    int fd = openat(dirfd, "ride.srl", O_WRONLY | O_APPEND | O_NOFOLLOW);
    assert(fd >= 0);
    assert(write(fd, "SRL", 3u) == 3);
    assert(fsync(fd) == 0);
    assert(close(fd) == 0);
}

static void normal_finish(void)
{
    fixture_t f;
    spica_ride_owner_t owner;
    spica_gps_fix_t point;
    spica_record_probe_t probe;
    spica_record_startup_t scan;
    spica_record_publish_info_t info;
    char xml[4096], summary[4096];
    size_t before;
    fixture_open(&f);
    start(&owner, f.fd);
    one_point(&owner);
    point = fix_at(INT64_C(1700000001500), 52.00001);
    assert(spica_ride_owner_fix(&owner, &point, 3000u).code == SPICA_OK);
    assert(spica_ride_owner_stop(&owner, 3200u).code == SPICA_OK);
    assert(owner.state == SPICA_OWNER_COMPLETE);
    assert(spica_ride_owner_has_full_trip_metrics(&owner));
    assert(spica_record_probe(f.fd, "ride.srl", &probe).code == SPICA_STORE_OK);
    assert(probe.finished && probe.points == 2u && probe.segments == 1u);
    before = file_text(f.fd, "ride.gpx", xml, sizeof(xml));
    assert(occurrences(xml, "<trkpt ") == 2u);
    file_text(f.fd, "ride.summary", summary, sizeof(summary));
    assert(strstr(summary, "status=finished\n") != NULL);
    assert(strstr(summary, "metrics=available\n") != NULL);
    assert(strstr(summary, "points=2\nsegments=1\n") != NULL);
    assert(spica_record_publish(f.fd, "ride.srl", "ride.gpx", false,
                                &info).code == SPICA_STORE_BUSY);
    assert(file_text(f.fd, "ride.gpx", xml, sizeof(xml)) == before);
    assert(spica_record_startup_scan(f.fd, "ride.srl", &scan).code == SPICA_STORE_OK);
    assert(scan.kind == SPICA_STARTUP_FINISHED);
    fixture_close(&f);
}

static void clean_restart(void)
{
    fixture_t f;
    spica_ride_owner_t owner, resumed;
    spica_record_startup_t scan;
    spica_ride_config_t ride = spica_ride_default_config();
    spica_gpx_config_t gpx = spica_gpx_default_config();
    spica_gps_fix_t point = fix_at(INT64_C(1700000030000), 52.00001);
    spica_record_probe_t probe;
    char xml[4096], summary[4096];
    fixture_open(&f);
    start(&owner, f.fd);
    one_point(&owner);
    assert(spica_ride_owner_interrupt(&owner).code == SPICA_OK);
    assert(spica_record_startup_scan(f.fd, "ride.srl", &scan).code == SPICA_STORE_OK);
    assert(scan.kind == SPICA_STARTUP_CLEAN_UNFINISHED);
    spica_ride_owner_init(&resumed);
    assert(spica_record_startup_continue(&scan, &resumed, "ride.gpx",
        "ride.summary", false, &ride, &gpx, 1000u, 100u).code == SPICA_ERR_INVALID);
    assert(resumed.state == SPICA_OWNER_NEW);
    assert(spica_record_startup_continue(&scan, &resumed, "ride.gpx",
        "ride.summary", true, &ride, &gpx, 1000u, 100u).code == SPICA_OK);
    assert(!spica_ride_owner_has_full_trip_metrics(&resumed));
    assert(spica_ride_owner_fix(&resumed, &point, 1500u).code == SPICA_OK);
    assert(spica_ride_owner_stop(&resumed, 2000u).code == SPICA_OK);
    assert(spica_record_probe(f.fd, "ride.srl", &probe).code == SPICA_STORE_OK);
    assert(probe.finished && probe.points == 2u && probe.segments == 2u);
    file_text(f.fd, "ride.gpx", xml, sizeof(xml));
    assert(occurrences(xml, "<trkpt ") == 2u);
    assert(occurrences(xml, "</trkseg>\n<trkseg>\n") == 1u);
    file_text(f.fd, "ride.summary", summary, sizeof(summary));
    assert(strstr(summary, "status=continued_after_restart\n") != NULL);
    assert(strstr(summary, "metrics=unavailable\n") != NULL);
    assert(strstr(summary, "distance_m=unavailable\n") != NULL);
    fixture_close(&f);
}

static void torn_recovery(void)
{
    fixture_t f;
    spica_ride_owner_t owner, other;
    spica_record_startup_t scan;
    spica_record_publish_info_t published;
    spica_ride_config_t ride = spica_ride_default_config();
    spica_gpx_config_t gpx = spica_gpx_default_config();
    char before[4096], after[4096], xml[4096], summary[4096];
    size_t count;
    fixture_open(&f);
    start(&owner, f.fd);
    one_point(&owner);
    assert(spica_ride_owner_interrupt(&owner).code == SPICA_OK);
    append_torn(f.fd);
    count = file_text(f.fd, "ride.srl", before, sizeof(before));
    assert(spica_record_startup_scan(f.fd, "ride.srl", &scan).code == SPICA_STORE_TORN_TAIL);
    assert(scan.kind == SPICA_STARTUP_TORN_UNFINISHED);
    spica_ride_owner_init(&other);
    assert(spica_record_startup_continue(&scan, &other, "ride.gpx",
        "ride.summary", true, &ride, &gpx, 1000u, 50u).code == SPICA_ERR_INVALID);
    assert(spica_record_startup_recover(&scan, "salvage.gpx",
        "salvage.summary", false, &published).code == SPICA_STORE_INVALID);
    assert(!exists(f.fd, "salvage.gpx"));
    assert(spica_record_startup_recover(&scan, "salvage.gpx",
        "salvage.summary", true, &published).code == SPICA_STORE_OK);
    assert(published.recovered && published.source.points == 1u);
    assert(file_text(f.fd, "ride.srl", after, sizeof(after)) == count);
    assert(memcmp(before, after, count) == 0);
    file_text(f.fd, "salvage.gpx", xml, sizeof(xml));
    assert(occurrences(xml, "<trkpt ") == 1u);
    assert(strstr(xml, "</trkseg></trk></gpx>\n") != NULL);
    file_text(f.fd, "salvage.summary", summary, sizeof(summary));
    assert(strstr(summary, "status=recovered\n") != NULL);
    assert(strstr(summary, "metrics=unavailable\n") != NULL);
    assert(spica_record_startup_recover(&scan, "salvage.gpx",
        "salvage.summary", true, &published).code == SPICA_STORE_BUSY);
    fixture_close(&f);
}

static void changed_snapshot_and_corruption(void)
{
    fixture_t f;
    spica_ride_owner_t owner, other;
    spica_record_startup_t scan;
    spica_record_publish_info_t published;
    spica_ride_config_t ride = spica_ride_default_config();
    spica_gpx_config_t gpx = spica_gpx_default_config();
    int fd;
    struct stat st;
    fixture_open(&f);
    start(&owner, f.fd);
    one_point(&owner);
    assert(spica_ride_owner_interrupt(&owner).code == SPICA_OK);
    assert(spica_record_startup_scan(f.fd, "ride.srl", &scan).code == SPICA_STORE_OK);
    append_torn(f.fd); /* Simulated interrupted SRL1 write after inspection. */
    spica_ride_owner_init(&other);
    assert(spica_record_startup_continue(&scan, &other, "ride.gpx",
        "ride.summary", true, &ride, &gpx, 1000u, 50u).code == SPICA_ERR_IO);
    assert(other.state == SPICA_OWNER_NEW);
    assert(spica_record_startup_recover(&scan, "salvage.gpx",
        "salvage.summary", true, &published).code == SPICA_STORE_BUSY);
    assert(!exists(f.fd, "salvage.gpx"));
    fixture_close(&f);

    fixture_open(&f);
    start(&owner, f.fd);
    one_point(&owner);
    assert(spica_ride_owner_interrupt(&owner).code == SPICA_OK);
    fd = openat(f.fd, "ride.srl", O_WRONLY | O_NOFOLLOW);
    assert(fd >= 0 && fstat(fd, &st) == 0 && st.st_size > 0);
    assert(pwrite(fd, "!", 1u, st.st_size - 1) == 1);
    assert(fsync(fd) == 0 && close(fd) == 0);
    assert(spica_record_startup_scan(f.fd, "ride.srl", &scan).code == SPICA_STORE_CORRUPT);
    assert(!scan.scanned && scan.kind == SPICA_STARTUP_UNSAFE);
    assert(spica_record_startup_recover(&scan, "salvage.gpx",
        "salvage.summary", true, &published).code == SPICA_STORE_INVALID);
    assert(!exists(f.fd, "salvage.gpx"));
    fixture_close(&f);
}

static void preflight_conflict(void)
{
    fixture_t f;
    spica_ride_owner_t owner;
    spica_record_startup_t scan;
    spica_record_publish_info_t published;
    char journal[4096], after[4096];
    size_t bytes;
    int fd;
    fixture_open(&f);
    start(&owner, f.fd);
    one_point(&owner);
    assert(spica_ride_owner_interrupt(&owner).code == SPICA_OK);
    bytes = file_text(f.fd, "ride.srl", journal, sizeof(journal));
    assert(spica_record_startup_scan(f.fd, "ride.srl", &scan).code == SPICA_STORE_OK);
    fd = openat(f.fd, "salvage.summary", O_WRONLY | O_CREAT | O_EXCL, 0600);
    assert(fd >= 0);
    assert(write(fd, "existing", 8u) == 8);
    assert(close(fd) == 0);
    assert(spica_record_startup_recover(&scan, "salvage.gpx",
        "salvage.summary", true, &published).code == SPICA_STORE_BUSY);
    assert(!exists(f.fd, "salvage.gpx"));
    assert(file_text(f.fd, "ride.srl", after, sizeof(after)) == bytes);
    assert(memcmp(journal, after, bytes) == 0);
    fixture_close(&f);
}

static void runtime_real_lifecycle(void)
{
    fixture_t f;
    spica_record_runtime_t runtime;
    spica_ride_owner_t prior;
    spica_ride_config_t ride = spica_ride_default_config();
    spica_gpx_config_t gpx = spica_gpx_default_config();
    spica_gps_fix_t point;
    char summary[4096];

    fixture_open(&f);
    spica_record_runtime_init(&runtime);
    assert(spica_record_runtime_scan(&runtime, f.fd, "ride.srl").code ==
           SPICA_STORE_MISSING);
    assert(runtime.state == SPICA_RUNTIME_AWAITING_CHOICE);
    assert(runtime.startup.kind == SPICA_STARTUP_ABSENT);
    assert(spica_record_runtime_new_ride(&runtime, "ride.srl", "ride.gpx",
        "ride.summary", false, &ride, &gpx, 1000u, 100u).code == SPICA_OK);
    assert(runtime.state == SPICA_RUNTIME_RECORDING);
    point = fix_at(INT64_C(1700000000000), 52.0);
    assert(spica_record_runtime_fix(&runtime, &point, 1500u).code == SPICA_OK);
    assert(spica_record_runtime_stop(&runtime, 2000u).code == SPICA_OK);
    assert(runtime.state == SPICA_RUNTIME_COMPLETE);
    file_text(f.fd, "ride.summary", summary, sizeof(summary));
    assert(strstr(summary, "status=finished\n") != NULL);
    assert(spica_record_runtime_stop(&runtime, 2001u).code == SPICA_ERR_INVALID);
    fixture_close(&f);

    fixture_open(&f);
    start(&prior, f.fd);
    one_point(&prior);
    assert(spica_ride_owner_interrupt(&prior).code == SPICA_OK);
    spica_record_runtime_init(&runtime);
    assert(spica_record_runtime_scan(&runtime, f.fd, "ride.srl").code ==
           SPICA_STORE_OK);
    assert(runtime.startup.kind == SPICA_STARTUP_CLEAN_UNFINISHED);
    assert(spica_record_runtime_continue(&runtime, "ride.gpx", "ride.summary",
        false, &ride, &gpx, 1000u, 100u).code == SPICA_ERR_INVALID);
    assert(runtime.state == SPICA_RUNTIME_AWAITING_CHOICE);
    assert(spica_record_runtime_continue(&runtime, "ride.gpx", "ride.summary",
        true, &ride, &gpx, 1000u, 100u).code == SPICA_OK);
    point = fix_at(INT64_C(1700000030000), 52.00001);
    assert(spica_record_runtime_fix(&runtime, &point, 1500u).code == SPICA_OK);
    assert(spica_record_runtime_stop(&runtime, 2000u).code == SPICA_OK);
    assert(runtime.state == SPICA_RUNTIME_COMPLETE);
    assert(!spica_ride_owner_has_full_trip_metrics(&runtime.owner));
    file_text(f.fd, "ride.summary", summary, sizeof(summary));
    assert(strstr(summary, "status=continued_after_restart\n") != NULL);
    assert(strstr(summary, "metrics=unavailable\n") != NULL);
    fixture_close(&f);

    fixture_open(&f);
    start(&prior, f.fd);
    one_point(&prior);
    assert(spica_ride_owner_interrupt(&prior).code == SPICA_OK);
    append_torn(f.fd);
    spica_record_runtime_init(&runtime);
    assert(spica_record_runtime_scan(&runtime, f.fd, "ride.srl").code ==
           SPICA_STORE_TORN_TAIL);
    assert(runtime.startup.kind == SPICA_STARTUP_TORN_UNFINISHED);
    assert(spica_record_runtime_continue(&runtime, "salvage.gpx",
        "salvage.summary", true, &ride, &gpx, 1000u, 100u).code ==
           SPICA_ERR_INVALID);
    assert(spica_record_runtime_recover(&runtime, "salvage.gpx",
        "salvage.summary", false).code == SPICA_STORE_INVALID);
    assert(!exists(f.fd, "salvage.gpx"));
    assert(spica_record_runtime_recover(&runtime, "salvage.gpx",
        "salvage.summary", true).code == SPICA_STORE_OK);
    assert(runtime.state == SPICA_RUNTIME_RECOVERED);
    assert(runtime.publication.recovered);
    assert(spica_record_runtime_recover(&runtime, "salvage.gpx",
        "salvage.summary", true).code == SPICA_STORE_INVALID);
    fixture_close(&f);
}

/* A failed last-mile publication may already have produced a durable
 * journal or GPX. Neither collision may overwrite a pre-existing file nor
 * grant the runtime a second stop attempt without a fresh inspection. */
static void runtime_publication_conflicts(void)
{
    static const char *const occupied[] = {"ride.gpx", "ride.summary"};
    size_t i;
    for (i = 0u; i < sizeof(occupied) / sizeof(occupied[0]); ++i) {
        fixture_t f;
        spica_record_runtime_t runtime;
        spica_record_probe_t probe;
        spica_ride_config_t ride = spica_ride_default_config();
        spica_gpx_config_t gpx = spica_gpx_default_config();
        spica_gps_fix_t point = fix_at(INT64_C(1700000000000), 52.0);
        char protected_text[64];
        int fd;

        fixture_open(&f);
        spica_record_runtime_init(&runtime);
        assert(spica_record_runtime_scan(&runtime, f.fd, "ride.srl").code ==
               SPICA_STORE_MISSING);
        assert(spica_record_runtime_new_ride(&runtime, "ride.srl",
            "ride.gpx", "ride.summary", false, &ride, &gpx, 1000u,
            100u).code == SPICA_OK);
        assert(spica_record_runtime_fix(&runtime, &point, 1500u).code ==
               SPICA_OK);

        fd = openat(f.fd, occupied[i],
                    O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW, 0600);
        assert(fd >= 0);
        assert(write(fd, "existing", 8u) == 8);
        assert(close(fd) == 0);

        assert(spica_record_runtime_stop(&runtime, 2000u).code ==
               SPICA_ERR_IO);
        assert(runtime.state == SPICA_RUNTIME_FAILED);
        assert(spica_record_probe(f.fd, "ride.srl", &probe).code ==
               SPICA_STORE_OK);
        assert(probe.finished && probe.points == 1u);
        assert(file_text(f.fd, occupied[i], protected_text,
                         sizeof(protected_text)) == 8u);
        assert(strcmp(protected_text, "existing") == 0);
        if (i == 0u) {
            assert(!exists(f.fd, "ride.summary"));
        } else {
            char xml[4096];
            assert(exists(f.fd, "ride.gpx"));
            (void)file_text(f.fd, "ride.gpx", xml, sizeof(xml));
            assert(strstr(xml, "</gpx>") != NULL);
        }
        assert(!exists(f.fd, ".ride.gpx.pending"));
        assert(!exists(f.fd, ".ride.summary.pending"));
        assert(spica_record_runtime_stop(&runtime, 2001u).code ==
               SPICA_ERR_INVALID);
        assert(runtime.state == SPICA_RUNTIME_FAILED);
        fixture_close(&f);
    }
}

/* Simulated logical button events through the real GPX/storage/ride modules.
 * No physical key codes or device bindings: caller selects a host directory. */
static spica_input_event_t choice_key(spica_input_action_t action, bool repeated)
{
    spica_input_event_t key = {action, true, repeated, 100u};
    return key;
}

static void flow_real_choice_lifecycle(void)
{
    fixture_t f;
    spica_record_flow_t flow;
    spica_ride_owner_t prior;
    spica_record_flow_request_t request;
    spica_ride_config_t ride = spica_ride_default_config();
    spica_gpx_config_t gpx = spica_gpx_default_config();
    spica_gps_fix_t point = fix_at(INT64_C(1700000030000), 52.00001);
    spica_input_event_t confirm = choice_key(SPICA_INPUT_CONFIRM, false);
    spica_input_event_t repeat = choice_key(SPICA_INPUT_CONFIRM, true);
    spica_input_event_t next = choice_key(SPICA_INPUT_PAGE_NEXT, false);
    char summary[4096];
    request.new_journal_name = "ride.srl";
    request.gpx_name = "ride.gpx";
    request.summary_name = "ride.summary";
    request.ride_config = &ride;
    request.gpx_config = &gpx;
    request.checkpoint_interval_ms = 1000u;

    fixture_open(&f);
    spica_record_flow_init(&flow);
    assert(spica_record_flow_scan(&flow, f.fd, "ride.srl").code ==
           SPICA_STORE_MISSING);
    assert(flow.option_count == 1u &&
           flow.options[0] == SPICA_FLOW_NEW_RIDE);
    assert(spica_record_flow_input(&flow, &repeat, &request) ==
           SPICA_ERR_AGAIN);
    assert(!exists(f.fd, "ride.srl"));
    assert(spica_record_flow_input(&flow, &confirm, &request) == SPICA_OK);
    assert(flow.dispatched && flow.runtime.state == SPICA_RUNTIME_RECORDING);
    assert(spica_record_runtime_fix(&flow.runtime, &point, 1500u).code ==
           SPICA_OK);
    assert(spica_record_runtime_stop(&flow.runtime, 2000u).code ==
           SPICA_OK);
    assert(spica_record_flow_input(&flow, &confirm, &request) ==
           SPICA_ERR_INVALID);
    file_text(f.fd, "ride.summary", summary, sizeof(summary));
    assert(strstr(summary, "status=finished\n") != NULL);
    fixture_close(&f);

    fixture_open(&f);
    start(&prior, f.fd);
    one_point(&prior);
    assert(spica_ride_owner_interrupt(&prior).code == SPICA_OK);
    spica_record_flow_init(&flow);
    assert(spica_record_flow_scan(&flow, f.fd, "ride.srl").code ==
           SPICA_STORE_OK);
    assert(flow.option_count == 3u);
    assert(flow.options[0] == SPICA_FLOW_CONTINUE);
    assert(spica_record_flow_input(&flow, &confirm, &request) == SPICA_OK);
    assert(flow.runtime.state == SPICA_RUNTIME_RECORDING);
    assert(!spica_ride_owner_has_full_trip_metrics(&flow.runtime.owner));
    assert(spica_record_runtime_fix(&flow.runtime, &point, 1500u).code ==
           SPICA_OK);
    assert(spica_record_runtime_stop(&flow.runtime, 2000u).code == SPICA_OK);
    file_text(f.fd, "ride.summary", summary, sizeof(summary));
    assert(strstr(summary, "status=continued_after_restart\n") != NULL);
    assert(strstr(summary, "metrics=unavailable\n") != NULL);
    fixture_close(&f);

    fixture_open(&f);
    start(&prior, f.fd);
    one_point(&prior);
    assert(spica_ride_owner_interrupt(&prior).code == SPICA_OK);
    spica_record_flow_init(&flow);
    assert(spica_record_flow_scan(&flow, f.fd, "ride.srl").code ==
           SPICA_STORE_OK);
    request.gpx_name = "salvage.gpx";
    request.summary_name = "salvage.summary";
    assert(spica_record_flow_input(&flow, &next, &request) == SPICA_ERR_AGAIN);
    assert(flow.options[flow.selected] == SPICA_FLOW_RECOVER);
    assert(spica_record_flow_input(&flow, &confirm, &request) == SPICA_OK);
    assert(flow.runtime.state == SPICA_RUNTIME_RECOVERED);
    assert(!exists(f.fd, "ride.gpx"));
    file_text(f.fd, "salvage.summary", summary, sizeof(summary));
    assert(strstr(summary, "status=recovered\n") != NULL);
    fixture_close(&f);
}

/* A rejected fix never reaches GPX encoding through ride_on_fix, but must
 * still provide a checkpoint clock for earlier accepted, dirty G1P records.
 * These are real linked ride/recorder/storage/probe tests; no mocked APIs. */
static void rejected_fix_durability_bridge(void)
{
    fixture_t f;
    spica_ride_owner_t owner;
    spica_gps_fix_t point = fix_at(INT64_C(1700000000000), 52.0);
    spica_record_probe_t probe;
    spica_owner_result_t outcome;

    fixture_open(&f);
    start(&owner, f.fd);
    assert(spica_ride_owner_fix(&owner, &point, 200u).code == SPICA_OK);
    assert(owner.recorder.pending_checkpoint &&
           owner.recorder.codec.points == 1u &&
           owner.recorder.last_checkpoint_ms == 100u);
    point.valid = false;
    assert(spica_ride_owner_fix(&owner, &point, 1099u).code == SPICA_ERR_INVALID);
    assert(owner.recorder.pending_checkpoint &&
           owner.recorder.last_checkpoint_ms == 100u);
    outcome = spica_ride_owner_fix(&owner, &point, 1100u);
    assert(outcome.code == SPICA_ERR_INVALID &&
           owner.state == SPICA_OWNER_ACTIVE &&
           !owner.recorder.pending_checkpoint &&
           owner.recorder.last_checkpoint_ms == 1100u &&
           owner.recorder.codec.points == 1u);
    assert(spica_ride_owner_fix(&owner, &point, 2200u).code == SPICA_ERR_INVALID);
    assert(owner.recorder.last_checkpoint_ms == 1100u);
    assert(spica_ride_owner_interrupt(&owner).code == SPICA_OK);
    assert(spica_record_probe(f.fd, "ride.srl", &probe).code == SPICA_STORE_OK);
    assert(probe.points == 1u && !probe.finished);
    fixture_close(&f);

    /* A parent-directory fsync fault must be terminal, not silently
     * reported as a harmless bad GPS sample. No GPX is published. */
    fixture_open(&f);
    start(&owner, f.fd);
    point = fix_at(INT64_C(1700000000000), 52.0);
    assert(spica_ride_owner_fix(&owner, &point, 200u).code == SPICA_OK);
    point.valid = false;
    assert(close(f.fd) == 0);
    f.fd = -1;
    outcome = spica_ride_owner_fix(&owner, &point, 1100u);
    assert(outcome.code == SPICA_ERR_IO &&
           outcome.storage.code == SPICA_STORE_DURABILITY_UNKNOWN &&
           owner.state == SPICA_OWNER_FAILED && !owner.recorder.open &&
           owner.recorder.codec.points == 1u);
    f.fd = open(f.path, O_RDONLY | O_DIRECTORY);
    assert(f.fd >= 0);
    assert(spica_record_probe(f.fd, "ride.srl", &probe).code == SPICA_STORE_OK);
    assert(probe.points == 1u && !probe.finished);
    assert(!exists(f.fd, "ride.gpx"));
    fixture_close(&f);
}

/* A brief invalid/stale GPS sample must not join two valid points with
 * an unearned continuous track line. Uses the real ride, codec, SRL1,
 * publisher and probe implementations rather than mocked APIs. */
static void rejected_gps_breaks_track(void)
{
    unsigned mode;
    for (mode = 0u; mode < 3u; ++mode) {
        fixture_t f;
        spica_ride_owner_t owner;
        spica_gps_fix_t bad, good;
        spica_record_probe_t probe;
        char xml[4096];
        fixture_open(&f);
        start(&owner, f.fd);
        one_point(&owner);
        bad = fix_at(INT64_C(1700000001000), 52.00001);
        if (mode == 0u) bad.valid = false;
        else if (mode == 1u) bad.stale = true;
        else bad.utc_ms = 0; /* Ride fix valid; codec rejects bad UTC. */
        assert(spica_ride_owner_fix(&owner, &bad, 2500u).code ==
               SPICA_ERR_INVALID);
        good = fix_at(INT64_C(1700000002000), 52.00002);
        assert(spica_ride_owner_fix(&owner, &good, 3500u).code == SPICA_OK);
        assert(spica_ride_owner_stop(&owner, 3800u).code == SPICA_OK);
        assert(spica_record_probe(f.fd, "ride.srl", &probe).code ==
               SPICA_STORE_OK);
        assert(probe.finished && probe.points == 2u && probe.segments == 2u);
        file_text(f.fd, "ride.gpx", xml, sizeof(xml));
        assert(occurrences(xml, "<trkpt ") == 2u);
        assert(occurrences(xml, "<trkseg>") == 2u);
        fixture_close(&f);
    }
}

int main(void)
{
    rejected_fix_durability_bridge();
    rejected_gps_breaks_track();
    normal_finish();
    clean_restart();
    torn_recovery();
    changed_snapshot_and_corruption();
    preflight_conflict();
    runtime_real_lifecycle();
    runtime_publication_conflicts();
    flow_real_choice_lifecycle();
    puts("Spica GPX real-module restart/integrity integration: PASS");
    return 0;
}
