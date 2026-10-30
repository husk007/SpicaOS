#define _POSIX_C_SOURCE 200809L
#include "spica_storage.h"

#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

/* GNU/Linux-only deterministic race: replace the caller-visible name
 * between the journal header read and the final checksum scan. */
static int directory_fd = -1;
static int replace_during_read = 0;
static int rewrite_in_place_during_read = 0;

ssize_t __real_read(int fd, void *buf, size_t len);

ssize_t __wrap_read(int fd, void *buf, size_t len)
{
    ssize_t n = __real_read(fd, buf, len);
    if (rewrite_in_place_during_read && len == 5u && n == 5) {
        char image[15]; /* One complete checksummed SRL1 record (10 + 5). */
        struct stat st;
        struct timespec times[2];
        int source, dest;
        rewrite_in_place_during_read = 0;
        source = openat(directory_fd, "replacement.srl", O_RDONLY | O_CLOEXEC);
        dest = openat(directory_fd, "source.srl",
                      O_WRONLY | O_NOFOLLOW | O_CLOEXEC);
        assert(source >= 0 && dest >= 0);
        assert(pread(source, image, sizeof(image), 0) == (ssize_t)sizeof(image));
        /* The scanner has read the old payload into its buffer. Replace the
         * same inode with another *valid*, equal-length record now. */
        assert(pwrite(dest, image, sizeof(image), 0) == (ssize_t)sizeof(image));
        assert(fstat(dest, &st) == 0);
        times[0] = st.st_atim;
        times[1] = st.st_mtim;
        times[1].tv_sec -= 2; /* Force a distinct mtime on coarse clocks. */
        assert(futimens(dest, times) == 0);
        assert(close(dest) == 0 && close(source) == 0);
    }
    if (replace_during_read && n > 0) {
        replace_during_read = 0;
        assert(renameat(directory_fd, "source.srl",
                        directory_fd, "parked.srl") == 0);
        assert(renameat(directory_fd, "replacement.srl",
                        directory_fd, "source.srl") == 0);
    }
    return n;
}

static void seed(int dirfd, const char *name, const char *data)
{
    spica_store_log_t log = {.fd = -1, .dirfd = -1, .failed = false};
    assert(spica_store_log_create_new(&log, dirfd, name).code == SPICA_STORE_OK);
    assert(spica_store_log_append(&log, data, 5u).code == SPICA_STORE_OK);
    assert(spica_store_log_checkpoint(&log).code == SPICA_STORE_OK);
    assert(spica_store_log_close(&log).code == SPICA_STORE_OK);
}

int main(void)
{
    char path[] = "/tmp/spica-storage-name-XXXXXX";
    spica_store_log_t log = {.fd = -1, .dirfd = -1, .failed = false};
    spica_store_status_t outcome;
    struct stat original, replacement, now, before_rewrite, after_rewrite;
    uint64_t good_end = 123u;
    size_t records = 0u;
    assert(mkdtemp(path) != NULL);
    directory_fd = open(path, O_RDONLY | O_DIRECTORY);
    assert(directory_fd >= 0);
    seed(directory_fd, "source.srl", "first");
    seed(directory_fd, "replacement.srl", "other");

    /* Both complete journals are valid and exactly 15 bytes. Rewriting the
     * current inode after the final read must invalidate clean-scan evidence,
     * even though name, device, inode and length are unchanged. */
    assert(fstatat(directory_fd, "source.srl",
                   &before_rewrite, AT_SYMLINK_NOFOLLOW) == 0);
    rewrite_in_place_during_read = 1;
    outcome = spica_store_log_recover(directory_fd, "source.srl", &good_end);
    assert(rewrite_in_place_during_read == 0);
    assert(outcome.code == SPICA_STORE_BUSY && good_end == 0u);
    assert(fstatat(directory_fd, "source.srl",
                   &after_rewrite, AT_SYMLINK_NOFOLLOW) == 0);
    assert(before_rewrite.st_dev == after_rewrite.st_dev &&
           before_rewrite.st_ino == after_rewrite.st_ino &&
           before_rewrite.st_size == after_rewrite.st_size);
    assert(before_rewrite.st_mtim.tv_sec != after_rewrite.st_mtim.tv_sec);
    assert(spica_store_log_scan(directory_fd, "source.srl",
                                &good_end, &records).code == SPICA_STORE_OK);
    assert(good_end == 15u && records == 1u);

    /* A hardlinked alias must not become a writable ride journal. */
    assert(linkat(directory_fd, "source.srl",
                  directory_fd, "alias.srl", 0) == 0);
    assert(fstatat(directory_fd, "source.srl",
                   &original, AT_SYMLINK_NOFOLLOW) == 0);
    assert(original.st_nlink == 2);
    outcome = spica_store_log_open_existing(&log, directory_fd, "source.srl");
    assert(outcome.code == SPICA_STORE_BUSY);
    assert(log.fd == -1 && log.dirfd == -1);
    outcome = spica_store_log_open(&log, directory_fd, "alias.srl");
    assert(outcome.code == SPICA_STORE_BUSY);
    assert(log.fd == -1 && log.dirfd == -1);
    assert(unlinkat(directory_fd, "alias.srl", 0) == 0);

    /* The path changes while scan_fd still reads the old locked inode. */
    assert(fstatat(directory_fd, "source.srl",
                   &original, AT_SYMLINK_NOFOLLOW) == 0);
    assert(fstatat(directory_fd, "replacement.srl",
                   &replacement, AT_SYMLINK_NOFOLLOW) == 0);
    replace_during_read = 1;
    outcome = spica_store_log_open_existing(&log, directory_fd, "source.srl");
    assert(replace_during_read == 0);
    assert(outcome.code == SPICA_STORE_BUSY);
    assert(log.fd == -1 && log.dirfd == -1);

    assert(fstatat(directory_fd, "parked.srl", &now, AT_SYMLINK_NOFOLLOW) == 0);
    assert(now.st_dev == original.st_dev && now.st_ino == original.st_ino);
    assert(now.st_size == original.st_size);
    assert(fstatat(directory_fd, "source.srl", &now, AT_SYMLINK_NOFOLLOW) == 0);
    assert(now.st_dev == replacement.st_dev && now.st_ino == replacement.st_ino);
    assert(now.st_size == replacement.st_size);

    /* Normal checked reopen remains usable after the race is resolved. */
    assert(spica_store_log_open_existing(&log, directory_fd, "source.srl").code ==
           SPICA_STORE_OK);
    assert(spica_store_log_close(&log).code == SPICA_STORE_OK);
    assert(unlinkat(directory_fd, "source.srl", 0) == 0);
    assert(unlinkat(directory_fd, "parked.srl", 0) == 0);
    assert(close(directory_fd) == 0);
    assert(rmdir(path) == 0);
    puts("Spica storage journal-name race host tests: OK");
    return 0;
}
