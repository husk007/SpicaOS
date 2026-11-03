# ROADMAP history — WP-1-02 and WP-1-03 entries through 2026-11-02

Archiwum. Nie jest kolejką zadań ani źródłem statusu; aktualny stan: [`../../ROADMAP.md`](../../ROADMAP.md). Treść przeniesiona bez zmian.

---

## Pre-closure WP-1-02 section

### 🟡 WP-1-02 — Crash-resilient GPX ride recording

**Status: PARTIAL.** The repository contains a bounded C99 GPX codec, accepted-GPS/pause/UTC segment policy, versioned checksummed SRL1 ride journal, file/directory checkpoints, read-only semantic replay, explicit owner-approved clean continuation/torn-tail handling, no-clobber GPX publication, versioned ride summary, and host-side SpicaBike startup/record/service flow. Individual package tests and isolated regressions have been run in earlier work, but a recent all-source linked acceptance run has **not** been completed. An isolated model does not prove linked application behavior.

**Verified linked recorder core host tests (2026-10-30):** Eight original GitHub `main` `34353c80` files were SHA-verified, then the checked-in `test_record.c` was compiled and run against unchanged original `spica_record.c` + `spica_gpx.c` + `spica_storage.c` (not mocked project APIs). GCC 14.2, Clang 17, Clang AddressSanitizer, Clang UndefinedBehaviorSanitizer and Clang static analysis all **PASS**. `--emit` produced both original SRL1 fixture types. This is a **real linked core host test**, not the entire record test target, owner/ride/SpicaBike live integration, repository `make check` or ARM cross-build. [Exact verified source hashes, executed commands and boundaries](docs/evidence/WP-1-02-record-core-current-main-2026-10-30.md). WP-1-02 remains **PARTIAL**.

**Latest focused change (2026-10-30):** A clean SRL1 recovery scan now
rejects an observable in-place same-inode/same-size journal rewrite using
mtime/ctime snapshots. A GNU/Linux read-wrapper regression is checked in;
only an isolated POSIX metadata contract passed GCC, Clang, ASan, UBSan and
static analysis. This is **not** evidence of executed in-repository storage
or linked recorder/SpicaBike tests, so WP-1-02 remains PARTIAL.

**Post-link journal source guard (2026-10-30):** The C GPX publisher now
revalidates both the held journal descriptor and its named path after each
post-link directory sync. A concurrent append/replacement cannot certify a
GPX exported from an outdated snapshot; the result is DURABILITY_UNKNOWN,
metadata is cleared and pending evidence survives when still linked. Two
GNU/Linux fsync-wrapper regression cases (first/second directory sync) are
checked in. The extracted four-case POSIX source-snapshot contract passed
GCC 14.2, Clang 17, Clang ASan/UBSan and static analysis; **the actual
repository publisher fixture has NOT RUN** without the complete checkout.
No linked recorder/ride/SpicaBike test, root make check or ARM build is
claimed. GitHub Actions intentionally skipped (quota). GT-I5700/microSD
power-loss and installation/recovery remain MANUAL; WP remains PARTIAL.

**Post-link source pathname replacement regression (2026-10-30):**
The existing real-source `test_publish_probe_swap.c` fixture now injects a
byte-identical, same-size SRL1 journal under a **different inode** at each
post-link directory sync. It checks that publication returns
DURABILITY_UNKNOWN without confirmed metadata and preserves pending GPX
evidence when still linked. This specifically verifies the held-descriptor
versus named-path comparison, rather than relying on appended bytes. The
new repository cases have **NOT RUN** without a complete checkout.
Only an extracted source-inode swap helper (not the in-repository publisher)
was compiled and executed successfully with GCC, Clang, Clang ASan/UBSan
and Clang static analysis. This does **not** prove the regression's linked
GPX behavior. Integration, root `make check` and ARM evidence remain
unverified. WP-1-02 stays PARTIAL; physical durability remains MANUAL.

**Scope:**
- record GPX track points only from accepted GPS fixes;
- checkpoint pending writes periodically and on owner-controlled lifecycle events;
- inspect interrupted journals and recover only with explicit consent, preserving ambiguous evidence;
- publish a complete GPX plus versioned ride summary without overwriting previous data;
- cover malformed, corrupt and torn-tail streams with deterministic host tests.

**Additional pending linked regression (2026-10-30):** The service-backed flow rejects per-key out-of-order input events; an unmatched release cannot satisfy the unfinished-journal warning. Mock service-loop and real-source live-integration fixtures cover stale CONFIRM release before a second press. These checked-in suites are **NOT RUN** here; isolated contract tests do not substitute for linked evidence.

**Remaining agent-actionable acceptance:** On a complete trusted checkout, run `make -C apps/bike/gpx test`, `make -C apps/bike/storage test`, `make -C apps/bike/record test`, `make -C apps/bike/record integration` and repository `make check`; repair any linked test failures, review the diff and evidence, and attempt `make doctor`/ARM cross-build only if the environment supports them. The repo includes offline evidence-handoff tooling for environments without GitHub network access. Avoid creating another isolated-code regression merely to mask the missing full-source verification. GitHub Actions remain intentionally unused while the quota is exhausted.

**Current-main GPX package run (2026-10-30):** The real GPX source, header, test fixture, Makefile and common services header were fetched via authenticated GitHub file API at `main` `db70e721`, reconstructed with matching relative paths and verified against all six Git blob SHAs. The original `make -C apps/bike/gpx test` compiled and **passed** under GCC 14.2, Clang 17, Clang ASan and Clang UBSan; `clang --analyze` **passed**. This advances *host package* evidence only, **not** complete-checkout or linked GPX/storage/record/SpicaBike acceptance. Storage and record suites, root `make check` and ARM build remain **NOT RUN**. See [exact hashes, commands and limitations](docs/evidence/WP-1-02-gpx-current-main-2026-10-30.md). The WP remains **PARTIAL**.

