#define _POSIX_C_SOURCE 200809L
#include "spica_storage.h"
#include <errno.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#define HEADER_BYTES 10u

static spica_store_status_t result(spica_store_code_t code, int err)
{
    spica_store_status_t r = {code, err};
    return r;
}

spica_store_status_t spica_store_from_errno(int err)
{
    if (err == ENOSPC || err == EDQUOT) return result(SPICA_STORE_NO_SPACE, err);
    if (err == EROFS || err == EACCES || err == EPERM)
        return result(SPICA_STORE_READ_ONLY, err);
    if (err == ENODEV || err == ENXIO || err == ESTALE || err == ENOMEDIUM)
        return result(SPICA_STORE_UNAVAILABLE, err);
    if (err == ENOENT) return result(SPICA_STORE_MISSING, err);
    if (err == EEXIST) return result(SPICA_STORE_BUSY, err);
    return result(SPICA_STORE_IO, err);
}

static bool valid_name(const char *name)
{
    size_t i;
    if (name == NULL || name[0] == '\0') return false;
    for (i = 0; i <= SPICA_STORE_MAX_NAME; ++i) {
        char c = name[i];
        if (c == '\0') return !(i == 1 && name[0] == '.') &&
                               !(i == 2 && name[0] == '.' && name[1] == '.');
        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
              (c >= '0' && c <= '9') || c == '.' || c == '_' || c == '-'))
            return false;
    }
    return false;
}

static bool valid_dir(int dirfd)
{
    struct stat st;
    return dirfd >= 0 && fstat(dirfd, &st) == 0 && S_ISDIR(st.st_mode);
}

static bool pending_name(const char *name, char out[SPICA_STORE_MAX_NAME + 12u])
{
    if (!valid_name(name)) return false;
    return snprintf(out, SPICA_STORE_MAX_NAME + 12u, ".%s.pending", name) > 0;
}

static spica_store_status_t regular_at(int dirfd, const char *name)
{
    struct stat st;
    if (fstatat(dirfd, name, &st, AT_SYMLINK_NOFOLLOW) == 0)
        return S_ISREG(st.st_mode) ? result(SPICA_STORE_OK, 0)
                                    : result(SPICA_STORE_INVALID, 0);
    if (errno == ENOENT) return result(SPICA_STORE_MISSING, ENOENT);
    return spica_store_from_errno(errno);
}

static spica_store_status_t regular_fd(int fd)
{
    struct stat st;
    if (fstat(fd, &st) < 0) return spica_store_from_errno(errno);
    return S_ISREG(st.st_mode) ? result(SPICA_STORE_OK, 0)
                                : result(SPICA_STORE_INVALID, 0);
}

static spica_store_status_t write_all(int fd, const void *data, size_t len)
{
    const uint8_t *p = data;
    while (len != 0) {
        ssize_t n = write(fd, p, len);
        if (n < 0 && errno == EINTR) continue;
        if (n < 0) return spica_store_from_errno(errno);
        if (n == 0) return result(SPICA_STORE_IO, EIO);
        p += (size_t)n;
        len -= (size_t)n;
    }
    return result(SPICA_STORE_OK, 0);
}

spica_store_status_t spica_store_atomic_replace(int dirfd, const char *name,
                                                const void *data, size_t len)
{
    char pending[SPICA_STORE_MAX_NAME + 12u];
    spica_store_status_t r;
    int fd;
    if (!valid_dir(dirfd) || !pending_name(name, pending) ||
        len > SPICA_STORE_MAX_STATE || (len && data == NULL))
        return result(SPICA_STORE_INVALID, 0);
    r = regular_at(dirfd, name);
    if (r.code != SPICA_STORE_OK && r.code != SPICA_STORE_MISSING) return r;
    fd = openat(dirfd, pending, O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW, 0600);
    if (fd < 0) return spica_store_from_errno(errno);
    r = write_all(fd, data, len);
    if (r.code == SPICA_STORE_OK && fsync(fd) < 0)
        r = spica_store_from_errno(errno);
    if (close(fd) < 0 && r.code == SPICA_STORE_OK)
        r = spica_store_from_errno(errno);
    if (r.code == SPICA_STORE_OK && renameat(dirfd, pending, dirfd, name) < 0)
        r = spica_store_from_errno(errno);
    if (r.code != SPICA_STORE_OK) {
        (void)unlinkat(dirfd, pending, 0); /* Only our newly created temp. */
        return r;
    }
    if (fsync(dirfd) < 0)
        return result(SPICA_STORE_DURABILITY_UNKNOWN, errno);
    return result(SPICA_STORE_OK, 0);
}

