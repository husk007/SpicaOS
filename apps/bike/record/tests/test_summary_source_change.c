#define _POSIX_C_SOURCE 200809L
#include "spica_record_summary.h"
#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

static int monitored_dirfd = -1;
static bool mutate_before_validation;
static bool mutated;
static bool swap_pending;
static bool edit_pending;
static bool pending_swapped;
static bool pending_edited;
static bool append_gpx_after_initial_check;
static bool late_gpx_appended;

/* Linker wrapper: mutate the *same* published GPX inode immediately before
 * the summary's final pathname check, restoring the original mtime and size.
 * A ctime comparison is needed to reject this stale publication metadata. */
int __real_fstatat(int dirfd, const char *path, struct stat *st, int flags);
int __wrap_fstatat(int dirfd, const char *path, struct stat *st, int flags)
{
    if (mutate_before_validation && dirfd == monitored_dirfd &&
        strcmp(path, "trace.gpx") == 0) {
        int fd;
        struct stat before, after;
        struct timespec times[2], delay = {0, 50000000L};
        char changed = 'X';
        mutate_before_validation = false;
        fd = openat(dirfd, path, O_RDWR | O_NOFOLLOW);
        assert(fd >= 0 && fstat(fd, &before) == 0);
        times[0] = before.st_atim;
        times[1] = before.st_mtim;
        assert(nanosleep(&delay, NULL) == 0);
        assert(pwrite(fd, &changed, 1, 0) == 1);
        assert(futimens(fd, times) == 0);
        assert(fstat(fd, &after) == 0);
        assert(close(fd) == 0);
        assert(after.st_size == before.st_size);
        assert(after.st_mtim.tv_sec == before.st_mtim.tv_sec &&
               after.st_mtim.tv_nsec == before.st_mtim.tv_nsec);
        assert(after.st_ctim.tv_sec != before.st_ctim.tv_sec ||
               after.st_ctim.tv_nsec != before.st_ctim.tv_nsec);
        mutated = true;
    }
    /* Injection point: after sidecar data/fsync, while source GPX is
     * rechecked, but before pending->final linkat. */
    if ((swap_pending || edit_pending) && dirfd == monitored_dirfd &&
        strcmp(path, "stable.gpx") == 0) {
        if (swap_pending) {
            swap_pending = false;
            assert(unlinkat(dirfd, ".swap.summary.pending", 0) == 0);
            assert(symlinkat("stable.gpx", dirfd,
                             ".swap.summary.pending") == 0);
            pending_swapped = true;
        } else {
            int pending_fd;
            edit_pending = false;
            pending_fd = openat(dirfd, ".inplace.summary.pending",
                                O_WRONLY | O_APPEND | O_NOFOLLOW);
            assert(pending_fd >= 0);
            assert(write(pending_fd, "TAMPER", 6u) == 6);
            assert(close(pending_fd) == 0);
            pending_edited = true;
        }
    }
    /* The earlier GPX check already passed. Append while the pending
     * sidecar path is being validated, immediately before final linkat. */
    if (append_gpx_after_initial_check && dirfd == monitored_dirfd &&
        strcmp(path, ".late.summary.pending") == 0) {
        int gpx_fd = openat(dirfd, "stable.gpx",
                            O_WRONLY | O_APPEND | O_NOFOLLOW);
        assert(gpx_fd >= 0);
        assert(write(gpx_fd, "LATE", 4u) == 4);
        assert(close(gpx_fd) == 0);
        append_gpx_after_initial_check = false;
        late_gpx_appended = true;
    }
    return __real_fstatat(dirfd, path, st, flags);
}

