#define _POSIX_C_SOURCE 200809L
#include "spica_record_summary.h"

#include <errno.h>
#include <fcntl.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#define SUMMARY_CAP 1024u

static spica_store_status_t result(spica_store_code_t code, int err)
{
    spica_store_status_t r = {code, err};
    return r;
}

static bool simple_name(const char *name, const char *suffix)
{
    size_t i, len, suffix_len;
    if (!name || !name[0]) return false;
    for (i = 0; i <= SPICA_STORE_MAX_NAME; ++i) {
        char c = name[i];
        if (!c) break;
        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
              (c >= '0' && c <= '9') || c == '_' || c == '.' || c == '-'))
            return false;
    }
    if (i == 0 || i > SPICA_STORE_MAX_NAME) return false;
    len = i;
    suffix_len = strlen(suffix);
    return len > suffix_len && strcmp(name + len - suffix_len, suffix) == 0;
}

static uint32_t fnv1a(const unsigned char *text, size_t len)
{
    uint32_t hash = UINT32_C(2166136261);
    size_t i;
    for (i = 0; i < len; ++i)
        hash = (hash ^ text[i]) * UINT32_C(16777619);
    return hash;
}

static spica_store_status_t write_all(int fd, const char *text, size_t len)
{
    while (len) {
        ssize_t n = write(fd, text, len);
        if (n < 0 && errno == EINTR) continue;
        if (n < 0) return spica_store_from_errno(errno);
        if (n == 0) return spica_store_from_errno(EIO);
        text += (size_t)n;
        len -= (size_t)n;
    }
    return result(SPICA_STORE_OK, 0);
}

/* V1 summary floats are canonical ASCII, never LC_NUMERIC-dependent.
 * Round to thousandths before formatting with integer conversions.  The
 * generous bound keeps the conversion exact and rejects implausibly large
 * values without risking an undefined floating-to-integer cast. */
static bool metric_milli(double value, uint64_t *whole, unsigned *fraction)
{
    double integral;
    double milli;
    if (!isfinite(value) || value < 0.0 || value > 1000000000000.0)
        return false;
    milli = modf(value, &integral) * 1000.0;
    *whole = (uint64_t)integral;
    *fraction = (unsigned)floor(milli + 0.5);
    if (*fraction == 1000u) {
        ++*whole;
        *fraction = 0u;
    }
    return true;
}

static bool valid_metrics(const spica_ride_metrics_t *m)
{
    if (!m || m->state != SPICA_RIDE_STOPPED ||
        !isfinite(m->distance_m) || m->distance_m < 0.0 ||
        !isfinite(m->current_speed_mps) || m->current_speed_mps < 0.0f ||
        !isfinite(m->average_speed_mps) || m->average_speed_mps < 0.0f ||
        !isfinite(m->max_speed_mps) || m->max_speed_mps < 0.0f ||
        m->moving_ms > m->elapsed_ms)
        return false;
    return true;
}

/* Refuse a summary if the GPX changed after publication handed it off.
 * Checking mtime alone is insufficient: an in-place rewrite can restore the
 * old mtime and length. ctime cannot be reset by ordinary user-space writes.
 * Revalidate both the named path and the held source descriptor. */
static bool same_gpx_source(const struct stat *a, const struct stat *b)
{
    return S_ISREG(a->st_mode) && S_ISREG(b->st_mode) &&
           a->st_nlink == 1 && b->st_nlink == 1 &&
           a->st_dev == b->st_dev && a->st_ino == b->st_ino &&
           a->st_size == b->st_size &&
           a->st_mtim.tv_sec == b->st_mtim.tv_sec &&
           a->st_mtim.tv_nsec == b->st_mtim.tv_nsec &&
           a->st_ctim.tv_sec == b->st_ctim.tv_sec &&
           a->st_ctim.tv_nsec == b->st_ctim.tv_nsec;
}

/* The pending sidecar must remain our own single-link regular inode. The
 * parent directory is caller-owned; this narrows non-cooperating swaps, not
 * an adversarial final check/use race. */
static bool same_pending(const struct stat *held, const struct stat *named)
{
    return S_ISREG(held->st_mode) && S_ISREG(named->st_mode) &&
           held->st_nlink == 1 && named->st_nlink == 1 &&
           held->st_dev == named->st_dev && held->st_ino == named->st_ino;
}

static bool same_pending_contents(const struct stat *staged,
                                  const struct stat *current)
{
    return staged->st_size == current->st_size &&
           staged->st_mtim.tv_sec == current->st_mtim.tv_sec &&
           staged->st_mtim.tv_nsec == current->st_mtim.tv_nsec &&
           staged->st_ctim.tv_sec == current->st_ctim.tv_sec &&
           staged->st_ctim.tv_nsec == current->st_ctim.tv_nsec;
}

