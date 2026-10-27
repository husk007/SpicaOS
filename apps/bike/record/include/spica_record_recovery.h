#ifndef SPICA_RECORD_RECOVERY_H
#define SPICA_RECORD_RECOVERY_H

#include "spica_record_summary.h"

/* Read-only startup snapshot: only a complete, semantically verified prefix
 * of an unfinished journal can be explicitly recovered. A torn record is
 * preserved in the source; no implicit repair or deletion is performed. */
typedef struct {
    spica_record_probe_t source;
    spica_store_code_t probe_code; /* OK or TORN_TAIL; otherwise unusable. */
    /* Optimistic same-file guard across the separate inspect/approve calls.
     * Include ctime as well as mtime: same-size rewrites can restore mtime.
     * Publisher additionally locks/revalidates while creating output. */
    uint64_t file_bytes;
    uint64_t device_id;
    uint64_t inode_id;
    int64_t mtime_sec;
    long mtime_nsec;
    int64_t ctime_sec;
    long ctime_nsec;
} spica_record_recovery_view_t;

/* Returns probe status (OK, TORN_TAIL, CORRUPT, MISSING, etc.). A successful
 * result also describes finished journals, but those are NOT eligible for
 * recovered export because their previous metrics are not persisted. */
spica_store_status_t spica_record_recovery_inspect(
    int dirfd, const char *journal_name, spica_record_recovery_view_t *view);

/* Caller confirms the original recorder is closed/dead, no uncooperative
 * writer exists and explicitly authorizes a recovered GPX + metrics-unknown
 * summary. 'observed' MUST be the previous read-only inspection snapshot.
 * A fresh probe must match before any output is created. The original journal
 * is never truncated, repaired or removed, even for TORN_TAIL.
 *
 * Both outputs are new files in the caller-owned dirfd. Once publish begins,
 * failure may leave GPX and/or summary published. Do NOT retry automatically
 * (particularly for DURABILITY_UNKNOWN); inspect disk and pending names.
 * 'publication' is populated if GPX publication completed, even if writing
 * its summary subsequently failed. Contradictory metadata after a reported
 * successful GPX publication returns DURABILITY_UNKNOWN, not retryable BUSY.
 * No on-device startup hook is installed. */
spica_store_status_t spica_record_recovery_publish(
    int dirfd, const char *journal_name, const char *gpx_name,
    const char *summary_name, const spica_record_recovery_view_t *observed,
    bool approved, spica_record_publish_info_t *publication);

#endif