**Current-main storage package host verification (2026-10-30):** Six authentic storage package blobs at `main` `eccd8bde` were fetched from GitHub file API, reconstructed unchanged and checked against their Git blob SHA-1. Original `make -C apps/bike/storage test` compiled and **passed** all three storage test executables under GCC 14.2, Clang 17, Clang ASan and Clang UBSan; Clang static analysis and a separately executed close/fsync fault test **passed**. This advances *storage host package* evidence only. **Record tests, linked record/SpicaBike integration, full `make check` and ARM build remain NOT RUN.** See [verified commands and source hashes](docs/evidence/WP-1-02-storage-current-main-2026-10-30.md). WP-1-02 remains **PARTIAL**.

**Separate MANUAL acceptance:** Physical GT-I5700 operation, microSD power-loss/durability, safe installation, flashing and recovery are not evidenced by host tests and cannot be marked complete by this runner.

**History:** All prior WP-1-02 roadmap entries through 2026-10-30 are preserved verbatim in [the archival roadmap ledger](docs/history/WP-1-02-roadmap-through-2026-10-30.md). Moving the ledger does not change past evidence or the PARTIAL status.


## Pre-closure WP-1-03 section

### 🟡 WP-1-03 — 320x480 ride data pages

Out-of-order logical input guard (2026-10-29): the host-only page presenter
now ignores a key event older than its last processed input timestamp,
without clearing a held key or triggering a page change. Equal timestamps
remain legal, and future-dated input still faults closed. A regression was
added to the dashboard presenter fixture (NOT RUN on complete project
sources). An isolated C99 reproduction of the presenter input/clock functions
passed GCC, Clang, Clang ASan, Clang UBSan and Clang static analysis; restoring
the previous input policy failed the stale-release assertion. Full package
make test, root make check and ARM cross-build remain NOT RUN because the
private checkout cannot be obtained by the test host (GitHub DNS). Actions
skipped (quota); GT-I5700 display/key evidence is MANUAL. WP-1-03 remains
PARTIAL: next complete-source linked dashboard checks and owning UI wiring.
Earlier WP-1-02 stays PARTIAL awaiting its full-source linked suites.

Low-battery readability and refresh (2026-10-29): the existing host
RGB565 ride dashboard displays an explicit LOW BAT label at a normalized
battery reading of 15% or lower when not charging, in regular and sunlight
layouts. Crossing this warning state forces an immediate page refresh
rather than waiting for the 500 ms telemetry throttle; percent-only
updates without a warning transition stay rate-limited. Renderer and
presenter regressions are checked into the existing package test suite.
A separate isolated six-case C99 warning predicate passed GCC/Clang strict,
Clang ASan/UBSan, and static analysis, but the actual project fixtures,
linked package tests, root make check and ARM build were NOT RUN (complete
private checkout inaccessible to the execution host). Actions deliberately
skipped (quota); phone battery/display tests remain MANUAL. WP-1-03
PARTIAL; next verify the dashboard on complete linked sources and attach
its read-only presenter to the owning simulated ride UI. WP-1-02 remains
PARTIAL, with full-source linked-test verification blocked by host DNS;
no physical GPX durability is claimed.

Host logical-key page/refresh presenter (2026-10-26): allocation-free
`spica_dashboard_loop` now bridges the existing read-only recorder snapshot
and RGB565 dashboard renderer to a caller-owned display.present service.
Three speed-first metric layouts cycle on normalized PAGE_NEXT/PAGE_PREV
rising edges only; repeats, held keys and ride-control actions do not
navigate pages. Unchanged values never repaint; changed telemetry is
throttled to 500 ms, while ride-state/GPS/battery-availability warnings and
page/sunlight changes redraw immediately. Clock rollback, future-dated
events, inconsistent runtime snapshots and display failures fail closed;
the presenter does not mutate a ride, poll hardware or infer full-trip
odometry after journal continuation.

Authored source/header/test bytes were matched to their GitHub blob SHA.
GCC strict C99 and Clang strict C99 host contract tests passed, plus
standalone Clang ASan, UBSan and static analysis, using contract-equivalent
mocked service/renderer/runtime headers. The branch's dashboard Makefile
adds the host fixture to its test target. Full fresh-checkout
`make -C apps/bike/dashboard test`, recorder integration, `make check`,
ARM cross-build and physical GT-I5700 evidence remain **NOT RUN** because
the private repository is inaccessible to the test container over GitHub
DNS/network. Actions deliberately skipped (quota). WP-1-03 remains
**PARTIAL** until fully linked checkout verification and caller-level
integration into the owning UI loop; physical mapping remains MANUAL.
WP-1-02 is also PARTIAL and its linked test blocker is unchanged.

Read-only runtime dashboard adapter subpackage (2026-10-26): a portable
C99 view bridge uses the recorder's copy-out metrics snapshot, rejects
inconsistent states and preserves session-only odometry after restart.
Recovered/interrupted/error/ready states expose no fabricated metrics;
stale power and GPS availability have explicit unknown presentation.
Deterministic mock-boundary adapter and renderer contract fixtures were
added to dashboard `make test`; old 320x480 pixel expected hashes are
preserved for the same available metrics. Isolated GCC/Clang C99,
Clang ASan/UBSan and static analysis PASS using locally equivalent API
stubs; complete in-repository linked dashboard test, root `make check`,
record integration and pixel goldens were NOT run because the container
cannot clone the private repo (GitHub DNS). GitHub Actions skipped
(quota). No ARM, phone or physical-storage evidence; WP-1-03 PARTIAL.
WP-1-02 remains PARTIAL pending its own linked host suite.

Host dashboard subpackage (2026-10-26): portable allocation-free C99 RGB565
320x480 ride screen with prominent km/h, configurable distance/time/speed
secondary panels, explicit GPS/battery/charging/ride indicators and a
monochrome sunlight palette. Invalid telemetry renders as unknown; resumed
rides show SESSION ONLY rather than claiming historical metrics. Deterministic
host label and pixel-FNV64 fixtures are hooked into scripts/check.sh.
Strict GCC/Clang C99 contract and snapshot fixtures PASS locally (pixel
fixture linked a functional local equivalent of the existing renderer),
Clang static analyzer PASS. Full repository linked test, make check and
ARM cross-build NOT RUN: private checkout is not accessible via container
DNS. Actions skipped (quota); no GT-I5700/device evidence is claimed.
WP-1-03 is PARTIAL until real-source full-checkout verification and runtime
snapshot/data-page integration. WP-1-02 stays independently PARTIAL because
its linked full-source acceptance is blocked by that same checkout issue.

