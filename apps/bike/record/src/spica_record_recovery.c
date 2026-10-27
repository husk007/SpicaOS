#define _POSIX_C_SOURCE 200809L
#include "spica_record_recovery.h"

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

static spica_store_status_t status(spica_store_code_t code, int err)
{
    spica_store_status_t s = {code, err};
    return s;
}

static bool simple_name(const char *name, const char *suffix)
{
    size_t i, tail;
    if (!name) return false;
    for (i = 0u; i <= SPICA_STORE_MAX_NAME; ++i) {
        char c = name[i];
        if (!c) break;
        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
              (c >= '0' && c <= '9') || c == '_' || c == '-' || c == '.'))
            return false;
    }
    if (i == 0u || i > SPICA_STORE_MAX_NAME ||
        (i == 1u && name[0] == '.') ||
        (i == 2u && name[0] == '.' && name[1] == '.')) return false;
    tail = strlen(suffix);
    return i > tail && strcmp(name + i - tail, suffix) == 0;
}

static bool same_source(const spica_record_probe_t *a,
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

static bool same_identity(const struct stat *a, const struct stat *b)
{
    return S_ISREG(a->st_mode) && S_ISREG(b->st_mode) &&
           a->st_nlink == 1 && b->st_nlink == 1 &&
           a->st_size >= 0 && b->st_size >= 0 &&
           a->st_dev == b->st_dev && a->st_ino == b->st_ino &&
           a->st_size == b->st_size &&
           a->st_mtim.tv_sec == b->st_mtim.tv_sec &&
           a->st_mtim.tv_nsec == b->st_mtim.tv_nsec &&
           a->st_ctim.tv_sec == b->st_ctim.tv_sec &&
           a->st_ctim.tv_nsec == b->st_ctim.tv_nsec;
}

static bool same_view(const spica_record_recovery_view_t *a,
                      const spica_record_recovery_view_t *b)
{
    return a->file_bytes == b->file_bytes &&
           a->device_id == b->device_id &&
           a->inode_id == b->inode_id &&
           a->mtime_sec == b->mtime_sec &&
           a->mtime_nsec == b->mtime_nsec &&
           a->ctime_sec == b->ctime_sec &&
           a->ctime_nsec == b->ctime_nsec &&
           same_source(&a->source, &b->source);
}

static bool recoverable(const spica_record_recovery_view_t *v)
{
    return v && !v->source.finished && v->source.verified_bytes > 0u &&
           v->file_bytes >= v->source.verified_bytes &&
           ((v->probe_code == SPICA_STORE_OK && !v->source.torn_tail) ||
            (v->probe_code == SPICA_STORE_TORN_TAIL && v->source.torn_tail));
}

spica_store_status_t spica_record_recovery_inspect(
    int dirfd, const char *journal_name, spica_record_recovery_view_t *view)
{
    spica_record_probe_t source;
    struct stat before, after;
    spica_store_status_t s;
    if (!view) return status(SPICA_STORE_INVALID, 0);
    memset(view, 0, sizeof(*view));
    view->probe_code = SPICA_STORE_INVALID;
    if (dirfd < 0 || !simple_name(journal_name, ""))
        return status(SPICA_STORE_INVALID, 0);
    if (fstatat(dirfd, journal_name, &before, AT_SYMLINK_NOFOLLOW) < 0)
        return spica_store_from_errno(errno);
    if (!S_ISREG(before.st_mode) || before.st_nlink != 1 ||
        before.st_size < 0) return status(SPICA_STORE_INVALID, 0);
    memset(&source, 0, sizeof(source));
    s = spica_record_probe(dirfd, journal_name, &source);
    if (s.code != SPICA_STORE_OK && s.code != SPICA_STORE_TORN_TAIL)
        return s;
    if (fstatat(dirfd, journal_name, &after, AT_SYMLINK_NOFOLLOW) < 0)
        return spica_store_from_errno(errno);
    if (!same_identity(&before, &after) ||
        source.verified_bytes == 0u ||
        (s.code == SPICA_STORE_OK &&
         ((uint64_t)after.st_size != source.verified_bytes || source.torn_tail)) ||
        (s.code == SPICA_STORE_TORN_TAIL &&
         ((uint64_t)after.st_size <= source.verified_bytes || !source.torn_tail)))
        return status(SPICA_STORE_BUSY, 0);

    view->source = source;
    view->probe_code = s.code;
    view->file_bytes = (uint64_t)after.st_size;
    view->device_id = (uint64_t)after.st_dev;
    view->inode_id = (uint64_t)after.st_ino;
    view->mtime_sec = (int64_t)after.st_mtim.tv_sec;
    view->mtime_nsec = after.st_mtim.tv_nsec;
    view->ctime_sec = (int64_t)after.st_ctim.tv_sec;
    view->ctime_nsec = after.st_ctim.tv_nsec;
    return s;
}

/* Cheap no-write destination preflight to avoid publishing GPX when a known
 * summary/pending conflict would prevent its sidecar. Both downstream APIs
 * still perform atomic no-clobber checks against races. */
static spica_store_status_t absent(int dirfd, const char *name)
{
    struct stat st;
    if (fstatat(dirfd, name, &st, AT_SYMLINK_NOFOLLOW) == 0)
        return status(SPICA_STORE_BUSY, EEXIST);
    if (errno != ENOENT) return spica_store_from_errno(errno);
    return status(SPICA_STORE_OK, 0);
}

spica_store_status_t spica_record_recovery_publish(
    int dirfd, const char *journal_name, const char *gpx_name,
    const char *summary_name, const spica_record_recovery_view_t *observed,
    bool approved, spica_record_publish_info_t *publication)
{
    spica_record_recovery_view_t current;
    spica_record_publish_info_t published;
    spica_store_status_t s;
    char pending[SPICA_STORE_MAX_NAME + 12u];
    int n;

    if (publication) memset(publication, 0, sizeof(*publication));
    if (!approved || !publication || dirfd < 0 || !recoverable(observed) ||
        !simple_name(journal_name, "") ||
        !simple_name(gpx_name, ".gpx") ||
        !simple_name(summary_name, ".summary") ||
        strcmp(journal_name, gpx_name) == 0 ||
        strcmp(journal_name, summary_name) == 0)
        return status(SPICA_STORE_INVALID, 0);

    s = spica_record_recovery_inspect(dirfd, journal_name, &current);
    if (s.code != observed->probe_code) {
        if (s.code == SPICA_STORE_OK || s.code == SPICA_STORE_TORN_TAIL)
            return status(SPICA_STORE_BUSY, 0);
        return s;
    }
    if (!recoverable(&current) ||
        !same_view(observed, &current))
        return status(SPICA_STORE_BUSY, 0);

    n = snprintf(pending, sizeof(pending), ".%s.pending", summary_name);
    if (n < 0 || (size_t)n >= sizeof(pending))
        return status(SPICA_STORE_INVALID, 0);
    s = absent(dirfd, summary_name);
    if (s.code != SPICA_STORE_OK) return s;
    s = absent(dirfd, pending);
    if (s.code != SPICA_STORE_OK) return s;

    /* This is a RECOVERED ride. No previous ride-engine odometry is durable. */
    s = spica_record_publish(dirfd, journal_name, gpx_name, true, &published);
    if (s.code != SPICA_STORE_OK) return s;
    *publication = published; /* Important if summary fails after GPX publish. */
    if (!published.recovered || published.source.finished ||
        !same_source(&current.source, &published.source)) {
        /* The GPX name may already be linked. A mismatch discovered only
         * AFTER publication is not a preflight BUSY/retry outcome. */
        return status(SPICA_STORE_DURABILITY_UNKNOWN, 0);
    }

    return spica_record_summary_save(dirfd, gpx_name, summary_name,
                                     &published, NULL);
}
