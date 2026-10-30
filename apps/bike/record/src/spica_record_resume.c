#define _POSIX_C_SOURCE 200809L
#include "spica_record.h"
#include "spica_record_probe.h"

#include <errno.h>
#include <fcntl.h>
#include <string.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <unistd.h>

#define MAX_CHECKPOINT_INTERVAL_MS 600000u

static spica_record_result_t invalid(void)
{
    spica_record_result_t result = {SPICA_ERR_INVALID, {SPICA_STORE_INVALID, 0}};
    return result;
}

static spica_record_result_t store_error(spica_store_status_t s)
{
    spica_record_result_t result = {SPICA_ERR_IO, {s.code, s.sys_errno}};
    return result;
}

static spica_store_status_t busy(void)
{
    spica_store_status_t s = {SPICA_STORE_BUSY, EBUSY};
    return s;
}

static bool same_probe(const spica_record_probe_t *a,
                       const spica_record_probe_t *b)
{
    return a->verified_bytes == b->verified_bytes &&
           a->points == b->points && a->segments == b->segments &&
           a->last_utc_ms == b->last_utc_ms &&
           a->last_latitude_deg == b->last_latitude_deg &&
           a->last_longitude_deg == b->last_longitude_deg &&
           a->have_point == b->have_point &&
           a->finished == b->finished && !a->torn_tail && !b->torn_tail;
}

/* A second semantic probe alone does not pin earlier GPX points: an
 * uncooperative writer can replace a checksummed, same-sized point while
 * preserving the point count and final coordinates. Require the same
 * single-link inode AND mtime/ctime before opening the writer, after the
 * locked probe, and after the checkpoint. This is fail-closed detection,
 * not a substitute for the cooperating-writer lock. */
static bool same_resume_file(const struct stat *a, const struct stat *b)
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

