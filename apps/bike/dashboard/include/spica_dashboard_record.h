#ifndef SPICA_DASHBOARD_RECORD_H
#define SPICA_DASHBOARD_RECORD_H

#include "spica_dashboard.h"
#include "spica_record_runtime.h"
#include "spica_services.h"

/* Device-neutral, read-only hand-off from the GPX owner's actual session
 * metrics to the 320x480 view. Only a successfully published STOP has a
 * saved-ride state; explicit recovery and interruption have NO odometry.
 * Power state is optional and may be stale/unavailable. Returns false on
 * inconsistent runtime/metrics; out is then a cleared ERROR view. */
bool spica_dashboard_from_runtime(const spica_record_runtime_t *runtime,
                                  const spica_power_state_t *power,
                                  spica_dashboard_data_t *out);

#endif
