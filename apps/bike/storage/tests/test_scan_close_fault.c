/* Host-only GNU ld fault injection. A failing close on a read-only scan
 * must not report a verified torn prefix or authorize tail truncation. */
#define _POSIX_C_SOURCE 200809L
#include "spica_storage.h"

#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <unistd.h>

static unsigned close_faults;
static unsigned close_fault_skip;
static int fsync_fault_fd = -1;
static unsigned fsync_faults;
static int clean_swap_dirfd = -1;
static unsigned clean_swap_on_close;

int __real_close(int fd);

int __wrap_close(int fd)
{
    int result = __real_close(fd);
    /* Swap two valid journals exactly when the read-only recovery scan
     * closes its descriptor, before the public recovery function returns. */
    if (result == 0 && clean_swap_on_close) {
        clean_swap_on_close = 0u;
        assert(clean_swap_dirfd >= 0);
        assert(renameat(clean_swap_dirfd, "ride.srl",
                        clean_swap_dirfd, "original.srl") == 0);
        assert(renameat(clean_swap_dirfd, "replacement.srl",
                        clean_swap_dirfd, "ride.srl") == 0);
    }
    if (close_faults > 0u && result == 0) {
        if (close_fault_skip > 0u) {
            --close_fault_skip; /* Skip the read-only recovery prescan close. */
        } else {
            --close_faults;
            errno = EIO; /* Descriptor is already closed, as POSIX permits. */
            return -1;
        }
    }
    return result;
}

int __real_fsync(int fd);

int __wrap_fsync(int fd)
{
    if (fd == fsync_fault_fd && fsync_faults > 0u) {
        --fsync_faults;
        errno = EIO;
        return -1;
    }
    return __real_fsync(fd);
}

static off_t file_size(int dirfd, const char *name);

/* A failed file or directory sync must make the CURRENT writer terminal:
 * a later good fsync must not re-label earlier uncertain data as durable.
 * These are simulated host syscall errors, not physical power-loss tests. */
static void test_checkpoint_faults(int dirfd)
{
    spica_store_log_t log = {-1, -1, false};
    spica_store_status_t status;
    off_t before;

    assert(spica_store_log_create_new(&log, dirfd, "file-fsync.srl").code ==
           SPICA_STORE_OK);
    assert(spica_store_log_append(&log, "one", 3u).code == SPICA_STORE_OK);
    fsync_fault_fd = log.fd;
    fsync_faults = 1u;
    status = spica_store_log_checkpoint(&log);
    assert(status.code == SPICA_STORE_IO && status.sys_errno == EIO);
    assert(fsync_faults == 0u && log.failed);
    before = file_size(dirfd, "file-fsync.srl");
    assert(spica_store_log_append(&log, "two", 3u).code ==
           SPICA_STORE_INVALID);
    assert(spica_store_log_checkpoint(&log).code == SPICA_STORE_INVALID);
    assert(file_size(dirfd, "file-fsync.srl") == before);
    fsync_fault_fd = -1;
    assert(spica_store_log_close(&log).code == SPICA_STORE_OK);
    assert(unlinkat(dirfd, "file-fsync.srl", 0) == 0);

    assert(spica_store_log_create_new(&log, dirfd, "dir-fsync.srl").code ==
           SPICA_STORE_OK);
    assert(spica_store_log_append(&log, "one", 3u).code == SPICA_STORE_OK);
    fsync_fault_fd = dirfd;
    fsync_faults = 1u;
    status = spica_store_log_checkpoint(&log);
    assert(status.code == SPICA_STORE_DURABILITY_UNKNOWN &&
           status.sys_errno == EIO);
    assert(fsync_faults == 0u && log.failed);
    before = file_size(dirfd, "dir-fsync.srl");
    assert(spica_store_log_append(&log, "two", 3u).code ==
           SPICA_STORE_INVALID);
    assert(spica_store_log_checkpoint(&log).code == SPICA_STORE_INVALID);
    assert(file_size(dirfd, "dir-fsync.srl") == before);
    fsync_fault_fd = -1;
    assert(spica_store_log_close(&log).code == SPICA_STORE_OK);
    assert(unlinkat(dirfd, "dir-fsync.srl", 0) == 0);

    /* Normal path remains usable before any fault. */
    assert(spica_store_log_create_new(&log, dirfd, "good-fsync.srl").code ==
           SPICA_STORE_OK);
    assert(spica_store_log_append(&log, "one", 3u).code == SPICA_STORE_OK);
    assert(spica_store_log_checkpoint(&log).code == SPICA_STORE_OK);
    assert(!log.failed);
    assert(spica_store_log_append(&log, "two", 3u).code == SPICA_STORE_OK);
    assert(spica_store_log_checkpoint(&log).code == SPICA_STORE_OK);
    assert(spica_store_log_close(&log).code == SPICA_STORE_OK);
    assert(unlinkat(dirfd, "good-fsync.srl", 0) == 0);
}