spica_record_result_t spica_record_resume(spica_recorder_t *recorder,
                                          int dirfd, const char *journal_name,
                                          const spica_gpx_config_t *gpx_config,
                                          uint32_t checkpoint_interval_ms,
                                          uint64_t now_ms)
{
    spica_record_probe_t before, after;
    spica_gpx_writer_t codec;
    spica_store_log_t log = {-1, -1, false};
    struct stat existing, opened, named;
    spica_store_status_t s;
    int err;

    if (!recorder || !journal_name || recorder->journal.fd != -1 ||
        recorder->journal.dirfd != -1 || recorder->journal.failed ||
        recorder->open || recorder->failed || recorder->finished ||
        recorder->used ||
        checkpoint_interval_ms == 0u ||
        checkpoint_interval_ms > MAX_CHECKPOINT_INTERVAL_MS ||
        spica_gpx_init(&codec, gpx_config) != SPICA_OK)
        return invalid();

    /* Probe rejects unsafe names, links, malformed records and torn tails.
     * Resume never truncates or repairs a journal implicitly. */
    s = spica_record_probe(dirfd, journal_name, &before);
    if (s.code != SPICA_STORE_OK) return store_error(s);
    if (before.finished) return invalid();

    if (fstatat(dirfd, journal_name, &existing, AT_SYMLINK_NOFOLLOW) < 0)
        return store_error(spica_store_from_errno(errno));
    if (!S_ISREG(existing.st_mode) || existing.st_nlink != 1 ||
        existing.st_size < 0 ||
        (uint64_t)existing.st_size != before.verified_bytes)
        return store_error(busy());

    s = spica_store_log_open_existing(&log, dirfd, journal_name);
    if (s.code != SPICA_STORE_OK) {
        /* The storage opener now locks before scanning. A BUSY rejection
         * still consumes this recorder, as the former post-open flock did.
         * Other pre-acquisition failures remain retryable after inspection. */
        if (s.code == SPICA_STORE_BUSY) recorder->used = true;
        return store_error(s);
    }
    /* Acquisition consumes this instance even if the advisory lock,
     * second probe, or initial checkpoint fails. A retry must explicitly
     * reinitialize a new recorder after inspecting the journal. */
    recorder->used = true;
    if (flock(log.fd, LOCK_EX | LOCK_NB) < 0) {
        err = errno;
        s = (err == EWOULDBLOCK || err == EAGAIN) ?
            busy() : spica_store_from_errno(err);
        goto fail;
    }
    if (fstat(log.fd, &opened) < 0 ||
        fstatat(dirfd, journal_name, &named, AT_SYMLINK_NOFOLLOW) < 0) {
        s = spica_store_from_errno(errno);
        goto fail;
    }
    if (!same_resume_file(&existing, &opened) ||
        !same_resume_file(&existing, &named)) {
        s = busy();
        goto fail;
    }
    /* Re-probe after taking the advisory writer lock. We assume all writers
     * honor the single-writer contract; no guessed hardware binding. */
    s = spica_record_probe(dirfd, journal_name, &after);
    if (s.code != SPICA_STORE_OK || !same_probe(&before, &after)) {
        if (s.code == SPICA_STORE_OK) s = busy();
        goto fail;
    }
    /* The read-only scanner opens the journal by name. A non-cooperating
     * writer may change an earlier point after that scan has already read
     * it, without changing the totals returned in the probe snapshot. */
    if (fstat(log.fd, &opened) < 0 ||
        fstatat(dirfd, journal_name, &named, AT_SYMLINK_NOFOLLOW) < 0) {
        s = spica_store_from_errno(errno);
        goto fail;
    }
    if (!same_resume_file(&existing, &opened) ||
        !same_resume_file(&existing, &named)) {
        s = busy();
        goto fail;
    }
    s = spica_store_log_checkpoint(&log);
    if (s.code != SPICA_STORE_OK) goto fail;
    /* Detect any change during the initial durability checkpoint as well.
     * A changed journal must be explicitly re-inspected, never continued
     * using the earlier validation. */
    if (fstat(log.fd, &opened) < 0 ||
        fstatat(dirfd, journal_name, &named, AT_SYMLINK_NOFOLLOW) < 0) {
        s = spica_store_from_errno(errno);
        goto fail;
    }
    if (!same_resume_file(&existing, &opened) ||
        !same_resume_file(&existing, &named)) {
        s = busy();
        goto fail;
    }

    codec.points = before.points;
    codec.segments = before.segments;
    codec.have_point = before.have_point;
    codec.last_utc_ms = before.last_utc_ms;
    codec.last_latitude_deg = before.last_latitude_deg;
    codec.last_longitude_deg = before.last_longitude_deg;
    /* Monotonic time does not survive reboot. Anchor sampling to the NEW
     * clock and always break the track at the recovery boundary. */
    codec.last_monotonic_ms = now_ms;
    codec.segment_break = before.have_point;
    recorder->journal = log;
    recorder->codec = codec;
    recorder->last_checkpoint_ms = now_ms;
    recorder->checkpoint_interval_ms = checkpoint_interval_ms;
    recorder->pending_checkpoint = false; /* Resume checkpoint completed. */
    recorder->open = true;
    recorder->finished = false;
    recorder->failed = false;
    {
        spica_record_result_t result = {SPICA_OK, {SPICA_STORE_OK, 0}};
        return result;
    }
fail:
    {
        spica_store_status_t cleanup = spica_store_log_close(&log);
        if (cleanup.code != SPICA_STORE_OK) {
            /* Closing the acquired writer failed: the outcome of this
             * attempted continuation cannot be certified from the earlier
             * probe, even when its original failure was only BUSY. Never
             * turn an uncertain close into a safe-to-retry status. */
            spica_store_status_t uncertain = {
                SPICA_STORE_DURABILITY_UNKNOWN, cleanup.sys_errno
            };
            return store_error(uncertain);
        }
    }
    return store_error(s);
}
