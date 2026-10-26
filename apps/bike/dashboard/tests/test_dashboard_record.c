#include "spica_dashboard_record.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static unsigned snapshots;
bool spica_record_runtime_metrics_snapshot(const spica_record_runtime_t *r,
                                            spica_record_metrics_snapshot_t *out)
{
    ++snapshots;
    if (!out) return false;
    memset(out,0,sizeof(*out));
    if (!r) return false;
    if (r->state == SPICA_RUNTIME_RECORDING && r->owner.state == SPICA_OWNER_ACTIVE &&
        (r->owner.ride.metrics.state == SPICA_RIDE_RECORDING ||
         r->owner.ride.metrics.state == SPICA_RIDE_PAUSED)) {
        out->metrics=r->owner.ride.metrics;
        out->full_trip_metrics=r->owner.full_trip_metrics;
        return true;
    }
    if (r->state == SPICA_RUNTIME_COMPLETE && r->owner.state == SPICA_OWNER_COMPLETE &&
        r->owner.ride.metrics.state == SPICA_RIDE_STOPPED) {
        out->metrics=r->owner.ride.metrics;
        out->full_trip_metrics=r->owner.full_trip_metrics;
        out->published=true;
        return true;
    }
    return false;
}
static void no_numbers(const spica_dashboard_data_t *out)
{
    assert(!out->metrics_available && !out->full_trip_metrics);
    assert(!out->gps_fix_available && !out->gps_stale);
    assert(out->distance_m == 0 && out->current_speed_mps == 0);
    assert(out->elapsed_ms == 0 && out->moving_ms == 0);
}
int main(void)
{
    spica_record_runtime_t runtime={0}, before;
    spica_dashboard_data_t out;
    spica_power_state_t power={true,false,82,true,false};
    assert(!spica_dashboard_from_runtime(&runtime,&power,NULL));
    memset(&out,0xa5,sizeof(out));
    assert(!spica_dashboard_from_runtime(NULL,&power,&out));
    assert(out.state == SPICA_DASH_FAILED);
    no_numbers(&out);
    assert(spica_dashboard_from_runtime(&runtime,&power,&out));
    assert(out.state == SPICA_DASH_READY && out.battery_percent_available);
    assert(out.battery_percent == 82 && out.charging);
    no_numbers(&out);
    runtime.state=SPICA_RUNTIME_AWAITING_CHOICE;
    assert(spica_dashboard_from_runtime(&runtime,NULL,&out));
    assert(out.state == SPICA_DASH_READY && !out.battery_percent_available);
    runtime.state=SPICA_RUNTIME_RECORDING;
    runtime.owner.state=SPICA_OWNER_ACTIVE;
    runtime.owner.ride.metrics.state=SPICA_RIDE_RECORDING;
    runtime.owner.ride.have_last_fix=true;
    runtime.owner.ride.metrics.gps_fresh=true;
    runtime.owner.ride.metrics.current_speed_mps=6.0f;
    runtime.owner.ride.metrics.distance_m=1200.5;
    runtime.owner.ride.metrics.moving_ms=60000;
    runtime.owner.full_trip_metrics=true;
    before=runtime;
    assert(spica_dashboard_from_runtime(&runtime,&power,&out));
    assert(runtime.state == before.state &&
           runtime.owner.state == before.owner.state &&
           runtime.owner.ride.metrics.distance_m == before.owner.ride.metrics.distance_m);
    assert(out.state == SPICA_DASH_RECORDING && out.metrics_available);
    assert(out.current_speed_mps==6.0f && out.distance_m==1200.5);
    assert(out.full_trip_metrics && out.gps_fix_available && !out.gps_stale);
    runtime.owner.ride.metrics.gps_fresh=false;
    assert(spica_dashboard_from_runtime(&runtime,NULL,&out));
    assert(out.gps_stale && out.gps_fix_available);
    runtime.owner.ride.metrics.state=SPICA_RIDE_PAUSED;
    runtime.owner.full_trip_metrics=false;
    assert(spica_dashboard_from_runtime(&runtime,NULL,&out));
    assert(out.state==SPICA_DASH_PAUSED && !out.full_trip_metrics);
    runtime.owner.ride.metrics.state=SPICA_RIDE_STOPPED;
    assert(!spica_dashboard_from_runtime(&runtime,NULL,&out));
    assert(out.state==SPICA_DASH_FAILED);
    no_numbers(&out);
    runtime.state=SPICA_RUNTIME_COMPLETE;
    runtime.owner.state=SPICA_OWNER_COMPLETE;
    assert(spica_dashboard_from_runtime(&runtime,NULL,&out));
    assert(out.state==SPICA_DASH_STOPPED && out.metrics_available);
    assert(!out.full_trip_metrics);
    runtime.owner.ride.metrics.gps_fresh=true;
    runtime.owner.ride.have_last_fix=false;
    assert(!spica_dashboard_from_runtime(&runtime,NULL,&out));
    no_numbers(&out);
    runtime.state=SPICA_RUNTIME_RECOVERED;
    assert(spica_dashboard_from_runtime(&runtime,NULL,&out));
    assert(out.state==SPICA_DASH_RECOVERED);
    no_numbers(&out);
    runtime.state=SPICA_RUNTIME_INTERRUPTED;
    assert(spica_dashboard_from_runtime(&runtime,NULL,&out));
    assert(out.state==SPICA_DASH_INTERRUPTED);
    no_numbers(&out);
    runtime.state=SPICA_RUNTIME_FAILED;
    assert(spica_dashboard_from_runtime(&runtime,NULL,&out));
    assert(out.state==SPICA_DASH_FAILED);
    no_numbers(&out);
    runtime.state=(spica_record_runtime_state_t)99;
    assert(!spica_dashboard_from_runtime(&runtime,NULL,&out));
    no_numbers(&out);
    runtime.state=SPICA_RUNTIME_RECORDING;
    runtime.owner.state=SPICA_OWNER_FAILED;
    assert(!spica_dashboard_from_runtime(&runtime,NULL,&out));
    no_numbers(&out);
    power.stale=true;
    runtime.state=SPICA_RUNTIME_RECOVERED;
    assert(spica_dashboard_from_runtime(&runtime,&power,&out));
    assert(!out.battery_percent_available && !out.charging);
    assert(snapshots>=7);
    puts("Spica dashboard runtime adapter fixture: PASS");
    return 0;
}
