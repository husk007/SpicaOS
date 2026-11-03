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

The live service loop now offers
`spica_record_service_loop_enable_keys(&loop)`, called **once while the
inspected startup choice is still open**. When opted in, the single existing
input consumer delegates all live key edges to the guarded runtime bridge.
The 320x480 dashboard shows the selected data page and the STOP warning
before the same display.present call. Page/confirmation changes redraw
immediately; otherwise ride data is repainted at most twice per second.
The startup menu still owns journal creation/recovery; a key event cannot
start a second owner. Power state is deliberately unknown in this path until
a verified service integration supplies it (no guessed battery sysfs).
Legacy callers that do not opt in retain the direct START_STOP-to-STOP route;
migrating the default safely is the next WP-1-04 subtask.

The new linked host integration fixture covers pause/resume, page navigation,
BACK-release/CONFIRM STOP consent, STOP overlay and a real GPX journal.
It is checked in but has **NOT RUN** in a full checkout here; do not claim
runtime validation or GT-I5700 hardware binding. Needs full-checkout run by
owner. Do not attach any second key poller or dashboard presenter to this loop.

Run: `make -C apps/bike/keys test`.
