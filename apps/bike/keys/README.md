# WP-1-04: device-neutral physical-key navigation policy

`spica_keys` consumes only normalized Gate 0B logical events. It produces
side-effect-free START, PAUSE, RESUME, STOP, VIEW_CHANGED and confirmation
intents for the owning ride controller, never writes to storage, and does not
map GT-I5700 hardware codes. START is only a request: storage and startup
choice validation still belong to the recorder owner.

During a live ride START_STOP toggles explicit PAUSE/RESUME. STOP requires
BACK press, a paired BACK release, and a fresh CONFIRM press. BACK again or a
page change cancels the stop warning. Repeats/held presses and stale queued
releases cannot authorize a STOP. Data pages cycle 0-2; a fourth MAP page is
shown only after a map provider explicitly enables it (WP-1-06).

The opt-in `spica_keys_owner` bridge now passes PAUSE, RESUME and
explicitly confirmed STOP directly to the existing real
`spica_record_runtime_*` entry points, stamps requests with the validated
service clock, and latches delegated failures to prevent a second write.
It refuses to turn a startup-menu key into a journal create/recovery. Page
selection and stop-pending remain in memory. `spica_keys_owner_draw_stop`
draws an amber warning over an already-rendered 320x480 dashboard; the caller
must composite it **before** presenting the frame.

This is an **opt-in adapter**, not yet connected to the live
`spica_record_service_loop` or dashboard refresh path. The existing live
loop still has its legacy START_STOP-to-STOP behavior until that wiring is
replaced and regression-tested. Do not attach two key consumers to one ride.
The checked-in host bridge test uses mocked runtime calls and render primitives,
not a real linked recorder. No physical key mapping or GT-I5700 test is claimed.
Needs full-checkout run by owner.

Run: `make -C apps/bike/keys test`.
