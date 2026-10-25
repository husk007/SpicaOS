#ifndef SPICA_RECORD_REPAIR_H
#define SPICA_RECORD_REPAIR_H

#include "spica_storage.h"

/* OWNER-AUTHORIZED, destructive only to an incomplete last journal record.
 * Call spica_record_probe first and explicitly consent to losing the trailing
 * incomplete bytes. Pass the observed good offset and entire file size as
 * optimistic guards; no implicit repair, autodiscovery or device access.
 * The prior recorder must be closed/dead. Concurrent writers MUST honor the
 * advisory lock; noncooperating writers cannot be made safe by this API.
 * A second GPX probe must preserve the entire verified semantic snapshot;
 * inode, size, mtime and ctime are rechecked before truncation.
 * On success, re-probe and explicitly call spica_record_resume if desired.
 * If durability is unknown or any error occurs, re-inspect before retrying.
 */
spica_store_status_t spica_record_repair_tail(int dirfd, const char *name,
                                              uint64_t expected_good_bytes,
                                              uint64_t expected_total_bytes);

#endif
