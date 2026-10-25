#define _POSIX_C_SOURCE 200809L
#include "spica_record_repair.h"
#include "spica_record_probe.h"

#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

/* Deterministic host-only simulated races against the real repair module.
 * A stable inode/size is NOT evidence of unchanged GPX journal content. */
static unsigned scans;
static bool change_semantics, change_ctime, injected_ctime;
static bool corrupt_after_truncate, stat_fail_after_truncate, injected_stat_failure;

spica_store_status_t spica_record_probe(int dirfd, const char *name,
                                        spica_record_probe_t *out)
{
    spica_store_status_t s = {SPICA_STORE_TORN_TAIL, 0};
    (void)dirfd;
    assert(strcmp(name, "ride.srl") == 0);
    assert(out != NULL);
    ++scans;
    memset(out, 0, sizeof(*out));
    out->verified_bytes = 20u;
    out->points = change_semantics && scans >= 2u ? 2u : 1u;
    out->segments = 1u;
    out->last_utc_ms = change_semantics && scans >= 2u ? 300u : 200u;
    out->last_latitude_deg = change_semantics && scans >= 2u ? 53.0 : 52.0;
    out->last_longitude_deg = 21.0;
    out->have_point = true;
    out->torn_tail = scans <= 2u;
    if (scans >= 3u)
        s.code = corrupt_after_truncate ? SPICA_STORE_CORRUPT : SPICA_STORE_OK;
    return s;
}

spica_store_status_t spica_store_from_errno(int err)
{
    spica_store_status_t s = {SPICA_STORE_IO, err};
    if (err == ENOENT) s.code = SPICA_STORE_MISSING;
    return s;
}

int __real_fstatat(int dirfd, const char *path, struct stat *buf, int flags);
int __wrap_fstatat(int dirfd, const char *path, struct stat *buf, int flags)
{
    int result = __real_fstatat(dirfd, path, buf, flags);
    if (result == 0 && change_ctime && scans == 2u && !injected_ctime &&
        strcmp(path, "ride.srl") == 0) {
        /* Equivalent to observing a same-inode rewrite whose size and mtime
         * were restored by a non-cooperating writer. No timing sleeps. */
        buf->st_ctim.tv_nsec = (buf->st_ctim.tv_nsec + 1) % 1000000000L;
        injected_ctime = true;
    }
    if (result == 0 && stat_fail_after_truncate && scans >= 3u &&
        !injected_stat_failure && strcmp(path, "ride.srl") == 0) {
        injected_stat_failure = true;
        errno = ENOENT;
        return -1;
    }
    return result;
}

static void reset_file(int dirfd)
{
    int fd = openat(dirfd, "ride.srl", O_WRONLY | O_CREAT | O_TRUNC, 0600);
    assert(fd >= 0);
    assert(write(fd, "123456789012345678901234", 24) == 24);
    assert(close(fd) == 0);
    scans = 0u;
    injected_ctime = false;
    injected_stat_failure = false;
}

static void assert_size(int dirfd, off_t expected)
{
    struct stat st;
    assert(fstatat(dirfd, "ride.srl", &st, AT_SYMLINK_NOFOLLOW) == 0);
    assert(st.st_size == expected);
}

int main(void)
{
    char folder[] = "/tmp/spica-repair-snapshot-XXXXXX";
    char *path = mkdtemp(folder);
    spica_store_status_t result;
    int dirfd;
    assert(path != NULL);
    dirfd = open(path, O_RDONLY | O_DIRECTORY);
    assert(dirfd >= 0);

    change_semantics = true;
    change_ctime = false;
    reset_file(dirfd);
    result = spica_record_repair_tail(dirfd, "ride.srl", 20u, 24u);
    assert(scans == 2u && result.code == SPICA_STORE_BUSY);
    assert_size(dirfd, 24); /* Absolutely no truncation after a changed probe. */

    change_semantics = false;
    change_ctime = true;
    reset_file(dirfd);
    result = spica_record_repair_tail(dirfd, "ride.srl", 20u, 24u);
    assert(injected_ctime && scans == 2u && result.code == SPICA_STORE_BUSY);
    assert_size(dirfd, 24); /* No truncation after ctime-only mutation. */

    change_ctime = false;
    reset_file(dirfd);
    result = spica_record_repair_tail(dirfd, "ride.srl", 20u, 24u);
    assert(result.code == SPICA_STORE_OK && scans == 3u);
    assert_size(dirfd, 20); /* Stable journal may still be repaired by owner. */

    /* Once the authorized ftruncate succeeds, a later failure must not
     * suggest the original tail remains intact or permit a blind retry. */
    corrupt_after_truncate = true;
    reset_file(dirfd);
    result = spica_record_repair_tail(dirfd, "ride.srl", 20u, 24u);
    assert(scans == 3u && result.code == SPICA_STORE_DURABILITY_UNKNOWN);
    assert_size(dirfd, 20); /* Data was already shortened: inspect again. */
    corrupt_after_truncate = false;

    stat_fail_after_truncate = true;
    reset_file(dirfd);
    result = spica_record_repair_tail(dirfd, "ride.srl", 20u, 24u);
    assert(injected_stat_failure && scans == 3u &&
           result.code == SPICA_STORE_DURABILITY_UNKNOWN);
    stat_fail_after_truncate = false;
    assert_size(dirfd, 20);

    assert(unlinkat(dirfd, "ride.srl", 0) == 0);
    assert(close(dirfd) == 0);
    assert(rmdir(path) == 0);
    puts("Spica authorized GPX repair post-truncate guard: OK");
    return 0;
}
