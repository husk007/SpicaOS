#define _POSIX_C_SOURCE 200809L
#include "spica_record.h"

#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <unistd.h>

#define UTC_0 INT64_C(1792746000123)

static spica_gps_fix_t sample(int64_t utc_ms, double lat)
{
    spica_gps_fix_t fix;
    memset(&fix, 0, sizeof(fix));
    fix.valid = true;
    fix.latitude_deg = lat;
    fix.longitude_deg = 21.0;
    fix.speed_mps = 5.0f;
    fix.altitude_m = 103.7f;
    fix.fix_quality = 1u;
    fix.utc_ms = utc_ms;
    return fix;
}

static size_t scan_count(int dirfd, const char *name)
{
    size_t count = 0;
    uint64_t end = 0;
    assert(spica_store_log_scan(dirfd, name, &end, &count).code == SPICA_STORE_OK);
    assert(end != 0u);
    return count;
}

static int temp_dir(char *name)
{
    char *path = mkdtemp(name);
    assert(path != NULL);
    int fd = open(path, O_RDONLY | O_DIRECTORY);
    assert(fd >= 0);
    return fd;
}

static void test_finished_and_filtered(void)
{
    char name[] = "/tmp/spica-record-XXXXXX";
    int dirfd = temp_dir(name);
    spica_recorder_t r, second;
    spica_gpx_config_t config = spica_gpx_default_config();
    spica_gps_fix_t fix = sample(UTC_0, 52.0);
    spica_record_init(&r);
    assert(spica_record_begin(&r, dirfd, "ride.srl", &config, 5000u, 1000u).code == SPICA_OK);
    assert(scan_count(dirfd, "ride.srl") == 1u);
    assert(r.last_checkpoint_ms == 1000u && !r.pending_checkpoint);
    assert(spica_record_fix(&r, &fix, true, 2000u).code == SPICA_OK);
    assert(r.codec.points == 1u && r.pending_checkpoint);
    fix.utc_ms += 50;
    assert(spica_record_fix(&r, &fix, true, 2050u).code == SPICA_ERR_AGAIN);
    assert(r.codec.points == 1u);
    fix.valid = false;
    assert(spica_record_fix(&r, &fix, true, 3000u).code == SPICA_ERR_INVALID);
    fix.valid = true;
    fix.utc_ms = UTC_0 + 1000;
    fix.latitude_deg += 0.00002;
    assert(spica_record_fix(&r, &fix, true, 6000u).code == SPICA_OK);
    assert(r.last_checkpoint_ms == 6000u && !r.pending_checkpoint);
    assert(spica_record_fix(&r, &fix, false, 7000u).code == SPICA_ERR_AGAIN);
    assert(spica_record_checkpoint(&r, 7000u).code == SPICA_OK);
    fix.utc_ms += 1000;
    fix.latitude_deg += 0.00002;
    assert(spica_record_fix(&r, &fix, true, 8000u).code == SPICA_OK);
    assert(r.codec.segments == 2u && r.pending_checkpoint);
    assert(spica_record_finish(&r, 9000u).code == SPICA_OK);
    assert(!r.pending_checkpoint);
    assert(r.finished && scan_count(dirfd, "ride.srl") == 5u);
    assert(spica_record_finish(&r, 10000u).code == SPICA_ERR_INVALID);
    assert(spica_record_fix(&r, &fix, true, 10000u).code == SPICA_ERR_INVALID);
    assert(spica_record_close(&r).code == SPICA_OK);
    spica_record_init(&second);
    assert(spica_record_begin(&second, dirfd, "ride.srl", &config, 5000u, 0u).code == SPICA_ERR_IO);
    assert(second.finished == false && second.open == false);
    assert(scan_count(dirfd, "ride.srl") == 5u);
    assert(unlinkat(dirfd, "ride.srl", 0) == 0);
    assert(close(dirfd) == 0);
    assert(rmdir(name) == 0);
}

