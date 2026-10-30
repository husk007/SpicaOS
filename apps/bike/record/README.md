# WP-1-02 - durable GPX journal writer and conservative restart

This C99/POSIX single-writer adapter connects the existing bounded GPX codec
to the Gate 0B checksummed `SRL1` append journal. It uses the established
`G1H:`, `G1P:` and `G1F:` payloads consumed by
`scripts/gpx_journal.py`. No heap, threads, guessed microSD path, device
firmware, or Python target runtime dependency is introduced.

## Linked recorder/GPX/storage core evidence (2026-10-30)

The original `tests/test_record.c` now has real current-main host execution evidence: GCC 14.2, Clang 17, Clang ASan and Clang UBSan all passed against SHA-verified original `record`, `gpx` and `storage` implementations; Clang static analysis passed. This **does not** prove the full recorder Makefile suite or SpicaBike/ride/service-loop integration. See [source manifest and commands](../../../docs/evidence/WP-1-02-record-core-current-main-2026-10-30.md). WP-1-02 remains PARTIAL.

## Recorder close-failure latch (WP-1-02; 2026-10-29)

If the SRL1 journal close reports an error, the recorder now retains a
terminal `failed` flag even though its underlying store has already
invalidated the file descriptor. The owner must treat the outcome as I/O
failure and inspect the unfinished journal rather than infer durability or
reuse that recorder. A deterministic host-only regression deliberately
invalidates a temporary journal fd to exercise the error path.

Executed: an isolated POSIX C99 extraction of the close/fault contract with
real `close(2)` passed GCC, Clang, Clang ASan, Clang UBSan and Clang static
analysis; the previous guard failed its fault-latch assertion. The checked-in
real record C test, full linked integration, root `make check` and ARM
cross-build were NOT run (private checkout unavailable to execution host).
GitHub Actions skipped due to quota. Actual GT-I5700/microSD power-loss and
installation/recovery evidence remains MANUAL.

## Checkpoint and finish monotonic order (WP-1-02; 2026-10-27)

The last durable checkpoint is not necessarily the last accepted GPS point:
a point may have been appended after it. Checkpoint and finish requests now
reject a timestamp earlier than the latest accepted point, even if that time
is still after the previous checkpoint. Controlled interruption
uses the later of those two trusted timestamps so it can still flush
pending points after a GPS/clock-service failure without requesting a
fresh clock reading. The finish check occurs before a G1F footer is
appended, so a clock rollback cannot leave a premature footer in
the journal. This is a non-mutating INVALID response, not a storage failure
or an instruction to discard the pending record.

A deterministic C regression was added to `tests/test_record.c`. An isolated
contract harness reproduced the old behavior (expected assertion failure)
and passed GCC, Clang, UBSan and Clang static analysis after the guard.
The **committed real-source test and linked integration have not run**:
the private checkout cannot be cloned in the execution container due to
GitHub DNS restrictions. No ARM cross-build or GT-I5700/microSD evidence
is implied. The WP remains PARTIAL until full-source host verification.

## Host GPX link result may be uncertain (WP-1-02; 2026-10-26)

The host-only `scripts/gpx_journal.py` exporter now checks the output name
when `os.link` raises: a failure cannot be considered a safe retry if the
output name already points to the verified staged inode. It reports
`PublicationUncertain` in that case (or if the post-error lookup itself
fails), preserves the published GPX, and removes only its own staging name.
An ordinary pre-link error and an unrelated existing output remain unchanged.
The deterministic pending-output test suite includes injected link-created-
then-error, no-link and foreign-output scenarios.

Evidence: the four scenarios passed in an isolated Python 3 host harness
mirroring the publication function; an initial pre-fix reproduction showed
the incorrect ordinary I/O result after output creation. The exact repository
`tests/test_gpx_journal_pending_swap.py`, full `make check`, and record
integration suite were **not** run from a complete checkout because container
DNS could not resolve github.com. GitHub Actions remain intentionally skipped
(quota). No ARM cross-build, physical GT-I5700 or microSD durability evidence
is implied by these host fault fixtures.

## Clean restart snapshot guard (WP-1-02)

A clean unfinished journal is eligible for continuation only when the
caller-selected single-link regular inode remains unchanged across initial
inspection, the nonblocking writer-lock acquisition, the second GPX-semantic
probe and the opening checkpoint. Both the held descriptor and its
caller-relative filename are checked for device/inode, length, mtime and
ctime. Any mismatch returns BUSY (reported by the recorder as IO), closes
the attempted writer and requires a new explicit inspection/authorization.
The original GPX journal is never truncated or auto-repaired.

`tests/test_resume_snapshot_race.c` is a GNU/Linux-only `--wrap` regression
that changes an earlier checksum-correct GPX point after the second probe
without altering record count or the final fix. A stale continuation must
be rejected while the source stays available for a fresh owner-approved
attempt. This narrows non-cooperating-writer races; POSIX metadata is not
a cryptographic content seal or physical phone/microSD durability evidence.
The committed real-source fixture still requires execution with a full
checkout (`make -C apps/bike/record test`); only an isolated host contract
with the real modified resume implementation has been run so far.

## Explicit interruption of an unfinished journal (WP-1-02)

The owner-controlled `spica_ride_owner_interrupt` is a graceful
interruption, including after an abstract GPS, clock or display-service
failure. If there are successfully appended but not yet checkpointed GPX
records, it calls the existing file-and-directory checkpoint **before**
closing the journal. This uses the recorder's last accepted checkpoint
clock anchor or newer accepted GPS-point monotonic timestamp (whichever
is later); it never depends on a fresh timestamp from a failed service.
With no pending records, it closes without an extra fsync.

Interruption still writes **no footer**, creates no GPX or summary and
never auto-recovers a prior ride. Checkpoint or close failure marks the
one-shot owner FAILED; the journal is closed best-effort and the caller
must inspect/recover the original file explicitly, not retry the same
interruption. Successful fsync is host/filesystem API evidence only, not
proof of GT-I5700 microSD survival through a power cut. Sudden power
loss cannot perform this controlled checkpoint.

The existing owner mock fixture covers dirty, clean and failed
checkpoint/close paths; the real-source service-loop fixture checks
the checkpoint after an injected GPS-service fault. These new committed
regressions require `make -C apps/bike/record test` and `integration`
on a complete checkout. They have not yet run in the private-checkout-
unavailable execution environment.

## Real-source service-loop host integration replay (WP-1-02)

`make -C apps/bike/record integration` compiles and runs both the original
real-source GPX restart fixture and `test_live_integration.c`. The latter
links the actual GPX journal, ride engine, startup/flow/runtime, 320x480
renderer, service loop and abstract service manager. Only GPS, clock, input,
display, power and storage-presence callbacks use the deterministic Gate 0B
simulator. Files are written only inside owned temporary host directories.
Both record test recipes use POSIX shell `set -e`, so any individual test
failure stops the suite with a nonzero exit code (the EXIT trap still removes
built test binaries); a later passing test cannot hide an earlier failure.

The normal-finish fixture now replays twenty GPS fixes through the same
eight-slot bounded simulator (one fix consumed per step), so queue reuse is
exercised by the real-source host suite once it can run. The extended linked
fixture has not yet been executed in a complete checkout.