spica_store_status_t spica_store_discard_pending(int dirfd, const char *name)
{
    char pending[SPICA_STORE_MAX_NAME + 12u];
    spica_store_status_t r;
    if (!valid_dir(dirfd) || !pending_name(name, pending))
        return result(SPICA_STORE_INVALID, 0);
    r = regular_at(dirfd, pending);
    if (r.code != SPICA_STORE_OK) return r;
    if (unlinkat(dirfd, pending, 0) < 0) return spica_store_from_errno(errno);
    if (fsync(dirfd) < 0) return result(SPICA_STORE_DURABILITY_UNKNOWN, errno);
    return result(SPICA_STORE_OK, 0);
}

static uint32_t checksum(const uint8_t *data, size_t len)
{
    uint32_t h = UINT32_C(2166136261);
    size_t i;
    for (i = 0; i < len; ++i) h = (h ^ data[i]) * UINT32_C(16777619);
    return h;
}

static uint32_t get_u32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static void put_u32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)(v >> 8);
    p[2] = (uint8_t)(v >> 16);
    p[3] = (uint8_t)(v >> 24);
}

static spica_store_status_t read_all(int fd, void *dest, size_t len)
{
    uint8_t *p = dest;
    while (len) {
        ssize_t n = read(fd, p, len);
        if (n < 0 && errno == EINTR) continue;
        if (n < 0) return spica_store_from_errno(errno);
        if (n == 0) return result(SPICA_STORE_TORN_TAIL, 0);
        len -= (size_t)n;
        p += (size_t)n;
    }
    return result(SPICA_STORE_OK, 0);
}

static spica_store_status_t scan_fd(int fd, uint64_t *good_end, size_t *records)
{
    struct stat st;
    off_t pos = 0;
    uint8_t header[HEADER_BYTES], payload[SPICA_STORE_MAX_RECORD];
    spica_store_status_t r;
    *good_end = 0;
    *records = 0;
    r = regular_fd(fd);
    if (r.code != SPICA_STORE_OK) return r;
    if (fstat(fd, &st) < 0) return spica_store_from_errno(errno);
    if (st.st_size < 0 || lseek(fd, 0, SEEK_SET) < 0)
        return result(SPICA_STORE_IO, errno);
    while (pos < st.st_size) {
        unsigned len;
        if (st.st_size - pos < (off_t)HEADER_BYTES)
            return result(SPICA_STORE_TORN_TAIL, 0);
        r = read_all(fd, header, sizeof(header));
        if (r.code != SPICA_STORE_OK) return r;
        if (memcmp(header, "SRL1", 4) != 0)
            return result(SPICA_STORE_CORRUPT, 0);
        len = (unsigned)header[4] | ((unsigned)header[5] << 8);
        if (len == 0 || len > SPICA_STORE_MAX_RECORD)
            return result(SPICA_STORE_CORRUPT, 0);
        if ((off_t)len > st.st_size - pos - (off_t)HEADER_BYTES)
            return result(SPICA_STORE_TORN_TAIL, 0);
        r = read_all(fd, payload, len);
        if (r.code != SPICA_STORE_OK) return r;
        if (checksum(payload, len) != get_u32(header + 6))
            return result(SPICA_STORE_CORRUPT, 0);
        pos += (off_t)HEADER_BYTES + (off_t)len;
        *good_end = (uint64_t)pos;
        ++*records;
    }
    return result(SPICA_STORE_OK, 0);
}

spica_store_status_t spica_store_log_scan(int dirfd, const char *name,
                                          uint64_t *good_end, size_t *records)
{
    spica_store_status_t r;
    int fd;
    if (!good_end || !records) return result(SPICA_STORE_INVALID, 0);
    /* No stale verified-prefix evidence on invalid/missing/special paths. */
    *good_end = 0u;
    *records = 0u;
    if (!valid_dir(dirfd) || !valid_name(name))
        return result(SPICA_STORE_INVALID, 0);
    /* Refuse FIFO/device paths without waiting for a reader or writer. */
    fd = openat(dirfd, name,
                O_RDONLY | O_NOFOLLOW | O_NONBLOCK | O_CLOEXEC);
    if (fd < 0) return spica_store_from_errno(errno);
    r = scan_fd(fd, good_end, records);
    /* A verified torn prefix is not trustworthy when descriptor close itself
     * fails. Do not authorize a later repair from an uncertain scan. */
    if (close(fd) < 0 && (r.code == SPICA_STORE_OK ||
                          r.code == SPICA_STORE_TORN_TAIL)) {
        int close_errno = errno;
        *good_end = 0u;
        *records = 0u;
        r = spica_store_from_errno(close_errno);
    }
    return r;
}

