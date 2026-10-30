#define _POSIX_C_SOURCE 200809L
#include "spica_record_publish.h"

#include <errno.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <unistd.h>

#define SRL_HEADER_SIZE 10u
#define GPX_END "</trkseg></trk></gpx>\n"

static spica_store_status_t status(spica_store_code_t code, int err)
{
    spica_store_status_t s = {code, err};
    return s;
}

static bool simple_name(const char *name)
{
    size_t i;
    if (!name || !name[0]) return false;
    for (i = 0; i <= SPICA_STORE_MAX_NAME; ++i) {
        char c = name[i];
        if (!c) return !(i == 1u && name[0] == '.') &&
                       !(i == 2u && name[0] == '.' && name[1] == '.');
        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
              (c >= '0' && c <= '9') || c == '_' || c == '.' || c == '-'))
            return false;
    }
    return false;
}

static bool gpx_name_ok(const char *name)
{
    size_t n;
    if (!simple_name(name)) return false;
    n = strlen(name);
    return n > 4u && strcmp(name + n - 4u, ".gpx") == 0;
}

static uint32_t checksum(const unsigned char *p, size_t n)
{
    uint32_t result = UINT32_C(2166136261);
    size_t i;
    for (i = 0; i < n; ++i) result = (result ^ p[i]) * UINT32_C(16777619);
    return result;
}