The fixture covers a normal GPS-to-GPX/summary finish, GPS-service loss
followed by explicit interruption and owner-selected recovery after a new
read-only scan, and read-only-storage refusal. It is **not** proof of a
physical GT-I5700 adapter or microSD durability. The new linked suite and
complete `make check` remain **unexecuted** until the entire private repo
is accessible to a host compiler; only isolated strict-C99 syntax checks
have been performed with an API declaration shim.

## Host runtime events (WP-1-02, fifteenth subpackage)

`spica_record_runtime` now accepts explicit host-supplied clock ticks, GPS
fixes, pause, resume, stop and interruption for a previously approved
live ride. The runtime reports COMPLETE after the GPX+summary stop flow,
INTERRUPTED after an explicitly unfinished close, and FAILED on a
storage/IO failure. Filtering (`SPICA_ERR_AGAIN`) does not cancel an
active recording. A terminal runtime refuses another action; callers
must inspect persisted files rather than retry after uncertain durability.

The record package includes a mock-dependent event transition fixture
and a real-source integration fixture exercising startup scan, new ride,
approved clean continuation, and explicit torn-tail publication through
the same runtime API. No path, physical input mapping, boot process or
autonomous selection is part of this feature. The staged runtime source passed strict GCC/Clang C99, standalone
ASan/UBSan and Clang static analysis in a separate local mock-contract
harness (Git blob SHA matched). The committed event fixture and
real-source integration suite remain unexecuted until a complete checkout
can be tested.

## Current implementation state (ninth subpackage)

The **new-ride** lifecycle is now composed by
`spica_record_owner.h` / `spica_record_owner.c`. It is a one-shot
hardware-neutral coordinator for a caller-owned storage directory. It starts
the versioned journal **before** allowing the ride engine to enter RECORDING,
feeds normalized GPS fixes into the ride engine before the GPX writer,
checkpoints on manual/automatic pause, and finalizes via
footer -> close -> no-clobber GPX publication -> versioned metrics summary.

Call `spica_ride_owner_init`, then `spica_ride_owner_begin` with three
distinct *unused* simple names (for example `ride.srl`, `ride.gpx` and
`ride.summary`). Drive `_tick`, `_fix`, `_pause` and `_resume` with
caller-provided monotonic time. `_stop` attempts normal publication and summary
exactly once. `_interrupt` closes an unfinished journal without inventing a
footer or deleting data. A persistence failure is terminal for this owner:
inspect the directory/journal before any new operation. Publication or summary
errors can occur **after** a file was created; the owner never retries a
potentially uncertain publication.

No target entrypoint, automatic startup scanning, tail repair, or physical GPS
and microSD adapter is introduced. The owner intentionally handles only fresh
rides: clean restart of an old journal still requires explicit APIs and
operator consent, and ride metrics cannot currently survive a reboot.
That restart flow and full cross-module interruption/fault tests remain TODO.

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
segment. Accepted fixes append one checksummed record each. If a GPX-filtered
in-recording fix arrives while earlier records await a checkpoint, the recorder
also flushes them when the interval elapses, without appending another point
or advancing the codec's accepted GPS anchor. A filtered fix still returns
`SPICA_ERR_AGAIN` after a successful checkpoint; a failed checkpoint returns
`SPICA_ERR_IO` and latches the recorder failure. Checkpoint work is not
repeated when no records are pending. The same deadline also checkpoints pending accepted points when a newer **invalid** in-recording GPS fix arrives: no invalid point is appended, the last accepted GPS timestamp is preserved, and the function still returns `SPICA_ERR_INVALID` if sync succeeds. A checkpoint failure takes precedence as terminal `SPICA_ERR_IO`. Clock rollback is rejected before any checkpoint, non-recording calls do not use this path, and GPS silence without callbacks still requires explicit sync. Call `spica_record_checkpoint`
explicitly on pause/suspend or before anticipated power loss; recording gaps
with no incoming fixes still do not trigger a background fsync.

`spica_record_finish` appends exactly one footer and checkpoints it.
`spica_record_close` releases the journal but does NOT invent a footer.
Only a successful checkpoint reports durability at the OS/filesystem API
boundary, not verified microSD persistence through electrical power failure.
Storage errors retain Gate 0B status and errno, mark the instance failed,
and prohibit further recording. After failure use a new recorder and
separately inspect/recover the prior journal; do not blindly re-append.

## Verification

For the no-mock real-source integration fixture alone, run
`make -C apps/bike/record integration` on a complete host checkout.
It now covers pre-existing GPX and summary collisions after a live runtime
stop: the journal must remain finished/inspectable, occupied output bytes
must not change, no pending output is left behind and the failed runtime
must refuse another stop. The GPX-versus-summary conflict branches
intentionally differ: a sidecar collision may leave a successfully published
GPX. Inspect files after a failure rather than replaying stop/recovery blindly.

This standalone target is not evidence of a passing integration run. It
remains unexecuted until source access is available to the host compiler.

Run `make -C apps/bike/record test`. Strict C99 tests cover filtering,
pause-induced segmentation, checkpoint cadence, explicit checkpoint,
exclusive name/symlink protection, interrupted tails, checksum corruption,
clock rollback, lifecycle and directory-fsync failure. Python integration
tests invoke the *actual compiled C writer* and decode its journal with the
existing read-only exporter, including unfinished explicit recovery and
checksum rejection.

## Remaining agent scope

Attach read-only probe, explicit clean journal continuation, owner-approved
torn-tail recovery and recovered GPX/summary publication to the startup UX
without inventing lost ride metrics. Follow with real-module cross-run
restart/interruption fixtures. Physical ARMv6/GT-I5700/microSD power-loss
acceptance stays MANUAL.

## Read-only restart inspection (fourth WP-1-02 subpackage)

The read-only probe opens a candidate with `O_NOFOLLOW | O_NONBLOCK` before
`fstat` rejects nonregular inputs. Without `O_NONBLOCK`, a FIFO named like
a journal can block forever waiting for a writer; this is not a safe scan
failure. The `test_probe.c` `mkfifoat` regression has an alarm so an old
blocking implementation fails promptly rather than hanging a host check.
On regular files POSIX ignores `O_NONBLOCK`; journal framing and checksum
validation are unchanged. The in-repo probe regression remains unexecuted
until a full host checkout is available; an isolated POSIX FIFO open/fstat
contract check passed using GCC and Clang (including sanitizers).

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
**Still outstanding:** automatic startup integration, atomic published GPX
and versioned ride summary. Probe results are inspection evidence, not a recovered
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

Torn-tail, full-record corruption, finished journals, symlinks, hard-linked
journals (`st_nlink != 1`), invalid names and disappeared/changed files are
refused. The hard-link count is checked before writable reopen and again
under the nonblocking writer lock: a journal with multiple directory names
may alias another owner's file and must not be continued in place. There is
**no implicit truncate**.
For explicit owner-authorized tail handling, use the separate
`spica_record_repair_tail` contract below after GPX semantic inspection;
never call generic Gate 0B recovery on an unverified GPX journal.

