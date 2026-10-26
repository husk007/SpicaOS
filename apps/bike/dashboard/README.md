# SpicaBike 320x480 dashboard (WP-1-03, partial)

A small allocation-free C99 RGB565 drawing layer built on the Gate 0B
renderer. The caller owns the 320x480 pixel buffer and all data. Nothing
reads sysfs, opens a device, accesses a network or writes a journal. This
remains a host-testable view, not a GT-I5700 hardware binding.

Current screen: prominent GPS ground speed in km/h; two configurable panels
(distance, moving/elapsed time or average/maximum speed); explicit GPS
OK/no fix/stale, battery percentage/charging and a sunlight-friendly
monochrome mode.

The read-only `spica_dashboard_from_runtime` adapter now consumes the
existing recorder `spica_record_runtime_metrics_snapshot` and an optional
normalized power-state value. It only shows live RECORDING/PAUSED metrics
or STOPPED metrics after successful GPX and summary publication. Explicit
journal RECOVERED and INTERRUPTED results show no invented odometry:
"NO RIDE METRICS", "GPX RECOVERED" or "JOURNAL KEPT". An inconsistent
runtime returns a cleared ERROR view and never reuses previous data.
Continued-after-restart rides show SESSION ONLY, not full-trip odometry.
An unavailable/stale power reading displays BAT -- rather than zero.
READY or failed runtime states show unknown metric placeholders.
This adapter does not create a new recorder/storage dependency at runtime;
it reads in-memory values only. No display, input or phone path is guessed.

`make -C apps/bike/dashboard test` builds the render contract, 320x480
pixel snapshot and runtime adapter fixture. Root `make check` also
includes these checks. The runtime fixture mocks only the already specified
copy-out metrics snapshot boundary, not filesystem or physical GPS behavior.

Evidence (2026-10-26): isolated GCC/Clang C99, Clang ASan, UBSan and
static analyzer checks passed for the adapter and a local API-compatible
renderer test. The in-repository linked fixture, complete dashboard
`make test`, full `make check` and real-source record integration were
NOT executed: a complete private checkout was unavailable to the host
container (github.com DNS/network). Existing 320x480 golden fixtures
were preserved for the same valid metric input, but NOT rerun this cycle.
GitHub Actions were deliberately skipped due to exhausted quota; ARM,
physical GT-I5700 display, GPS, input and microSD evidence remain MANUAL.

Next: run/fix actual linked host suites on a full checkout, then attach
the read-only view to service/display scheduling and page switching through
logical input actions without assuming device-specific key codes.