static off_t file_size(int dirfd, const char *name)
{
    struct stat st;
    assert(fstatat(dirfd, name, &st, AT_SYMLINK_NOFOLLOW) == 0);
    return st.st_size;
}

/* A journal owner cannot distinguish a delayed close writeback failure from
 * a harmless close status. Even when close actually consumed the descriptor,
 * report UNKNOWN, never suggest a blind retry. */
static void test_writer_close_uncertainty(int dirfd)
{
    const char *names[2] = {"checkpoint-close.srl", "pending-close.srl"};
    unsigned i;
    for (i = 0u; i < 2u; ++i) {
        spica_store_log_t log = {-1, -1, false};
        spica_store_status_t status;
        uint64_t end = 0u;
        size_t count = 0u;
        int owned_fd;

        assert(spica_store_log_create_new(&log, dirfd, names[i]).code ==
               SPICA_STORE_OK);
        assert(spica_store_log_append(&log, "point", 5u).code ==
               SPICA_STORE_OK);
        if (i == 0u)
            assert(spica_store_log_checkpoint(&log).code == SPICA_STORE_OK);
        owned_fd = log.fd;
        close_fault_skip = 0u;
        close_faults = 1u;
        status = spica_store_log_close(&log);
        assert(status.code == SPICA_STORE_DURABILITY_UNKNOWN &&
               status.sys_errno == EIO);
        assert(close_faults == 0u && log.fd == -1 && log.dirfd == -1);
        errno = 0;
        assert(fcntl(owned_fd, F_GETFD) == -1 && errno == EBADF);
        assert(spica_store_log_close(&log).code == SPICA_STORE_INVALID);

        /* Inspection is possible, but a successful host scan cannot prove
         * persisted microSD contents across a real power cut. */
        status = spica_store_log_scan(dirfd, names[i], &end, &count);
        assert(status.code == SPICA_STORE_OK && end > 0u && count == 1u);
        assert(unlinkat(dirfd, names[i], 0) == 0);
    }
}