`tests/test_resume.c` covers valid restart/segment boundary, double writer,
completed/corrupt/torn journal refusal, manual torn-tail recovery,
symlink/hard-link/name rejection and preservation of the existing file on
refusals. It is wired into
`make -C apps/bike/record test` and therefore the top-level `make check`.
On 2026-10-23, strict GCC and Clang C99 builds, individual Clang ASan/UBSan
and static analysis passed for the branch-matching restart source against a
small host dependency-stub fixture. `tests/test_resume.c` separately passed
strict GCC syntax compilation with matching public API signatures. The full
in-repo integration test and top-level `make check` were **not executed**:
the host container could not resolve `github.com` for a clean private checkout.
No ARM cross-build or GT-I5700/microSD evidence is claimed.


## Explicit owner-authorized torn-tail repair (sixth WP-1-02 subpackage)

This is a separate, opt-in **data-truncating** API. The ride owner must ensure
the original writer is dead or closed and explicitly consent to dropping only
the trailing incomplete SRL1 bytes. First run `spica_record_probe` and require
`SPICA_STORE_TORN_TAIL` with a valid G1H/G1P* prefix. Record the reported
`verified_bytes` and, separately, the whole file size via `fstatat`.
Call `spica_record_repair_tail(dirfd, name, verified_bytes, file_size)` only
after deciding to recover that exact file. No automatic repair at boot.

The repair module re-probes GPX semantics, checks the expected offsets and
device/inode/size, excludes hard links and symlinks, locks one cooperating
writer nonblocking, then requires the locked GPX semantic snapshot to match
the first probe (points, segments, last UTC/position and flags). It also
compares inode/size/mtime/ctime before the truncation. A same-sized edit
or replacement during verification returns BUSY without discarding the tail. After `ftruncate`, it fsyncs the file
and directory, probes the clean result, and refuses mismatched state.
Complete-record checksum/grammar errors, finished journals, post-footer
tails and absent/changed files are never treated as recoverable. An error
after truncation, including `SPICA_STORE_DURABILITY_UNKNOWN`, is **not**
proof that the original bytes remain: inspect again before any retry.
A successful return allows a separate explicit `spica_record_resume`.

The single-writer lock is advisory: an uncooperative process can still race,
so the owner must stop all writers before authorizing the operation. Preserve
the original journal externally first if recovery forensics matter.
No target microSD path or destructive phone command is introduced.

The deterministic `tests/test_repair.c` fixture covers approved repair,
size/offset mismatches, lock contention, restart after repair, finished and
post-footer corruption refusal, damaged complete records, hardlinks,
symlinks, path traversal, and missing journals. It is wired into
`make -C apps/bike/record test`; available local checks and their
limitations are recorded in `docs/STATUS.md`.

## Atomic no-clobber GPX publication (seventh WP-1-02 subpackage)

The portable C99/POSIX API spica_record_publish(dirfd, journal_name,
gpx_name, allow_recovered, &info) reads a validated SRL1/G1* source journal
through a caller-owned directory descriptor. The caller MUST have stopped
the ride writer. Both names are simple path components in that directory;
the output must end in .gpx, and input/output names must differ. No device
path discovery, background writer or Python target dependency is introduced.

The publisher acquires a nonblocking advisory source lock, refuses symlinked
and hardlinked sources, verifies GPX semantics with the existing probe,
copies checksum-verified XML fragments into a new .<output>.pending file,
then rechecks source identity, size, timestamps and probe results. After
file fsync it publishes with linkat (atomic no-clobber), syncs the directory,
removes the pending hardlink and syncs the directory again. An existing
GPX/symlink target or stale pending file is NEVER overwritten. The original
journal is NEVER truncated or deleted.

A finished journal publishes without recovery permission. An unfinished
clean journal or a verified torn-tail prefix requires allow_recovered=true;
only verified prefix bytes are exported with a synthetic GPX closing footer.
A corrupt complete record, invalid GPX semantic state or a torn tail after
a footer remains an error. Incomplete bytes stay in the source journal.

Advisory locking protects cooperating processes only; the ride owner MUST
ensure no uncooperative writer is active before publishing. Failures after
linkat can leave an existing, successfully linked GPX. A directory sync
failure reports SPICA_STORE_DURABILITY_UNKNOWN: inspect destination and
pending names before any retry. This API does not prove real microSD
durability under sudden physical power loss.

Both post-link directory syncs are now followed by a no-follow GPX destination
check against the fsynced pending file's inode/device, size and mtime. If the
destination disappeared, was replaced (including by a symlink), or was
modified in place, the C publisher returns DURABILITY_UNKNOWN instead of
SPICA_STORE_OK. A mismatch before unlinking the pending hardlink retains
that staging evidence; a mismatch after cleanup cannot recreate it.
This is a best-effort cooperative-filesystem snapshot check, not a lock against
untrusted concurrent writers or proof of real microSD crash persistence.
Three deterministic GNU/Linux wrapped-fsync cases were added to
tests/test_publish_probe_swap.c and enabled in the record Makefile. They remain
UNEXECUTED on a full checkout (GitHub DNS inaccessible); a standalone extracted
stat predicate passed GCC/Clang, ASan, UBSan and Clang static analysis.

The new deterministic test_publish.c is part of the record Makefile,
compiles the actual repository semantic GPX probe, and uses a minimal
spica_store_from_errno host test shim. Coverage includes finished, unfinished,
torn and checksum-corrupt journals; duplicate GPX, symlink/hardlink and stale
pending protection; advisory lock contention; invalid names and unchanged
source bytes. Strict GCC and Clang C99 runs, Clang AddressSanitizer,
UndefinedBehaviorSanitizer and static analysis passed in a local bundle.
The probe and relevant headers were verified byte-for-byte against main.
Complete repository make check, ARM cross-build and physical phone tests
were not executed.

Remaining WP-1-02 agent work: versioned persisted final/recovered ride metrics
summary, ride-owner/startup lifecycle attachment and full multi-module
interruption/restart fault integration verification.


## Versioned ride summary (eighth WP-1-02 subpackage)

After a successful `spica_record_publish` and after stopping every
cooperating GPX writer, call `spica_record_summary_save` with the same
caller-owned directory descriptor, published `.gpx` name, a fresh
`.summary` name and the returned publication metadata. For a normally
finished ride, pass a STOPPED `spica_ride_metrics_t` snapshot. The function
rejects NaN, negative speeds/distance and moving time exceeding elapsed
time. For an explicitly recovered GPX, pass NULL: the recorder journal
does not persist the ride engine's distance, speeds or timers, so the
summary explicitly marks these values `unavailable` rather than making
up measurements from a sparse track.

The ASCII `SPICA_RIDE_SUMMARY_V1` schema records the GPX name, finished
vs recovered status, verified point/segment count, last GPS UTC (ms),
metric availability, distance in metres, elapsed/moving times in ms and
average/maximum speeds in m/s. The final `fnv1a` line checksums all
preceding bytes (including newlines); this detects accidental corruption
but is not a security signature. Consumers must reject unknown versions
or checksum mismatches. A summary's publication metadata is supplied by
the caller, so the caller must preserve its association with that GPX.

The implementation uses only a caller-chosen directory, `O_NOFOLLOW`
regular GPX check, exclusive `.<summary>.pending` creation, file fsync,
atomic `linkat` no-clobber and directory fsync. It never overwrites
existing summaries, GPX or journal files. It detects a changed/replaced
GPX before publication. A post-link failure may leave an already
published summary: `SPICA_STORE_DURABILITY_UNKNOWN` requires manual
inspection rather than blind retry. Advisory locks and the higher-level
one-writer rule remain the owner's responsibility.

