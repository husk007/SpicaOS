#ifndef SPICA_RECORD_PROBE_H
#define SPICA_RECORD_PROBE_H

#include "spica_storage.h"

/* Read-only, allocation-free SRL1 + G1* journal inspection. Caller owns dirfd.
 * This is not a resume/repair function and never modifies the source file. */
typedef struct {
    uint64_t verified_bytes;
    uint32_t points;
    uint32_t segments;
    int64_t last_utc_ms;
    double last_latitude_deg;
    double last_longitude_deg;
    bool have_point;
    bool finished;
    bool torn_tail;
} spica_record_probe_t;

/* OK: all records valid, including unfinished journals with clean EOF.
 * TORN_TAIL: only the last incomplete SRL1 record is invalid; a verified
 * prefix is returned, but caller MUST explicitly authorize any repair.
 * CORRUPT: invalid complete record, payload, order or timestamps; out is zero.
 * Any non-OK/non-TORN_TAIL outcome, including INVALID for a bad directory or
 * filename and MISSING, clears non-NULL out to prevent stale evidence reuse.
 * NULL out is rejected as INVALID without any dereference.
 * No device node/path discovery, follow-symlinks, truncation or writes. */
spica_store_status_t spica_record_probe(int dirfd, const char *name,
                                        spica_record_probe_t *out);

#endif
