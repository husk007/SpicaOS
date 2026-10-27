#ifndef SPICA_RECORD_SUMMARY_H
#define SPICA_RECORD_SUMMARY_H

#include "spica_record_publish.h"
#include "spica_ride.h"

/* Called only after successful GPX publication and after all ride writers
 * have stopped. A recovered recording has no trustworthy ride-engine metrics:
 * pass NULL, which writes explicit unavailable values instead of inventing
 * distance/speeds/times from sparse GPX points.
 * An ambiguous link failure or later close error after possible sidecar
 * publication returns DURABILITY_UNKNOWN (not retry-safe IO); inspect the
 * sidecar and pending file before another attempt. */
spica_store_status_t spica_record_summary_save(
    int dirfd, const char *gpx_name, const char *summary_name,
    const spica_record_publish_info_t *publication,
    const spica_ride_metrics_t *finished_metrics);

/* Finished GPX that was continued after a restart: the pre-restart ride
 * metrics were never durable. Persist explicit unavailable values rather than
 * misrepresenting the post-restart session as complete-trip statistics. */
spica_store_status_t spica_record_summary_save_continued(
    int dirfd, const char *gpx_name, const char *summary_name,
    const spica_record_publish_info_t *publication);

#endif