`make -C apps/bike/record test` now includes `test_summary.c`: finished
metrics, recovered-with-unknown metrics, duplicate/symlink/stale-pending
refusal, invalid metrics and paths, absent or symlinked GPX. The tested
summary source/header/test match the committed blob hashes. Local GCC
and Clang strict C99 tests, Clang AddressSanitizer, UndefinedBehaviorSanitizer
and static analysis passed against a small dependency-header/storage-error
shim. Full checkout tests and ARM/physical evidence are not claimed.

Remaining agent work in WP-1-02: wire the recorder, explicit recovery choice,
publisher and summary into the application ride-owner/startup lifecycle;
exercise full multi-module restart/fault fixtures. Metrics cannot be
reconstructed from the current GPX journal after a crash unless future
separately versioned checkpoints are added. Physical GT-I5700/microSD
durability remains MANUAL.


## Owner-approved recovered GPX + unknown-metrics summary (tenth WP-1-02 subpackage)

The C99 `spica_record_recovery_inspect(dirfd, journal, &view)` performs a
read-only semantic GPX/SRL1 probe. The caller must present its original
inspection snapshot and explicit `approved=true` to
`spica_record_recovery_publish(dirfd, journal, gpx, summary, &view, approved,
&publication)`. This is a separate, conscious recovery decision, **not**
automatic boot repair or reuse of a previous ride's volatile metrics.

This operation accepts clean-but-unfinished G1H/G1P* journals and verified
torn final SRL1 record prefixes; it refuses finished journals, invalid
complete records, changed inspected state and unsafe filenames. A second
probe runs before publication; a previously existing summary or stale
`.<summary>.pending` blocks the operation before GPX publication. The
existing publisher revalidates source identity and provides no-clobber
creation; it synthesizes the GPX footer without modifying the journal.
Then the summary writer receives **NULL metrics**, producing
`status=recovered`, `metrics=unavailable`, not fictitious distance,
speed or moving-time values.

The caller MUST stop the original writer and prevent uncooperative writes.
Advisory locks coordinate cooperating processes only. Recovery is not
transactional across GPX and summary: a publisher or summary error
(particularly `SPICA_STORE_DURABILITY_UNKNOWN`) can leave files on disk.
Never automatically retry; inspect the original journal, output and
`.pending` names. The returned publication metadata remains populated
after successful GPX publication even if summary creation subsequently fails.
Neither original log nor phone storage is erased, truncated or flashed.

The deterministic `test_recovery.c` contract fixture is included in
`make -C apps/bike/record test`. In the isolated environment it passed
strict GCC/Clang C99, separate Clang ASan and UBSan, and Clang static
analysis. The fixture mocks the probe/publisher/summary dependencies while
using actual host POSIX directory operations to verify known summary and
pending-name conflicts. **The real cross-module test target has not been
executed** because the private checkout cannot resolve github.com.
It is not hardware evidence.

Remaining repository work: associate startup choice with the live ride owner,
support explicit clean continuation with correctly degraded metrics, and run
real cross-module interruption/restart/failure tests. Physical ARM/GT-I5700
and microSD power-loss acceptance remain MANUAL.

## Explicit owner continuation after a clean restart (twelfth subpackage)

After an explicit read-only `spica_record_startup_scan`, only
`SPICA_STARTUP_CLEAN_UNFINISHED` may be passed to
`spica_record_startup_continue` with `approved=true`. The selected journal
snapshot (size, inode/device, modification time, GPX semantic prefix) is
re-inspected before the existing `spica_record_resume` takes its cooperative
writer lock and probes again. Torn tails, completed/corrupt logs, missing
consent or changed snapshots fail closed; no automatic truncate/repair occurs.
The caller guarantees the previous writer is dead/closed and provides new
monotonic time, ride config and distinct unused output names.

Continuation starts a fresh **session** ride engine from zero while appending
to the existing GPX track after a segment break. `spica_ride_owner_metrics`
returns session-only metrics; check `spica_ride_owner_has_full_trip_metrics`
before presenting any value as a whole-trip aggregate. A later normal stop
publishes a complete GPX with a `status=continued_after_restart`,
`metrics=unavailable` versioned summary. Neither previous odometry nor a
previous monotonic clock is reconstructed. Any failed publication still
requires inspection instead of automatic retry; no physical target binding
or appliance boot integration is installed.

This continuation API does not solve the uncooperative-writer race (advisory
locks do not block arbitrary file writes). The added owner/startup/summary
contract regression cases are part of the existing record `make test` target.


## Full-source GPX restart fixture (2026-10-24)

Run `make -C apps/bike/record test` on a complete checkout. The new
`tests/test_integration.c` target links the actual ride engine, GPX codec,
SRL1 storage, record writer/probe/clean resume, startup/recovery,
no-clobber publisher and versioned summary (no internal dependency mocks).
Deterministic host POSIX cases cover normal finish, clean restart with
explicit consent and unknown previous trip metrics, a simulated torn
SRL1 tail and authorized recovery, stale inspection, corrupt full record,
pre-existing summary collision and no-clobber output. Only temporary
`mkdtemp` host directories are mutated and removed.

At introduction, GCC/Clang strict-C99 syntax-only and Clang static analysis
passed for the new test source against a small API declaration shim;
tested Git blob: `7856f822c394002784cab2c93004849d596df76d`.
The linked real-source executable and full `make check` were **not run**:
this runtime could not clone the private repository because github.com DNS
resolution/connectivity is unavailable. GitHub Actions were intentionally
not used (quota exhausted). Added fixture != demonstrated integration pass.
ARM cross-build, GT-I5700 and microSD power-loss evidence remain MANUAL.

## Host-testable startup hand-off (WP-1-02)

`spica_record_runtime_init` + `spica_record_runtime_scan` now provide a
single inspected startup state for a caller-owned storage directory. A UI or
host simulator can then call exactly one of `spica_record_runtime_new_ride`,
`spica_record_runtime_continue` or `spica_record_runtime_recover` with
explicit approval where required. A rejected/absent approval leaves the
choice available; a delegated write error is terminal for this instance, as
outputs may exist with uncertain durability. Only CLEAN unfinished journals
can continue. A resumed owner's metrics describe the new session only.

No loop, device path, framebuffer prompt, automatic boot decision, file
truncation or phone binding is introduced. The deterministic `test_runtime.c`
uses contract-compatible mocked startup/owner/recovery dependencies; it
checks the one-choice policy but is **not** real-source integration evidence.
Use `make -C apps/bike/record test` for both this mock fixture and the
previously added real-source GPX restart fixture when a complete checkout is
available. Hardware and real microSD power-loss evidence remain MANUAL.

## Logical input startup flow (WP-1-02 partial)

`spica_record_flow_init` and `spica_record_flow_scan` expose an ordered
set of read-only startup choices based on one selected journal. A host
simulator or later 320x480 UI can display `options`, `selected` and
`confirm_abandon` and send normalized `spica_input_event_t` events via
`spica_record_flow_input`. No physical key codes or filename discovery
are built into this module.

- ABSENT/FINISHED: new ride only.
- CLEAN unfinished: continue (session metrics only), recover GPX, or start
  a different new journal after a separate second CONFIRM.
- TORN unfinished: recover GPX or begin a separate new journal with two
  confirmations; never continue it directly.