/* GPX fresh rides must retain the SAME fd obtained by O_EXCL.
 * Do not reserve, close and reopen a name: it can be replaced in between.
 * This new empty journal needs no checksum scan. The advisory lock also
 * excludes cooperating recovery/publication while the writer is live. */
spica_store_status_t spica_store_log_create_new(spica_store_log_t *log,
                                                int dirfd, const char *name)
{
    struct stat st;
    spica_store_status_t r;
    int fd, err;
    if (!log || log->fd != -1 || !valid_dir(dirfd) || !valid_name(name))
        return result(SPICA_STORE_INVALID, 0);
    fd = openat(dirfd, name,
                O_RDWR | O_CREAT | O_EXCL | O_NOFOLLOW | O_CLOEXEC, 0600);
    if (fd < 0) return spica_store_from_errno(errno);
    if (flock(fd, LOCK_EX | LOCK_NB) < 0) {
        err = errno;
        r = (err == EWOULDBLOCK || err == EAGAIN) ?
            result(SPICA_STORE_BUSY, err) : spica_store_from_errno(err);
        (void)close(fd); /* Leave reserved name untouched for inspection. */
        return r;
    }
    if (fstat(fd, &st) < 0) {
        err = errno;
        (void)close(fd);
        return spica_store_from_errno(err);
    }
    if (!S_ISREG(st.st_mode) || st.st_nlink != 1) {
        (void)close(fd);
        return result(SPICA_STORE_BUSY, EBUSY);
    }
    log->fd = fd;
    log->dirfd = dirfd; /* Borrowed; never close caller-owned directory. */
    log->failed = false;
    return result(SPICA_STORE_OK, 0);
}

/* A writable journal must still belong to its caller-relative name.
 * Reject external hardlinks and a name swapped while a checksum scan runs.
 * This protects cooperating/controlled directories; the final check is
 * not a lock against a deliberately hostile writer of directory entries. */
static spica_store_status_t journal_writer_name(int fd, int dirfd,
                                               const char *name)
{
    struct stat opened, named;
    if (fstat(fd, &opened) < 0) return spica_store_from_errno(errno);
    if (fstatat(dirfd, name, &named, AT_SYMLINK_NOFOLLOW) < 0)
        return spica_store_from_errno(errno);
    if (!S_ISREG(opened.st_mode) || !S_ISREG(named.st_mode) ||
        opened.st_nlink != 1 || named.st_nlink != 1 ||
        opened.st_dev != named.st_dev || opened.st_ino != named.st_ino)
        return result(SPICA_STORE_BUSY, EBUSY);
    return result(SPICA_STORE_OK, 0);
}

static spica_store_status_t log_open_mode(spica_store_log_t *log, int dirfd,
                                           const char *name, bool create)
{
    uint64_t end;
    size_t count;
    spica_store_status_t r;
    int fd;
    if (!log || log->fd != -1 || !valid_dir(dirfd) || !valid_name(name))
        return result(SPICA_STORE_INVALID, 0);
    /* The subsequent scan rejects nonregular nodes. Opening must not wait. */
    fd = openat(dirfd, name, O_RDWR | O_NOFOLLOW | O_NONBLOCK |
                O_CLOEXEC | (create ? O_CREAT : 0), 0600);
    if (fd < 0) return spica_store_from_errno(errno);
    /* A checksum scan must not race a cooperating append writer. Acquire
     * the nonblocking exclusive lock on THIS open descriptor before scan,
     * and retain it until log_close. Reject special files before flock. */
    r = regular_fd(fd);
    if (r.code == SPICA_STORE_OK && flock(fd, LOCK_EX | LOCK_NB) < 0) {
        int err = errno;
        r = (err == EWOULDBLOCK || err == EAGAIN) ?
            result(SPICA_STORE_BUSY, err) : spica_store_from_errno(err);
    }
    if (r.code == SPICA_STORE_OK)
        r = journal_writer_name(fd, dirfd, name);
    if (r.code == SPICA_STORE_OK)
        r = scan_fd(fd, &end, &count);
    if (r.code == SPICA_STORE_OK)
        r = journal_writer_name(fd, dirfd, name);
    if (r.code == SPICA_STORE_OK && lseek(fd, 0, SEEK_END) < 0)
        r = spica_store_from_errno(errno);
    if (r.code != SPICA_STORE_OK) {
        (void)close(fd);
        return r;
    }
    log->fd = fd;
    log->dirfd = dirfd;
    log->failed = false;
    return r;
}