Scope:
- high-contrast full-screen pages,
- current speed prominent,
- configurable secondary fields,
- battery/GPS/recording indicators,
- layout snapshots at 320x480,
- sunlight-friendly mode without relying on color alone.


## Run ledger appended after ONGOING RULES (2026-10-25 .. 2026-10-26)

## Current next autonomous package

`WP-1-02 — Crash-resilient GPX ride recording` is the next agent-actionable package.

`WP-0B-06 — Battery/power state contract` is complete in repository/host-test scope on merge. GT-I5700 battery/charging/backlight binding and runtime measurements remain MANUAL under later bring-up/target-adapter packages.

The next unresolved physical package is `WP-0A-07` and remains MANUAL. The autonomous runner must not flash the phone.

## WP-1-02 — Restart/recovery snapshot ctime guard (2026-10-25)

Status: **PARTIAL**. The read-only GPX journal inspection previously compared
inode, size and mtime before/after its semantic probe, and restart/recovery
authorization compared those same metadata fields. A same-inode modification
could preserve the size and restore mtime, making a stale owner approval appear
unchanged. Inspection now also compares POSIX ctime (seconds and nanoseconds)
before/after probing; its published snapshot carries ctime; explicit recovery
and clean-EOF continuation refuse stale ctime with `SPICA_STORE_BUSY`.
No implicit repair, reauthorization, truncation or target hardware assumptions
were added. The new host regressions cover a ctime-only change during probe,
after owner inspection before recovered publication, and before clean restart.

**Executed:** strict GCC C99 and Clang C99 builds/runs of the exact GitHub
production `spica_record_recovery.c` (blob
`ffee3e94a6eaeba65b1e9f8ff15ea670f1b453db`) in an isolated POSIX host
fixture with contract-compatible declaration shims and mocked semantic
probe/publisher/summary dependencies: PASS. Separate Clang ASan and UBSan
builds/runs: PASS; `clang --analyze`: PASS. The deterministic ctime change
fixture failed as expected against the original GitHub source (blob
`8b09dcf2b344acf3203f2d976ef8a1033edc6eb9`), then passed with the
patched module. These checks are **not** a run of the committed complete
`test_recovery.c` or `test_startup.c` suites.

**Not executed:** full repository `make check`, record `make test` and
`make integration` (the execution container cannot resolve github.com for
the complete private checkout), Actions (exhausted quota; intentionally
skipped), ARM cross-build, real GT-I5700/microSD/power-cut and
installation/recovery tests. ctime is a conservative change detector, not a
cryptographic content seal or defense against non-cooperating writers. Next
agent-safe scope remains obtaining a complete checkout and running/fixing
the real linked host record/GPX/SpicaBike integration; physical acceptance
remains MANUAL.

## WP-1-02 — Rejected GPS samples do not bridge a GPX track (2026-10-25)

Status: **PARTIAL**. The live recorder owner now requests a new GPX track
segment when the ride engine invalidates a bad/stale fix or when the GPX
encoder rejects an otherwise ride-accepted invalid UTC sample. It preserves
the rejected sample's no-write behavior and does not treat a monotonic clock
rollback as a fresh GPS dropout. A short missing-fix interval can no longer
silently connect two accepted points with one continuous track segment.
Added owner-stub checks and real-source integration replay cases for invalid,
stale and invalid-UTC samples; those committed fixtures **have not been
compiled or executed** because the runner container cannot resolve github.com
to retrieve a complete private checkout. An isolated C99 owner-fix contract
harness (mocked ride/record dependencies, not real-module linkage) was
executed: GCC PASS, Clang PASS, Clang ASan PASS, Clang UBSan PASS and Clang
static analysis PASS. GitHub Actions were deliberately not run (quota).
No ARM/device/microSD/flash evidence.
Next: run `make -C apps/bike/record test`, `integration` and root
`make check` on a complete checkout, then fix any failures; physical
validation stays MANUAL.

## WP-1-02 — Clock-driven dirty GPX checkpoint (2026-10-25)

**PARTIAL.** The recorder previously checkpointed periodically only when an
accepted point arrived; a GPS outage or prolonged quiet period could leave
already appended GPX records without an fsync beyond the configured interval.
An in-memory pending-checkpoint bit now tracks successful uncheckpointed SRL1
appends, clears only after a successful checkpoint, and stays clear on a
completed clean journal resume checkpoint. The active ride owner uses its
validated monotonic service tick to checkpoint dirty journals even when GPS
produces no new fixes; idle clean ticks avoid redundant storage writes.
A checkpoint error fails the owner closed and preserves the unfinished
journal, without automatic publication/recovery. Stub-owner, real-writer
and simulated-service/real-journal regression fixtures are committed.
Isolated tick-policy contract reproducer: old policy FAIL as expected,
new policy PASS with strict GCC/Clang C99, Clang ASan, UBSan and analyzer.
**The committed repository fixtures, actual complete linked record tests,
full make check and ARM cross-build were not executed** (private GitHub
checkout unavailable to the execution container: DNS/outbound restriction).
GitHub Actions intentionally skipped (capacity). Physical GT-I5700,
microSD durability, power-loss and recovery evidence remains MANUAL.
Next: obtain an accessible complete checkout and run/fix all real-source
record integration and root host checks.

## WP-1-02 — Post-probe GPX source snapshot check (2026-10-25)

**PARTIAL.** The publisher already validates the journal's inode, size, mtime
and ctime before its final GPX-semantic probe, but the source could change
*inside* that last probe or immediately after it returned. A non-cooperating
writer appending a well-formed SRL1 record in that interval could result in
publication of an outdated GPX. The publisher now revalidates both the
held source descriptor and the caller-relative source name after the second
semantic probe and before linking the no-clobber GPX. Changed sources cause
BUSY without publishing the old snapshot or deleting the original journal.

