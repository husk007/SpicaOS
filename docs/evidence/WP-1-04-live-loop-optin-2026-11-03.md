# WP-1-04 — opt-in key service-loop wiring (2026-11-03)

- Base: main c2e3dd9894548784b9b9cb8563658122a82858bc (PR #186).
- Package: WP-1-04 PARTIAL; one short-lived branch, no device operations.
- Opt-in only during AWAITING_CHOICE, before dispatch; cannot toggle live.
- Exclusive live input path to spica_keys_owner_input; startup flow unchanged.
- START_STOP -> manual PAUSE/RESUME; guarded BACK-release/CONFIRM -> STOP.
- Dashboard page 0/1/2 and STOP banner share one canvas/present.
- Immediate page/consent redraw; bounded half-second live refresh.
- Default non-opted legacy STOP route retained until verified migration.
- Mock service-loop and real linked recorder replay added to existing tests.
- Linked replay creates only temporary host GPX/SRL1; no hardware paths.
- Static review: connector read and changed-file/Makefile contract checks.
- C compile/test: NOT RUN (container connection failed twice).
- make check / make host-test / cross-build: NOT RUN.
- GitHub Actions: NOT RUN (quota instruction).
- No simulated replay is claimed as executed, only checked in.
- GT-I5700 keys/display, microSD, GPS, battery, install/recovery: MANUAL.
- Next: original full-checkout tests, fix failures, then make guarded route
  default and retire legacy live START_STOP-to-STOP behavior.
