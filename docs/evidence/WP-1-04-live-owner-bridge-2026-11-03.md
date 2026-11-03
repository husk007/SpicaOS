# WP-1-04 — opt-in live key-to-owner bridge (2026-11-03)

Baseline: `main` `194041a9f93c17eae3fae289372bb333cd6fd53e`.

## Scope
- Add a bounded runtime adapter for already-active recording sessions.
- Route fresh PAUSE/RESUME and BACK-release/CONFIRM STOP intents to
  `spica_record_runtime_pause/resume/stop` with trusted service-clock time.
- Latch a failed/contradictory delegated operation; never auto-retry.
- Keep startup journal creation and repair outside this adapter.
- Provide caller-composited amber STOP warning on 320x480 RGB565.
- Register deterministic mocked-runtime/renderer tests in keys Makefile.

## Evidence (distinguish levels)
- Local extracted source/compatible-header replay on a host:
  `cc -std=c99 -Wall -Wextra -Werror -pedantic -O2 ...`: PASS.
  `clang -std=c99 -Wall -Wextra -Werror -pedantic -O2 ...`: PASS.
  `clang -fsanitize=address,undefined ...`: PASS.
  `clang --analyze ... spica_keys_owner.c`: PASS.
- Original checked-in replay against full GitHub checkout: NOT RUN.
- `make -C apps/bike/keys test`, root `make check`, real linked record
  integration and ARM cross-build: NOT RUN (private checkout unavailable).
- GitHub Actions: SKIPPED (quota). GT-I5700 keys/screen/flash: MANUAL.

## Remaining
- Wire the adapter into `spica_record_service_loop` safely, removing
  legacy direct START_STOP-to-STOP for that opted-in path; connect selected
  dashboard page and redraw/composite warning before display.present().
- Run actual linked fixture and host suite on the complete checkout.
- No flashing, deletion, recovery or hardware path discovery performed.