- UNSAFE/corrupt: no actionable choices.

CONFIRM key-release/repeat events cannot authorize writes, and BACK or
option changes cancel a pending abandon confirmation. A delegated write or
recovery is always one-shot, including errors/durability-unknown outcomes;
inspect results and re-scan in a new instance instead of blindly retrying.
Supplied names, configs and caller-owned directory descriptor are passed
to the existing runtime: no automatic repair, overwrite, target storage
path, device input binding, actual dashboard or flash operation exists.

`make -C apps/bike/record test` includes the mocked runtime flow policy
fixture; `make -C apps/bike/record integration` now also links the real
flow and adds logical-key replay for fresh start, explicit clean restart
and recovery. The real-module integration case was **not run** in the
2026-10-24 execution environment because a complete private checkout
could not be fetched (github.com DNS). Only the byte-identical standalone
flow with a contract shim was tested under GCC/Clang, Clang ASan/UBSan and
Clang static analysis. Device tests remain MANUAL.

## Simulated RGB565 startup screen (WP-1-02 partial)

`spica_record_screen_render(canvas, flow)` draws a high-contrast 320x480
RGB565 startup/status screen with the existing `spica_render` primitives.
The view consumes only the journal category, already authorized choices,
selection/confirmation state, runtime state and full-trip-metrics provenance.
No filesystem mutation occurs while rendering. The caller supplies a bound
320x480 canvas and selected journal; an invalid canvas/flow is rejected.

`spica_record_screen_step(canvas, flow, event, request)` optionally delegates
exactly one logical input event to `spica_record_flow_input`, then redraws.
Pass NULL for event to redraw without any write. It refuses invalid canvas
geometry before dispatch. Back cancels pending leave-confirmation; key repeats
are ignored by the underlying flow. An unfinished journal is retained when
starting another ride, subject to explicit double confirmation. Error state
is terminal for that flow: do not retry writes without fresh inspection.

`make -C apps/bike/record test` includes `tests/test_screen.c`, a strict
host RGB565 screen/input replay with deterministic FNV64 frames and a mock
runtime underneath the **real** flow and software renderer. The test can
optionally emit a 320x480 P6 preview with `--ppm` when built separately.
This is NOT a target framebuffer/input/microSD path or a verified physical
phone boot UI. Tests do not imply successful cross-build or on-device safety.

## Explicit interrupted-journal shutdown after service faults (WP-1-02)

`spica_record_service_loop_interrupt` is an explicit owner action, not a
background recovery policy. When a GPS/clock/input/display service faults
while a ride is still RECORDING, the regular step function is latched off,
but the caller may request a one-shot close of the unfinished GPX journal
before stopping services. The journal is preserved: no GPX footer, no
publication and no silent recovery. A failed close is terminal and requires
file inspection, not a blind second call. A display redraw may fail *after*
a successful journal close; inspect runtime INTERRUPTED versus FAILED to
understand whether the recorder is still live. This API assumes a borrowed
valid directory and does not assert GT-I5700 microSD behavior.

## Guarded service teardown (WP-1-02 partial)

`spica_record_service_loop_stop` now returns a status instead of silently
shutting down a service while its GPX journal is still RECORDING. An active
ride returns `SPICA_ERR_UNAVAILABLE` and leaves services running, even when
normal event handling is fault-latched. The caller must first deliberately
finish via the normal ride stop, or explicitly interrupt and preserve the
unfinished journal; it can then stop the services. A repeated stop returns
`SPICA_ERR_NOT_STARTED`. Invalid pointers return `SPICA_ERR_INVALID`.
Startup display failure still rolls back the services started by that failed
startup; this does not close or finalize the journal. A FAILED recorder
requires manual file inspection, not blind retry. A FAILED runtime alone is
not evidence that the journal closed: its owner may remain ACTIVE or its
recorder may still hold an open fd following an inconsistent delegated
result. Teardown now checks all three conditions independently and returns
UNAVAILABLE rather than orphaning a writer. The normal interrupt entrypoint
does not accept an already FAILED runtime, so an external owner must inspect
and close the journal before services can stop; no automatic retry or
mutation is introduced. Mock-service regressions exercise normal and
faulted shutdown refusal; there is no GT-I5700 binding.

## Reentrant startup safety for the host service loop (WP-1-02 partial)

A `spica_record_service_loop_t` must be zero-initialized before its first
`spica_record_service_loop_start` call. Starting an already-started
instance returns `SPICA_ERR_UNAVAILABLE` **without** resetting the instance,
restarting services, or discarding the state of a live journal. This also
applies to a loop faulted by an initial display failure while recording.
To reuse an instance, first close/interrupt an active journal explicitly
and then successfully stop its services; a non-recording failed first
presentation rolls back and permits a subsequent start. Nothing in this
policy invokes a device-specific service or mutates stored GPX data.

The committed mock-service fixture covers these lifecycle transitions.
Only an isolated contract-equivalent C99 fixture was executed for this
change (GCC/Clang, ASan/UBSan, static analyzer PASS). Full linked-module
integration and `make check` remain unverified due to unavailable
private GitHub checkout; physical GT-I5700/microSD evidence remains MANUAL.

## Host replay: explicitly leaving an unfinished journal (WP-1-02)

The real-source `tests/test_live_integration.c` suite now includes a
second-ride scenario after explicitly interrupting a first recording. The
startup chooser must select NEW using separate PAGE_NEXT presses, and must
see **two fresh CONFIRM press edges with a release between them** before
creating `fresh.srl`. A held CONFIRM never grants the second consent. The
test checks that the original `ride.srl` remains unfinished and that the
distinct `fresh.srl` has a finalized GPX recording. Its temporary host
directory is cleaned explicitly; no device paths or destructive actions
are involved.

This scenario is **committed, not executed** on 2026-10-24. GitHub's
connected repository API provided the exact file bytes and a recursive
source tree; a static audit confirmed all 33 C source paths referenced in
the record Makefile exist and checked the new test's symbol/consent
invariants. A fresh private clone still fails DNS on the isolated host, so
the real-source linked integration, root `make check`, cross-build and
physical microSD tests are not reported as PASS. GitHub Actions were
intentionally skipped (exhausted quota).

## Host replay: continued recording after restart (WP-1-02)

`test_live_integration.c` also covers a clean unfinished journal resumed
with a **fresh simulated service-clock epoch**. After an explicit first
session interruption, the chooser offers CONTINUE; a new CONFIRM starts
appending to the same SRL1 journal, with a new GPX segment. Stopping the
second session must produce a complete two-point/two-segment GPX and a
versioned summary with `status=continued_after_restart` and
`metrics=unavailable`. The second session's ride metrics are never
presented as known whole-trip metrics. The original ride is neither
recovered nor deleted automatically.

This new scenario is committed but **not yet linked or run**: the host
cannot obtain the complete private checkout because github.com DNS is
unavailable. It supplies intended regression coverage, not successful
integration or physical GT-I5700/microSD evidence.

## Single-open fresh journal and cooperative writer lock (WP-1-02)

