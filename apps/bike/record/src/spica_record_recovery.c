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

static bool recoverable(const spica_record_recovery_view_t *v)
{
    return v && !v->source.finished && v->source.verified_bytes > 0u &&
           ((v->probe_code == SPICA_STORE_OK && !v->source.torn_tail) ||
            (v->probe_code == SPICA_STORE_TORN_TAIL && v->source.torn_tail));
}

spica_store_status_t spica_record_recovery_inspect(
    int dirfd, const char *journal_name, spica_record_recovery_view_t *view)
{
    spica_store_status_t s;
    if (!view) return status(SPICA_STORE_INVALID, 0);
    memset(view, 0, sizeof(*view));
    view->probe_code = SPICA_STORE_INVALID;
    s = spica_record_probe(dirfd, journal_name, &view->source);
    if (s.code == SPICA_STORE_OK || s.code == SPICA_STORE_TORN_TAIL) {
        view->probe_code = s.code;
    } else {
        memset(&view->source, 0, sizeof(view->source));
    }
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
        !same_source(&observed->source, &current.source))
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
        !same_source(&current.source, &published.source))
        return status(SPICA_STORE_BUSY, 0);

    return spica_record_summary_save(dirfd, gpx_name, summary_name,
                                     &published, NULL);
}
