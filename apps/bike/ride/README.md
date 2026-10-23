# SpicaBike ride metrics (WP-1-01)

This allocation-free C99 engine takes `spica_gps_fix_t` samples from the existing
hardware-neutral GPS service and explicit monotonic millisecond timestamps.
It does not open devices, use GPS wall clock for elapsed time, persist data,
or control the screen. State transitions are IDLE -> READY -> RECORDING ->
PAUSED -> RECORDING -> STOPPED; a stopped ride can be prepared anew.

- GPS-reported ground speed is used for current/max speed, rather than
  differentiating GPS coordinates. Values are m/s; convert in the UI.
- Geodesic trip distance uses successive accepted positions (haversine),
  ignores sub-2m jitter, impossible jumps and gaps beyond max_fix_gap_ms.
  No gap, invalid fix, paused segment or resumed segment is bridged.
- Average speed is trip distance divided by *known-fresh moving time*,
  not by elapsed time. Elapsed time includes pauses until STOPPED.
- Moving time accrues only during RECORDING with fresh moving GPS evidence.
  A delayed tick credits at most the remaining freshness interval.
- Below-threshold speed sustained for auto_pause_after_ms triggers an
  automatic PAUSED state. Auto-resume requires sustained speed above the
  higher resume_speed_mps threshold. A manual pause never auto-resumes.
  Setting auto_pause_after_ms=0 disables automatic transitions.
- Invalid, stale or out-of-order fixes cannot resume a ride or add distance.
  Clock rollback is rejected. Long gaps clear the geometry anchor.
- A caller should invoke `spica_ride_tick` regularly, including during GPS
  silence, and feed new normalized fixes through `spica_ride_on_fix`.
  Commands and GPS calls share the same monotonic clock domain.

To test: `make -C apps/bike/ride test`, or run `make check` from the repo.
The replay fixture uses synthetic geocoordinates and does **not** prove
GPS, input, microSD or physical GT-I5700 behavior. GPX recording and
recovery policy belongs to WP-1-02.