static void test_torn_and_corrupt_recovery(void)
{
    char name[] = "/tmp/spica-record-XXXXXX";
    int dirfd = temp_dir(name);
    int fd;
    uint64_t end;
    size_t count;
    spica_recorder_t r;
    spica_gpx_config_t config = spica_gpx_default_config();
    spica_gps_fix_t fix = sample(UTC_0, 52.0);
    spica_record_init(&r);
    assert(spica_record_begin(&r, dirfd, "torn.srl", &config, 10000u, 0u).code == SPICA_OK);
    assert(spica_record_fix(&r, &fix, true, 1000u).code == SPICA_OK);
    assert(spica_record_close(&r).code == SPICA_OK);
    /* An unfinished journal is still owned by the consumed recorder object.
     * New rides and recovery require a separately initialized instance. */
    assert(spica_record_begin(&r, dirfd, "reused.srl", &config,
                              10000u, 2000u).code == SPICA_ERR_INVALID);
    errno = 0;
    assert(fstatat(dirfd, "reused.srl", &(struct stat){0},
                   AT_SYMLINK_NOFOLLOW) == -1 && errno == ENOENT);
    fd = openat(dirfd, "torn.srl", O_WRONLY | O_APPEND);
    assert(fd >= 0);
    assert(write(fd, "SRL", 3u) == 3);
    assert(close(fd) == 0);
    assert(spica_store_log_scan(dirfd, "torn.srl", &end, &count).code == SPICA_STORE_TORN_TAIL);
    assert(count == 2u);
    assert(spica_store_log_recover(dirfd, "torn.srl", &end).code == SPICA_STORE_OK);
    assert(scan_count(dirfd, "torn.srl") == 2u);
    fd = openat(dirfd, "torn.srl", O_RDWR);
    assert(fd >= 0);
    assert(pwrite(fd, "X", 1u, 0) == 1);
    assert(close(fd) == 0);
    assert(spica_store_log_scan(dirfd, "torn.srl", &end, &count).code == SPICA_STORE_CORRUPT);
    assert(spica_store_log_recover(dirfd, "torn.srl", &end).code == SPICA_STORE_CORRUPT);
    assert(unlinkat(dirfd, "torn.srl", 0) == 0);
    assert(close(dirfd) == 0);
    assert(rmdir(name) == 0);
}

static void test_validation_and_failed_checkpoint(void)
{
    char name[] = "/tmp/spica-record-XXXXXX";
    int dirfd = temp_dir(name);
    spica_recorder_t r;
    spica_gpx_config_t config = spica_gpx_default_config();
    spica_gps_fix_t fix = sample(UTC_0, 52.0);
    spica_record_init(&r);
    assert(spica_record_begin(&r, dirfd, "../escape", &config, 5000u, 0u).code == SPICA_ERR_INVALID);
    assert(spica_record_begin(&r, dirfd, "ride.srl", &config, 0u, 0u).code == SPICA_ERR_INVALID);
    assert(symlinkat("/dev/null", dirfd, "link.srl") == 0);
    assert(spica_record_begin(&r, dirfd, "link.srl", &config, 5000u, 0u).code == SPICA_ERR_IO);
    assert(spica_record_begin(&r, dirfd, "ride.srl", &config, 5000u, 0u).code == SPICA_OK);
    assert(spica_record_finish(&r, UINT64_MAX).code == SPICA_OK);
    assert(spica_record_close(&r).code == SPICA_OK);
    assert(unlinkat(dirfd, "ride.srl", 0) == 0);
    assert(unlinkat(dirfd, "link.srl", 0) == 0);

    spica_record_init(&r);
    assert(spica_record_begin(&r, dirfd, "fail.srl", &config, 5000u, 1000u).code == SPICA_OK);
    assert(spica_record_checkpoint(&r, 999u).code == SPICA_ERR_INVALID);
    assert(spica_record_fix(&r, &fix, true, 500u).code == SPICA_ERR_INVALID);
    assert(spica_record_fix(&r, &fix, true, 2000u).code == SPICA_OK);
    /* Simulate an unavailable borrowed directory handle for directory fsync. */
    assert(close(dirfd) == 0);
    spica_record_result_t result = spica_record_checkpoint(&r, 3000u);
    assert(result.code == SPICA_ERR_IO);
    assert(result.storage.code == SPICA_STORE_DURABILITY_UNKNOWN);
    assert(r.failed);
    assert(spica_record_fix(&r, &fix, true, 4000u).code == SPICA_ERR_INVALID);
    assert(spica_record_close(&r).code == SPICA_OK);
    dirfd = open(name, O_RDONLY | O_DIRECTORY);
    assert(dirfd >= 0);
    assert(scan_count(dirfd, "fail.srl") == 2u);
    assert(unlinkat(dirfd, "fail.srl", 0) == 0);
    assert(close(dirfd) == 0);
    assert(rmdir(name) == 0);
}