spica_store_status_t spica_store_log_open(spica_store_log_t *log, int dirfd,
                                          const char *name)
{
    return log_open_mode(log, dirfd, name, true);
}

spica_store_status_t spica_store_log_open_existing(spica_store_log_t *log,
                                                   int dirfd, const char *name)
{
    return log_open_mode(log, dirfd, name, false);
}

spica_store_status_t spica_store_log_append(spica_store_log_t *log,
                                            const void *data, size_t len)
{
    uint8_t h[HEADER_BYTES] = {'S','R','L','1',0,0,0,0,0,0};
    spica_store_status_t r;
    if (!log || log->fd < 0 || log->failed || !data ||
        len == 0 || len > SPICA_STORE_MAX_RECORD)
        return result(SPICA_STORE_INVALID, 0);
    h[4] = (uint8_t)len;
    h[5] = (uint8_t)(len >> 8);
    put_u32(h + 6, checksum(data, len));
    r = write_all(log->fd, h, sizeof(h));
    if (r.code == SPICA_STORE_OK) r = write_all(log->fd, data, len);
    if (r.code != SPICA_STORE_OK) log->failed = true;
    return r;
}

spica_store_status_t spica_store_log_checkpoint(spica_store_log_t *log)
{
    if (!log || log->fd < 0 || log->failed)
        return result(SPICA_STORE_INVALID, 0);
    if (fsync(log->fd) < 0) {
        int saved_errno = errno;
        log->failed = true;
        return spica_store_from_errno(saved_errno);
    }
    if (fsync(log->dirfd) < 0) {
        int saved_errno = errno;
        log->failed = true;
        return result(SPICA_STORE_DURABILITY_UNKNOWN, saved_errno);
    }
    return result(SPICA_STORE_OK, 0);
}

spica_store_status_t spica_store_log_close(spica_store_log_t *log)
{
    int fd;
    if (!log || log->fd < 0) return result(SPICA_STORE_INVALID, 0);
    fd = log->fd;
    log->fd = -1;
    log->dirfd = -1;
    log->failed = false;
    /* close() may report delayed writeback failure even after a checkpoint.
     * The fd has been consumed; never suggest a safe automatic retry. */
    return close(fd) < 0 ? result(SPICA_STORE_DURABILITY_UNKNOWN, errno)
                         : result(SPICA_STORE_OK, 0);
}

/* Recovery is the ONLY generic SRL1 operation that discards bytes.
 * Preserve the verified prefix only after cooperative writer exclusion,
 * stable inode/name/size checks and a second checksum scan under the lock.
 * Never erase an all-unverified file. GPX journals additionally require
 * the GPX-semantic, explicit owner-authorized repair API. */
static bool same_recover_file(const struct stat *a, const struct stat *b)
{
    return S_ISREG(a->st_mode) && S_ISREG(b->st_mode) &&
           a->st_nlink == 1 && b->st_nlink == 1 &&
           a->st_size >= 0 && a->st_size == b->st_size &&
           a->st_dev == b->st_dev && a->st_ino == b->st_ino &&
           /* A clean scan is evidence about the inspected bytes, not just
            * the pathname/length. Reject same-inode rewrites during replay. */
           a->st_mtim.tv_sec == b->st_mtim.tv_sec &&
           a->st_mtim.tv_nsec == b->st_mtim.tv_nsec &&
           a->st_ctim.tv_sec == b->st_ctim.tv_sec &&
           a->st_ctim.tv_nsec == b->st_ctim.tv_nsec;
}