/* A published sidecar must still reference the fsynced pending inode.
 * Hard-link creation/removal changes ctime and link count, not size/mtime.
 * These checks narrow non-cooperating races; they are not a directory lock. */
static bool same_published(const struct stat *staged, const struct stat *named)
{
    return S_ISREG(named->st_mode) &&
           staged->st_dev == named->st_dev &&
           staged->st_ino == named->st_ino &&
           staged->st_size == named->st_size &&
           staged->st_mtim.tv_sec == named->st_mtim.tv_sec &&
           staged->st_mtim.tv_nsec == named->st_mtim.tv_nsec;
}

/* A published sidecar must not certify a GPX changed while the sidecar
 * directory entry was being synced. After linkat succeeded any such failure
 * leaves an inspection-required, uncertain sidecar publication. */
static spica_store_status_t verify_gpx_after_link(
    int dirfd, int source, const char *gpx_name, const struct stat *initial)
{
    struct stat held, named;
    if (fstat(source, &held) < 0 ||
        fstatat(dirfd, gpx_name, &named, AT_SYMLINK_NOFOLLOW) < 0)
        return result(SPICA_STORE_DURABILITY_UNKNOWN, errno);
    if (!same_gpx_source(initial, &held) ||
        !same_gpx_source(initial, &named))
        return result(SPICA_STORE_DURABILITY_UNKNOWN, 0);
    return result(SPICA_STORE_OK, 0);
}