A fresh `spica_record_begin` previously used a reserve-close-reopen
sequence: `openat(O_EXCL)` reserved the filename, but the reservation fd
was closed and `spica_store_log_open` reopened the pathname before writing
G1H. An external rename/replacement in that window could direct subsequent
writes to a different inode. Fresh starts now call
`spica_store_log_create_new`, retaining the *original* exclusive-create
descriptor and its nonblocking advisory writer lock until the recorder
closes. A duplicate name or symlink is never overwritten. This is a
repository-host race hardening, not a claim of filesystem behavior on the
actual GT-I5700.

The record and storage regression fixtures assert writer-lock exclusion
from a separately opened fd and successful release on close. A separate
temporary-directory POSIX host experiment demonstrated that after a
pathname replacement the retained descriptor writes to its original
inode rather than the replacement; GCC/Clang C99, separate Clang
ASan/UBSan and Clang static analysis all passed. The experiment compiles
the helper body with small contract-equivalent dependencies; it is **not**
a compiled full checkout. The in-repository test targets, root `make check`,
cross-build, device and microSD power-loss tests remain unexecuted; the
isolated container still cannot resolve github.com and GitHub Actions
were intentionally skipped due to quota.

### Nonblocking authorized tail-repair open and deterministic FIFO-swap test

The explicit, owner-approved `spica_record_repair_tail` must never block
while opening a journal name that could have changed after inspection.
Its `O_RDWR | O_NOFOLLOW | O_NONBLOCK` open is nonblocking even if an
unpaired FIFO replaces a formerly regular file between `fstatat` and
`openat`. The subsequent cooperative lock and inode/name/type revalidation
reject a changed file; it is **not** a reason to bypass explicit owner
consent or to repair an unrelated path.

`make -C apps/bike/record test` includes a GNU/Linux-only linker-wrapped
`openat` race fixture. The fixture runs the real repair translation unit
against stubbed semantic-probe/errno dependencies, swaps the journal name
at the open boundary, checks that `O_NONBLOCK` was used, and confirms that
the original file is not truncated. The wrapper returns early if the flag is
absent so a regression fails rather than leaving a hanging test process.
This host simulation is not physical GT-I5700 or microSD evidence.


## Service-start failure with an already-live journal (WP-1-02)

A caller can attach the host service loop to an already recording GPX owner.
If `spica_services_start_all` fails (for example, no GPS adapter), that
function rolls back the adapters it started. The loop now retains the live
owner as `started=true, faulted=true, services_started=false`: no polling or
second start is permitted, but the caller can explicitly interrupt the
unfinished journal once and then stop the loop. Interrupt does not attempt
to draw through the rolled-back display and stop does not stop services twice.
For a non-recording flow a failed service start remains retryable.

A regression test uses mocked service lifecycle failures and a second test
checks the real journal/flow/GPX/storage modules with simulated failed GPS
startup. This behavior does not infer a GT-I5700 service binding or physical
microSD durability. Full linked-suite execution remains pending.


## First-frame display failure: non-live rollback versus active journal

The service loop now clears both started and services_started when its
initial RGB565 presentation fails **before** any ride recording is active.
All started service adapters are stopped, and a new start can be attempted
with a working display. If an SRL1 writer already owns an unfinished ride,
the failed frame instead retains running adapters and a fault latch: the
caller must explicitly interrupt the journal, without synthesizing a GPX
footer. A failing status redraw does not undo a successful interruption.

The real-source simulator suite includes both paths, verifying complete
non-live adapter rollback/restart and retention of an unfinished real journal
after a live first-frame failure. The mock service-loop fixture also asserts
the cleared start flag. These scenarios have **not been linked or run** on
a complete checkout in this run (private GitHub checkout DNS failure);
they are not physical GT-I5700/framebuffer/microSD evidence. Actions
remain intentionally unused because the quota is exhausted.



### Summary sidecar source-stability recheck (WP-1-02)

Before publishing a ride summary, the sidecar writer revalidates **both** its
open GPX descriptor and the current directory entry against the originally
opened single-link regular file. Device/inode, link count, size, mtime **and
ctime** must still match. An in-place GPX rewrite can preserve file length
and deliberately restore mtime; detecting its changed ctime prevents
publishing a summary tied to an unverified changed GPX on POSIX filesystems
that report change-time updates. A mismatch returns BUSY, removes only the
writer's unpublished pending sidecar, and leaves the GPX untouched. Successful
unchanged publications continue to use no-clobber link and fsync policy.

A GNU/Linux host-only `test_summary_source_change.c` fixture wraps
`fstatat` to rewrite the same GPX inode immediately before the final check,
restoring mtime and size. It verifies refusal/no sidecar/no pending-file leak,
plus normal publication on an unchanged source. No physical microSD ctime
behavior or GT-I5700 durability is inferred from this host fixture.

## ctime-based restart and recovery authorization guard (WP-1-02)

A read-only journal inspection records its inode, device, byte length,
mtime **and ctime** (each with seconds/nanoseconds) and compares that metadata
before and after its semantic GPX probe. An explicit recovered GPX publication
or clean-journal continuation requires a fresh snapshot equal to the
owner-approved one, including ctime; a metadata change returns
`SPICA_STORE_BUSY` without authorizing a write. The caller must inspect the
source anew, obtain consent again where appropriate and never blindly retry
an uncertain publication. Source modes and content are not changed by these
checks. The recorded ctime is only a conservative local change indicator: it
is neither a cryptographic content integrity proof nor a guarantee against
uncooperative concurrent writes or coarse filesystem timestamp granularity.

Deterministic regression coverage in `tests/test_recovery.c` changes only
ctime (via a temporary host fixture chmod) during inspection and after
approval, preserving inode, size and mtime. `tests/test_startup.c` checks
that a changed ctime prevents clean continuation. These committed tests have
not yet run as part of the complete repository suite in the DNS-limited
container. An isolated host test using the exact patched production recovery
source and stubbed dependencies passed strict GCC/Clang, ASan, UBSan and Clang
static analysis; full `make check`, ARM build and physical microSD behavior
remain unverified.

## Invalid GPS fixes and GPX segment continuity (WP-1-02)

The live ride owner does not append a point when the ride engine rejects a
malformed or stale GPS fix. If the rejected sample invalidates GPS freshness,
it marks the in-memory GPX writer to start a new `<trkseg>` at the next
accepted point, even if the interruption was shorter than the normal
`max_gap_ms` split interval. The same rule applies when the ride engine
accepted a sample but the GPX codec rejected its UTC timestamp. Previously,
a later accepted point could silently connect across either omitted sample.
The segment marker changes no persistent bytes until a later valid point is
successfully journaled; a clock rollback is not treated as an ordinary GPS
loss. Auto-pause and explicit pause retain their existing split behavior.

The owner stub fixture checks the decision branches; the real-module
`test_integration.c` replay adds invalid, stale and invalid-UTC mid-ride
samples and checks that the finalized GPX contains two separate segments but
only two accepted points. A separate isolated C99 harness with the updated owner-fix function body and
mocked record/ride dependencies passed GCC, Clang, ASan, UBSan and Clang
static analysis. This checks the gap-decision paths only, **not** real-module
linkage or the committed fixtures. Those committed tests are **not yet
executed** on a full checkout because this runner host cannot resolve
github.com; none of this demonstrates target GPS behavior, microSD durability
or real riding.

### Post-probe GPX source revalidation (WP-1-02)

