#define _POSIX_C_SOURCE 200809L
#include "spica_record.h"
#include "spica_record_probe.h"

#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

/* GNU/Linux linker --wrap fixture: a writer ignoring flock changes an
 * EARLIER valid point after the second semantic scan but before it returns.
 * Recomputed SRL1 checksum, same file size/count/tail fix; only the inode
 * mtime/ctime reveal the invalidated pre-approval snapshot. No target I/O. */
static bool inject_change;
static bool changed;
static unsigned probe_calls;
static bool fail_cleanup_close;
static bool close_fault_injected;

int __real_close(int fd);
int __wrap_close(int fd)
{
    if (fail_cleanup_close && changed && !close_fault_injected) {
        /* Simulate the OS reporting EIO after the descriptor is consumed.
         * A second close is never a safe retry of that fd. */
        assert(__real_close(fd) == 0);
        close_fault_injected = true;
        errno = EIO;
        return -1;
    }
    return __real_close(fd);
}

spica_store_status_t __real_spica_record_probe(int dirfd, const char *name,
                                                spica_record_probe_t *out);

static uint32_t checksum(const unsigned char *data, size_t count)
{
    uint32_t value = UINT32_C(2166136261);
    size_t i;
    for (i = 0u; i < count; ++i)
        value = (value ^ data[i]) * UINT32_C(16777619);
    return value;
}

static size_t payload_size(const unsigned char header[10])
{
    assert(memcmp(header, "SRL1", 4u) == 0);
    return (size_t)header[4] | ((size_t)header[5] << 8);
}

static void replace_earlier_point(int dirfd, const char *name)
{
    unsigned char header[10], payload[SPICA_STORE_MAX_RECORD];
    struct stat previous;
    struct timespec times[2];
    size_t first_size, point_size, i;
    off_t start;
    uint32_t hash;
    int fd = openat(dirfd, name, O_RDWR | O_NOFOLLOW);
    assert(fd >= 0);
    assert(fstat(fd, &previous) == 0);
    assert(pread(fd, header, sizeof(header), 0) == (ssize_t)sizeof(header));
    first_size = payload_size(header);
    assert(first_size >= 4u && first_size <= SPICA_STORE_MAX_RECORD);
    start = (off_t)(10u + first_size);
    assert(pread(fd, header, sizeof(header), start) == (ssize_t)sizeof(header));
    point_size = payload_size(header);
    assert(point_size > 20u && point_size <= sizeof(payload));
    assert(pread(fd, payload, point_size, start + 10) == (ssize_t)point_size);
    assert(memcmp(payload, "G1P:", 4u) == 0);
    for (i = 4u; i + 8u <= point_size; ++i) {
        if (memcmp(payload + i, "lat=\"52.", 8u) == 0) break;
    }
    assert(i + 8u <= point_size);
    payload[i + 6u] = '1'; /* 52 -> 51, same length, valid coordinate. */
    hash = checksum(payload, point_size);
    header[6] = (unsigned char)hash;
    header[7] = (unsigned char)(hash >> 8);
    header[8] = (unsigned char)(hash >> 16);
    header[9] = (unsigned char)(hash >> 24);
    assert(pwrite(fd, payload, point_size, start + 10) == (ssize_t)point_size);
    assert(pwrite(fd, header + 6u, 4u, start + 6) == 4);
    /* Make the metadata change deterministic, not dependent on timer
     * granularity or filesystem timestamp resolution. */
    times[0] = previous.st_atim;
    times[1] = previous.st_mtim;
    times[1].tv_sec += 7;
    assert(futimens(fd, times) == 0);
    assert(close(fd) == 0);
    changed = true;
}

spica_store_status_t __wrap_spica_record_probe(int dirfd, const char *name,
                                                spica_record_probe_t *out)
{
    spica_store_status_t result = __real_spica_record_probe(dirfd, name, out);
    if (inject_change && result.code == SPICA_STORE_OK && ++probe_calls == 2u)
        replace_earlier_point(dirfd, name);
    return result;
}

static spica_gps_fix_t fix_at(int64_t utc, double latitude)
{
    spica_gps_fix_t fix = {0};
    fix.valid = true;
    fix.fix_quality = 1u;
    fix.latitude_deg = latitude;
    fix.longitude_deg = 21.0;
    fix.speed_mps = 5.0f;
    fix.utc_ms = utc;
    return fix;
}

