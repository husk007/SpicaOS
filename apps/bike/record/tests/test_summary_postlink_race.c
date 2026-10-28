#define _POSIX_C_SOURCE 200809L
#include "spica_record_summary.h"
#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

enum fault_kind {
    NO_FAULT,
    APPEND_DEST_FIRST_SYNC,
    SWAP_DEST_FIRST_SYNC,
    SWAP_PENDING_FIRST_SYNC,
    DELETE_DEST_SECOND_SYNC,
    APPEND_GPX_FIRST_SYNC,
    REPLACE_GPX_FIRST_SYNC,
    APPEND_GPX_SECOND_SYNC,
    HARDLINK_DEST_FIRST_SYNC,
    HARDLINK_DEST_SECOND_SYNC
};

static int monitored_dirfd = -1;
static enum fault_kind fault;
static const char *output_name;
static char pending_name[SPICA_STORE_MAX_NAME + 12u];
static unsigned directory_syncs;
static unsigned injections;

/* Host-only GNU linker injection: competing write during the actual sidecar
 * directory fsync, not a model of the summary publication function. */
int __real_fsync(int fd);
int __wrap_fsync(int fd)
{
    if (fd == monitored_dirfd) {
        ++directory_syncs;
        if ((directory_syncs == 1 && fault != NO_FAULT &&
             fault != DELETE_DEST_SECOND_SYNC &&
             fault != APPEND_GPX_SECOND_SYNC &&
             fault != HARDLINK_DEST_SECOND_SYNC) ||
            (directory_syncs == 2 && (fault == DELETE_DEST_SECOND_SYNC ||
                                      fault == APPEND_GPX_SECOND_SYNC ||
                                      fault == HARDLINK_DEST_SECOND_SYNC))) {
            ++injections;
            switch (fault) {
            case APPEND_DEST_FIRST_SYNC: {
                int output = openat(fd, output_name, O_WRONLY | O_APPEND | O_NOFOLLOW);
                assert(output >= 0);
                assert(write(output, "TAMPER", 6) == 6);
                assert(close(output) == 0);
                break;
            }
            case SWAP_DEST_FIRST_SYNC:
                assert(unlinkat(fd, output_name, 0) == 0);
                assert(symlinkat("ride.gpx", fd, output_name) == 0);
                break;
            case SWAP_PENDING_FIRST_SYNC:
                assert(unlinkat(fd, pending_name, 0) == 0);
                assert(symlinkat("ride.gpx", fd, pending_name) == 0);
                break;
            case DELETE_DEST_SECOND_SYNC:
                assert(unlinkat(fd, output_name, 0) == 0);
                break;
            case APPEND_GPX_FIRST_SYNC:
            case APPEND_GPX_SECOND_SYNC: {
                int gpx = openat(fd, "ride.gpx", O_WRONLY | O_APPEND | O_NOFOLLOW);
                assert(gpx >= 0);
                assert(write(gpx, "TAMPER", 6) == 6);
                assert(close(gpx) == 0);
                break;
            }
            case HARDLINK_DEST_FIRST_SYNC:
            case HARDLINK_DEST_SECOND_SYNC:
                assert(linkat(fd, output_name, fd, "external.summary.copy",
                              0) == 0);
                break;
            case REPLACE_GPX_FIRST_SYNC: {
                int replacement;
                assert(renameat(fd, "ride.gpx", fd, "ride.original.gpx") == 0);
                replacement = openat(fd, "ride.gpx",
                                     O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW,
                                     0600);
                assert(replacement >= 0);
                assert(write(replacement, "<gpx/>\n", 7) == 7);
                assert(close(replacement) == 0);
                break;
            }
            case NO_FAULT:
                abort();
            }
        }
    }
    return __real_fsync(fd);
}