spica_store_status_t spica_store_log_recover(int dirfd, const char *name,
                                             uint64_t *good_end)
{
    spica_store_status_t r;
    struct stat initial, opened, named, current;
    uint64_t inspected_end = 0u, locked_end = 0u;
    size_t inspected_records = 0u, locked_records = 0u;
    int fd, err;

    if (!good_end) return result(SPICA_STORE_INVALID, 0);
    /* Invalid path arguments must not expose an earlier verified offset. */
    *good_end = 0u;
    if (!valid_dir(dirfd) || !valid_name(name))
        return result(SPICA_STORE_INVALID, 0);
    if (fstatat(dirfd, name, &initial, AT_SYMLINK_NOFOLLOW) < 0)
        return spica_store_from_errno(errno);
    if (!S_ISREG(initial.st_mode) || initial.st_size < 0)
        return result(SPICA_STORE_INVALID, 0);
    if (initial.st_nlink != 1)
        return result(SPICA_STORE_BUSY, EBUSY);

    r = spica_store_log_scan(dirfd, name, &inspected_end, &inspected_records);
    if (r.code == SPICA_STORE_OK) {
        /* The read-only scan opened the name separately.  A concurrent
         * rename may leave a different, still-valid journal at that name.
         * Never return the old file's extent as evidence for the new one. */
        if (fstatat(dirfd, name, &named, AT_SYMLINK_NOFOLLOW) < 0)
            return spica_store_from_errno(errno);
        if (!same_recover_file(&initial, &named))
            return result(SPICA_STORE_BUSY, EBUSY);
        *good_end = inspected_end; /* Already clean: no mutation needed. */
        return r;
    }
    if (r.code != SPICA_STORE_TORN_TAIL) return r;
    if (inspected_records == 0u || inspected_end == 0u)
        return result(SPICA_STORE_CORRUPT, 0);

    fd = openat(dirfd, name, O_RDWR | O_NOFOLLOW | O_NONBLOCK | O_CLOEXEC);
    if (fd < 0) return spica_store_from_errno(errno);
    if (flock(fd, LOCK_EX | LOCK_NB) < 0) {
        err = errno;
        r = (err == EWOULDBLOCK || err == EAGAIN) ?
            result(SPICA_STORE_BUSY, err) : spica_store_from_errno(err);
        goto done;
    }
    if (fstat(fd, &opened) < 0 ||
        fstatat(dirfd, name, &named, AT_SYMLINK_NOFOLLOW) < 0) {
        r = spica_store_from_errno(errno);
        goto done;
    }
    if (!same_recover_file(&initial, &opened) ||
        !same_recover_file(&opened, &named)) {
        r = result(SPICA_STORE_BUSY, EBUSY);
        goto done;
    }

    r = scan_fd(fd, &locked_end, &locked_records);
    if (r.code != SPICA_STORE_TORN_TAIL ||
        locked_end != inspected_end || locked_records != inspected_records) {
        if (r.code == SPICA_STORE_OK || r.code == SPICA_STORE_TORN_TAIL)
            r = result(SPICA_STORE_BUSY, EBUSY);
        goto done;
    }
    if ((uint64_t)(off_t)locked_end != locked_end) {
        r = result(SPICA_STORE_INVALID, 0);
        goto done;
    }
    if (fstat(fd, &current) < 0 ||
        fstatat(dirfd, name, &named, AT_SYMLINK_NOFOLLOW) < 0) {
        r = spica_store_from_errno(errno);
        goto done;
    }
    if (!same_recover_file(&opened, &current) ||
        !same_recover_file(&opened, &named)) {
        r = result(SPICA_STORE_BUSY, EBUSY);
        goto done;
    }

    if (ftruncate(fd, (off_t)locked_end) < 0)
        r = spica_store_from_errno(errno);
    else if (fsync(fd) < 0)
        r = result(SPICA_STORE_DURABILITY_UNKNOWN, errno);
    else if (fsync(dirfd) < 0)
        r = result(SPICA_STORE_DURABILITY_UNKNOWN, errno);
    else {
        r = result(SPICA_STORE_OK, 0);
        *good_end = locked_end;
    }
done:
    if (close(fd) < 0 && r.code == SPICA_STORE_OK) {
        /* The torn tail has already been truncated and synced. close() can
         * still report a delayed write error: treat the outcome as unknown,
         * not as an ordinary IO failure that might invite a blind retry. */
        int close_errno = errno;
        *good_end = 0u;
        r = result(SPICA_STORE_DURABILITY_UNKNOWN, close_errno);
    }
    return r;
}