/* A fix may be appended after the last file checkpoint. Reject a clock
 * rollback relative to that accepted point, not merely the older checkpoint.
 * In particular, STOP must not append a G1F footer before noticing rollback. */
static void test_control_clock_rollback_after_point(void)
{
    char name[] = "/tmp/spica-record-clock-XXXXXX";
    int dirfd = temp_dir(name);
    spica_recorder_t recorder;
    spica_gpx_config_t config = spica_gpx_default_config();
    spica_gps_fix_t fix = sample(UTC_0, 52.0);

    spica_record_init(&recorder);
    assert(spica_record_begin(&recorder, dirfd, "clock.srl",
                              &config, 10000u, 1000u).code == SPICA_OK);
    assert(spica_record_fix(&recorder, &fix, true, 4000u).code == SPICA_OK);
    assert(recorder.codec.have_point && recorder.codec.last_monotonic_ms == 4000u);
    assert(recorder.last_checkpoint_ms == 1000u && recorder.pending_checkpoint);
    assert(scan_count(dirfd, "clock.srl") == 2u);

    assert(spica_record_checkpoint(&recorder, 2000u).code == SPICA_ERR_INVALID);
    assert(spica_record_finish(&recorder, 2500u).code == SPICA_ERR_INVALID);
    assert(!recorder.finished && !recorder.failed && recorder.pending_checkpoint);
    assert(recorder.last_checkpoint_ms == 1000u);
    assert(scan_count(dirfd, "clock.srl") == 2u); /* No premature footer. */

    assert(spica_record_checkpoint(&recorder, 4000u).code == SPICA_OK);
    assert(!recorder.pending_checkpoint && recorder.last_checkpoint_ms == 4000u);
    assert(spica_record_finish(&recorder, 5000u).code == SPICA_OK);
    assert(recorder.finished && scan_count(dirfd, "clock.srl") == 3u);
    assert(spica_record_close(&recorder).code == SPICA_OK);
    assert(unlinkat(dirfd, "clock.srl", 0) == 0);
    assert(close(dirfd) == 0);
    assert(rmdir(name) == 0);
}

/* Regression for the old reserve-close-reopen gap: a fresh recorder must
 * retain the exclusively created inode under an advisory writer lock.
 * Independent opens cannot acquire a second writer lock until close. */
