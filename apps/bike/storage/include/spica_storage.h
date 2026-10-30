#ifndef SPICA_STORAGE_H
#define SPICA_STORAGE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define SPICA_STORE_MAX_STATE 4096u
#define SPICA_STORE_MAX_RECORD 512u
#define SPICA_STORE_MAX_NAME 60u

typedef enum {
    SPICA_STORE_OK = 0,
    SPICA_STORE_INVALID,
    SPICA_STORE_MISSING,
    SPICA_STORE_READ_ONLY,
    SPICA_STORE_NO_SPACE,
    SPICA_STORE_UNAVAILABLE,
    SPICA_STORE_BUSY,
    SPICA_STORE_IO,
    SPICA_STORE_TORN_TAIL,
    SPICA_STORE_CORRUPT,
    SPICA_STORE_DURABILITY_UNKNOWN
} spica_store_code_t;

typedef struct {
    spica_store_code_t code;
    int sys_errno; /* Positive errno for OS failures, 0 for logical outcomes. */
} spica_store_status_t;

typedef struct {
    int fd; /* -1 when closed; set to -1 before first open. */
    int dirfd; /* Borrowed; caller keeps directory open until close. */
    bool failed; /* A partial record may exist; close and recover before reuse. */
} spica_store_log_t;

spica_store_status_t spica_store_from_errno(int err);

/* dirfd must be a caller-opened directory, name one simple filename. */
/* Write <=4 KiB to .<name>.pending, fsync, rename, fsync directory. */
/* BUSY for a stale pending file: committed state is not touched. */
spica_store_status_t spica_store_atomic_replace(int dirfd, const char *name,
                                                const void *data, size_t len);
/* Explicitly discard only a validated regular pending file after a crash. */
spica_store_status_t spica_store_discard_pending(int dirfd, const char *name);

/* Fresh ride: exclusively create a new empty SRL1 journal and retain the
 * original fd, avoiding any reserve/close/reopen name-replacement window.
 * Takes a nonblocking advisory exclusive lock for cooperating writers.
 * Caller initializes log->fd = -1 before use and closes with log_close().
 * A failed post-creation check may leave an empty named file for inspection. */
spica_store_status_t spica_store_log_create_new(spica_store_log_t *log,
                                                int dirfd, const char *name);

/* Single-writer append journal; no allocation; caller calls checkpoint. */
/* Opens take a nonblocking advisory writer lock before checking the journal.
 * The name must resolve to the same single-link regular inode both before
 * and after the checksum scan; a changed name or extra hardlink is refused.
 * A final name check cannot stop a malicious concurrent directory writer. */
/* Open scans entire bounded-record journal and refuses corrupt/torn tails. */
spica_store_status_t spica_store_log_open(spica_store_log_t *log, int dirfd,
                                          const char *name);
/* Require an existing regular SRL1 file: no O_CREAT, no implicit repair.
 * Intended for validated restart/reopen, not for fresh rides. */
spica_store_status_t spica_store_log_open_existing(spica_store_log_t *log,
                                                   int dirfd, const char *name);
/* A record is NOT durable until checkpoint returns OK. An fsync failure
 * poisons the open writer: further appends/checkpoints must fail until
 * explicit close/inspection, not silently turn uncertainty into success. */
spica_store_status_t spica_store_log_append(spica_store_log_t *log,
                                            const void *data, size_t len);
spica_store_status_t spica_store_log_checkpoint(spica_store_log_t *log);
/* Consumes the writable fd exactly once, even on close failure. A close
 * error is DURABILITY_UNKNOWN: do not retry on the old descriptor; inspect
 * the journal through a fresh read-only operation. */
spica_store_status_t spica_store_log_close(spica_store_log_t *log);
/* Analyze journal; outputs last verified byte offset and record count.
 * With both output pointers present, clear stale values before path validation
 * and open. A started TORN_TAIL/CORRUPT scan may report a verified prefix;
 * the status, not a nonzero offset, controls any recovery decision. */
spica_store_status_t spica_store_log_scan(int dirfd, const char *name,
                                          uint64_t *good_end, size_t *records);
/* Explicitly truncate only a torn tail after at least one verified record.
 * Require a single-link regular inode, nonblocking exclusive advisory writer
 * lock and revalidation before mutation. BUSY means no truncation; failed
 * durability requires inspection. Not sufficient for GPX semantic repair.
 * A clean read-only prescan also rechecks the named single-link inode and
 * size before returning an accepted extent: a changed name returns BUSY.
 * Once truncate succeeds, a later close error is DURABILITY_UNKNOWN. */
/* When good_end is supplied, clear stale caller evidence even for invalid
 * directory/name arguments. Only SPICA_STORE_OK reports an accepted extent. */
spica_store_status_t spica_store_log_recover(int dirfd, const char *name,
                                             uint64_t *good_end);

#endif