static void run_case(int dirfd, const char *name, enum fault_kind active,
                     const spica_record_publish_info_t *publication,
                     const spica_ride_metrics_t *metrics)
{
    spica_store_status_t outcome;
    struct stat info;
    int count;
    output_name = name;
    count = snprintf(pending_name, sizeof(pending_name), ".%s.pending", name);
    assert(count > 0 && (size_t)count < sizeof(pending_name));
    fault = active;
    injections = 0;
    directory_syncs = 0;
    outcome = spica_record_summary_save(dirfd, "ride.gpx", name,
                                         publication, metrics);
    assert(outcome.code == (active == NO_FAULT ? SPICA_STORE_OK :
                           SPICA_STORE_DURABILITY_UNKNOWN));
    assert(injections == (active == NO_FAULT ? 0u : 1u));
    assert(directory_syncs == (active == NO_FAULT ||
                               active == DELETE_DEST_SECOND_SYNC ||
                               active == APPEND_GPX_SECOND_SYNC ||
                               active == HARDLINK_DEST_SECOND_SYNC ? 2u : 1u));

    if (active == DELETE_DEST_SECOND_SYNC) {
        assert(fstatat(dirfd, name, &info, AT_SYMLINK_NOFOLLOW) < 0 &&
               errno == ENOENT);
        assert(fstatat(dirfd, pending_name, &info, AT_SYMLINK_NOFOLLOW) < 0 &&
               errno == ENOENT);
    } else {
        assert(fstatat(dirfd, name, &info, AT_SYMLINK_NOFOLLOW) == 0);
        assert((active == SWAP_DEST_FIRST_SYNC) ?
               S_ISLNK(info.st_mode) : S_ISREG(info.st_mode));
        if (active == HARDLINK_DEST_FIRST_SYNC)
            assert(info.st_nlink == 3);
        if (active == HARDLINK_DEST_SECOND_SYNC)
            assert(info.st_nlink == 2);
        assert(fstatat(dirfd, pending_name, &info, AT_SYMLINK_NOFOLLOW) ==
               (active == NO_FAULT || active == APPEND_GPX_SECOND_SYNC ||
                active == HARDLINK_DEST_SECOND_SYNC ? -1 : 0));
        if (active == NO_FAULT || active == APPEND_GPX_SECOND_SYNC ||
            active == HARDLINK_DEST_SECOND_SYNC) {
            assert(errno == ENOENT);
        } else {
            assert((active == SWAP_PENDING_FIRST_SYNC) ?
                   S_ISLNK(info.st_mode) : S_ISREG(info.st_mode));
        }
        assert(unlinkat(dirfd, name, 0) == 0);
        if (active != NO_FAULT && active != APPEND_GPX_SECOND_SYNC &&
            active != HARDLINK_DEST_SECOND_SYNC)
            assert(unlinkat(dirfd, pending_name, 0) == 0);
        if (active == HARDLINK_DEST_FIRST_SYNC ||
            active == HARDLINK_DEST_SECOND_SYNC)
            assert(unlinkat(dirfd, "external.summary.copy", 0) == 0);
    }
    /* Restore the source fixture between cases. These are non-destructive
     * host tests; the source is never modified by summary_save itself. */
    if (active == APPEND_GPX_FIRST_SYNC ||
        active == APPEND_GPX_SECOND_SYNC) {
        int gpx = openat(dirfd, "ride.gpx", O_WRONLY | O_NOFOLLOW);
        assert(gpx >= 0);
        assert(ftruncate(gpx, 7) == 0);
        assert(close(gpx) == 0);
    } else if (active == REPLACE_GPX_FIRST_SYNC) {
        assert(unlinkat(dirfd, "ride.gpx", 0) == 0);
        assert(renameat(dirfd, "ride.original.gpx", dirfd, "ride.gpx") == 0);
    }
}

int main(void)
{
    char directory[] = "/tmp/spica-summary-postlink-XXXXXX";
    spica_record_publish_info_t publication = {0};
    spica_ride_metrics_t metrics = {0};
    int dirfd, fd;
    assert(mkdtemp(directory) != NULL);
    dirfd = open(directory, O_RDONLY | O_DIRECTORY);
    assert(dirfd >= 0);
    fd = openat(dirfd, "ride.gpx", O_WRONLY | O_CREAT | O_EXCL, 0600);
    assert(fd >= 0);
    assert(write(fd, "<gpx/>\n", 7) == 7);
    assert(close(fd) == 0);
    publication.source.finished = true;
    publication.source.points = 1;
    publication.source.segments = 1;
    metrics.state = SPICA_RIDE_STOPPED;
    metrics.elapsed_ms = 1000;
    metrics.moving_ms = 500;
    monitored_dirfd = dirfd;
    run_case(dirfd, "append.summary", APPEND_DEST_FIRST_SYNC,
             &publication, &metrics);
    run_case(dirfd, "swapped.summary", SWAP_DEST_FIRST_SYNC,
             &publication, &metrics);
    run_case(dirfd, "pending.summary", SWAP_PENDING_FIRST_SYNC,
             &publication, &metrics);
    run_case(dirfd, "removed.summary", DELETE_DEST_SECOND_SYNC,
             &publication, &metrics);
    run_case(dirfd, "gpx-append-first.summary", APPEND_GPX_FIRST_SYNC,
             &publication, &metrics);
    run_case(dirfd, "gpx-replaced.summary", REPLACE_GPX_FIRST_SYNC,
             &publication, &metrics);
    run_case(dirfd, "gpx-append-second.summary", APPEND_GPX_SECOND_SYNC,
             &publication, &metrics);
    run_case(dirfd, "linked-first.summary", HARDLINK_DEST_FIRST_SYNC,
             &publication, &metrics);
    run_case(dirfd, "linked-second.summary", HARDLINK_DEST_SECOND_SYNC,
             &publication, &metrics);
    run_case(dirfd, "success.summary", NO_FAULT, &publication, &metrics);
    assert(unlinkat(dirfd, "ride.gpx", 0) == 0);
    assert(close(dirfd) == 0);
    assert(rmdir(directory) == 0);
    puts("summary post-link publication races: PASS");
    return 0;
}