static void test_fresh_journal_stays_locked(void)
{
    char name[] = "/tmp/spica-record-lock-XXXXXX";
    spica_gpx_config_t config = spica_gpx_default_config();
    spica_recorder_t recorder;
    struct stat writer_stat, observer_stat;
    int dirfd = temp_dir(name);
    int observer;
    spica_record_init(&recorder);
    assert(spica_record_begin(&recorder, dirfd, "fresh.srl", &config,
                              5000u, 1000u).code == SPICA_OK);
    observer = openat(dirfd, "fresh.srl", O_RDWR | O_NOFOLLOW);
    assert(observer >= 0);
    assert(fstat(recorder.journal.fd, &writer_stat) == 0);
    assert(fstat(observer, &observer_stat) == 0);
    assert(writer_stat.st_dev == observer_stat.st_dev &&
           writer_stat.st_ino == observer_stat.st_ino);
    errno = 0;
    assert(flock(observer, LOCK_EX | LOCK_NB) == -1);
    assert(errno == EWOULDBLOCK || errno == EAGAIN);
    assert(spica_record_finish(&recorder, 2000u).code == SPICA_OK);
    assert(spica_record_close(&recorder).code == SPICA_OK);
    assert(flock(observer, LOCK_EX | LOCK_NB) == 0);
    assert(flock(observer, LOCK_UN) == 0);
    assert(close(observer) == 0);
    assert(unlinkat(dirfd, "fresh.srl", 0) == 0);
    assert(close(dirfd) == 0);
    assert(rmdir(name) == 0);
}

/* A fresh recorder must have a fully released, healthy inner SRL1 log.
 * An orphaned borrowed directory descriptor or latched log failure must
 * never be overwritten by fresh journal creation. */
static void test_reject_inconsistent_idle_journal(void)
{
    char folder[] = "/tmp/spica-record-inner-XXXXXX";
    int dirfd = temp_dir(folder);
    spica_recorder_t recorder;
    spica_gpx_config_t config = spica_gpx_default_config();
    unsigned variant;

    for (variant = 0u; variant < 2u; ++variant) {
        spica_record_init(&recorder);
        if (variant == 0u)
            recorder.journal.dirfd = dirfd;
        else
            recorder.journal.failed = true;
        assert(spica_record_begin(&recorder, dirfd, "unexpected.srl",
                                  &config, 5000u, 0u).code == SPICA_ERR_INVALID);
        assert(!recorder.open && !recorder.used && recorder.journal.fd == -1);
        errno = 0;
        assert(fstatat(dirfd, "unexpected.srl", &(struct stat){0},
                       AT_SYMLINK_NOFOLLOW) == -1 && errno == ENOENT);
    }
    assert(close(dirfd) == 0 && rmdir(folder) == 0);
}

/* GPX throttling is not a reason to leave earlier appended journal records
 * pending indefinitely. A filtered in-recording fix may advance the durability
 * checkpoint without appending a G1P point or changing the accepted anchor. */
static void test_filtered_fix_checkpoint_deadline(void)
{
    char folder[] = "/tmp/spica-filtered-checkpoint-XXXXXX";
    int dirfd = temp_dir(folder);
    spica_recorder_t recorder;
    spica_gpx_config_t config = spica_gpx_default_config();
    spica_gps_fix_t fix = sample(UTC_0, 52.0);

    config.min_sample_ms = 10000u; /* Longer than the durability deadline. */
    spica_record_init(&recorder);
    assert(spica_record_begin(&recorder, dirfd, "filtered.srl",
                              &config, 2000u, 0u).code == SPICA_OK);
    assert(spica_record_fix(&recorder, &fix, true, 1000u).code == SPICA_OK);
    assert(recorder.pending_checkpoint && recorder.last_checkpoint_ms == 0u);
    assert(scan_count(dirfd, "filtered.srl") == 2u);

    fix.utc_ms += 1000;
    assert(spica_record_fix(&recorder, &fix, true, 3000u).code ==
           SPICA_ERR_AGAIN);
    assert(!recorder.pending_checkpoint && recorder.last_checkpoint_ms == 3000u);
    assert(recorder.codec.points == 1u && recorder.codec.segments == 1u);
    assert(recorder.codec.last_monotonic_ms == 1000u);
    assert(scan_count(dirfd, "filtered.srl") == 2u);
    fix.utc_ms += 1000;
    assert(spica_record_fix(&recorder, &fix, true, 4000u).code ==
           SPICA_ERR_AGAIN);
    assert(recorder.last_checkpoint_ms == 3000u);
    assert(scan_count(dirfd, "filtered.srl") == 2u);

    fix.utc_ms = UTC_0 + 12000;
    assert(spica_record_fix(&recorder, &fix, true, 12000u).code == SPICA_OK);
    assert(recorder.codec.points == 2u && recorder.codec.segments == 2u);
    assert(scan_count(dirfd, "filtered.srl") == 3u);
    assert(spica_record_finish(&recorder, 13000u).code == SPICA_OK);
    assert(spica_record_close(&recorder).code == SPICA_OK);
    assert(scan_count(dirfd, "filtered.srl") == 4u);
    assert(unlinkat(dirfd, "filtered.srl", 0) == 0);
    assert(close(dirfd) == 0);
    assert(rmdir(folder) == 0);
}

