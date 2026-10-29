/* Host-only GNU ld fault injection. A failing close on a read-only scan
 * must not report a verified torn prefix or authorize tail truncation. */
#define _POSIX_C_SOURCE 200809L
#include "spica_storage.h"

#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <unistd.h>

static unsigned close_faults;

int __real_close(int fd);

int __wrap_close(int fd)
{
    int result = __real_close(fd);
    if (close_faults > 0u && result == 0) {
        --close_faults;
        errno = EIO; /* Descriptor is already closed, as POSIX permits. */
        return -1;
    }
    return result;
}

static off_t file_size(int dirfd, const char *name)
{
    struct stat st;
    assert(fstatat(dirfd, name, &st, AT_SYMLINK_NOFOLLOW) == 0);
    return st.st_size;
}

int main(void)
{
    char folder[] = "/tmp/spica-srl1-close-scan-XXXXXX";
    int dirfd, fd;
    spica_store_log_t log = {-1, -1, false};
    spica_store_status_t result;
    uint64_t good_end = 0u, known_end;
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

    assert(unlinkat(dirfd, "ride.srl", 0) == 0);
    assert(close(dirfd) == 0);
    assert(rmdir(folder) == 0);
    return 0;
}
