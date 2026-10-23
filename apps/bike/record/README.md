# WP-1-02 - durable GPX journal writer and conservative restart

This C99/POSIX single-writer adapter connects the existing bounded GPX codec
to the Gate 0B checksummed `SRL1` append journal. It uses the established
`G1H:`, `G1P:` and `G1F:` payloads consumed by
`scripts/gpx_journal.py`. No heap, threads, guessed microSD path, device
firmware, or Python target runtime dependency is introduced.

## Contract

Call `spica_record_init`, then `spica_record_begin` with a directory file
descriptor opened by the caller, a fresh filename, a GPX configuration,
checkpoint interval (1 to 600000 ms), and monotonic time. The adapter
exclusively creates the new journal, refusing existing files and symlinks.
The header is written and fsynced before begin succeeds. A partially created
journal on failure is left in place for inspection, never silently deleted.

Pass normalized fixes through the ride state engine before
`spica_record_fix`. Filtering returns `SPICA_ERR_AGAIN` and does not advance
the codec's accepted GPS anchor. A false recording state breaks the next GPX
segment. Accepted fixes append one checksummed record each. Automatic
checkpoints happen after an accepted fix once the interval elapses.
Call `spica_record_checkpoint` explicitly on pause/suspend or before
anticipated power loss; recording gaps with no accepted fixes do not trigger
a background fsync.

`spica_record_finish` appends exactly one footer and checkpoints it.
`spica_record_close` releases the journal but does NOT invent a footer.
Only a successful checkpoint reports durability at the OS/filesystem API
boundary, not verified microSD persistence through electrical power failure.
Storage errors retain Gate 0B status and errno, mark the instance failed,
and prohibit further recording. After failure use a new recorder and
separately inspect/recover the prior journal; do not blindly re-append.

## Verification

Run `make -C apps/bike/record test`. Strict C99 tests cover filtering,
pause-induced segmentation, checkpoint cadence, explicit checkpoint,
exclusive name/symlink protection, interrupted tails, checksum corruption,
clock rollback, lifecycle and directory-fsync failure. Python integration
tests invoke the *actual compiled C writer* and decode its journal with the
existing read-only exporter, including unfinished explicit recovery and
checksum rejection.

## Still outstanding in WP-1-02

Clean unfinished SRL1/G1* journals can now be resumed explicitly through the
C99/POSIX restart API described below. Automatic startup integration, authorized
torn-tail handling, final GPX publication, versioned ride-metrics summary, and
verified physical storage durability remain outstanding. The existing host-only
exporter is still a separate explicit tool.
ARM cross-build and GT-I5700/microSD tests are distinct MANUAL evidence.

## Read-only restart inspection (fourth WP-1-02 subpackage)

`spica_record_probe` reads a caller-selected SRL1 journal using a borrowed
directory descriptor, no heap, and no writes. It validates each FNV-1a
checksum, exact G1H/G1P/G1F ordering, canonical GPX point structure,
coordinate bounds, UTC date validity/monotonicity, and segment counts.
For a clean but unfinished journal, it returns the last verified point,
UTC timestamp, number of points/segments and verified byte offset.
For an incomplete last record, it returns `SPICA_STORE_TORN_TAIL` with
a verified prefix; full-record corruption or a tail after a footer is
rejected, with no recoverable state exposed. Paths and symlinks are
rejected conservatively. Only the caller may later authorize a repair.

Run `make -C apps/bike/record test` to exercise the probe together with
the existing writer/host exporter tests. The new probe fixture includes
clean and incomplete journals, valid footer, checksum/magic changes,
duplicate header, invalid coordinates and dates, non-increasing UTC,
post-finalization data and symlink/path rejection.

**Implemented in the fifth subpackage:** explicit clean-EOF journal re-open,
verified codec-state reconstruction and new-clock sampling anchor.
**Still outstanding:** explicit authorized tail repair, automatic startup
integration, atomic published GPX and versioned ride summary. Probe results are inspection evidence, not a recovered
on-device ride. No GT-I5700, real microSD or power-failure test is claimed.

## Clean-EOF restart (fifth WP-1-02 subpackage)

Call `spica_record_init` on a fresh instance, then
`spica_record_resume(recorder, dirfd, journal_name, config, interval_ms, now_ms)`
**only after the previous writer is closed/dead**. The function requires an
already-existing regular journal with a complete, valid G1H/G1P* prefix and
no footer. It probes read-only, opens through the Gate 0B store, takes a
nonblocking advisory `flock` writer lock, verifies the inode/size and full
semantic probe again, then checkpoints before exposing the reopened recorder.
A second cooperating resume fails with `SPICA_STORE_BUSY`. The lock is held
on the writer's file descriptor until `spica_record_close`.

The codec reconstructs point/segment counts, last accepted UTC and position,
but a reboot invalidates the old monotonic clock. Sampling begins from the
new `now_ms` and the next accepted point **always starts a new GPX segment**.
The next GPS UTC must be strictly later than the last recorded UTC. No
background poller, device path or autonomous restart is added. The caller
retains the one-writer guarantee; advisory locks do not prevent an unrelated
process from writing without taking the same lock.

Torn-tail, full-record corruption, finished journals, symlinks, invalid names
and disappeared/changed files are refused. There is **no implicit truncate**.
For explicit owner-authorized tail handling, first verify GPX semantics with
`spica_record_probe`; only a confirmed `SPICA_STORE_TORN_TAIL` can be considered
for Gate 0B's separate recovery operation, followed by another probe before
resuming. A generic storage checksum scan alone is not proof of valid GPX.

`tests/test_resume.c` covers valid restart/segment boundary, double writer,
completed/corrupt/torn journal refusal, manual torn-tail recovery, name/link
rejection and preservation of the existing file on refusals. It is wired into
`make -C apps/bike/record test` and therefore the top-level `make check`.
On 2026-10-23, strict GCC and Clang C99 builds, individual Clang ASan/UBSan
and static analysis passed for the branch-matching restart source against a
small host dependency-stub fixture. `tests/test_resume.c` separately passed
strict GCC syntax compilation with matching public API signatures. The full
in-repo integration test and top-level `make check` were **not executed**:
the host container could not resolve `github.com` for a clean private checkout.
No ARM cross-build or GT-I5700/microSD evidence is claimed.