A deterministic GNU/Linux real-source wrapper fixture appends a new valid GPX
point immediately after the second probe and asserts refusal and absence of
stale output/pending name; a separate fresh attempt should include both
points. The regression and its package Makefile registration were reviewed
statically. An isolated POSIX metadata-contract reproducer (not linked to the
SpicaOS modules) passed strict GCC/Clang C99 compile/run, separate Clang
ASan/UBSan, and Clang static analysis. **Not executed:** the committed C regression, complete record
`make test`/`make integration`, repository `make check`, cross-build or
GT-I5700 tests, because this execution host cannot retrieve the private
checkout through github.com DNS. GitHub Actions deliberately skipped
(exhausted quota). Metadata revalidation is not a cryptographic source seal
and cannot eliminate all possible races against non-cooperating writers.
Next agent-safe work: obtain complete checkout; run/fix all real-source host
record integration and root checks. Physical microSD/power-loss/install
evidence remains MANUAL.


## WP-1-02 — Durable owner-approved interruption (2026-10-25)

Status: **PARTIAL**. Explicit ride interruption previously closed an
unfinished GPX SRL1 journal without checkpointing the most recently
accepted points. An owner-controlled interruption now checkpoints **only
if** accepted appended records remain dirty, before closing the journal.
It uses the recorder's last trusted checkpoint timestamp rather than
polling a potentially failed service clock. It does not append a GPX
footer, publish a GPX/summary, automatically repair the journal or retry
failed writes. A checkpoint failure is terminal, and a best-effort close
preserves the file for inspection.

Added deterministic owner-stub regressions for pending-versus-clean
journals, checkpoint error, close error and one-shot interruption.
Extended the existing linked service-loop replay fixture to assert that
an injected GPS-service failure followed by explicit interruption clears
the pending-checkpoint flag and leaves the previous clock anchor intact.
The fixtures are registered by the existing record package Makefile.

**Executed:** an isolated, dependency-mocked C99 interruption-contract
reproducer (not the full repository module) failed on the old immediate-close
behavior and passed with the updated checkpoint-before-close policy using
GCC, Clang, Clang ASan, Clang UBSan and Clang static analysis.
**Not executed:** committed project regression fixtures,
`make -C apps/bike/record test`, `integration`, root `make check`, or ARM
cross-build. The private checkout is still unavailable to the host due to
github.com DNS resolution failure. GitHub Actions were deliberately skipped
(quota). Neither microSD electrical durability nor physical GT-I5700
hardware/install evidence is claimed.

Next agent-actionable WP-1-02 scope: run the full real-source host suites
on an accessible checkout and fix any integration failures. Physical
power-loss/storage/target evidence remains MANUAL; do not treat the
repository-side interruption guard as hardware validation.


## WP-1-02 — Revalidate GPX continuation after the locked semantic probe (2026-10-25)

**PARTIAL.** Clean SRL1/G1H/G1P journal continuation previously compared
the two semantic probe results (record count, segment count, final UTC and
coordinates) and inode/length. A non-cooperating process could replace an
*earlier* checksummed GPX point with a same-length valid point immediately
after the second probe returned, leaving those summary values unchanged.
The recorder could then reopen a now-different track using stale validation.

The resume adapter now compares device/inode, single link, size, **mtime**
and **ctime** (seconds + nanoseconds) across the named journal and the held
descriptor before and after the second probe, and again after its initial
checkpoint. A mismatch returns BUSY/IO, releases the writer and leaves the
journal for explicit reinspection. No automatic truncation, repair, GPX
publication, hardware I/O or destructive action was introduced.

Added a GNU/Linux `--wrap=spica_record_probe` regression replacing an
earlier point after the second probe and recomputing the SRL1 checksum.
It checks BUSY/no writer, that the revised original is still semantically
valid, and that a later explicit fresh resume is permitted.

**Executed on host:** baseline **FAIL** (the stale source was accepted),
patched real `spica_record_resume.c` + isolated contract-compatible
GPX/journal dependencies **PASS** with strict GCC 14 C99, Clang 17 C99,
Clang AddressSanitizer, UndefinedBehaviorSanitizer, and static analysis.
The new regression source was also compiled/run with that isolated contract
and simulated journal, not all real modules. **Not executed:** the committed
full-module GNU/Linux regression, `make -C apps/bike/record test`,
`make -C apps/bike/record integration`, root `make check`, and ARM
cross-build; private-repo checkout is unavailable due to github.com DNS
in the host test environment. GitHub Actions intentionally skipped
(exhausted quota). This conservative POSIX metadata check is not a
cryptographic guarantee against uncooperative writers, coarse timestamps
or an adversarial final check/use race. Physical GT-I5700/microSD
durability/installation remains MANUAL. Next: run/fix the actual linked
record, simulator and root host checks on an accessible checkout.

## WP-1-02 — Explicit CONFIRM key-up before abandoning unfinished GPX (2026-10-25)

**PARTIAL.** The standalone startup flow previously treated two consecutive
`CONFIRM pressed=true, repeated=false` calls as independent consent, so a
repeated/duplicated key-down could start a separate NEW ride without a
physical key-up after the warning. The flow now records a non-repeated
CONFIRM release **after** the first warning and requires a new press before
it dispatches the owner-authorized NEW operation. BACK/page selection
clears pending approval; service-loop releases reach the same core flow.
No automatic journal repair, removal, recovery, hardware binding or flash.
Flow, 320x480 screen and service-loop mock regressions were updated.

A local test exercised the byte-identical modified `spica_record_flow.c` with contract-compatible startup/runtime mocks: GCC C99 PASS, Clang C99 PASS, Clang ASan PASS, Clang UBSan PASS, Clang static analysis PASS. The pre-fix source (Git blob be0b2da21986b06c733057059be1523e3d583628) reproduced an assertion failure on duplicate pressed events. These are isolated tests, NOT full in-repository builds.

The committed flow/screen/service-loop regression suites, real GPX/storage linkage, `make -C apps/bike/record test`, `make -C apps/bike/record integration`, root `make check`, and ARM cross-build were NOT run: full private checkout still fails DNS (`Could not resolve host: github.com`). GitHub Actions intentionally skipped (quota). GT-I5700/microSD/power-loss/recovery evidence is MANUAL.
Next agent-actionable scope: run and fix the full real-source linked
record/simulator suites on an accessible checkout; do not advance past
WP-1-02 while its host verification remains outstanding.