int main(void)
{
    char folder[] = "/tmp/spica-resume-snapshot-XXXXXX";
    spica_gpx_config_t config = spica_gpx_default_config();
    spica_recorder_t writer, resumed;
    spica_record_probe_t probe;
    spica_record_result_t result;
    spica_gps_fix_t fix = fix_at(INT64_C(1792746000123), 52.0);
    int dirfd;

    assert(mkdtemp(folder) != NULL);
    dirfd = open(folder, O_RDONLY | O_DIRECTORY);
    assert(dirfd >= 0);
    spica_record_init(&writer);
    assert(spica_record_begin(&writer, dirfd, "ride.srl", &config,
                              5000u, 0u).code == SPICA_OK);
    assert(spica_record_fix(&writer, &fix, true, 1000u).code == SPICA_OK);
    fix = fix_at(INT64_C(1792746002123), 52.00001);
    assert(spica_record_fix(&writer, &fix, true, 3000u).code == SPICA_OK);
    assert(spica_record_close(&writer).code == SPICA_OK);
    assert(spica_record_probe(dirfd, "ride.srl", &probe).code == SPICA_STORE_OK);
    assert(probe.points == 2u && probe.segments == 1u && !probe.finished);

    spica_record_init(&resumed);
    inject_change = true;
    result = spica_record_resume(&resumed, dirfd, "ride.srl", &config,
                                  5000u, 100u);
    inject_change = false;
    assert(changed && probe_calls == 2u);
    assert(result.code == SPICA_ERR_IO && result.storage.code == SPICA_STORE_BUSY);
    assert(!resumed.open && resumed.journal.fd == -1);
    /* The snapshot changed after this instance opened the journal.
     * Neither an immediate retry nor a fresh start may reuse it. */
    assert(resumed.used);
    assert(spica_record_resume(&resumed, dirfd, "ride.srl", &config,
                               5000u, 150u).code == SPICA_ERR_INVALID);
    assert(spica_record_begin(&resumed, dirfd, "reuse-blocked.srl", &config,
                              5000u, 150u).code == SPICA_ERR_INVALID);
    errno = 0;
    assert(fstatat(dirfd, "reuse-blocked.srl", &(struct stat){0},
                   AT_SYMLINK_NOFOLLOW) == -1 && errno == ENOENT);
    /* The adversarial edit itself is valid SRL1/GPX data, not a torn tail.
     * The failed continuation never edits, truncates or publishes it. */
    assert(spica_record_probe(dirfd, "ride.srl", &probe).code == SPICA_STORE_OK);
    assert(probe.points == 2u && probe.segments == 1u && !probe.finished);
    assert(probe.last_latitude_deg > 52.0 &&
           probe.last_latitude_deg < 52.0001);
    /* An owner who inspects again can intentionally resume the new snapshot. */
    spica_record_init(&resumed);
    assert(spica_record_resume(&resumed, dirfd, "ride.srl", &config,
                               5000u, 200u).code == SPICA_OK);
    assert(spica_record_close(&resumed).code == SPICA_OK);

    /* A changed source normally yields BUSY. If cleanup close then fails,
     * BUSY must not hide uncertain journal ownership/durability. */
    spica_record_init(&writer);
    fix = fix_at(INT64_C(1792746000123), 52.0);
    assert(spica_record_begin(&writer, dirfd, "close-fault.srl", &config,
                              5000u, 0u).code == SPICA_OK);
    assert(spica_record_fix(&writer, &fix, true, 1000u).code == SPICA_OK);
    assert(spica_record_close(&writer).code == SPICA_OK);
    probe_calls = 0u;
    changed = false;
    close_fault_injected = false;
    fail_cleanup_close = true;
    inject_change = true;
    spica_record_init(&resumed);
    result = spica_record_resume(&resumed, dirfd, "close-fault.srl", &config,
                                 5000u, 300u);
    inject_change = false;
    fail_cleanup_close = false;
    assert(changed && probe_calls == 2u && close_fault_injected);
    assert(result.code == SPICA_ERR_IO &&
           result.storage.code == SPICA_STORE_DURABILITY_UNKNOWN &&
           result.storage.sys_errno == EIO);
    assert(!resumed.open && resumed.used && resumed.journal.fd == -1);
    assert(spica_record_probe(dirfd, "close-fault.srl", &probe).code == SPICA_STORE_OK);
    assert(probe.points == 1u && !probe.finished);
    assert(spica_record_resume(&resumed, dirfd, "close-fault.srl", &config,
                               5000u, 400u).code == SPICA_ERR_INVALID);
    assert(unlinkat(dirfd, "close-fault.srl", 0) == 0);
    assert(unlinkat(dirfd, "ride.srl", 0) == 0);
    assert(close(dirfd) == 0 && rmdir(folder) == 0);
    puts("Spica GPX resume changed-snapshot regression: OK");
    return 0;
}