int main(void)
{
    char folder[] = "/tmp/spica-srl1-close-scan-XXXXXX";
    int dirfd, fd;
    spica_store_log_t log = {-1, -1, false};
    spica_store_status_t result;
    uint64_t good_end = 0u, known_end, replacement_end;
    size_t count = 0u;
    off_t torn_size;
    static const unsigned char payload[] = {0x47, 0x31, 0x48, 0x3a, 0x78};

    assert(mkdtemp(folder) != NULL);
    dirfd = open(folder, O_RDONLY | O_DIRECTORY | O_CLOEXEC);
    assert(dirfd >= 0);

    assert(spica_store_log_create_new(&log, dirfd, "ride.srl").code ==
           SPICA_STORE_OK);
    assert(spica_store_log_append(&log, payload, sizeof(payload)).code ==
           SPICA_STORE_OK);
    assert(spica_store_log_checkpoint(&log).code == SPICA_STORE_OK);
    assert(spica_store_log_close(&log).code == SPICA_STORE_OK);

    result = spica_store_log_scan(dirfd, "ride.srl", &good_end, &count);
    assert(result.code == SPICA_STORE_OK);
    assert(good_end > 0u && count == 1u);
    known_end = good_end;

    /* Even a clean scan must not return OK if close reports EIO. */
    close_faults = 1u;
    good_end = 88u;
    count = 88u;
    result = spica_store_log_scan(dirfd, "ride.srl", &good_end, &count);
    assert(result.code == SPICA_STORE_IO && result.sys_errno == EIO);
    assert(close_faults == 0u && good_end == 0u && count == 0u);
    assert(file_size(dirfd, "ride.srl") == (off_t)known_end);

    /* A short final SRL1 header is recoverable only after a clean scan. */
    fd = openat(dirfd, "ride.srl", O_WRONLY | O_APPEND | O_CLOEXEC);
    assert(fd >= 0);
    assert(write(fd, "X", 1u) == 1);
    assert(close(fd) == 0);
    torn_size = file_size(dirfd, "ride.srl");
    assert(torn_size == (off_t)known_end + 1);

    good_end = 0u;
    count = 0u;
    result = spica_store_log_scan(dirfd, "ride.srl", &good_end, &count);
    assert(result.code == SPICA_STORE_TORN_TAIL);
    assert(good_end == known_end && count == 1u);

    /* The torn scan's close failure invalidates all candidate metadata. */
    close_faults = 1u;
    good_end = 88u;
    count = 88u;
    result = spica_store_log_scan(dirfd, "ride.srl", &good_end, &count);
    assert(result.code == SPICA_STORE_IO && result.sys_errno == EIO);
    assert(close_faults == 0u && good_end == 0u && count == 0u);

    /* The generic repair must not truncate after an uncertain pre-scan. */
    close_faults = 1u;
    good_end = 88u;
    result = spica_store_log_recover(dirfd, "ride.srl", &good_end);
    assert(result.code == SPICA_STORE_IO && result.sys_errno == EIO);
    assert(close_faults == 0u && good_end == 0u);
    assert(file_size(dirfd, "ride.srl") == torn_size);

    /* A subsequent un-faulted read preserves the expected torn prefix. */
    result = spica_store_log_scan(dirfd, "ride.srl", &good_end, &count);
    assert(result.code == SPICA_STORE_TORN_TAIL);
    assert(good_end == known_end && count == 1u);

    /* The first close belongs to the read-only prescan. Inject EIO only
     * after the second, writable recovery fd has truncated and synced.
     * The bytes may have changed, so an ordinary IO error is insufficient. */
    close_fault_skip = 1u;
    close_faults = 1u;
    good_end = 88u;
    result = spica_store_log_recover(dirfd, "ride.srl", &good_end);
    assert(result.code == SPICA_STORE_DURABILITY_UNKNOWN &&
           result.sys_errno == EIO);
    assert(close_faults == 0u && close_fault_skip == 0u && good_end == 0u);
    assert(file_size(dirfd, "ride.srl") == (off_t)known_end);

    /* Inspect the file instead of retrying a destructive tail repair. */
    good_end = 0u;
    count = 0u;
    result = spica_store_log_scan(dirfd, "ride.srl", &good_end, &count);
    assert(result.code == SPICA_STORE_OK &&
           good_end == known_end && count == 1u);
    result = spica_store_log_recover(dirfd, "ride.srl", &good_end);
    assert(result.code == SPICA_STORE_OK && good_end == known_end);

    test_checkpoint_faults(dirfd);
    test_writer_close_uncertainty(dirfd);

    /* Clean generic recovery previously reported the verified extent of
     * the original journal even when its NAME changed during the scan.
     * The new named journal is independently valid, but its byte extent
     * has never been verified by that recovery operation. */
    assert(spica_store_log_create_new(&log, dirfd, "replacement.srl").code ==
           SPICA_STORE_OK);
    assert(spica_store_log_append(&log, "alternate-payload",
                                  sizeof("alternate-payload") - 1u).code ==
           SPICA_STORE_OK);
    assert(spica_store_log_checkpoint(&log).code == SPICA_STORE_OK);
    assert(spica_store_log_close(&log).code == SPICA_STORE_OK);
    result = spica_store_log_scan(dirfd, "replacement.srl", &replacement_end,
                                  &count);
    assert(result.code == SPICA_STORE_OK &&
           replacement_end != known_end && count == 1u);

    clean_swap_dirfd = dirfd;
    clean_swap_on_close = 1u;
    good_end = 88u;
    result = spica_store_log_recover(dirfd, "ride.srl", &good_end);
    assert(result.code == SPICA_STORE_BUSY && good_end == 0u);
    assert(clean_swap_on_close == 0u);

    /* Refusal does not modify either valid journal. Later, stable recovery
     * of the new name reports the new extent, not the old one. */
    result = spica_store_log_scan(dirfd, "original.srl", &good_end, &count);
    assert(result.code == SPICA_STORE_OK &&
           good_end == known_end && count == 1u);
    result = spica_store_log_scan(dirfd, "ride.srl", &good_end, &count);
    assert(result.code == SPICA_STORE_OK &&
           good_end == replacement_end && count == 1u);
    good_end = 0u;
    result = spica_store_log_recover(dirfd, "ride.srl", &good_end);
    assert(result.code == SPICA_STORE_OK && good_end == replacement_end);
    assert(unlinkat(dirfd, "original.srl", 0) == 0);
    assert(unlinkat(dirfd, "ride.srl", 0) == 0);
    assert(close(dirfd) == 0);
    assert(rmdir(folder) == 0);
    return 0;
}