## WP-1-02 — Host SRL1 GPX exporter fail-closed validation (2026-10-25)

Status: **PARTIAL**. A focused host-only subpackage aligns `scripts/gpx_journal.py`
with the existing C semantic GPX probe for three safety-relevant cases.
Host journal inspection now uses nonblocking read-only open, so a FIFO with
no writer is rejected on POSIX hosts rather than hanging before the
regular-file check. Exported G1P UTC values must be actual calendar times
in 2000–2099 and strictly increase across all GPX segments; a track-segment
break before the first point is refused. Bad complete journal records are
never silently repaired and no source file is modified.

Evidence **executed** on locally reconstructed original script/test files
whose Git blob SHAs matched GitHub main, followed by exact SHA-matched patched
GitHub blobs: Python 3 `unittest discover` 12/12 PASS and `py_compile`
PASS; Python `-X dev` 12/12 PASS. The same new tests fail against the
original implementation, including the FIFO subprocess timeout. This is
isolated **host exporter** evidence, not in-repository `make check` or
C record/GPX/storage integration. GitHub Actions deliberately not run
(exhausted quota); full private checkout still unavailable from the host
because `github.com` DNS resolution fails. No ARM build, physical GT-I5700,
microSD power-cut or installation/recovery evidence is claimed.

Next agent-safe WP-1-02 work: obtain a complete checkout and execute/fix
`make -C apps/bike/record test`, `integration` and root `make check`;
separate physical/storage evidence remains MANUAL.

## WP-1-02 — Host GPX pending-output identity and safe cleanup (2026-10-25)

Status: **PARTIAL**. The host-only SRL1 exporter now checks that the
fsynced GPX staging name still refers to the opened regular single-link
inode, with unchanged size, mtime and ctime, before a no-clobber hardlink.
The hardlink operation does not follow source symlinks; error cleanup only
removes a staging name still owned by this exporter. Substitutions with a
foreign symlink or regular file are rejected without deleting the replacement.
This closes the reproducible pre-publication name-swap failure but does not
eliminate an adversarial check/use race in an untrusted output directory.

**Executed host evidence:** baseline regression reproduced both name-swap
failures before the fix; GitHub-main-matched original exporter
(44771045b7917a27b4942a9d70f2fa07378d5d4b) and host test
(bb3a9e04bfddf95a9fad93edbcb7fdb6e701aa3e) were reconstructed locally.
The changed exporter and new test passed **15/15** Python unit tests, also
**15/15** with `python3 -X dev`, and `py_compile` for all three Python files.
New regression covers clean/no-clobber, symlink and regular-name replacement.
The changes are registered in `scripts/check.sh` but full repository
`make check`, real C GPX/storage integration, ARM cross-build and physical
GT-I5700/microSD testing were **not executed** (private checkout DNS failure).
GitHub Actions intentionally not run (exhausted quota).

Next agent-actionable WP-1-02 scope: obtain a complete repository checkout,
run and fix `make -C apps/bike/record test`, `integration`, and root
`make check`. Physical and recovery evidence remains MANUAL.

## WP-1-02 — Host SRL1 source-snapshot validation (2026-10-25)

Status: **PARTIAL**. The host-only GPX journal exporter now records
the source regular file's device/inode, size, mode/link count, mtime
and ctime before reading, revalidates the open descriptor and the
pathname after reading, and checks the original source again after the
GPX staging fsync just before no-clobber publication. Modified, moved
or substituted journals are rejected; the exporter never deletes or
repairs the source. The metadata guard is conservative evidence only
and cannot make a non-cooperating filesystem writer transactional.

Deterministic tests cover successful unchanged publication, in-place
modification with restored mtime, inode/name substitution after
decoding, appended source data during staging fsync, and source removal.
**Executed:** the exact changed Python source and existing upstream
test blobs with the new fixture in an isolated host reconstruction:
`unittest discover` **20/20 PASS**, `python3 -X dev` **20/20 PASS**,
`py_compile` **PASS** and `bash -n scripts/check.sh` **PASS**.
Registration in `scripts/check.sh` is committed. These are Python host
tests, not linked C source or physical device evidence.

**Not executed:** package C `make test`/`integration`, full root
`make check`, ARM cross-build, physical GT-I5700 or microSD
power-cut tests (private full checkout still unavailable due
`github.com` DNS failure). GitHub Actions deliberately not run
(exhausted quota). Next agent-safe work remains obtaining a complete
checkout to run/fix real linked GPX, recorder, storage and SpicaBike
checks; physical acceptance stays MANUAL.

## WP-1-02 — Host GPX canonical-point grammar parity (2026-10-25)

**PARTIAL.** The Python host SRL1-to-GPX exporter accepted G1P coordinates
with redundant leading zeros or more than three integer digits, and elevation
values longer than six integer digits. The real C `spica_record_probe.c`
semantic validator rejects these noncanonical forms. Align the host point
grammar with the C probe: coordinate integer part `0` or a nonzero leading
digit plus at most two digits; signed coordinates retain exactly seven
fractional digits; signed elevation retains one to six integer digits and
exactly one fractional digit. Normal coordinate range and date checks still
apply. There is no journal mutation, implicit repair, phone I/O or flash.

**Executed:** actual Python exporter module reconstructed from current
GitHub `main` (verified original blob
`07f28cf9eb82e6610a32c1a27448b06ea0ef05c4`) and patched source
`c1776441dfd04a02a05b87577364f6ca41a45a52` ran the new
deterministic SRL1/GPX CLI fixture: 3/3 unittest methods PASS under normal
Python and `python3 -X dev`, comprising ten negative and three accepted
boundary samples; `py_compile` PASS. Injecting the original G1P regex
reproduced ten expected test failures, confirming the regression. Source
journal remained byte-identical and no pending GPX files were left behind.
The new regression file matches its published Git blob. The central
`scripts/check.sh` calls this test.

**Not executed:** actual full private checkout, existing entire Python test
suite, package C `make test` / `integration`, repository `make check`,
ARM cross-build or physical GT-I5700/microSD power-loss/recovery evidence.
The execution container cannot clone private github.com due DNS/network
restriction; GitHub Actions deliberately not run (exhausted quota). This is
host-only export validation and **not** proof that C and Python were linked
or run together. Next agent work remains obtaining an accessible complete
checkout and running/fixing the all-real-module record and repository suites.