/* A filtered-fix checkpoint failure must be reported as IO and latch the
 * recorder, rather than quietly returning AGAIN as if nothing happened. */
static void test_filtered_fix_checkpoint_failure(void)
{
    char folder[] = "/tmp/spica-filtered-fault-XXXXXX";
    int dirfd = temp_dir(folder);
    spica_recorder_t recorder;
    spica_record_result_t result;
    spica_gpx_config_t config = spica_gpx_default_config();
    spica_gps_fix_t fix = sample(UTC_0, 52.0);

    config.min_sample_ms = 10000u;
    spica_record_init(&recorder);
    assert(spica_record_begin(&recorder, dirfd, "fault.srl",
                              &config, 2000u, 0u).code == SPICA_OK);
    assert(spica_record_fix(&recorder, &fix, true, 1000u).code == SPICA_OK);
    assert(recorder.pending_checkpoint);
    /* Inject a parent-directory fsync fault without touching phone storage. */
    assert(close(dirfd) == 0);
    fix.utc_ms += 1000;
    result = spica_record_fix(&recorder, &fix, true, 3000u);
    assert(result.code == SPICA_ERR_IO);
    assert(result.storage.code == SPICA_STORE_DURABILITY_UNKNOWN);
    assert(recorder.failed && recorder.pending_checkpoint);
    assert(recorder.codec.points == 1u);
    assert(spica_record_fix(&recorder, &fix, true, 4000u).code ==
           SPICA_ERR_INVALID);
    assert(spica_record_close(&recorder).code == SPICA_OK);
    dirfd = open(folder, O_RDONLY | O_DIRECTORY);
    assert(dirfd >= 0);
    assert(scan_count(dirfd, "fault.srl") == 2u);
    assert(unlinkat(dirfd, "fault.srl", 0) == 0);
    assert(close(dirfd) == 0);
    assert(rmdir(folder) == 0);
}

/* A rejected GPS sample must not indefinitely postpone durability for the
 * earlier accepted point. INVALID remains INVALID after a successful sync;
 * invalid samples never add track points or move the accepted GPS anchor. */