static uint32_t le32(const unsigned char *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static spica_store_status_t read_all(int fd, unsigned char *p, size_t n)
{
    while (n) {
        ssize_t got = read(fd, p, n);
        if (got < 0 && errno == EINTR) continue;
        if (got < 0) return spica_store_from_errno(errno);
        if (got == 0) return status(SPICA_STORE_CORRUPT, 0);
        p += (size_t)got;
        n -= (size_t)got;
    }
    return status(SPICA_STORE_OK, 0);
}

static spica_store_status_t write_all(int fd, const unsigned char *p, size_t n)
{
    while (n) {
        ssize_t put = write(fd, p, n);
        if (put < 0 && errno == EINTR) continue;
        if (put < 0) return spica_store_from_errno(errno);
        if (put == 0) return spica_store_from_errno(EIO);
        p += (size_t)put;
        n -= (size_t)put;
    }
    return status(SPICA_STORE_OK, 0);
}

/* Only a probe-validated prefix is copied. Each copied record is checked
 * again for framing and checksum while the single-writer lock is held. */
static spica_store_status_t copy_verified(int source, int destination,
                                          const spica_record_probe_t *probe)
{
    uint64_t position = 0;
    unsigned char header[SRL_HEADER_SIZE];
    unsigned char payload[SPICA_STORE_MAX_RECORD];
    bool first = true, finished = false;
    spica_store_status_t r;
    if (lseek(source, 0, SEEK_SET) < 0) return spica_store_from_errno(errno);
    while (position < probe->verified_bytes) {
        size_t n;
        if (probe->verified_bytes - position < SRL_HEADER_SIZE)
            return status(SPICA_STORE_CORRUPT, 0);
        r = read_all(source, header, sizeof(header));
        if (r.code != SPICA_STORE_OK) return r;
        if (memcmp(header, "SRL1", 4) != 0)
            return status(SPICA_STORE_CORRUPT, 0);
        n = (size_t)header[4] | ((size_t)header[5] << 8);
        if (n < 4u || n > SPICA_STORE_MAX_RECORD ||
            n > probe->verified_bytes - position - SRL_HEADER_SIZE)
            return status(SPICA_STORE_CORRUPT, 0);
        r = read_all(source, payload, n);
        if (r.code != SPICA_STORE_OK) return r;
        if (checksum(payload, n) != le32(header + 6u) || finished)
            return status(SPICA_STORE_CORRUPT, 0);
        if (first) {
            if (memcmp(payload, "G1H:", 4u) != 0)
                return status(SPICA_STORE_CORRUPT, 0);
        } else if (memcmp(payload, "G1F:", 4u) == 0) {
            finished = true;
        } else if (memcmp(payload, "G1P:", 4u) != 0) {
            return status(SPICA_STORE_CORRUPT, 0);
        }
        r = write_all(destination, payload + 4u, n - 4u);
        if (r.code != SPICA_STORE_OK) return r;
        first = false;
        position += SRL_HEADER_SIZE + n;
    }
    if (first || finished != probe->finished)
        return status(SPICA_STORE_CORRUPT, 0);
    if (!finished)
        return write_all(destination, (const unsigned char *)GPX_END,
                         sizeof(GPX_END) - 1u);
    return status(SPICA_STORE_OK, 0);
}

static bool same_source(const struct stat *before, const struct stat *after)
{
    return S_ISREG(after->st_mode) && after->st_nlink == 1 &&
           before->st_dev == after->st_dev &&
           before->st_ino == after->st_ino &&
           before->st_size == after->st_size &&
           before->st_mtim.tv_sec == after->st_mtim.tv_sec &&
           before->st_mtim.tv_nsec == after->st_mtim.tv_nsec &&
           before->st_ctim.tv_sec == after->st_ctim.tv_sec &&
           before->st_ctim.tv_nsec == after->st_ctim.tv_nsec;
}

/* The pending name can be swapped after exclusive creation and fsync. */
static bool same_pending(const struct stat *descriptor, const struct stat *named)
{
    return S_ISREG(descriptor->st_mode) && S_ISREG(named->st_mode) &&
           descriptor->st_nlink == 1 && named->st_nlink == 1 &&
           descriptor->st_dev == named->st_dev &&
           descriptor->st_ino == named->st_ino;
}

/* A held pending inode can still be changed in place after fsync.
 * Preserve its post-fsync size/timestamps until the no-clobber link. */
static bool same_pending_contents(const struct stat *staged,
                                  const struct stat *current)
{
    return staged->st_size == current->st_size &&
           staged->st_mtim.tv_sec == current->st_mtim.tv_sec &&
           staged->st_mtim.tv_nsec == current->st_mtim.tv_nsec &&
           staged->st_ctim.tv_sec == current->st_ctim.tv_sec &&
           staged->st_ctim.tv_nsec == current->st_ctim.tv_nsec;
}

/* A completed link can be renamed away, replaced, or changed in place by a
 * non-cooperating writer during either directory fsync. Unlike the pending
 * inode's ctime/link count, identity/size/mtime remain stable across link and
 * unlink of the staging name. This is evidence, not a directory lock. */
static bool same_published(const struct stat *staged,
                           const struct stat *published)
{
    return S_ISREG(published->st_mode) &&
           staged->st_dev == published->st_dev &&
           staged->st_ino == published->st_ino &&
           staged->st_size == published->st_size &&
           staged->st_mtim.tv_sec == published->st_mtim.tv_sec &&
           staged->st_mtim.tv_nsec == published->st_mtim.tv_nsec;
}

/* A GPX publication must still describe the journal that was probed.
 * Once linkat succeeds, mutation or replacement during either directory
 * sync makes the already-visible output inspection-required, not a
 * certified saved ride. The advisory lock assumes cooperative writers. */
static spica_store_status_t verify_journal_after_link(
    int dirfd, int source, const char *journal_name, const struct stat *initial)
{
    struct stat held, named;
    if (fstat(source, &held) < 0 ||
        fstatat(dirfd, journal_name, &named, AT_SYMLINK_NOFOLLOW) < 0)
        return status(SPICA_STORE_DURABILITY_UNKNOWN, errno);
    if (!same_source(initial, &held) ||
        !same_source(initial, &named))
        return status(SPICA_STORE_DURABILITY_UNKNOWN, 0);
    return status(SPICA_STORE_OK, 0);
}

static bool same_probe(const spica_record_probe_t *a,
                       const spica_record_probe_t *b)
{
    return a->verified_bytes == b->verified_bytes &&
           a->points == b->points && a->segments == b->segments &&
           a->last_utc_ms == b->last_utc_ms &&
           a->have_point == b->have_point &&
           a->finished == b->finished && a->torn_tail == b->torn_tail &&
           a->last_latitude_deg == b->last_latitude_deg &&
           a->last_longitude_deg == b->last_longitude_deg;
}

spica_store_status_t spica_record_publish(int dirfd, const char *journal_name,
                                          const char *gpx_name,
                                          bool allow_recovered,
                                          spica_record_publish_info_t *info)
{
    char pending[SPICA_STORE_MAX_NAME + 12u];
    struct stat directory, initial, current, path_stat, staged;
    spica_record_probe_t first, again;
    spica_store_status_t r;
    int source = -1, temp = -1;
    bool temp_created = false, linked = false;
    size_t name_len;
    if (info) memset(info, 0, sizeof(*info));
    if (!info || dirfd < 0 || fstat(dirfd, &directory) < 0 ||
        !S_ISDIR(directory.st_mode) || !simple_name(journal_name) ||
        !gpx_name_ok(gpx_name) || strcmp(journal_name, gpx_name) == 0)
        return status(SPICA_STORE_INVALID, 0);
    name_len = strlen(gpx_name);
    if (name_len + sizeof("..pending") > sizeof(pending))
        return status(SPICA_STORE_INVALID, 0);
    (void)snprintf(pending, sizeof(pending), ".%s.pending", gpx_name);

    /* No accidental publication over an existing regular file or symlink. */
    if (fstatat(dirfd, gpx_name, &path_stat, AT_SYMLINK_NOFOLLOW) == 0)
        return status(SPICA_STORE_BUSY, EEXIST);
    if (errno != ENOENT) return spica_store_from_errno(errno);
    source = openat(dirfd, journal_name, O_RDONLY | O_NOFOLLOW | O_NONBLOCK);
    if (source < 0) return spica_store_from_errno(errno);
    if (fstat(source, &initial) < 0) {
        r = spica_store_from_errno(errno); goto done;
    }
    if (!S_ISREG(initial.st_mode) || initial.st_nlink != 1 ||
        initial.st_size <= 0) {
        r = status(SPICA_STORE_INVALID, 0); goto done;
    }
    if (flock(source, LOCK_EX | LOCK_NB) < 0) {
        r = errno == EWOULDBLOCK ? status(SPICA_STORE_BUSY, errno)
                                 : spica_store_from_errno(errno);
        goto done;
    }
    r = spica_record_probe(dirfd, journal_name, &first);
    if (r.code != SPICA_STORE_OK && r.code != SPICA_STORE_TORN_TAIL) goto done;
    if ((!first.finished && !allow_recovered) ||
        (first.torn_tail && !allow_recovered) ||
        (first.finished && r.code != SPICA_STORE_OK) ||
        first.verified_bytes > (uint64_t)initial.st_size ||
        (!first.torn_tail && first.verified_bytes != (uint64_t)initial.st_size)) {
        r = status(SPICA_STORE_INVALID, 0); goto done;
    }
    if (fstatat(dirfd, journal_name, &path_stat, AT_SYMLINK_NOFOLLOW) < 0) {
        r = spica_store_from_errno(errno); goto done;
    }
    if (!same_source(&initial, &path_stat)) {
        r = status(SPICA_STORE_BUSY, 0); goto done;
    }
    temp = openat(dirfd, pending, O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW, 0600);
    if (temp < 0) { r = spica_store_from_errno(errno); goto done; }
    temp_created = true;
    r = copy_verified(source, temp, &first);
    if (r.code != SPICA_STORE_OK) goto done;
    if (fsync(temp) < 0) { r = spica_store_from_errno(errno); goto done; }
    /* Baseline after fully writing and syncing our pending GPX, before
     * the second semantic probe permits any non-cooperating process to run. */
    if (fstat(temp, &staged) < 0) {
        r = spica_store_from_errno(errno); goto done;
    }
    if (fstat(source, &current) < 0) {
        r = spica_store_from_errno(errno); goto done;
    }
    if (fstatat(dirfd, journal_name, &path_stat, AT_SYMLINK_NOFOLLOW) < 0) {
        r = spica_store_from_errno(errno); goto done;
    }
    if (!same_source(&initial, &current) ||
        !same_source(&initial, &path_stat)) {
        r = status(SPICA_STORE_BUSY, 0); goto done;
    }
    r = spica_record_probe(dirfd, journal_name, &again);
    if ((r.code != SPICA_STORE_OK && r.code != SPICA_STORE_TORN_TAIL) ||
        !same_probe(&first, &again)) {
        r = status(SPICA_STORE_BUSY, 0); goto done;
    }
    /* A non-cooperating writer can alter the journal while the second
     * read-only semantic probe is running. Recheck both the opened inode and
     * the named source before linking the GPX snapshot into place. */
    if (fstat(source, &current) < 0 ||
        fstatat(dirfd, journal_name, &path_stat, AT_SYMLINK_NOFOLLOW) < 0) {
        r = spica_store_from_errno(errno); goto done;
    }
    if (!same_source(&initial, &current) ||
        !same_source(&initial, &path_stat)) {
        r = status(SPICA_STORE_BUSY, 0); goto done;
    }
    /* Validate the pending output name as well as the GPX journal after
     * the last semantic probe; never publish a replaced name. */
    if (fstat(temp, &current) < 0 ||
        fstatat(dirfd, pending, &path_stat, AT_SYMLINK_NOFOLLOW) < 0) {
        r = spica_store_from_errno(errno); goto done;
    }
    if (!same_pending(&staged, &current) ||
        !same_pending(&current, &path_stat) ||
        !same_pending_contents(&staged, &current)) {
        /* Same-inode edits are just as unsafe as a name replacement: a
         * changed pending GPX must never be published as validated. */
        r = status(SPICA_STORE_BUSY, 0); goto done;
    }
    if (linkat(dirfd, pending, dirfd, gpx_name, 0) < 0) {
        /* A failed syscall does not prove that the destination name was
         * never installed (e.g. a post-link I/O failure). Inspect the
         * destination against the fsynced pending inode before cleanup. */
        int link_errno = errno;
        struct stat observed;
        if (fstatat(dirfd, gpx_name, &observed, AT_SYMLINK_NOFOLLOW) == 0) {
            if (S_ISREG(observed.st_mode) &&
                observed.st_dev == staged.st_dev &&
                observed.st_ino == staged.st_ino) {
                linked = true;
                r = status(SPICA_STORE_DURABILITY_UNKNOWN, link_errno);
            } else {
                r = spica_store_from_errno(link_errno);
            }
        } else if (errno == ENOENT) {
            r = spica_store_from_errno(link_errno);
        } else {
            /* Even inspection failed. Keep pending evidence; no blind retry. */
            linked = true;
            r = status(SPICA_STORE_DURABILITY_UNKNOWN, link_errno);
        }
        goto done;
    }
    linked = true;
    if (fsync(dirfd) < 0) {
        r = status(SPICA_STORE_DURABILITY_UNKNOWN, errno); goto done;
    }
    /* A competing writer might change the destination during first sync.
     * Before removing the staged name, retain it if publication is uncertain. */
    if (fstatat(dirfd, gpx_name, &path_stat, AT_SYMLINK_NOFOLLOW) < 0) {
        r = status(SPICA_STORE_DURABILITY_UNKNOWN, errno); goto done;
    }
    if (!same_published(&staged, &path_stat) || path_stat.st_nlink != 2) {
        r = status(SPICA_STORE_DURABILITY_UNKNOWN, 0); goto done;
    }
    r = verify_journal_after_link(dirfd, source, journal_name, &initial);
    if (r.code != SPICA_STORE_OK) goto done;
    /* The pending name may be removed or replaced during the first directory
     * fsync, even when the published GPX is still intact. Check the held
     * staging inode AND its current name before unlink: never delete a
     * foreign pending file or claim clean publication after losing ownership.
     * The expected link count is two (pending name and published name).
     * This is not an atomic defense against a malicious check/unlink race. */
    if (fstat(temp, &current) < 0 ||
        fstatat(dirfd, pending, &path_stat, AT_SYMLINK_NOFOLLOW) < 0) {
        r = status(SPICA_STORE_DURABILITY_UNKNOWN, errno); goto done;
    }
    if (!same_published(&staged, &current) ||
        !same_published(&staged, &path_stat) ||
        current.st_nlink != 2 || path_stat.st_nlink != 2) {
        r = status(SPICA_STORE_DURABILITY_UNKNOWN, 0); goto done;
    }
    if (unlinkat(dirfd, pending, 0) < 0) {
        r = status(SPICA_STORE_DURABILITY_UNKNOWN, errno); goto done;
    }
    temp_created = false;
    if (fsync(dirfd) < 0) {
        r = status(SPICA_STORE_DURABILITY_UNKNOWN, errno); goto done;
    }
    /* Likewise, do not report success when a later actor changes the
     * published name or adds a hardlink while staging removal is synced.
     * The output must be the sole remaining link. */
    if (fstatat(dirfd, gpx_name, &path_stat, AT_SYMLINK_NOFOLLOW) < 0) {
        r = status(SPICA_STORE_DURABILITY_UNKNOWN, errno); goto done;
    }
    if (!same_published(&staged, &path_stat) || path_stat.st_nlink != 1) {
        r = status(SPICA_STORE_DURABILITY_UNKNOWN, 0); goto done;
    }
    r = verify_journal_after_link(dirfd, source, journal_name, &initial);
    if (r.code != SPICA_STORE_OK) goto done;
    info->source = first;
    info->recovered = !first.finished;
    r = status(SPICA_STORE_OK, 0);
done:
    /* Only unlink our own unlinked-from-output pending file, keeping its
     * descriptor alive for identity comparison. The caller owns this
     * directory: a malicious rename between stat and unlink is still
     * outside the cooperative-writer safety contract. */
    if (temp_created && !linked) {
        struct stat held_pending, named_pending;
        if (temp >= 0 && fstat(temp, &held_pending) == 0 &&
            fstatat(dirfd, pending, &named_pending, AT_SYMLINK_NOFOLLOW) == 0 &&
            same_pending(&held_pending, &named_pending)) {
            if (unlinkat(dirfd, pending, 0) < 0 || fsync(dirfd) < 0)
                r = status(SPICA_STORE_DURABILITY_UNKNOWN, errno);
        }
    }
    if (temp >= 0 && close(temp) < 0 && r.code == SPICA_STORE_OK)
        r = spica_store_from_errno(errno);
    if (source >= 0 && close(source) < 0 && r.code == SPICA_STORE_OK)
        r = spica_store_from_errno(errno);
    /* linkat may have published the GPX/sidecar already. A late close
     * failure must not look like a safe-to-retry pre-publication I/O error.
     * Require inspection of the existing output before another attempt. */
    if (linked && r.code != SPICA_STORE_OK)
        r = status(SPICA_STORE_DURABILITY_UNKNOWN, r.sys_errno);
    /* A late close can turn a published file into an uncertain outcome.
     * Do not expose its ride metadata as confirmed on any failed result. */
    if (r.code != SPICA_STORE_OK)
        memset(info, 0, sizeof(*info));
    return r;
}