## WP-1-02 — Pending ride-summary identity and content guard (2026-10-25)

Status: **PARTIAL**. The versioned ride-summary sidecar had an unchecked
window between pending-file `fsync` and no-clobber publication. A process
could substitute `.summary.pending` with a symlink or edit the original
inode after `fsync`; unconditional failure cleanup could remove a foreign
replacement. The C99/POSIX publisher now snapshots its own pending fd,
rechecks descriptor/path type, link count, device/inode, size, mtime and
ctime just before `linkat`, and only removes a pending name confirmed
to still belong to its descriptor. The existing real-source GNU/Linux
`--wrap=fstatat` fixture injects both fault cases, asserts refusal and
safe cleanup, then a successful fresh publication.

**Executed:** an isolated POSIX descriptor/path metadata contract under
GCC and Clang strict C99, AddressSanitizer, UndefinedBehaviorSanitizer and
Clang static analyzer — PASS. These checks did not link the changed
SpicaOS C implementation. **Not executed:** the committed regression
against full real headers/storage, `make -C apps/bike/record test`,
`make -C apps/bike/record integration`, root `make check`, or ARM
cross-build; complete private checkout remains inaccessible via the
container's GitHub DNS/network route. GitHub Actions deliberately not
run or awaited (exhausted quota). Physical GT-I5700, microSD power-loss,
install/recovery and flashing evidence remain MANUAL. Metadata checks
cannot eliminate a hostile final check/use race in an untrusted directory.

Next agent-safe WP-1-02 work: obtain the full checkout, execute/fix
all-real-source record integration and full repository checks. Do not
advance to WP-1-03 while the earlier actionable work remains.

## WP-1-02 — Host GPX recheck after the final source guard (2026-10-25)

Status: **PARTIAL**. The read-only host SRL1 exporter already checked its
fsynced pending GPX's name, inode, size, mtime and ctime, but did so
**before** calling the source-journal revalidation hook. A late staging
symlink substitution or same-inode append during that hook could therefore
reach the no-clobber hardlink despite the earlier check. The exporter now
reuses the same pending-file snapshot validator immediately after the
source recheck and before linking. It refuses the changed output and only
removes staging names still belonging to its own inode; it does not modify
or automatically recover the SRL1 source.

**Executed host evidence:** original GitHub main source/test matched Git
blob hashes; two new deterministic late-mutation cases failed on the
original implementation and passed after the change. The patched exact
Python exporter and extended regression test matched their feature-branch
Git blobs. The six direct pending-publication unit tests passed with
normal Python and `python3 -X dev`; `py_compile` passed. An unchanged
source guard also has a successful-publication regression. These checks
were on the exact host Python module and test file reconstructed in an
isolated directory, **not** a complete repository checkout or linked C
SpicaBike test.

**Not executed:** full `make -C apps/bike/record test` /
`integration` and repository `make check` (the container still cannot
resolve github.com to clone the private repository), ARM cross-build,
physical GT-I5700, microSD power-loss or install/recovery. GitHub Actions
deliberately not used (quota exhausted). This guard narrows a deterministic
late-change window but does not guarantee safety against an adversarial
check-to-use race in an untrusted output directory.

Next agent-safe task: run/fix the full real-module recorder/GPX/storage/
SpicaBike suites on an accessible complete checkout. Physical evidence
remains MANUAL; do not advance to WP-1-03 before WP-1-02 is resolved.

## WP-1-02 — Portable canonical V1 summary decimals (2026-10-25)

**PARTIAL.** Fixed the final/recovered GPX sidecar's finished-ride metric
serialization so `distance_m`, `average_speed_mps`, and `max_speed_mps`
use a literal ASCII period and three fractional digits, independent of the
host's `LC_NUMERIC`. All rounded values are generated by bounded C99
integer conversions; values above 1e12 are rejected before creating
a pending summary. Existing version/checksum and no-clobber semantics
are preserved. `test_summary.c` checks rounding carry, checksum,
overlarge-metric refusal, and comma-decimal hosts when such a locale is
installed; normal C-locale cases always run.

**Evidence actually run:** identical 427-byte formatting helper from the
feature-branch C source (FNV-1a 5ce468ac) in an isolated strict-C99
host contract: GCC PASS, Clang ASan+UBSan PASS, Clang static analysis PASS.
These checks did **not** compile/link the complete SpicaOS summary module
or run the committed full-source fixture. The execution container still
cannot resolve or reach github.com for the private checkout. GitHub
Actions intentionally not run due exhausted quota.

**Next agent-actionable scope:** fetch/obtain a complete private checkout,
run and repair `make -C apps/bike/record test`, `integration`, then
repository `make check`; keep WP-1-02 PARTIAL until executed real-source
verification is recorded. ARM cross-build, GT-I5700, real microSD power-loss
and installation/recovery evidence remain MANUAL.


## WP-1-02 — Torn-tail repair prefix snapshot guard (2026-10-25)

Status: **PARTIAL**. Explicit owner-authorized repair now checks complete
GPX prefix semantics and inode/size/mtime/ctime stability before discarding
the incomplete final record, rather than relying only on byte counts and
inode size. A deterministic GNU/Linux `fstatat` wrapper/probe fixture
simulates a changed semantic snapshot and a ctime-only source change;
both must return BUSY without truncation, while an unchanged record
remains repairable. No automatic repair or new GT-I5700 I/O was introduced.

**Evidence actually run:** source copy matched original Git blob
`aaa81ae1ff92a8c692b2d7d605a2ea912b8dd878`; isolated real-source
C99 repair module + mocked probe fixture passed GCC, Clang, Clang ASan,
Clang UBSan and Clang static analysis. The regression failed on old code,
as expected. The new committed fixture and complete repository suites
`make -C apps/bike/record test`, `integration`, and `make check`
were **not run** in the full project because the private checkout was
unavailable (github.com DNS); Actions not started due to quota.
Physical ARM, GT-I5700, microSD and recovery evidence remain MANUAL.
Next: run complete linked record/GPX/storage/SpicaBike host tests,
repair any failures, and reassess repository-side WP-1-02 DoD.