static void test_invalid_fix_checkpoint_deadline(void)
{
    char folder[] = "/tmp/spica-invalid-checkpoint-XXXXXX";
    int dirfd = temp_dir(folder);
    spica_recorder_t recorder;
    spica_gpx_config_t config = spica_gpx_default_config();
    spica_gps_fix_t fix = sample(UTC_0, 52.0);

    spica_record_init(&recorder);
    assert(spica_record_begin(&recorder, dirfd, "invalid.srl",
                              &config, 2000u, 0u).code == SPICA_OK);
    assert(spica_record_fix(&recorder, &fix, true, 1000u).code == SPICA_OK);
    assert(recorder.pending_checkpoint && recorder.codec.points == 1u);
    fix.valid = false;
    assert(spica_record_fix(&recorder, &fix, true, 1999u).code ==
           SPICA_ERR_INVALID);
    assert(recorder.pending_checkpoint && recorder.last_checkpoint_ms == 0u);
    assert(spica_record_fix(&recorder, &fix, true, 3000u).code ==
           SPICA_ERR_INVALID);
    assert(!recorder.pending_checkpoint && recorder.last_checkpoint_ms == 3000u);
    assert(recorder.codec.points == 1u && recorder.codec.segments == 1u);
    assert(recorder.codec.last_monotonic_ms == 1000u);
    assert(scan_count(dirfd, "invalid.srl") == 2u);
    /* No redundant checkpoint when there are no outstanding writes. */
    assert(spica_record_fix(&recorder, NULL, true, 4000u).code ==
           SPICA_ERR_INVALID);
    assert(recorder.last_checkpoint_ms == 3000u);

    fix.valid = true;
    fix.utc_ms += 1000;
    fix.latitude_deg += 0.00002;
    assert(spica_record_fix(&recorder, &fix, true, 5000u).code == SPICA_OK);
    assert(recorder.codec.points == 2u);
    assert(spica_record_finish(&recorder, 6000u).code == SPICA_OK);
    assert(spica_record_close(&recorder).code == SPICA_OK);
    assert(scan_count(dirfd, "invalid.srl") == 4u);
    assert(unlinkat(dirfd, "invalid.srl", 0) == 0);
    assert(close(dirfd) == 0 && rmdir(folder) == 0);
}

/* A failed checkpoint triggered by invalid GPS still reports IO, retains
 * dirty-journal evidence and latches failure rather than returning INVALID. */
static void test_invalid_fix_checkpoint_failure(void)
{
    char folder[] = "/tmp/spica-invalid-fault-XXXXXX";
    int dirfd = temp_dir(folder);
    spica_recorder_t recorder;
    spica_record_result_t result;
    spica_gpx_config_t config = spica_gpx_default_config();
    spica_gps_fix_t fix = sample(UTC_0, 52.0);

    spica_record_init(&recorder);
    assert(spica_record_begin(&recorder, dirfd, "fault.srl",
                              &config, 2000u, 0u).code == SPICA_OK);
    assert(spica_record_fix(&recorder, &fix, true, 1000u).code == SPICA_OK);
    assert(recorder.pending_checkpoint);
    assert(close(dirfd) == 0); /* Host-only borrowed-dirfd fsync fault. */
    fix.valid = false;
    result = spica_record_fix(&recorder, &fix, true, 3000u);
    assert(result.code == SPICA_ERR_IO);
    assert(result.storage.code == SPICA_STORE_DURABILITY_UNKNOWN);
    assert(recorder.failed && recorder.pending_checkpoint);
    assert(recorder.codec.points == 1u);
    assert(spica_record_fix(&recorder, &fix, true, 4000u).code ==
           SPICA_ERR_INVALID);
    assert(spica_record_close(&recorder).code == SPICA_OK);
    dirfd = open(folder, O_RDONLY | O_DIRECTORY);
    assert(dirfd >= 0);
    assert(scan_count(dirfd, "fault.srl") == 2u);
    assert(unlinkat(dirfd, "fault.srl", 0) == 0);
    assert(close(dirfd) == 0 && rmdir(folder) == 0);
}

/* A non-recording fix is a GPX segment boundary, but only if its clock is
 * current. An out-of-order pause between the last checkpoint and a newer
 * accepted point must not change the in-memory segment state or journal. */
