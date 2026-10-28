#ifndef SPICA_RECORD_PUBLISH_H
#define SPICA_RECORD_PUBLISH_H

#include "spica_record_probe.h"

/* A new GPX file is published from a semantically validated SRL1/G1* log.
 * Caller owns a directory FD and has stopped the ride's writer. This operation
 * is non-destructive to the journal; unfinished exports require explicit opt-in.
 * No existing destination or stale .<name>.pending file is overwritten. */
typedef struct {
    spica_record_probe_t source;
    bool recovered;  /* true: explicit unfinished/torn-prefix export */
} spica_record_publish_info_t;

/* Once the destination hard link might exist, a reported post-link syscall
 * or later close(2) error is DURABILITY_UNKNOWN: inspect output and pending
 * before deciding on recovery, never blindly retry. Confirmed pre-link
 * failures retain ordinary statuses. All names
 * are single components in the caller's directory; output must end in .gpx.
 * The output info is zeroed on every non-OK result (including a late
 * DURABILITY_UNKNOWN); only SPICA_STORE_OK carries confirmed ride metadata. */
spica_store_status_t spica_record_publish(int dirfd, const char *journal_name,
                                          const char *gpx_name,
                                          bool allow_recovered,
                                          spica_record_publish_info_t *info);

#endif
