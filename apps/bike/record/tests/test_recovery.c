#define _POSIX_C_SOURCE 200809L
#include "spica_record_recovery.h"

#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

static spica_record_probe_t simulated;
static spica_store_code_t probe_code;
static spica_store_code_t publish_code;
static spica_store_code_t summary_code;
static bool change_publication;
static bool publish_recovered;
static bool change_during_probe;
static unsigned probes, publications, summaries;

static spica_store_status_t result(spica_store_code_t code)
{
    spica_store_status_t s = {code, 0};
    return s;
}

spica_store_status_t spica_store_from_errno(int err)
{
    spica_store_status_t s = {SPICA_STORE_IO, err};
    return s;
}

spica_store_status_t spica_record_probe(int dirfd, const char *name,
                                        spica_record_probe_t *out)
{
    assert(dirfd >= 0 && strcmp(name, "ride.srl") == 0 && out);
    ++probes;
    if (change_during_probe) {
        struct stat before, after;
        struct timespec delay = {0, 20000000L};
        assert(fstatat(dirfd, name, &before, AT_SYMLINK_NOFOLLOW) == 0);
        assert(nanosleep(&delay, NULL) == 0);
        assert(fchmodat(dirfd, name,
               (before.st_mode & 0777) ^ S_IRGRP, 0) == 0);
        assert(fstatat(dirfd, name, &after, AT_SYMLINK_NOFOLLOW) == 0);
        assert(before.st_ino == after.st_ino && before.st_size == after.st_size);
        assert(before.st_mtim.tv_sec == after.st_mtim.tv_sec &&
               before.st_mtim.tv_nsec == after.st_mtim.tv_nsec);
        assert(before.st_ctim.tv_sec != after.st_ctim.tv_sec ||
               before.st_ctim.tv_nsec != after.st_ctim.tv_nsec);
        change_during_probe = false;
    }
    if (probe_code == SPICA_STORE_OK || probe_code == SPICA_STORE_TORN_TAIL)
        *out = simulated;
    return result(probe_code);
}

spica_store_status_t spica_record_publish(int dirfd, const char *journal,
                                          const char *gpx, bool allowed,
                                          spica_record_publish_info_t *out)
{
    assert(dirfd >= 0 && strcmp(journal, "ride.srl") == 0);
    assert(strcmp(gpx, "ride.gpx") == 0 && allowed && out);
    ++publications;
    if (publish_code != SPICA_STORE_OK) return result(publish_code);
    memset(out, 0, sizeof(*out));
    out->source = simulated;
    out->recovered = publish_recovered;
    if (change_publication) out->source.points += 1u;
    return result(SPICA_STORE_OK);
}

spica_store_status_t spica_record_summary_save(
    int dirfd, const char *gpx, const char *summary,
    const spica_record_publish_info_t *publication,
    const spica_ride_metrics_t *metrics)
{
    assert(dirfd >= 0 && strcmp(gpx, "ride.gpx") == 0);
    assert(strcmp(summary, "ride.summary") == 0);
    assert(publication && publication->recovered && metrics == NULL);
    ++summaries;
    return result(summary_code);
}

static void reset(void)
{
    memset(&simulated, 0, sizeof(simulated));
    simulated.verified_bytes = 213u;
    simulated.points = 2u;
    simulated.segments = 1u;
    simulated.last_utc_ms = 1700000000000LL;
    simulated.last_latitude_deg = 52.0;
    simulated.last_longitude_deg = 21.0;
    simulated.have_point = true;
    probe_code = publish_code = summary_code = SPICA_STORE_OK;
    publish_recovered = true;
    change_publication = change_during_probe = false;
    probes = publications = summaries = 0u;
}

static void expect_no_writes(void)
{
    assert(publications == 0u && summaries == 0u);
}

