#define _POSIX_C_SOURCE 200809L
#include "spica_record.h"

#include <errno.h>
#include <fcntl.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#define PREFIX_BYTES 4u
#define MAX_CHECKPOINT_INTERVAL_MS 600000u

static spica_record_result_t ok(spica_result_t code)
{
    spica_record_result_t r = {code, {SPICA_STORE_OK, 0}};
    return r;
}

static spica_record_result_t storage_error(spica_store_status_t store)
{
    spica_record_result_t r = {SPICA_ERR_IO, {store.code, store.sys_errno}};
    return r;
}

static bool safe_name(const char *name)
{
    size_t i;
    if (!name || !name[0]) return false;
    for (i = 0; i <= SPICA_STORE_MAX_NAME; ++i) {
        char c = name[i];
        if (c == '\0') return !(i == 1u && name[0] == '.') &&
                              !(i == 2u && name[0] == '.' && name[1] == '.');
        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
              (c >= '0' && c <= '9') || c == '.' || c == '_' || c == '-'))
            return false;
    }
    return false;
}

static spica_record_result_t append_xml(spica_recorder_t *recorder,
                                        const char prefix[PREFIX_BYTES],
                                        const char *xml, size_t len)
{
    unsigned char payload[SPICA_STORE_MAX_RECORD];
    spica_store_status_t r;
    if (len > sizeof(payload) - PREFIX_BYTES) return ok(SPICA_ERR_INVALID);
    memcpy(payload, prefix, PREFIX_BYTES);
    memcpy(payload + PREFIX_BYTES, xml, len);
    r = spica_store_log_append(&recorder->journal, payload, len + PREFIX_BYTES);
    if (r.code != SPICA_STORE_OK) {
        recorder->failed = true;
        return storage_error(r);
    }
    /* An accepted journal record needs a later file+directory checkpoint,
     * even when GPS stops delivering fixes before the next sampling tick. */
    recorder->pending_checkpoint = true;
    return ok(SPICA_OK);
}

void spica_record_init(spica_recorder_t *recorder)
{
    if (!recorder) return;
    memset(recorder, 0, sizeof(*recorder));
    recorder->journal.fd = -1;
    recorder->journal.dirfd = -1;
}

spica_record_result_t spica_record_begin(spica_recorder_t *recorder, int dirfd,
                                         const char *journal_name,
                                         const spica_gpx_config_t *gpx_config,
                                         uint32_t checkpoint_interval_ms,
                                         uint64_t now_ms)
{
    spica_gpx_writer_t candidate;
    spica_store_status_t s;
    char xml[SPICA_STORE_MAX_RECORD];
    size_t len;
    struct stat directory;
    spica_record_result_t r;
    if (dirfd < 0 || fstat(dirfd, &directory) < 0 || !S_ISDIR(directory.st_mode) ||
        !recorder || recorder->journal.fd != -1 ||
        recorder->journal.dirfd != -1 || recorder->journal.failed ||
        recorder->open ||
        recorder->failed || recorder->finished || recorder->used ||
        !safe_name(journal_name) ||
        checkpoint_interval_ms == 0u ||
        checkpoint_interval_ms > MAX_CHECKPOINT_INTERVAL_MS ||
        spica_gpx_init(&candidate, gpx_config) != SPICA_OK ||
        spica_gpx_header(xml, sizeof(xml), &len) != SPICA_OK)
        return ok(SPICA_ERR_INVALID);

    /* The storage layer atomically creates and keeps the exact O_EXCL fd.
     * Never close and reopen by filename between reservation and G1H:
     * a rename/symlink swap could otherwise redirect journal writes.
     * The same fd remains locked until record_close(). */
    s = spica_store_log_create_new(&recorder->journal, dirfd, journal_name);
    if (s.code != SPICA_STORE_OK) return storage_error(s);
    recorder->open = true;
    recorder->used = true;
    recorder->codec = candidate;
    recorder->checkpoint_interval_ms = checkpoint_interval_ms;
    recorder->last_checkpoint_ms = now_ms;
    recorder->failed = false;
    r = append_xml(recorder, "G1H:", xml, len);
    if (r.code != SPICA_OK) return r;
    return spica_record_checkpoint(recorder, now_ms);
}