## WP-1-02 — Post-truncate repair outcome must be uncertain on error (2026-10-25)

Status: **PARTIAL**. The explicitly authorized torn-tail repair previously
could successfully `ftruncate` a journal, then fail the final semantic
re-probe or pathname check and return CORRUPT/BUSY/IO. Such a result concealed
that the source was already shortened. After any successful truncation,
all subsequent failures now become `SPICA_STORE_DURABILITY_UNKNOWN` and
require a new owner inspection before any further action. Errors before
truncation retain their original outcomes; fully checked successful repair
still returns OK. No automatic repair or GT-I5700 device operation is added.

Deterministic test injections in
`apps/bike/record/tests/test_repair_snapshot_race.c` cover a failed
post-truncate semantic probe and a final metadata failure, verifying both
the uncertain result and the already-shortened file. **Actually executed:**
the changed real C99 repair implementation with contract-equivalent mock
probe/storage headers passed strict GCC and Clang host builds, standalone
Clang ASan/UBSan and Clang static analysis; both failure injections and
the pre-truncate BUSY/normal OK cases passed. The complete GitHub-linked
record/GPX/storage integration suite, `make -C apps/bike/record test`,
`make -C apps/bike/record integration` and repository `make check`
were **not run** because the container cannot clone the private checkout
(DNS resolution for github.com fails). GitHub Actions were intentionally
not started (exhausted quota). ARM cross-build, physical GT-I5700/microSD
power-loss durability and installation/recovery remain MANUAL.

Next agent-actionable scope is to obtain the full checkout, execute the
real-source linked tests, repair actual failures and then reassess the
repository-side WP-1-02 DoD before starting WP-1-03.

## WP-1-02 — Reproducible host verification evidence bundle (2026-10-25)

Status: **PARTIAL**. Added a host-only `scripts/verify-wp-1-02-host.sh`
runner that independently runs `make -C apps/bike/record integration`
and root `make check`, preserves both complete logs and records the exact
checked-out HEAD, tracked-worktree cleanliness, per-step exit results, and
the explicit lack of GitHub Actions, ARM cross-build, physical GT-I5700 and
installation/recovery evidence. Output is under ignored `out/verification/`;
it never fetches sources or touches a device. A hermetic shell self-test
covers success, integration failure and repository-check failure and is
included in root `make check`.

**Actually executed locally:** `bash -n` on the two new scripts (PASS),
and `bash tests/verify-wp-1-02-host.sh` against mocked Git/make
(PASS, three result scenarios). **Not executed:** the full-source
`make -C apps/bike/record integration`, `make test` or root `make check`,
because this host still cannot resolve github.com to clone the private
checkout. GitHub Actions deliberately not run (quota). ARM/phone/microSD
power-loss remains MANUAL. Next agent task: run the new bundle against
a complete checkout, inspect logs, fix real-source failures, and reassess
repository-side WP-1-02 completion. No status is promoted on mocked evidence.

## WP-1-02 — Fail-closed host evidence provenance (2026-10-26)

Status: **PARTIAL**. The WP-1-02 host verification reporter now refuses to
start when `git status` fails, rather than incorrectly recording a clean
checkout after a failed command substitution. It checks Git before creating
its evidence directory, separately records modified tracked files and
untracked paths (`TRACKED_WORKTREE_DIRTY`, `UNTRACKED_WORKTREE_PRESENT`,
`WORKTREE_DIRTY`), and warns that either kind is not clean-commit evidence.
The existing full-source integration and root check commands are unchanged.

**Executed locally:** exact current-main copies of the original two shell
scripts were verified by Git blob SHA; both patched scripts passed `bash -n`.
The hermetic reporter self-test passed all five scenarios (clean, integration
failure, root-check failure, untracked source, and Git status failure).
An additional real-Git fixture verified clean, untracked and tracked+untracked
classification with a stub `make` command. These are reporter tests only,
not the actual linked SpicaBike tests. Full private checkout remains unavailable
to the host container (GitHub DNS/connectivity), so record `make test`,
`make integration`, root `make check` and ARM cross-build were **not run**.
GitHub Actions were intentionally skipped due to exhausted capacity.
Physical GT-I5700, microSD interruption and install/recovery evidence remain
MANUAL. Next: run and fix the complete host integration/check suite once a
full checkout is available; no WP completion is claimed from mock tests.

## WP-1-02 — Post-run host evidence source consistency (2026-10-26)

Status: **PARTIAL**. The host evidence runner now verifies both the Git
HEAD and exact tracked/untracked porcelain status again **after** record
integration and root checks. If either query fails or the checkout changes
during execution, `POSTCHECK` and `OVERALL` report FAIL even if individual
make targets returned PASS; no successful evidence is attributed to an
unverified source snapshot. Preexisting dirty worktree evidence retains its
explicit warning and may pass only if the snapshot stays unchanged.

**Executed locally:** `bash -n` on the two exact branch-matching shell
scripts (PASS); eight hermetic mocked Git/make outcome scenarios (PASS);
four real-Git temporary-repository checks (clean, newly untracked, tracked
mutation, moved HEAD — PASS). Both modified scripts were verified against
their Git blob IDs. These are **only reporter checks**, with mocked make
commands; no linked SpicaBike tests ran. Complete private checkout cannot
be cloned in the test container (GitHub network/DNS unavailable).
`make -C apps/bike/record test`, `integration` and root `make check`
remain unexecuted on the real complete project. GitHub Actions intentionally
not run (quota). ARM cross-build, physical GT-I5700, microSD power-loss and
install/recovery evidence remain MANUAL. Next: obtain accessible full
checkout and run/fix the real-source linked host suites before considering
WP-1-02 DONE or advancing to WP-1-03.

## WP-1-02 — Final GPX source check before summary link (2026-10-26)

**PARTIAL.** The versioned sidecar writer revalidates the held GPX inode and
its caller-relative name again after validating the pending sidecar and
immediately before `linkat`. Previously, a non-cooperating append during the
pending-file check could leave the GPX changed after the only source check,
while a stale summary was still published. The existing GNU/Linux
`--wrap=fstatat` regression now injects exactly that late append and expects
BUSY, no published summary and no abandoned owned pending file.

