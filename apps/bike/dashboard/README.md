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

Next: run/fix the real linked suites on a full checkout, then wire the
read-only page presenter into the device-neutral owning UI state machine.

## Logical pages and bounded host presenter (2026-10-26)

`spica_dashboard_loop` is a caller-driven, read-only RGB565 data-page
presenter. It uses the existing runtime snapshot adapter and `display.present`
service interface; it does not start services, poll GPS or touch the journal.
Three speed-first secondary layouts are selected using only normalized
PAGE_NEXT/PAGE_PREV actions. Only new pressed edges count; repeats and
held presses do not skip pages. Out-of-order input timestamps are ignored
without changing the page or held-key state: a delayed release cannot
rearm a held key, and a delayed press cannot navigate backwards. Equal
input timestamps remain valid; future-dated events still fault closed.
START/STOP, CONFIRM and BACK remain for the owning ride controller to handle. An explicit setting changes the sunlight
theme without changing the recording state.

The presenter compares normalized visible values and only redraws
telemetry when it changed and at least 500 ms have elapsed since the previous
successful frame. Page/theme changes and ride/GPS/battery availability
warnings render immediately. Identical frames are skipped. A failed
display.present never commits the new frame as seen, and faults the presenter
instead of silently retrying. Clock rollback, future-dated inputs and
inconsistent runtime snapshots fail closed. The screen continues to show
SESSION ONLY and unknown fields according to the established adapter.

`make -C apps/bike/dashboard test` now includes
`tests/test_dashboard_loop.c` with mocked display, canvas, snapshot and
renderer boundaries. **Actually executed** for this subpackage: its authored
source plus the mocked host contract compiled/ran under GCC and Clang strict
C99; separate Clang ASan and UBSan runs passed; Clang static analysis
passed. This is bounded presenter-policy evidence only, not a linked test
with the exact repository runtime/renderer or full `make check`. The private
repo cannot be cloned into the test container (DNS/connectivity). Actions
were intentionally skipped (quota); ARM cross-build, physical screen/keys,
GPS and microSD behavior remain MANUAL. This is not yet the physical
SpicaBike startup or service-loop integration.
