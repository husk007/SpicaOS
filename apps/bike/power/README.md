# WP-0B-06 — Battery/power state contract

Portable C99, allocation-free battery/power normalization and display policy. The module has **no device I/O**, sysfs assumptions, scheduling, sleeps or automatic backlight writes. Physical target adapters belong to WP-0B-08 after WP-0B-07 confirms their actual paths and semantics.

An adapter supplies explicit three-state battery presence and external power (unknown/absent/present), an optional 0..100 percent reading, and an explicit charging state (unknown/charging/discharging/full/not charging). Unknown is never silently interpreted as discharging. Unavailable/invalid samples are not retained as fresh facts. Out-of-order monotonic timestamps are rejected. After a configured age or an explicit sensor failure, the snapshot becomes stale, retains its capture timestamp for diagnostics, and clears all observable battery fields. A monotonic clock rollback also invalidates the reading.

`spica_power_policy_evaluate` returns *advice*, not commands. It offers KEEP/DIM/BLANK from configurable inactivity thresholds with a `keep_awake` override (for active riding or user interaction); blanking is disabled in the default policy. A low-battery warning requires fresh, known battery percentage and no positively known external supply. Unknown or stale battery readings never produce low-battery warnings. The caller retains full authority to disable dim/blank for safety/ride flows and to choose actual brightness levels.

The older `spica_power_state_t` in `services/include/spica_services.h` exposes coarse compatibility flags; this richer normalization contract is intentionally separate so unknown charge and supply states are not conflated with false. A future verified target adapter may populate this model and map to the coarse service view explicitly, rather than inventing sysfs values.

Run `make -C apps/bike/power test` for deterministic replay and edge-case tests (staleness boundaries, data validity, missing sensor, timestamp rollback, charge/power semantics, opt-in display policy and low-battery warnings). No ARM cross-build, physical GT-I5700 power reading, measured runtime, screen control or flash/install/recovery is claimed.