static void test_stale_nonrecording_clock_does_not_split(void)
{
    char folder[] = "/tmp/spica-stale-pause-XXXXXX";
    int dirfd = temp_dir(folder);
    spica_recorder_t recorder;
    spica_gpx_config_t config = spica_gpx_default_config();
    spica_gps_fix_t fix = sample(UTC_0, 52.0);

    spica_record_init(&recorder);
    assert(spica_record_begin(&recorder, dirfd, "pause.srl",
                              &config, 10000u, 1000u).code == SPICA_OK);
    assert(spica_record_fix(&recorder, &fix, true, 4000u).code == SPICA_OK);
    assert(recorder.pending_checkpoint && recorder.last_checkpoint_ms == 1000u);
    assert(!recorder.codec.segment_break && recorder.codec.points == 1u);
    assert(spica_record_fix(&recorder, NULL, false, 2000u).code ==
           SPICA_ERR_INVALID);
    assert(!recorder.codec.segment_break && recorder.codec.points == 1u);
    assert(recorder.codec.last_monotonic_ms == 4000u);
    assert(recorder.pending_checkpoint && recorder.last_checkpoint_ms == 1000u);
    assert(scan_count(dirfd, "pause.srl") == 2u);

    fix.utc_ms += 1000;
    fix.latitude_deg += 0.00002;
    assert(spica_record_fix(&recorder, &fix, true, 5000u).code == SPICA_OK);
    assert(recorder.codec.points == 2u && recorder.codec.segments == 1u);
    /* A real, forward-clock pause must still split the next valid point. */
    assert(spica_record_fix(&recorder, NULL, false, 5500u).code ==
           SPICA_ERR_AGAIN);
    assert(recorder.codec.segment_break);
    fix.utc_ms += 1000;
    fix.latitude_deg += 0.00002;
    /* A delayed fix between the last point and pause must not append. */
    assert(spica_record_fix(&recorder, &fix, true, 5250u).code ==
           SPICA_ERR_INVALID);
    assert(spica_record_fix(&recorder, &fix, true, 5500u).code ==
           SPICA_ERR_INVALID);
    assert(recorder.codec.points == 2u && recorder.codec.segments == 1u);
    assert(recorder.codec.segment_break && scan_count(dirfd, "pause.srl") == 3u);
    assert(spica_record_fix(&recorder, &fix, true, 6000u).code == SPICA_OK);
    assert(recorder.codec.points == 3u && recorder.codec.segments == 2u);
    assert(spica_record_finish(&recorder, 7000u).code == SPICA_OK);
    assert(spica_record_close(&recorder).code == SPICA_OK);
    assert(scan_count(dirfd, "pause.srl") == 5u);
    assert(unlinkat(dirfd, "pause.srl", 0) == 0);
    assert(close(dirfd) == 0);
    assert(rmdir(folder) == 0);
}

/* A failed close is terminal, even though storage has invalidated the fd.
 * Force EBADF only on an owned temporary-host journal (no phone I/O). */
static void test_close_failure_latches_recorder_fault(void)
{
    char folder[] = "/tmp/spica-record-close-XXXXXX";
    int dirfd = temp_dir(folder);
    spica_recorder_t recorder;
    spica_record_result_t result;
    spica_gpx_config_t config = spica_gpx_default_config();

    spica_record_init(&recorder);
    assert(spica_record_begin(&recorder, dirfd, "close.srl",
                              &config, 5000u, 1000u).code == SPICA_OK);
    assert(close(recorder.journal.fd) == 0);
    result = spica_record_close(&recorder);
    assert(result.code == SPICA_ERR_IO);
    assert(result.storage.code == SPICA_STORE_DURABILITY_UNKNOWN);
    assert(result.storage.sys_errno == EBADF);
    assert(recorder.failed && !recorder.open);
    assert(recorder.journal.fd == -1 && recorder.journal.dirfd == -1);
    assert(spica_record_close(&recorder).code == SPICA_ERR_INVALID);
    assert(unlinkat(dirfd, "close.srl", 0) == 0);
    assert(close(dirfd) == 0);
    assert(rmdir(folder) == 0);
}

