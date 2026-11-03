# WP-1-04 — paused-ride STOP consent replay (2026-11-03)

- Base: main 2cc1de82e7a5d7b1cf3ac992cfbd8da1da5bb1a1.
- Test-only subpackage: real-module integration fixture, no behavior change.
- Replays START_STOP to manual PAUSE, then BACK to arm STOP.
- PAGE_NEXT cancels pending consent and changes the dashboard page.
- Standalone CONFIRM cannot stop a paused ride after cancellation.
- Re-armed BACK without key-up cannot authorize STOP.
- Fresh BACK key-up followed by CONFIRM finishes the ride once.
- Checks actual SRL1 probe and finished sidecar after finalization.
- Uses the existing host temporary-directory fixture, never a device path.
- Static checks: old/new test insertion, one main() registration,
  stable symbols and chronological monotonic stamps reviewed.
- C compile/test, make check, make host-test, ARM build: NOT RUN.
- Reason: local execution container returned connection errors.
- GitHub Actions intentionally NOT RUN (quota).
- GT-I5700 keys/display/GPS/microSD, installation/recovery: MANUAL.
- WP remains PARTIAL; full-checkout run by owner needed before
  switching default live route away from legacy direct STOP.