int main(void)
{
    char dir[] = "/tmp/spica-recovery-XXXXXX";
    spica_record_recovery_view_t observed;
    spica_record_publish_info_t publication;
    spica_store_status_t s;
    int fd, file;

    assert(mkdtemp(dir) != NULL);
    fd = open(dir, O_RDONLY | O_DIRECTORY);
    assert(fd >= 0);

    file = openat(fd, "ride.srl", O_CREAT | O_EXCL | O_RDWR, 0600);
    assert(file >= 0 && ftruncate(file, 213) == 0 && close(file) == 0);

    reset();
    s = spica_record_recovery_inspect(fd, "../ride.srl", &observed);
    assert(s.code == SPICA_STORE_INVALID && probes == 0u);
    s = spica_record_recovery_inspect(fd, "ride.srl", &observed);
    assert(s.code == SPICA_STORE_OK && observed.probe_code == SPICA_STORE_OK);
    assert(observed.source.points == 2u && probes == 1u);
    s = spica_record_recovery_publish(fd, "ride.srl", "ride.gpx",
        "ride.summary", &observed, false, &publication);
    assert(s.code == SPICA_STORE_INVALID && probes == 1u);
    expect_no_writes();
    s = spica_record_recovery_publish(fd, "ride.srl", "ride.gpx",
        "ride.summary", &observed, true, &publication);
    assert(s.code == SPICA_STORE_OK && probes == 2u);
    assert(publications == 1u && summaries == 1u);
    assert(publication.recovered && publication.source.points == 2u);

    reset();
    file = openat(fd, "ride.srl", O_RDWR);
    assert(file >= 0 && ftruncate(file, 214) == 0 && close(file) == 0);
    simulated.torn_tail = true;
    probe_code = SPICA_STORE_TORN_TAIL;
    s = spica_record_recovery_inspect(fd, "ride.srl", &observed);
    assert(s.code == SPICA_STORE_TORN_TAIL && observed.source.torn_tail);
    s = spica_record_recovery_publish(fd, "ride.srl", "ride.gpx",
        "ride.summary", &observed, true, &publication);
    assert(s.code == SPICA_STORE_OK && publications == 1u && summaries == 1u);

    file = openat(fd, "ride.srl", O_RDWR);
    assert(file >= 0 && ftruncate(file, 213) == 0 && close(file) == 0);
    reset();
    simulated.finished = true;
    s = spica_record_recovery_inspect(fd, "ride.srl", &observed);
    assert(s.code == SPICA_STORE_OK && observed.source.finished);
    s = spica_record_recovery_publish(fd, "ride.srl", "ride.gpx",
        "ride.summary", &observed, true, &publication);
    assert(s.code == SPICA_STORE_INVALID);
    expect_no_writes();

    reset();
    probe_code = SPICA_STORE_CORRUPT;
    s = spica_record_recovery_inspect(fd, "ride.srl", &observed);
    assert(s.code == SPICA_STORE_CORRUPT);
    assert(observed.source.verified_bytes == 0u);
    s = spica_record_recovery_publish(fd, "ride.srl", "ride.gpx",
        "ride.summary", &observed, true, &publication);
    assert(s.code == SPICA_STORE_INVALID);
    expect_no_writes();

    /* ctime detects mutations that keep inode, length and mtime stable. */
    reset();
    change_during_probe = true;
    s = spica_record_recovery_inspect(fd, "ride.srl", &observed);
    assert(s.code == SPICA_STORE_BUSY && !change_during_probe);
    assert(observed.probe_code == SPICA_STORE_INVALID);
    expect_no_writes();

    reset();
    s = spica_record_recovery_inspect(fd, "ride.srl", &observed);
    assert(s.code == SPICA_STORE_OK);
    {
        struct stat before, after;
        struct timespec delay = {0, 20000000L};
        assert(fstatat(fd, "ride.srl", &before, AT_SYMLINK_NOFOLLOW) == 0);
        assert(nanosleep(&delay, NULL) == 0);
        assert(fchmodat(fd, "ride.srl",
               (before.st_mode & 0777) ^ S_IRGRP, 0) == 0);
        assert(fstatat(fd, "ride.srl", &after, AT_SYMLINK_NOFOLLOW) == 0);
        assert(before.st_size == after.st_size && before.st_ino == after.st_ino);
        assert(before.st_mtim.tv_sec == after.st_mtim.tv_sec &&
               before.st_mtim.tv_nsec == after.st_mtim.tv_nsec);
        assert(before.st_ctim.tv_sec != after.st_ctim.tv_sec ||
               before.st_ctim.tv_nsec != after.st_ctim.tv_nsec);
    }
    s = spica_record_recovery_publish(fd, "ride.srl", "ride.gpx",
        "ride.summary", &observed, true, &publication);
    assert(s.code == SPICA_STORE_BUSY);
    expect_no_writes();

    reset();
    (void)spica_record_recovery_inspect(fd, "ride.srl", &observed);
    simulated.points += 1u; /* Changed since explicit authorization. */
    s = spica_record_recovery_publish(fd, "ride.srl", "ride.gpx",
        "ride.summary", &observed, true, &publication);
    assert(s.code == SPICA_STORE_BUSY);
    expect_no_writes();

    reset();
    (void)spica_record_recovery_inspect(fd, "ride.srl", &observed);
    probe_code = SPICA_STORE_CORRUPT;
    s = spica_record_recovery_publish(fd, "ride.srl", "ride.gpx",
        "ride.summary", &observed, true, &publication);
    assert(s.code == SPICA_STORE_CORRUPT);
    expect_no_writes();

    reset();
    (void)spica_record_recovery_inspect(fd, "ride.srl", &observed);
    /* The file's identity/length matters even when mock probe metadata stays. */
    file = openat(fd, "ride.srl", O_RDWR);
    assert(file >= 0 && ftruncate(file, 215) == 0 && close(file) == 0);
    s = spica_record_recovery_publish(fd, "ride.srl", "ride.gpx",
        "ride.summary", &observed, true, &publication);
    assert(s.code == SPICA_STORE_BUSY);
    expect_no_writes();
    file = openat(fd, "ride.srl", O_RDWR);
    assert(file >= 0 && ftruncate(file, 213) == 0 && close(file) == 0);

    reset();
    (void)spica_record_recovery_inspect(fd, "ride.srl", &observed);
    s = spica_record_recovery_publish(fd, "ride.srl", "../ride.gpx",
        "ride.summary", &observed, true, &publication);
    assert(s.code == SPICA_STORE_INVALID);
    s = spica_record_recovery_publish(fd, "ride.srl", "ride.gpx",
        ".", &observed, true, &publication);
    assert(s.code == SPICA_STORE_INVALID);
    expect_no_writes();

    reset();
    (void)spica_record_recovery_inspect(fd, "ride.srl", &observed);
    file = openat(fd, "ride.summary", O_CREAT | O_EXCL | O_WRONLY, 0600);
    assert(file >= 0 && close(file) == 0);
    s = spica_record_recovery_publish(fd, "ride.srl", "ride.gpx",
        "ride.summary", &observed, true, &publication);
    assert(s.code == SPICA_STORE_BUSY);
    expect_no_writes();
    assert(unlinkat(fd, "ride.summary", 0) == 0);
    file = openat(fd, ".ride.summary.pending", O_CREAT | O_EXCL | O_WRONLY, 0600);
    assert(file >= 0 && close(file) == 0);
    s = spica_record_recovery_publish(fd, "ride.srl", "ride.gpx",
        "ride.summary", &observed, true, &publication);
    assert(s.code == SPICA_STORE_BUSY);
    expect_no_writes();
    assert(unlinkat(fd, ".ride.summary.pending", 0) == 0);

    reset();
    (void)spica_record_recovery_inspect(fd, "ride.srl", &observed);
    publish_code = SPICA_STORE_DURABILITY_UNKNOWN;
    s = spica_record_recovery_publish(fd, "ride.srl", "ride.gpx",
        "ride.summary", &observed, true, &publication);
    assert(s.code == SPICA_STORE_DURABILITY_UNKNOWN);
    assert(publications == 1u && summaries == 0u);

    reset();
    (void)spica_record_recovery_inspect(fd, "ride.srl", &observed);
    summary_code = SPICA_STORE_NO_SPACE;
    s = spica_record_recovery_publish(fd, "ride.srl", "ride.gpx",
        "ride.summary", &observed, true, &publication);
    assert(s.code == SPICA_STORE_NO_SPACE);
    assert(publications == 1u && summaries == 1u);
    assert(publication.recovered); /* GPX may already exist. */

    reset();
    (void)spica_record_recovery_inspect(fd, "ride.srl", &observed);
    change_publication = true;
    s = spica_record_recovery_publish(fd, "ride.srl", "ride.gpx",
        "ride.summary", &observed, true, &publication);
    assert(s.code == SPICA_STORE_DURABILITY_UNKNOWN && summaries == 0u);
    assert(publication.recovered && publications == 1u);

    reset();
    (void)spica_record_recovery_inspect(fd, "ride.srl", &observed);
    publish_recovered = false;
    s = spica_record_recovery_publish(fd, "ride.srl", "ride.gpx",
        "ride.summary", &observed, true, &publication);
    assert(s.code == SPICA_STORE_DURABILITY_UNKNOWN && summaries == 0u);
    assert(!publication.recovered && publications == 1u);

    assert(unlinkat(fd, "ride.srl", 0) == 0);
    assert(close(fd) == 0 && rmdir(dir) == 0);
    puts("spica GPX owner-authorized recovery: PASS");
    return 0;
}