/* A ride paused before its first fix must not append queued older samples. */
static void test_pause_before_first_recorded_fix(void)
{
    char folder[] = "/tmp/spica-empty-pause-XXXXXX";
    int dirfd = temp_dir(folder);
    spica_recorder_t recorder;
    spica_gpx_config_t config = spica_gpx_default_config();
    spica_gps_fix_t fix = sample(UTC_0, 52.0);

    spica_record_init(&recorder);
    assert(spica_record_begin(&recorder, dirfd, "empty.srl",
                              &config, 10000u, 1000u).code == SPICA_OK);
    assert(scan_count(dirfd, "empty.srl") == 1u);
    assert(spica_record_fix(&recorder, NULL, false, 3000u).code == SPICA_ERR_AGAIN);
    assert(recorder.codec.have_pause && !recorder.codec.have_point);
    assert(spica_record_fix(&recorder, &fix, true, 2000u).code == SPICA_ERR_INVALID);
    assert(spica_record_fix(&recorder, &fix, true, 3000u).code == SPICA_ERR_INVALID);
    assert(recorder.codec.points == 0u && scan_count(dirfd, "empty.srl") == 1u);
    assert(spica_record_fix(&recorder, &fix, true, 4000u).code == SPICA_OK);
    assert(recorder.codec.points == 1u && recorder.codec.segments == 1u);
    assert(spica_record_finish(&recorder, 5000u).code == SPICA_OK);
    assert(spica_record_close(&recorder).code == SPICA_OK);
    assert(scan_count(dirfd, "empty.srl") == 3u);
    assert(unlinkat(dirfd, "empty.srl", 0) == 0);
    assert(close(dirfd) == 0);
    assert(rmdir(folder) == 0);
}

static void emit_fixture(const char *directory)
{
    int dirfd = open(directory, O_RDONLY | O_DIRECTORY);
    spica_gpx_config_t config = spica_gpx_default_config();
    spica_gps_fix_t fix = sample(UTC_0, 52.0);
    spica_recorder_t recorder;
    assert(dirfd >= 0);
    spica_record_init(&recorder);
    assert(spica_record_begin(&recorder, dirfd, "complete.srl", &config, 3000u, 0u).code == SPICA_OK);
    assert(spica_record_fix(&recorder, &fix, true, 1000u).code == SPICA_OK);
    assert(spica_record_fix(&recorder, &fix, false, 1500u).code == SPICA_ERR_AGAIN);
    fix.utc_ms += 1000;
    fix.latitude_deg += 0.00002;
    assert(spica_record_fix(&recorder, &fix, true, 2000u).code == SPICA_OK);
    assert(spica_record_finish(&recorder, 3000u).code == SPICA_OK);
    assert(spica_record_close(&recorder).code == SPICA_OK);
    spica_record_init(&recorder);
    assert(spica_record_begin(&recorder, dirfd, "unfinished.srl", &config, 3000u, 0u).code == SPICA_OK);
    assert(spica_record_fix(&recorder, &fix, true, 2000u).code == SPICA_OK);
    assert(spica_record_close(&recorder).code == SPICA_OK);
    assert(close(dirfd) == 0);
}

int main(int argc, char **argv)
{
    if (argc == 3 && strcmp(argv[1], "--emit") == 0) {
        emit_fixture(argv[2]);
        return 0;
    }
    assert(argc == 1);
    test_finished_and_filtered();
    test_torn_and_corrupt_recovery();
    test_validation_and_failed_checkpoint();
    test_control_clock_rollback_after_point();
    test_fresh_journal_stays_locked();
    test_reject_inconsistent_idle_journal();
    test_filtered_fix_checkpoint_deadline();
    test_filtered_fix_checkpoint_failure();
    test_invalid_fix_checkpoint_deadline();
    test_invalid_fix_checkpoint_failure();
    test_stale_nonrecording_clock_does_not_split();
    test_pause_before_first_recorded_fix();
    test_close_failure_latches_recorder_fault();
    puts("Spica GPX persistent journal writer host tests: OK");
    return 0;
}
