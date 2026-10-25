#define _POSIX_C_SOURCE 200809L
#include "spica_record_repair.h"
#include "spica_record_probe.h"

#include <errno.h>
#include <fcntl.h>
#include <stdint.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

static spica_store_status_t status(spica_store_code_t code, int err)
{
    spica_store_status_t s = {code, err};
    return s;
}

static spica_store_status_t busy(void)
{
    return status(SPICA_STORE_BUSY, EBUSY);
}

/* The owner authorizes a particular GPX prefix, not merely its length.
 * Detect same-inode writes even if an external writer restores the file size
 * and modification time. This is not a substitute for cooperative locking. */
static bool same_file(const struct stat *a, const struct stat *b)
{
    return S_ISREG(a->st_mode) && S_ISREG(b->st_mode) &&
           a->st_dev == b->st_dev && a->st_ino == b->st_ino &&
           a->st_size == b->st_size && a->st_nlink == 1 && b->st_nlink == 1 &&
           a->st_mtim.tv_sec == b->st_mtim.tv_sec &&
           a->st_mtim.tv_nsec == b->st_mtim.tv_nsec &&
           a->st_ctim.tv_sec == b->st_ctim.tv_sec &&
           a->st_ctim.tv_nsec == b->st_ctim.tv_nsec;
}

/* A checksum-valid rewrite may preserve byte counts but change the ride.
 * Never discard a tail after the two read-only GPX views disagree. */
static bool same_probe(const spica_record_probe_t *a,
                       const spica_record_probe_t *b)
{
    return a->verified_bytes == b->verified_bytes &&
           a->points == b->points && a->segments == b->segments &&
           a->last_utc_ms == b->last_utc_ms &&
           a->last_latitude_deg == b->last_latitude_deg &&
           a->last_longitude_deg == b->last_longitude_deg &&
           a->have_point == b->have_point &&
           a->finished == b->finished && a->torn_tail == b->torn_tail;
}

spica_store_status_t spica_record_repair_tail(int dirfd, const char *name,
                                              uint64_t expected_good_bytes,
                                              uint64_t expected_total_bytes)
{
    spica_record_probe_t before, locked, after;
    struct stat original, opened, named, current;
    spica_store_status_t r;
    int fd, err;
    bool shortened = false;

    if (!name || expected_good_bytes == 0u ||
        expected_good_bytes >= expected_total_bytes ||
        (uint64_t)(off_t)expected_good_bytes != expected_good_bytes)
        return status(SPICA_STORE_INVALID, 0);

    /* The semantic probe validates the complete verified prefix, not just
     * SRL1 checksums. Corrupt complete records and finished rides are refused. */
    r = spica_record_probe(dirfd, name, &before);
    if (r.code != SPICA_STORE_TORN_TAIL) return r.code == SPICA_STORE_OK ?
        status(SPICA_STORE_INVALID, 0) : r;
    if (!before.torn_tail || before.finished ||
        before.verified_bytes != expected_good_bytes)
        return busy();

    if (fstatat(dirfd, name, &original, AT_SYMLINK_NOFOLLOW) < 0)
        return spica_store_from_errno(errno);
    if (!S_ISREG(original.st_mode) || original.st_nlink != 1)
        return status(SPICA_STORE_INVALID, 0);
    if (original.st_size < 0 || (uint64_t)original.st_size != expected_total_bytes)
        return busy();

    /* The name can be swapped to a FIFO after fstatat; O_NONBLOCK avoids
     * waiting for a reader before fstat rejects the changed inode. Never
     * create/follow a target, and still require a cooperative writer lock. */
    fd = openat(dirfd, name, O_RDWR | O_NOFOLLOW | O_NONBLOCK | O_CLOEXEC);
    if (fd < 0) return spica_store_from_errno(errno);
    if (flock(fd, LOCK_EX | LOCK_NB) < 0) {
        err = errno;
        r = (err == EWOULDBLOCK || err == EAGAIN) ?
            busy() : spica_store_from_errno(err);
        goto done;
    }
    if (fstat(fd, &opened) < 0 ||
        fstatat(dirfd, name, &named, AT_SYMLINK_NOFOLLOW) < 0) {
        r = spica_store_from_errno(errno);
        goto done;
    }
    if (!same_file(&original, &opened) || !same_file(&opened, &named)) {
        r = busy();
        goto done;
    }

    /* Check again under the advisory writer lock. This catches changed
     * bytes as well as size/identity changes before the irreversible step. */
    r = spica_record_probe(dirfd, name, &locked);
    if (r.code != SPICA_STORE_TORN_TAIL || !locked.torn_tail ||
        locked.finished || locked.verified_bytes != expected_good_bytes ||
        !same_probe(&before, &locked)) {
        if (r.code == SPICA_STORE_OK || r.code == SPICA_STORE_TORN_TAIL)
            r = busy();
        goto done;
    }
    if (fstat(fd, &current) < 0 ||
        fstatat(dirfd, name, &named, AT_SYMLINK_NOFOLLOW) < 0) {
        r = spica_store_from_errno(errno);
        goto done;
    }
    if (!same_file(&opened, &current) || !same_file(&opened, &named)) {
        r = busy();
        goto done;
    }

    /* Only the owner-specified incomplete trailing bytes are discarded. */
    if (ftruncate(fd, (off_t)expected_good_bytes) < 0) {
        r = spica_store_from_errno(errno);
        goto done;
    }
    shortened = true; /* A successful truncate is irreversible in this call. */
    if (fsync(fd) < 0) {
        r = status(SPICA_STORE_DURABILITY_UNKNOWN, errno);
        goto done;
    }
    if (fsync(dirfd) < 0) {
        r = status(SPICA_STORE_DURABILITY_UNKNOWN, errno);
        goto done;
    }
    r = spica_record_probe(dirfd, name, &after);
    if (r.code != SPICA_STORE_OK || after.torn_tail || after.finished ||
        after.verified_bytes != expected_good_bytes) {
        if (r.code == SPICA_STORE_OK) r = busy();
        goto done;
    }
    if (fstat(fd, &current) < 0 ||
        fstatat(dirfd, name, &named, AT_SYMLINK_NOFOLLOW) < 0) {
        r = spica_store_from_errno(errno);
        goto done;
    }
    if (!same_file(&current, &named) || current.st_size < 0 ||
        (uint64_t)current.st_size != expected_good_bytes)
        r = busy();

done:
    /* The lock remains held until this fd is closed. A close error must not
     * erase a previous (more informative) failure. */
    if (close(fd) < 0 && r.code == SPICA_STORE_OK)
        r = spica_store_from_errno(errno);
    /* After a successful ftruncate, even a read-only re-probe or final
     * metadata check can fail. Never return BUSY/IO/CORRUPT in a way that
     * suggests the original tail was preserved or a blind retry is safe.
     * Require caller inspection before any further modification. */
    if (shortened && r.code != SPICA_STORE_OK)
        r = status(SPICA_STORE_DURABILITY_UNKNOWN, r.sys_errno);
    return r;
}