Before no-clobber GPX publication, the publisher now checks the opened SRL1
journal descriptor and its caller-relative name **again after** the final
semantic GPX probe. If a non-cooperating writer changes the source during the
probe, publication returns BUSY and removes only its own unlinked pending GPX.
The initial writer lock and two GPX probes still apply. This reduces a stale
snapshot race; advisory locking and stat metadata do not protect against every
possible non-cooperating writer or the final check/link scheduling window.

The GNU/Linux host regression `tests/test_publish_probe_swap.c` wraps the
second semantic probe, appends a complete valid point immediately after the
probe returns, and expects the first publication to refuse a stale GPX. A
new explicitly requested publication must then include both points. This
fixture is registered in `make -C apps/bike/record test`, but requires
execution on a complete checkout; this environment has not run it.
An isolated POSIX snapshot metadata contract (not the actual module) passed
GCC/Clang C99, separate Clang ASan/UBSan and static analysis.
No GT-I5700 microSD durability or power-loss evidence is inferred.

## Unfinished-ride NEW consent: CONFIRM release required (WP-1-02)

When NEW would leave a clean or torn unfinished GPX journal behind, the
startup flow first displays a warning. A second `pressed=true` event
alone cannot approve that choice: the flow must observe an explicit
non-repeated `CONFIRM` key-up after the warning, followed by a fresh
non-repeated key-down. BACK or selection change clears the warning and
its release state. The service-loop adapter forwards this key-up event
to the same flow; callers invoking the flow or screen directly must do
likewise. CONTINUE/RECOVER and NEW without an unfinished journal retain
single-confirm semantics. The old journal is never deleted automatically.

A local test exercised the byte-identical modified `spica_record_flow.c` with contract-compatible startup/runtime mocks: GCC C99 PASS, Clang C99 PASS, Clang ASan PASS, Clang UBSan PASS, Clang static analysis PASS. The pre-fix source (Git blob be0b2da21986b06c733057059be1523e3d583628) reproduced an assertion failure on duplicate pressed events. These are isolated tests, NOT full in-repository builds.

The committed flow/screen/service-loop regression suites, real GPX/storage linkage, `make -C apps/bike/record test`, `make -C apps/bike/record integration`, root `make check`, and ARM cross-build were NOT run: full private checkout still fails DNS (`Could not resolve host: github.com`). GitHub Actions intentionally skipped (quota). GT-I5700/microSD/power-loss/recovery evidence is MANUAL.

## Pending GPX output name validation (WP-1-02)

A pending GPX filename can be replaced by a non-cooperating process after
exclusive creation and fsync. The publisher now requires its pending path
to reference the same single-link regular inode as the held output fd before
no-clobber publication. On an error, cleanup likewise only removes the
pending path if it still names the created inode; foreign replacements are
preserved for inspection. The existing GNU/Linux probe-wrapper regression
now injects a symlink replacement before publication and verifies BUSY,
no incorrect output, preservation, and a later successful fresh attempt.
The new linked regression remains unexecuted without a full checkout.
These checks narrow the race only: a deliberately hostile last-instant name
swap between stat and link/unlink still needs a trusted caller-owned directory.
No GT-I5700 or microSD power-loss evidence is claimed.

## Host-only SRL1 GPX exporter validation (2026-10-25)

The separate `scripts/gpx_journal.py` host exporter now opens input
nonblocking before rejecting nonregular sources such as an unpaired FIFO.
Its point replay checks real UTC calendar validity (years 2000–2099),
strictly increasing UTC across segment breaks, and disallows a segment
break before the first point. These mirror the C read-only GPX probe's
conservative semantic acceptance for those cases. Failed validation does
not overwrite the requested output or rewrite the input journal.

The host utility has deterministic Python tests, including a timeout-bound
FIFO regression and leap-year/chronology examples. This does **not** replace
the real-source C record/storage integration tests, GT-I5700 validation,
or physical microSD durability checks.


## Pending ride-summary publication guard (WP-1-02, 2026-10-25)

After writing and syncing the versioned `.summary.pending` file, the
summary publisher saves its regular-file descriptor's identity, size,
mtime and ctime. Immediately before its no-clobber `linkat`, it checks
both the held descriptor and the pending filename for an unchanged
single-link regular inode and content metadata. An intervening symlink
replacement or same-inode append refuses publication; on error, cleanup
unlinks a pending name only if it still identifies our held file. Foreign
replacement names are left for explicit inspection. Existing GPX/journal
files are not changed.

The existing GNU/Linux `test_summary_source_change.c` now injects both
cases via `--wrap=fstatat`. Actual in-repository linked execution is
pending: a complete private checkout remains unavailable here. A separate
isolated POSIX inode/metadata contract was executed using GCC/Clang C99,
Clang ASan/UBSan and static analysis; this is **not** proof that the changed
project test or `make check` passed. The caller-controlled directory and
cooperating-writer boundary remains: filesystem timestamps are not a
cryptographic seal and the last check cannot exclude an adversarial
check-to-link race. ARM cross-build, microSD power cut and GT-I5700
verification remain separate MANUAL evidence.

## Locale-independent V1 summary numbers (WP-1-02, 2026-10-25)

The final `SPICA_RIDE_SUMMARY_V1` sidecar serializes distance and speed
values as unsigned integer and three-digit fractional fields separated
by a literal ASCII dot. The output cannot silently change to a comma
when a host has a non-C `LC_NUMERIC`. Finite nonnegative values above
1,000,000,000,000 are conservatively refused before creating the pending
summary (conversion is bounded for deterministic 64-bit arithmetic).
Round-to-nearest thousandth carries correctly into the integer part.
The versioned checksum still covers exactly the serialized ASCII bytes.

`tests/test_summary.c` now checks carry, range refusal, the full
FNV-1a checksum, and comma-decimal locales when they are installed;
on C-only hosts that optional locale case reports SKIP. A strict C99
isolated formatting-helper contract passed GCC, Clang ASan/UBSan and
Clang static analysis on 2026-10-25; the helper text was checked
byte-for-byte against the GitHub branch by FNV-1a. The actual
repository-linked summary tests remain **unexecuted** until a complete
checkout can run. No ARM, microSD or phone evidence is implied.

## Post-truncate repair errors require inspection (WP-1-02, 2026-10-25)

`spica_record_repair_tail` is an explicitly owner-authorized destructive
operation limited to a validated incomplete final SRL1 record. Before a
successful `ftruncate`, unchanged/source-refusal failures preserve their
original status and the file is not truncated. Once `ftruncate` succeeds,
**any** later failure (file/directory fsync, semantic re-probe, final inode
check or close) returns `SPICA_STORE_DURABILITY_UNKNOWN`. This means the
original tail might already have been removed even when the operation did
not complete successfully. The caller must inspect the journal again before
considering another authorized action; never retry the same truncation
blindly. A normal verified and synchronized repair still returns OK.

The deterministic GNU/Linux `test_repair_snapshot_race.c` exercises mock
post-truncate semantic corruption and final metadata failure, and verifies
that the bytes were already shortened while the API reports uncertainty.
An isolated strict-C99 host fixture using the actual repair module and
contract-matching mock dependencies passed GCC, Clang, ASan, UBSan and
Clang static analysis. The full project-linked fixture, repository-wide
checks, ARM build and physical GT-I5700/microSD power-loss tests were not
run in this environment. No device operation is performed.

## Capturing host integration evidence (WP-1-02)