spica_record_result_t spica_record_checkpoint(spica_recorder_t *recorder,
                                              uint64_t now_ms)
{
    spica_store_status_t s;
    if (!recorder || !recorder->open || recorder->finished ||
        recorder->failed || now_ms < recorder->last_checkpoint_ms ||
        (recorder->codec.have_point &&
         now_ms < recorder->codec.last_monotonic_ms))
        return ok(SPICA_ERR_INVALID);
    s = spica_store_log_checkpoint(&recorder->journal);
    if (s.code != SPICA_STORE_OK) {
        recorder->failed = true;
        return storage_error(s);
    }
    recorder->last_checkpoint_ms = now_ms;
    recorder->pending_checkpoint = false;
    return ok(SPICA_OK);
}

spica_record_result_t spica_record_fix(spica_recorder_t *recorder,
                                       const spica_gps_fix_t *fix,
                                       bool recording, uint64_t now_ms)
{
    spica_gpx_writer_t candidate;
    spica_result_t code;
    spica_record_result_t r;
    char xml[SPICA_STORE_MAX_RECORD];
    size_t len;
    if (!recorder || !recorder->open || recorder->finished ||
        recorder->failed || now_ms < recorder->last_checkpoint_ms ||
        (recorder->codec.have_point &&
         now_ms < recorder->codec.last_monotonic_ms))
        return ok(SPICA_ERR_INVALID);
    /* A stale pause/no-recording call must not set segment_break: that
     * would split the next accepted GPX point without a valid pause. */
    candidate = recorder->codec;
    code = spica_gpx_encode(&candidate, fix, recording, now_ms,
                            xml, sizeof(xml), &len);
    if (code == SPICA_ERR_AGAIN && !recording) {
        recorder->codec = candidate; /* Pause must break the next segment. */
        return ok(code);
    }
    /* Even if GPS is filtered or invalid, its current clock tick can flush
     * previously accepted journal records at the durability deadline. No
     * rejected point is appended or used to advance the GPX codec anchor.
     * A failed sync must override AGAIN/INVALID with terminal IO. */
    if (recording &&
        (code == SPICA_ERR_AGAIN || code == SPICA_ERR_INVALID) &&
        recorder->pending_checkpoint &&
        now_ms - recorder->last_checkpoint_ms >= recorder->checkpoint_interval_ms) {
        r = spica_record_checkpoint(recorder, now_ms);
        if (r.code != SPICA_OK) return r;
    }
    if (code != SPICA_OK) return ok(code);
    r = append_xml(recorder, "G1P:", xml, len);
    if (r.code != SPICA_OK) return r; /* No advancement on failed append. */
    recorder->codec = candidate;
    if (now_ms - recorder->last_checkpoint_ms >= recorder->checkpoint_interval_ms)
        return spica_record_checkpoint(recorder, now_ms);
    return ok(SPICA_OK);
}

spica_record_result_t spica_record_finish(spica_recorder_t *recorder,
                                          uint64_t now_ms)
{
    spica_record_result_t r;
    char xml[SPICA_STORE_MAX_RECORD];
    size_t len;
    if (!recorder || !recorder->open || recorder->finished ||
        recorder->failed || now_ms < recorder->last_checkpoint_ms ||
        (recorder->codec.have_point &&
         now_ms < recorder->codec.last_monotonic_ms) ||
        spica_gpx_footer(xml, sizeof(xml), &len) != SPICA_OK)
        return ok(SPICA_ERR_INVALID);
    r = append_xml(recorder, "G1F:", xml, len);
    if (r.code != SPICA_OK) return r;
    r = spica_record_checkpoint(recorder, now_ms);
    if (r.code == SPICA_OK) recorder->finished = true;
    return r;
}

spica_record_result_t spica_record_close(spica_recorder_t *recorder)
{
    spica_store_status_t s;
    if (!recorder || !recorder->open) return ok(SPICA_ERR_INVALID);
    s = spica_store_log_close(&recorder->journal);
    recorder->open = false;
    if (s.code != SPICA_STORE_OK) {
        /* A failed close has an uncertain outcome. The store releases its
         * handle even on error; preserve a terminal recorder fault too. */
        recorder->failed = true;
        return storage_error(s);
    }
    return ok(SPICA_OK);
}