**Actually executed in this run:** a small isolated POSIX source-snapshot
contract test with GCC C99, Clang C99, Clang ASan, Clang UBSan and Clang
static analysis (PASS). The modified real C source and in-repo regression
have **not** been compiled or run together: the full private checkout is
still inaccessible to the test container (github.com DNS/network failure).
Record `make test`, `make integration`, root `make check`, ARM cross-build and
GT-I5700/microSD power-cut tests remain unexecuted; GitHub Actions were
intentionally skipped because of quota. Physical/install evidence stays
MANUAL. Next agent scope: obtain the complete checkout, run/fix the linked
suites, and reassess WP-1-02 DoD before WP-1-03.

## WP-1-02 — Late close failure after GPX/summary publication (2026-10-26)

Status: **PARTIAL**. Both the GPX publisher and versioned ride-summary
sidecar writer now report `SPICA_STORE_DURABILITY_UNKNOWN` when a failure
occurs after the no-clobber destination link succeeded, including a late
`close(2)` failure on either descriptor. The output may already be present;
callers must inspect it rather than retrying the same name. Pre-link errors
retain their ordinary statuses. An in-repository, real-module GNU/Linux
`--wrap=linkat` / `--wrap=close` fixture covers four post-link cases and
checks that the destination exists, pending files are absent and blind
retry is refused; it is registered in the recorder's `make test` target.

**Executed in this run:** a standalone host C contract of the status
transition and existing-file outcome passed strict GCC C99 and Clang C99,
Clang ASan and UBSan runs, and Clang static analysis. This isolated contract
does **not** substitute for the newly added real-module test, which could
not run here: the complete private checkout is still inaccessible from the
host container (github.com DNS failure). The actual recorder `make test`,
`make integration`, root `make check` and ARM cross-build remain unexecuted
this run; GitHub Actions were intentionally not used (quota). Physical
GT-I5700/microSD sudden-power-loss and install/recovery evidence is MANUAL.
Next agent scope is still to obtain a complete checkout, run/fix the
real-source linked host tests and reassess repository-side WP-1-02 completion.

## WP-1-02 — Probe invalid arguments clear stale scan metadata (2026-10-26)

Status: **PARTIAL.** The read-only GPX journal probe now zeroes caller-owned
result metadata before validating a non-NULL output's journal name and
directory. Previously, an INVALID return could leave evidence from an older
successful probe, while other failures already cleared it. NULL output is
rejected without a dereference. The existing record probe regression now
checks invalid name, invalid directory, NULL name, NULL output and missing
journal without stale verified-prefix fields. No journal is modified.

**Executed host checks:** on a standalone copied C probe implementation with
a contract-equivalent storage header/errno stub and dedicated regression,
GCC C99 and Clang C99 compile/run passed; separate Clang ASan and UBSan
runs passed; Clang static analysis passed. The new failure cases reproduced
the previous stale-output bug before the change. This was **not** a full
checkout/link of the committed package test and the local copied source has
not been established as byte-identical to its GitHub blob. The complete
private checkout remains unavailable to the execution container because
GitHub DNS resolution fails. Recorder `make test`/`integration`, root
`make check` and ARM cross-build were not run. GitHub Actions deliberately
not run (exhausted quota). No GT-I5700, microSD power-cut, flashing or
install/recovery evidence; those are separate MANUAL scopes. Next agent
work: linked host checks on a complete checkout and targeted fixes before
closing WP-1-02 or proceeding to WP-1-03.


## WP-1-02 — Durable host GPX staging-name cleanup (2026-10-26)

Status: **PARTIAL**. The host `scripts/gpx_journal.py` now syncs the parent
directory a second time after unlinking its owned staging name. The initial
sync establishes the new no-clobber GPX link; the second persists removal of
an obsolete pending filename. A post-link/post-cleanup directory-sync error
raises `PublicationUncertain`; inspect the output before any retry. No
source journal write or phone action occurs. This matches the C publisher's
existing publication order.

**Executed:** 9 original host pending-output tests passed against GitHub-main
SHA-matched Python files. Both newly added fault/sync fixtures failed on the
old implementation and then the whole 11-test module passed after the fix.
Python syntax compilation passed. The source and test branch Git blob SHAs
matched the locally tested files. **Unavailable:** full Python suite,
recorder C integration, root `make check`, ARM cross-build, physical GT-I5700,
actual microSD durability and install/recovery. The container cannot resolve
`github.com` to fetch the private repository. GitHub Actions deliberately
not invoked (quota). Next agent scope: complete checkout, linked host tests,
fix failures and reassess WP-1-02 DoD. Physical acceptance remains MANUAL.


## WP-1-02 — Host source-content verification guard (2026-10-26)

**PARTIAL.** The WP-1-02 host evidence script now fingerprints Git-tracked and
non-ignored untracked file contents, paths, missing entries and symlink
targets before and after its checks. Identical HEAD and `git status --porcelain`
output did not prevent bytes in an already-dirty file from changing midway.
Such changes now fail POSTCHECK/OVERALL. The fingerprint does not follow
symlinks or claim any hardware/storage durability evidence.

**Actually executed:** a standalone real-Git regression reproduced unchanged
porcelain status despite changed tracked bytes; fingerprint checks covered
stable sources, tracked/untracked edits and symlink target changes (PASS).
The branch's exact, Git-blob-SHA-matched verifier script passed `bash -n` and
four isolated real-Git reporter scenarios with stubbed `make`: clean PASS,
same-status tracked/untracked mutations correctly FAIL, and a simulated
integration error correctly FAIL. The Git-blob-SHA-matched in-repo mocked verifier fixture itself passed
all 9 scenarios in an isolated directory with stubbed Git/make (PASS).
These are reporter-policy tests, **not** real SpicaBike compilation. Linked
real-source record/SpicaBike suites,
root `make check`, cross-build and physical GT-I5700/microSD power-cut remain
unexecuted or MANUAL as applicable. Container networking still prevents
a private GitHub checkout. GitHub Actions were intentionally not run (quota).

Next: run and fix linked host integration/check suites from a complete
checkout before considering WP-1-02 DONE; physical evidence is separate.
