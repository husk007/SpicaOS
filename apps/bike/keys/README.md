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

This is a standalone host-tested intent boundary, **not yet wired to** the
record service loop or dashboard presenter. Rendering the stop warning and
handling intents through the real owner are part of the remaining WP-1-04
integration. No physical key mapping or GT-I5700 test is claimed.

Run: `make -C apps/bike/keys test`.