From a **complete local Git checkout** on Linux, run
`bash scripts/verify-wp-1-02-host.sh` from the repository root
(the script also works from any current directory). It runs the linked
record integration target and the root `make check`, capturing full logs
under `out/verification/wp-1-02.XXXXXXXX/`. Review `result.env`,
`environment.txt`, `RECORD_INTEGRATION.log` and `REPOSITORY_CHECK.log`.
Any failed stage produces a nonzero exit status; both stages are attempted
so the logs show independent failures. The report identifies the exact checked-out commit and independently records
tracked modifications, untracked paths, and overall worktree cleanliness in
`result.env`. Tracked or untracked changes are **not clean-commit evidence**.
If Git cannot read the worktree status, verification aborts **before** writing
an evidence report rather than treating a failed query as a clean checkout. The script never fetches sources,
flashes or accesses GT-I5700, or starts GitHub Actions, and it does not
claim ARM, microSD power-loss, phone or recovery verification.

The reporter also rechecks **both** Git HEAD and the exact porcelain
worktree status **after both test stages**. If the checkout changes while
tests are running (including a newly untracked file or moved commit), or
the final Git query fails, `POSTCHECK=FAIL:...` and `OVERALL=FAIL` are
written even when both individual make targets returned PASS. A stable
preexisting dirty worktree may still report PASS but is explicitly **not**
clean-commit evidence. These are cooperative snapshot/provenance checks,
not an atomic filesystem snapshot or protection against hostile changes.

This is a **test runner**, not evidence by its mere presence in the repo.
Only an actually executed run on the complete project can close the
remaining repository-side WP-1-02 testing gap.

### Late source revalidation before GPX summary publication

The sidecar publisher checks the source GPX descriptor and caller-owned
pathname a second time, after verifying its pending sidecar but before the
atomic no-clobber link. If an unrelated writer extends/replaces the GPX
in that interval, the sidecar publish fails BUSY and does not expose an
inconsistent new summary. The deterministic GNU/Linux `fstatat` wrapper
in `tests/test_summary_source_change.c` injects an append at this late
boundary. The source directory still requires one cooperating owner;
metadata snapshots cannot prove immunity to an adversarial final race.
The integrated regression is pending execution in a complete host checkout.

### Read-only GPX probe: close errors invalidate torn-tail evidence

A valid SRL1 checksum scan is not sufficient if closing the read-only source
descriptor reports an I/O error. `spica_record_probe` now rejects **both**
clean-EOF and verified-torn-tail scans on a failed `close()`, returns the
storage errno status, and clears all result metadata. In particular, an
unreliable close must never return an apparently usable `TORN_TAIL` prefix
for an authorized repair. An earlier validation/corruption failure retains
its original error rather than being overwritten by a later close failure.

The Linux-only deterministic `test_probe_close_fault.c` uses
`-Wl,--wrap=close` to inject EIO after an actual descriptor close, for a
valid header and for an otherwise valid torn prefix. It checks that the
prefix is cleared, errno is preserved, and a later normal scan still
succeeds. The fixture is run by the record package `make test`.

Isolated host verification on 2026-10-26: the modified real probe C,
GitHub-matched public headers, the committed fixture (same Git blob SHA)
and a contract-equivalent copy of the storage errno mapper passed strict
GCC/Clang C99, separate Clang ASan/UBSan and Clang static analysis. The
unmodified probe failed the new torn-tail regression. The real linked
package target, full repository `make check`, cross-build and physical
GT-I5700/microSD checks **were not run**, because private GitHub checkout
is inaccessible in the isolated container. Actions were not used (quota).

## Post-publication close failures (WP-1-02 host regression)

GPX publication and ride-summary sidecars use no-clobber hard-link publication.
Once the destination link exists, any later close error is reported as
`SPICA_STORE_DURABILITY_UNKNOWN` (preserving the OS errno), even if file and
directory fsync calls already succeeded. The destination may already exist:
**inspect it and its journal/source before any retry**, rather than treating
the late error as a pre-publication I/O failure. Errors before the successful
link retain their existing statuses. This is not physical microSD durability
evidence. `tests/test_postlink_close_fault.c` injects failures on each of the
two final closes after a successful link for both the GPX and summary writers.


## Host GPX exporter: publication outcome after link (2026-10-26)

The separate host-only `scripts/gpx_journal.py` exporter does not overwrite an
existing output. A successful hard-link creation can precede a later
directory-fsync/close or pending-name cleanup error. Those post-link errors
now raise `PublicationUncertain`: the destination may already exist and
the operator must inspect it and any pending entry before attempting a
new export. Pre-link source/pending verification failures still leave no
new destination and do not falsely claim uncertain publication.

Focused POSIX fault-injection contract tests covered directory-fsync and
pending-unlink errors after the link and a source-guard error before it.
The full committed Python test file, repository `make check`, linked C host
suite and real microSD/device behavior were not verified in that isolated
environment. No automatic cleanup of a foreign pending name is attempted.


## Host GPX exporter: persist staging-name removal (2026-10-26)

After the host-only exporter creates a no-clobber GPX hard link and fsyncs its
parent directory, it removes the owned staging name and fsyncs the directory
**again**. This mirrors the C recorder publisher's ordering: a successful
host export must not rely on an unflushed directory unlink, which could leave
an obsolete `.spica-gpx-*` name after a crash. If this second sync fails, the
GPX destination may already exist: `PublicationUncertain` requires inspection
before retry, never a blind overwrite. The input SRL1 journal is untouched.

On 2026-10-26, the exact GitHub-blob-matching host exporter and its pending
output test module were reconstructed in an isolated POSIX host directory.
Before the fix the two new regression cases failed; after it, all **11/11**
module tests passed, including the existing no-clobber and error cases.
`python3 -m py_compile` passed for the two files. This is executed Python
host evidence for these files only, **not** a complete repository `make check`,
recorder C integration test, ARM cross-build, actual microSD crash test or
physical GT-I5700 proof. GitHub Actions were not used (exhausted quota).

## Host service-loop terminal STOP/TICK result contract (2026-10-26)

A ride-runtime fault is terminal even if a STOP/TICK implementation returns
`SPICA_OK` or `SPICA_ERR_AGAIN` after setting its state to
`SPICA_RUNTIME_FAILED`. The synchronous service loop reports
`SPICA_ERR_IO` and latches further event/GPS polling. The result is
not a successful stop or a harmless clock tick, and the caller must not
blindly retry a GPX write. A normal STOP finishing in COMPLETE and a
normal still-recording TICK retain their previous semantics.

The service-loop fixture now injects both benign-looking results at both
boundaries. The committed fixture and real module are pending an integrated
host execution; only a smaller C99 policy reproduction passed local
GCC/Clang/ASan/UBSan/analyzer checks. No physical phone or storage durability
evidence is implied.

A rejected same-inode resume is not automatically safe to retry: if the
writer descriptor also reports a close error while unwinding the failed
resume, the operation returns `SPICA_STORE_DURABILITY_UNKNOWN` rather than
its earlier `BUSY` reason. The one-shot recorder stays consumed; the owner
must inspect the journal before creating a fresh recorder. A GNU/Linux host
fixture wraps `close` after a deterministic semantic-snapshot mutation. This
is an error contract, not evidence of microSD power-loss durability.
