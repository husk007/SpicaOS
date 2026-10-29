#ifndef SPICA_RECORD_H
#define SPICA_RECORD_H

#include "spica_gpx.h"
#include "spica_storage.h"

/* This adapter writes the versioned G1H/G1P/G1F payloads understood by the
 * host recovery exporter into the Gate 0B SRL1 journal. No device paths. */
typedef struct {
    spica_result_t code;          /* OK, AGAIN (filtered), INVALID or IO. */
    spica_store_status_t storage; /* Store reason/errno when code is IO. */
} spica_record_result_t;

typedef struct {
    spica_store_log_t journal;
    spica_gpx_writer_t codec;
    uint64_t last_checkpoint_ms;
    uint32_t checkpoint_interval_ms;
    bool pending_checkpoint; /* Journal append not yet fsynced. */
    bool used; /* A journal was acquired; close never makes this instance reusable. */
    bool open;
    bool finished;
    bool failed;
} spica_recorder_t;

/* Initialize before first use. An instance is single-use, even after close.
 * Fresh begin/resume require an unowned (-1/-1), healthy SRL1 log. */
void spica_record_init(spica_recorder_t *recorder);

/* The journal name must be a previously UNUSED simple filename in dirfd.
 * Exclusive creation avoids overwriting recorded rides and symlink targets.
 * The G1H record is checkpointed before returning success. A failed begin may
 * leave an unfinished journal for explicit owner-controlled recovery. */
spica_record_result_t spica_record_begin(spica_recorder_t *recorder, int dirfd,
                                         const char *journal_name,
                                         const spica_gpx_config_t *gpx_config,
                                         uint32_t checkpoint_interval_ms,
                                         uint64_t now_ms);

/* Recording-state fixes are encoded and appended. A non-recording call marks
 * a segment break only if its monotonic timestamp is not older than the last
 * accepted point. Older calls are INVALID and leave recorder state unchanged.
 * AGAIN is a filtered fix,
 * with no journal mutation. Accepted points are NOT guaranteed durable until
 * an automatic or explicit checkpoint succeeds. The caller must supply fixes
 * already processed by the ride state machine. */
spica_record_result_t spica_record_fix(spica_recorder_t *recorder,
                                       const spica_gps_fix_t *fix,
                                       bool recording, uint64_t now_ms);

/* Explicitly sync when pausing, when entering background, or before poweroff. */
spica_record_result_t spica_record_checkpoint(spica_recorder_t *recorder,
                                              uint64_t now_ms);

/* Append footer, then fsync journal and directory before claiming success. */
spica_record_result_t spica_record_finish(spica_recorder_t *recorder,
                                          uint64_t now_ms);

/* Closing an unfinished recorder does not invent a GPX footer. */
spica_record_result_t spica_record_close(spica_recorder_t *recorder);

/* Explicitly continue ONLY a clean, unfinished SRL1/G1* journal after restart.
 * Re-probes the GPX stream and checkpoints before opening for append.
 * Keeps a nonblocking advisory writer lock until spica_record_close().
 * Restores UTC/position/point counters, but NOT the previous monotonic clock:
 * new fixes begin a new GPX segment, and sampling restarts at now_ms.
 * Refuses torn/corrupt/finished journals without changing their bytes.
 * The caller must ensure there is exactly one cooperating writer. */
spica_record_result_t spica_record_resume(spica_recorder_t *recorder, int dirfd,
                                          const char *journal_name,
                                          const spica_gpx_config_t *gpx_config,
                                          uint32_t checkpoint_interval_ms,
                                          uint64_t now_ms);

#endif