static spica_store_status_t save_summary(
    int dirfd, const char *gpx_name, const char *summary_name,
    const spica_record_publish_info_t *publication,
    const spica_ride_metrics_t *finished_metrics, bool continued)
{
    struct stat dir, file, dest, current, staged, named_pending;
    char pending[SPICA_STORE_MAX_NAME + 12u];
    char payload[SUMMARY_CAP];
    size_t length;
    int n, fd = -1, source = -1;
    uint64_t distance_whole, average_whole, maximum_whole;
    unsigned distance_fraction, average_fraction, maximum_fraction;
    bool created = false, linked = false;
    spica_store_status_t r = result(SPICA_STORE_INVALID, 0);
    if (dirfd < 0 || fstat(dirfd, &dir) < 0 || !S_ISDIR(dir.st_mode) ||
        !simple_name(gpx_name, ".gpx") ||
        !simple_name(summary_name, ".summary") || !publication ||
        (publication->source.torn_tail && !publication->recovered) ||
        publication->source.finished == publication->recovered ||
        (continued ? (publication->recovered || !publication->source.finished ||
                      finished_metrics != NULL) :
                     (publication->recovered ? finished_metrics != NULL :
                                               !valid_metrics(finished_metrics))))
        return r;

    n = snprintf(pending, sizeof(pending), ".%s.pending", summary_name);
    if (n < 0 || (size_t)n >= sizeof(pending)) return r;
    source = openat(dirfd, gpx_name, O_RDONLY | O_NOFOLLOW | O_NONBLOCK);
    if (source < 0) return spica_store_from_errno(errno);
    if (fstat(source, &file) < 0) {
        r = spica_store_from_errno(errno); goto done;
    }
    if (!S_ISREG(file.st_mode) || file.st_nlink != 1 || file.st_size <= 0) {
        r = result(SPICA_STORE_INVALID, 0); goto done;
    }
    if (fstatat(dirfd, summary_name, &dest, AT_SYMLINK_NOFOLLOW) == 0) {
        r = result(SPICA_STORE_BUSY, EEXIST); goto done;
    }
    if (errno != ENOENT) { r = spica_store_from_errno(errno); goto done; }

    if (publication->recovered || continued) {
        n = snprintf(payload, sizeof(payload),
            "SPICA_RIDE_SUMMARY_V1\n"
            "gpx=%s\nstatus=%s\npoints=%u\nsegments=%u\n"
            "last_gps_utc_ms=%lld\nmetrics=unavailable\n"
            "distance_m=unavailable\nelapsed_ms=unavailable\n"
            "moving_ms=unavailable\naverage_speed_mps=unavailable\n"
            "max_speed_mps=unavailable\n",
            gpx_name, continued ? "continued_after_restart" : "recovered",
            (unsigned)publication->source.points,
            (unsigned)publication->source.segments,
            (long long)publication->source.last_utc_ms);
    } else {
        if (!metric_milli(finished_metrics->distance_m, &distance_whole,
                          &distance_fraction) ||
            !metric_milli(finished_metrics->average_speed_mps,
                          &average_whole, &average_fraction) ||
            !metric_milli(finished_metrics->max_speed_mps,
                          &maximum_whole, &maximum_fraction)) {
            r = result(SPICA_STORE_INVALID, 0); goto done;
        }
        n = snprintf(payload, sizeof(payload),
            "SPICA_RIDE_SUMMARY_V1\n"
            "gpx=%s\nstatus=finished\npoints=%u\nsegments=%u\n"
            "last_gps_utc_ms=%lld\nmetrics=available\n"
            "distance_m=%llu.%03u\nelapsed_ms=%llu\nmoving_ms=%llu\n"
            "average_speed_mps=%llu.%03u\nmax_speed_mps=%llu.%03u\n",
            gpx_name, (unsigned)publication->source.points,
            (unsigned)publication->source.segments,
            (long long)publication->source.last_utc_ms,
            (unsigned long long)distance_whole, distance_fraction,
            (unsigned long long)finished_metrics->elapsed_ms,
            (unsigned long long)finished_metrics->moving_ms,
            (unsigned long long)average_whole, average_fraction,
            (unsigned long long)maximum_whole, maximum_fraction);
    }
    if (n < 0 || (size_t)n >= sizeof(payload) - 20u) {
        r = result(SPICA_STORE_INVALID, 0); goto done;
    }
    length = (size_t)n;
    n = snprintf(payload + length, sizeof(payload) - length, "fnv1a=%08x\n",
                 (unsigned)fnv1a((const unsigned char *)payload, length));
    if (n < 0 || (size_t)n >= sizeof(payload) - length) {
        r = result(SPICA_STORE_INVALID, 0); goto done;
    }
    length += (size_t)n;

    fd = openat(dirfd, pending, O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW, 0600);
    if (fd < 0) { r = spica_store_from_errno(errno); goto done; }
    created = true;
    r = write_all(fd, payload, length);
    if (r.code != SPICA_STORE_OK) goto done;
    if (fsync(fd) < 0) { r = spica_store_from_errno(errno); goto done; }
    if (fstat(fd, &staged) < 0) {
        r = spica_store_from_errno(errno); goto done;
    }
    if (fstatat(dirfd, gpx_name, &dest, AT_SYMLINK_NOFOLLOW) < 0) {
        r = spica_store_from_errno(errno); goto done;
    }
    if (fstat(source, &current) < 0) {
        r = spica_store_from_errno(errno); goto done;
    }
    if (!same_gpx_source(&file, &current) ||
        !same_gpx_source(&file, &dest)) {
        r = result(SPICA_STORE_BUSY, 0); goto done;
    }
    /* Recheck both the pending name and its content snapshot immediately
     * before publishing. A symlink substitution or in-place append after
     * fsync must not become the published ride summary. */
    if (fstat(fd, &current) < 0 ||
        fstatat(dirfd, pending, &named_pending, AT_SYMLINK_NOFOLLOW) < 0) {
        r = spica_store_from_errno(errno); goto done;
    }
    if (!same_pending(&staged, &current) ||
        !same_pending(&current, &named_pending) ||
        !same_pending_contents(&staged, &current)) {
        r = result(SPICA_STORE_BUSY, 0); goto done;
    }
    /* A writer can change the GPX while we validate the pending summary.
     * Check the held descriptor AND name again at the last safe boundary.
     * The caller must still enforce the cooperative single-writer contract. */
    if (fstat(source, &current) < 0 ||
        fstatat(dirfd, gpx_name, &dest, AT_SYMLINK_NOFOLLOW) < 0) {
        r = spica_store_from_errno(errno); goto done;
    }
    if (!same_gpx_source(&file, &current) ||
        !same_gpx_source(&file, &dest)) {
        r = result(SPICA_STORE_BUSY, 0); goto done;
    }
    if (linkat(dirfd, pending, dirfd, summary_name, 0) < 0) {
        /* A reported link failure may follow successful name creation.
         * Keep our pending inode and require inspection when the output
         * already aliases it or the destination cannot be inspected. */
        int link_errno = errno;
        struct stat observed;
        if (fstatat(dirfd, summary_name, &observed, AT_SYMLINK_NOFOLLOW) == 0) {
            if (S_ISREG(observed.st_mode) &&
                observed.st_dev == staged.st_dev &&
                observed.st_ino == staged.st_ino) {
                linked = true;
                r = result(SPICA_STORE_DURABILITY_UNKNOWN, link_errno);
            } else {
                r = spica_store_from_errno(link_errno);
            }
        } else if (errno == ENOENT) {
            r = spica_store_from_errno(link_errno);
        } else {
            linked = true;
            r = result(SPICA_STORE_DURABILITY_UNKNOWN, link_errno);
        }
        goto done;
    }
    linked = true;
    if (fsync(dirfd) < 0) {
        r = result(SPICA_STORE_DURABILITY_UNKNOWN, errno); goto done;
    }
    /* A competing writer may change the visible summary during first sync.
     * Preserve our pending inode for inspection on any mismatch. */
    if (fstatat(dirfd, summary_name, &dest, AT_SYMLINK_NOFOLLOW) < 0) {
        r = result(SPICA_STORE_DURABILITY_UNKNOWN, errno); goto done;
    }
    if (!same_published(&staged, &dest) || dest.st_nlink != 2) {
        r = result(SPICA_STORE_DURABILITY_UNKNOWN, 0); goto done;
    }
    r = verify_gpx_after_link(dirfd, source, gpx_name, &file);
    if (r.code != SPICA_STORE_OK) goto done;
    /* Verify the pending descriptor AND pathname before unlinking. Never
     * remove a foreign replacement or report clean publication after loss
     * of the original staging name. Both links must still exist. */
    if (fstat(fd, &current) < 0 ||
        fstatat(dirfd, pending, &named_pending, AT_SYMLINK_NOFOLLOW) < 0) {
        r = result(SPICA_STORE_DURABILITY_UNKNOWN, errno); goto done;
    }
    if (!same_published(&staged, &current) ||
        !same_published(&staged, &named_pending) ||
        current.st_nlink != 2 || named_pending.st_nlink != 2) {
        r = result(SPICA_STORE_DURABILITY_UNKNOWN, 0); goto done;
    }
    if (unlinkat(dirfd, pending, 0) < 0) {
        r = result(SPICA_STORE_DURABILITY_UNKNOWN, errno); goto done;
    }
    created = false;
    if (fsync(dirfd) < 0) {
        r = result(SPICA_STORE_DURABILITY_UNKNOWN, errno); goto done;
    }
    /* The final sync must leave exactly one destination hardlink: another
     * directory name appearing here makes a confirmed save unsafe. */
    if (fstatat(dirfd, summary_name, &dest, AT_SYMLINK_NOFOLLOW) < 0) {
        r = result(SPICA_STORE_DURABILITY_UNKNOWN, errno); goto done;
    }
    if (!same_published(&staged, &dest) || dest.st_nlink != 1) {
        r = result(SPICA_STORE_DURABILITY_UNKNOWN, 0); goto done;
    }
    r = verify_gpx_after_link(dirfd, source, gpx_name, &file);
    if (r.code != SPICA_STORE_OK) goto done;
    r = result(SPICA_STORE_OK, 0);
done:
    /* Keep the descriptor open while deciding whether a pending name is
     * ours to remove. Never unlink somebody else's replacement. */
    if (created && !linked) {
        struct stat held_pending, path_pending;
        if (fd >= 0 && fstat(fd, &held_pending) == 0 &&
            fstatat(dirfd, pending, &path_pending, AT_SYMLINK_NOFOLLOW) == 0 &&
            same_pending(&held_pending, &path_pending)) {
            if (unlinkat(dirfd, pending, 0) < 0 || fsync(dirfd) < 0)
                r = result(SPICA_STORE_DURABILITY_UNKNOWN, errno);
        }
    }
    if (fd >= 0 && close(fd) < 0 && r.code == SPICA_STORE_OK)
        r = spica_store_from_errno(errno);
    if (source >= 0 && close(source) < 0 && r.code == SPICA_STORE_OK)
        r = spica_store_from_errno(errno);
    /* The sidecar may already exist once linkat succeeded. A close error
     * afterwards must not imply that a blind retry is safe. */
    if (linked && r.code != SPICA_STORE_OK)
        r = result(SPICA_STORE_DURABILITY_UNKNOWN, r.sys_errno);
    return r;
}

spica_store_status_t spica_record_summary_save(
    int dirfd, const char *gpx_name, const char *summary_name,
    const spica_record_publish_info_t *publication,
    const spica_ride_metrics_t *finished_metrics)
{
    return save_summary(dirfd, gpx_name, summary_name, publication,
                        finished_metrics, false);
}

spica_store_status_t spica_record_summary_save_continued(
    int dirfd, const char *gpx_name, const char *summary_name,
    const spica_record_publish_info_t *publication)
{
    return save_summary(dirfd, gpx_name, summary_name, publication, NULL, true);
}
