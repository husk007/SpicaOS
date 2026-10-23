# WP-1-02 — bounded GPX 1.1 codec (first subpackage)

This is the **host-only serialization/filtering** portion of WP-1-02. It
accepts normalized `spica_gps_fix_t` samples after the ride engine has
processed them, and emits bounded GPX 1.1 XML fragments into caller-owned
buffers. No heap, threading, filesystem I/O, guessed microSD path or Samsung
userspace dependency is involved. Header and footer are emitted separately.
The caller must choose durable recording storage and serialize GPX fragments in
order; no `.gpx` file is persisted by this codec yet.

- Only valid, non-stale fixes while recording are encoded. Invalid coordinates,
  speed, pre-2000/out-of-range UTC, timestamp rollback and duplicates are rejected.
- Configurable monotonic sampling interval, plausible-jump filter, and segment
  breaks after GPS gaps or when the caller reports pause/resume. Rejected
  samples do not modify the last accepted anchor.
- UTC output uses a Gregorian integer conversion, avoiding the 32-bit `time_t`
  limit around 2038. Negative coordinates and GPS elevation (only with nonzero fix quality) use
  bounded decimal formatting. No user-controlled XML strings are interpolated.
- `SPICA_ERR_AGAIN` means filtered sample or too-small output buffer;
  `*written=0` and the last accepted point is not advanced. The host caller
  must pass the same monotonic clock domain as the ride engine. Explicitly call
  `spica_gpx_break_segment` on manual/automatic pause transitions even if no GPS
  message is delivered while paused.
- The codec's jump limit should be set to match the ride engine's configured
  `max_step_speed_mps`; otherwise recording and ride metrics can disagree.

Verification: `make -C apps/bike/gpx test` or the central `make check` hook.
The golden GPX fixture covers XML prolog, two track points and UTC timestamps;
unit tests cover pauses/gaps, unrealistic jumps, duplicate/invalid fixes,
undersized buffers, coordinates around zero, elevation omission and 2040 UTC.

**Still TODO within WP-1-02:** journal-backed append/periodic checkpoint,
conservative torn-tail recovery, durable GPX finalization and a versioned ride
summary. The pre-existing `apps/bike/storage` journal is the intended
persistence primitive; it refuses checksum corruption and supports explicitly
recovering only torn tails. Do not mark this WP DONE until those capabilities
are implemented and tested. Cross-build and microSD/power-loss evidence remain
separate MANUAL work, and this module does not claim GT-I5700 validation.