int main(void)
{
    char directory[] = "/tmp/spica-summary-ctime-XXXXXX";
    spica_record_publish_info_t pub = {0};
    spica_ride_metrics_t metrics = {0};
    spica_store_status_t result;
    int fd, dirfd;
    assert(mkdtemp(directory));
    dirfd = open(directory, O_RDONLY | O_DIRECTORY);
    assert(dirfd >= 0);
    fd = openat(dirfd, "trace.gpx", O_WRONLY | O_CREAT | O_EXCL, 0600);
    assert(fd >= 0 && write(fd, "<gpx/>\n", 7) == 7 && close(fd) == 0);
    pub.source.finished = true;
    pub.source.points = 1;
    pub.source.segments = 1;
    pub.source.last_utc_ms = INT64_C(1700000000000);
    metrics.state = SPICA_RIDE_STOPPED;
    metrics.elapsed_ms = 1;
    monitored_dirfd = dirfd;
    mutate_before_validation = true;
    result = spica_record_summary_save(dirfd, "trace.gpx", "trace.summary",
                                       &pub, &metrics);
    assert(mutated && !mutate_before_validation);
    if (result.code != SPICA_STORE_BUSY) {
        fprintf(stderr, "expected BUSY after same-inode GPX rewrite, got %d\n",
                (int)result.code);
        return 1;
    }
    assert(faccessat(dirfd, "trace.summary", F_OK, AT_SYMLINK_NOFOLLOW) == -1 && errno == ENOENT);
    assert(faccessat(dirfd, ".trace.summary.pending", F_OK, AT_SYMLINK_NOFOLLOW) == -1 && errno == ENOENT);
    /* The same API still publishes a summary for a stable independent GPX. */
    fd = openat(dirfd, "stable.gpx", O_WRONLY | O_CREAT | O_EXCL, 0600);
    assert(fd >= 0 && write(fd, "<gpx/>\n", 7) == 7 && close(fd) == 0);
    /* A non-cooperating actor can swap the pending name to a symlink.
     * Refuse publication and preserve the foreign name on failure. */
    swap_pending = true;
    result = spica_record_summary_save(dirfd, "stable.gpx",
                                       "swap.summary", &pub, &metrics);
    assert(pending_swapped && !swap_pending);
    assert(result.code == SPICA_STORE_BUSY);
    assert(faccessat(dirfd, "swap.summary", F_OK, AT_SYMLINK_NOFOLLOW) == -1 &&
           errno == ENOENT);
    {
        struct stat named;
        assert(fstatat(dirfd, ".swap.summary.pending", &named,
                       AT_SYMLINK_NOFOLLOW) == 0 && S_ISLNK(named.st_mode));
    }
    assert(unlinkat(dirfd, ".swap.summary.pending", 0) == 0);
    /* The name can stay the same while its contents change after fsync.
     * Reject the modified inode and clean up only our own pending file. */
    edit_pending = true;
    result = spica_record_summary_save(dirfd, "stable.gpx",
                                       "inplace.summary", &pub, &metrics);
    assert(pending_edited && !edit_pending);
    assert(result.code == SPICA_STORE_BUSY);
    assert(faccessat(dirfd, "inplace.summary", F_OK, AT_SYMLINK_NOFOLLOW) == -1 &&
           errno == ENOENT);
    assert(faccessat(dirfd, ".inplace.summary.pending", F_OK,
                     AT_SYMLINK_NOFOLLOW) == -1 && errno == ENOENT);
    /* A non-cooperating GPX write after the first source check must not
     * publish a stale summary, even if the pending file itself is intact. */
    append_gpx_after_initial_check = true;
    result = spica_record_summary_save(dirfd, "stable.gpx",
                                       "late.summary", &pub, &metrics);
    assert(late_gpx_appended && !append_gpx_after_initial_check);
    assert(result.code == SPICA_STORE_BUSY);
    assert(faccessat(dirfd, "late.summary", F_OK,
                     AT_SYMLINK_NOFOLLOW) == -1 && errno == ENOENT);
    assert(faccessat(dirfd, ".late.summary.pending", F_OK,
                     AT_SYMLINK_NOFOLLOW) == -1 && errno == ENOENT);
    /* Restore the owned temporary fixture before the positive test. */
    fd = openat(dirfd, "stable.gpx", O_WRONLY | O_TRUNC | O_NOFOLLOW);
    assert(fd >= 0 && write(fd, "<gpx/>\n", 7) == 7 &&
           close(fd) == 0);
    /* A fresh stable attempt still works with no name collisions. */
    assert(spica_record_summary_save(dirfd, "stable.gpx", "stable.summary",
                                     &pub, &metrics).code == SPICA_STORE_OK);
    assert(unlinkat(dirfd, "stable.summary", 0) == 0);
    assert(unlinkat(dirfd, "stable.gpx", 0) == 0);
    assert(unlinkat(dirfd, "trace.gpx", 0) == 0);
    assert(close(dirfd) == 0);
    assert(rmdir(directory) == 0);
    puts("summary source and pending snapshot regressions: PASS");
    return 0;
}
