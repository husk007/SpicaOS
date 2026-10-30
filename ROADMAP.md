# SpicaOS ROADMAP

The roadmap is an execution queue for small, reviewable work packages. One autonomous runner cycle handles at most one `WP-...` package.

Legend:

- ✅ DONE — repository-side scope completed with truthful evidence
- 🟡 PARTIAL — useful work exists but agent-actionable scope remains
- ⬜ TODO — ready for autonomous work when its gate/dependencies allow it
- 🧑 MANUAL — requires the owner, physical GT-I5700 or destructive/external action
- ⛔ BLOCKED — dependency not yet satisfied
- ⏸ DEFERRED — intentionally later
- 🔁 ONGOING — recurring rule, not a next task

## Selection rule

The generic runner selects the first `⬜ TODO` or `🟡 PARTIAL` package in the earliest open gate that is executable without violating `AGENTS.md`. It does not pick individual checkboxes.

Manual packages do not block selection of a later agent-actionable package when the roadmap explicitly separates repository work from physical evidence. A later gate may start only when its stated repository dependencies are satisfied.

---

## GATE 0A — Repository, safety and reproducible host build

### ✅ WP-0A-01 — Bootstrap and pinned-source baseline

- repository skeleton,
- pinned Linux 3.0 GT-I5700 kernel source,
- pinned historical device/OpenFIMG references,
- Buildroot ARM1176JZF-S baseline,
- source fetch/build/package scripts,
- minimal rootfs overlay and diagnostics,
- initial hardware/architecture/bring-up documentation.

### ✅ WP-0A-02 — Agent governance and incremental execution model

- canonical `AGENTS.md`,
- work-package/gate roadmap,
- `docs/STATUS.md` source of truth,
- one-package-per-run rule,
- safe GitHub write/retry behavior,
- physical/destructive work separated into MANUAL packages.

### ✅ WP-0A-03 — Repository quality/preflight checks

Goal: make mistakes cheap before expensive cross-builds.

Scope:
- extend `make check` to validate pinned-source/config invariants without network access,
- shell syntax/static checks for host scripts where practical,
- validate generated directories stay ignored,
- validate required docs/config paths,
- deterministic test fixtures for version/config parsing,
- document actual checks in STATUS.

### ✅ WP-0A-04 — Buildroot/rootfs reproducibility hardening

Scope:
- audit current Buildroot config for ARMv6/Linux-3.0 compatibility,
- remove accidental target-side dependencies not needed for first boot,
- make rootfs packaging deterministic where practical,
- document artifact layout and hashes,
- add host-side checks that do not require the phone.

### ✅ WP-0A-05 — Legacy kernel toolchain compatibility plan

Scope:
- audit Linux 3.0 build assumptions against the selected compiler/binutils,
- encode known compiler/version constraints,
- prepare minimal compatibility patches only when justified,
- keep each patch attributable and reversible,
- do not silently switch toolchains.

### 🧑 MANUAL WP-0A-06 — Clean host cross-build evidence

Requires Linux/WSL2 build environment with adequate toolchain/network/cache.

Verify:
- `make doctor`,
- pinned source fetch,
- first successful rootfs,
- unmodified `gt_i5700_defconfig` kernel attempt,
- kernel/rootfs artifact hashes and sizes,
- document exact host/toolchain versions.

### 🧑 MANUAL WP-0A-07 — Physical device inventory and recovery baseline

Partial evidence already exists: normal-boot and Download Mode USB enumeration plus the failed Heimdall PIT/protocol handshake are recorded in `docs/BRINGUP.md`. The package remains incomplete.

Before any internal flash:
- current firmware/build,
- recovery and download/USB modes,
- partition/layout evidence,
- known-good stock restore procedure,
- backup checklist and recovery media,
- record exact device observations in `docs/BRINGUP.md`.

---

## GATE 0B — Host-testable hardware-service foundations

Repository-side work in this gate may proceed before physical bring-up when hardware access is abstracted behind interfaces and replay fixtures.

### ✅ WP-0B-01 — Service/API skeleton and simulator boundary

Scope:
- define small interfaces for GPS, input, framebuffer/display, storage, battery/power and clock,
- provide host simulation/replay adapters,
- keep target adapters separate,
- define lifecycle/error semantics,
- add a tiny host harness to exercise services without GT-I5700 hardware.

### ✅ WP-0B-02 — GPS/NMEA service with replay tests

Scope:
- ingest representative NMEA sentences/stream framing,
- expose position, UTC time, speed, heading, altitude and fix quality,
- reject/flag invalid or stale fixes,
- deterministic replay fixtures,
- no Samsung proprietary GPS dependency in the domain API.

Repository evidence:
- bounded RMC/GGA decoder behind a generic byte-source adapter,
- checksum/framing validation, invalid-fix handling and monotonic stale reporting,
- deterministic host replay fixture covering GP/GN talkers, RMC/GGA field fusion and invalid status,
- no device node, Samsung library or proprietary GPS path is assumed.

### ✅ WP-0B-03 — Input event abstraction

Scope:
- logical actions independent of Linux event-code details,
- touch and physical-key mapping layer,
- host event replay,
- long-press/repeat behavior defined,
- no unverified GT-I5700 key code claimed as physical evidence.

Repository evidence:
- bounded key/touch zone mapping to logical actions, monotonic hold and repeat with queue backpressure,
- deterministic synthetic replay fixture, C99 host tests and host sanitizer checks,
- no claimed physical GT-I5700 input codes, event paths or touchscreen binding; physical evidence remains MANUAL.

### ✅ WP-0B-04 — Framebuffer-compatible rendering core

Scope:
- 320x480 software surface abstraction,
- bitmap/font primitives needed by the appliance UI,
- clipping and bounded drawing,
- host-rendered frame/snapshot fixtures,
- no mandatory heavyweight GUI toolkit.

### ✅ WP-0B-05 — Storage and crash-safe file primitives

Scope:
- atomic replace helper for small settings/state,
- append/checkpoint strategy for ride logs,
- removable-storage error handling contract,
- host failure/interruption tests,
- microSD physical behavior remains MANUAL evidence.

Repository evidence (completed on merge): bounded caller-dirfd C99/POSIX state replacement, exclusive pending file with fsync/rename/parent fsync, versioned checksummed append journal, explicit checkpoints and conservative torn-tail recovery. Deterministic host fixtures and a central `scripts/check.sh` hook are included. GCC, Clang, ASan and UBSan package tests passed on a recovered local bundle with GitHub-matched implementation/header/Makefile; the latest GitHub test source and full fresh-checkout `make check` could not be rerun because github.com DNS was unavailable. No ARM cross-build or physical GT-I5700/microSD evidence is claimed.

### ✅ WP-0B-06 — Battery/power state contract

Scope:
- normalized battery/charging state model,
- stale/unavailable sensor handling,
- policy hooks for dim/blank decisions,
- host fixtures,
- no invented physical battery sysfs paths.

Repository evidence (completed on merge): portable allocation-free C99 battery/power monitor and advisory KEEP/DIM/BLANK display policy with opt-in blanking, deterministic replay/edge-case tests, and `scripts/check.sh` integration. On 2026-10-23, verified branch-matching sources passed GCC and Clang C99 tests, separate ASan/UBSan runs and Clang static analysis. Full fresh-checkout `make check` was unavailable because github.com DNS resolution failed; GitHub Actions were intentionally not run. No ARM cross-build or physical GT-I5700 battery/charging/display test is claimed; physical adapter and runtime evidence remain MANUAL.

### 🧑 MANUAL WP-0B-07 — Physical minimal-OS bring-up

Verify on the actual phone, non-destructively where possible:
- boot/test path,
- early kernel log,
- BusyBox userspace,
- `/proc`, `/sys`, `/dev`,
- framebuffer discovery,
- input discovery,
- microSD/block-device discovery,
- GPS device/protocol/NMEA availability discovery,
- battery/charging/power-supply path discovery,
- RAM usage and startup timing.

### ⛔ BLOCKED WP-0B-08 — Verified GT-I5700 target adapters

Dependency: physical paths/protocols required by each adapter must first be recorded by WP-0B-07. Host/domain work must not guess them.

Scope:
- implement target adapters for the verified framebuffer, input, storage, battery/power, clock and GPS paths,
- keep target bindings behind the Gate 0B service interfaces,
- preserve host simulation/replay adapters,
- fail explicitly when a verified device/service is unavailable,
- add integration checks that can run against captured/replayed device evidence where practical,
- do not hard-code guessed event numbers, sysfs paths or proprietary GPS behavior.

---

## GATE 1 — SpicaBike MVP

Dependency: the host-testable Gate 0B foundations required by each package. Repository-side SpicaBike work may continue while WP-0B-08 is blocked on physical evidence; only physical ride validation (WP-1-12) explicitly requires the verified target adapters.

### ✅ WP-1-01 — Ride state machine and core metrics

Repository evidence: portable C99 ride-state/metrics engine, monotonic elapsed/moving time, GPS ground speed and bounded distance calculation, automatic pause/resume with hysteresis, deterministic replay and invalid/stale/jump/gap cases. Hardware and full cross-build evidence are separate.

Scope:
- explicit ride states: idle/ready/recording/paused/stopped,
- current/average/max speed,
- trip distance,
- elapsed and moving time,
- moving/stopped detection and configurable auto-pause,
- deterministic GPS replay tests including bad/stale fixes and stop/start sequences.

### 🟡 WP-1-02 — Crash-resilient GPX ride recording

Pre-first-fix GPX pause cutoff / stale fixture correction (2026-10-30):
A timestamped non-recording event now saves its monotonic cutoff even when
no GPX point exists. Queued fixes at/before that pause are INVALID, do not
append SRL1 records, and cannot become the first post-pause track point.
A legacy codec assertion that accepted a same-tick fix after a pause was
inconsistent with the 2026-10-30 cutoff rule; it now rejects the same tick
and accepts a strictly newer fix. GPX codec and recorder regressions were
added. Actually executed: source-matched targeted C99 GPX harness (GCC,
Clang, Clang ASan, Clang UBSan, Clang static analysis PASS); the pre-change
real GPX source failed the first-point assertion. The newly checked-in
GPX/record test binaries, linked GPX/storage/ride integration, root make
check and ARM cross-build remain NOT RUN (full private checkout unavailable
to host via github.com DNS); Actions intentionally skipped (quota).
GT-I5700/microSD power-loss and installation/recovery remain MANUAL.
WP-1-02 stays PARTIAL; next: run real linked host suites on full sources.

Pause-to-fix ordering cutoff (2026-10-30):
The GPX writer now remembers the latest accepted timestamped pause until
a subsequent point is accepted. Delayed fixes at or before this cutoff
and older repeated pause notifications are INVALID; neither can append
a pre-pause point to a new GPX segment. Added codec and real-recorder
journal regressions. Actually executed a targeted C99 harness against
the actual main GPX source/header (baseline Git blob SHAs checked),
with reduced service declarations: GCC, Clang, ASan, UBSan and Clang
static analysis PASS. The unmodified main codec failed the late-fix test.
The checked-in expanded GPX/recorder fixtures, linked GPX/storage/ride
integration, root make check and ARM cross-build have NOT RUN (complete
private checkout inaccessible to this host via DNS). GitHub Actions
skipped due to quota; GT-I5700/microSD power-loss and install/recovery
remain MANUAL. WP-1-02 PARTIAL; next real linked host-suite verification.

UTC/monotonic motion plausibility (2026-10-30):
A continuous GPX segment now bounds connected displacement using the
shorter of host monotonic and GNSS UTC elapsed milliseconds. A GNSS timestamp
that advances only 100 ms cannot justify a 22 m movement merely because the
host clock advanced one second. A genuine >max_gap_ms break in either clock
still starts a new segment and is not interpreted as connected motion.
A deterministic in-repository codec regression was added but NOT RUN in the
complete checkout. An isolated C99 movement-policy reproducer
demonstrated the predecessor failure and passed four cases with GCC, Clang,
Clang ASan, Clang UBSan and Clang static analysis. This is not actual
linked SpicaBike/GPX/storage/ride or ARM cross-build evidence. Full make check
NOT RUN (private repo unavailable over host DNS); Actions skipped (quota).
Physical GT-I5700/microSD power loss and install/recovery stay MANUAL.
WP-1-02 remains PARTIAL; next: verified linked host suites.

Writer close durability uncertainty (2026-10-30):
An acquired writable SRL1 journal whose close() reports an error is now
classified DURABILITY_UNKNOWN rather than an ordinary mapped IO error.
The descriptor is consumed exactly once; no blind close retry is attempted.
The recorder reports terminal IO with the underlying UNKNOWN storage status.
A deterministic GNU --wrap=close regression simulates EIO after the real
close for both checkpointed and pending journal writes; it checks the
consumed descriptor and a subsequent read-only scan. The existing recorder
close-failure fixture also asserts the propagated UNKNOWN status.
Actually executed: isolated two-case C99/POSIX close-contract harness,
strict GCC and Clang, Clang ASan, Clang UBSan and Clang static analysis PASS;
the old mapping failed the new assertion. This is an extracted entrypoint
contract, NOT an execution of the changed in-repository storage/recorder
fixtures, linked GPX/storage/ride integration, root make check or ARM
cross-build (complete private checkout unavailable due to host DNS).
GitHub Actions intentionally skipped (quota); physical GT-I5700/microSD
power-loss and installation/recovery evidence stays MANUAL. WP-1-02 remains
PARTIAL; next: run linked host tests on a verified complete source snapshot.

Resume failure cleanup-close uncertainty (2026-10-30):
After an acquired writer rejects a changed journal snapshot, failure to
close that descriptor now overrides the earlier BUSY/IO reason with
DURABILITY_UNKNOWN. The close has consumed its descriptor and the recorder
is one-shot; callers must inspect rather than retry the old journal. The
existing real-source resume snapshot race fixture now injects a deterministic
close EIO after its GPX point mutation and checks the uncertain result,
while retaining the normal BUSY test. The in-repository linked fixture has
NOT RUN (complete private checkout unavailable to this container). A small
POSIX GNU-linker close-wrapper contract ran on GCC, Clang, Clang ASan/UBSan
and Clang static analysis: PASS. Root make check, linked recorder/storage/
GPX/ride integration and ARM cross-build remain NOT RUN; GitHub Actions
skipped (exhausted quota). Physical GT-I5700, microSD power-loss,
installation/recovery remain MANUAL. WP-1-02 stays PARTIAL.


Stale GPX pause monotonic guard (2026-10-29): a delayed non-recording event
older than the last accepted point now returns INVALID without changing
the segment break or output. A same-time pause still splits the next point.
Source-matched full GPX package test and new regression: GCC 14, Clang 17,
Clang ASan, Clang UBSan and static analysis PASS; old source failed new test.
Root make check, linked recorder/storage/ride tests, ARM cross-build NOT RUN
(host DNS prevents full private checkout). Actions skipped (quota); physical
GT-I5700/microSD power loss and install/recovery remain MANUAL.
WP-1-02 stays PARTIAL; next full trusted-source linked integration.


Clean SRL1 recovery path identity (2026-10-29):
Generic `spica_store_log_recover` now checks that a clean read-only
checksum scan still belongs to the same named single-link inode and size
initially inspected. A concurrent journal-name replacement returns BUSY
and clears `good_end`, instead of returning the old file's valid offset.
The deterministic GNU --wrap=close storage-suite test swaps two valid
journals exactly on prescan close, verifies refusal/no mutation, then
checks stable recovery of the replacement. Baseline real source reproduced
the failure. All six complete storage-package files matched their GitHub
branch blob SHAs. The real three-binary storage `make test` passed GCC 14,
Clang 17, Clang ASan and Clang UBSan; Clang static analysis of changed
source/fixture passed. Root `make check`, full record/GPX/ride integration
and ARM cross-build NOT RUN (private complete checkout unavailable over DNS).
GitHub Actions skipped (exhausted quota); GT-I5700/microSD power loss,
install/recovery remain MANUAL. WP-1-02 stays PARTIAL; next: full linked
host verification and repair of any regressions.

SRL1 post-truncation close durability (2026-10-29):
If generic explicit torn-tail recovery finishes truncation and file/directory
fsync but the writable descriptor close reports EIO, recovery now returns
DURABILITY_UNKNOWN (not a plain IO result) and clears the candidate good_end.
This avoids suggesting a safe blind retry after potentially mutated bytes.
A deterministic --wrap=close regression in the storage suite skips the clean
read-only prescan close and fails the post-truncation close. A subsequent
non-destructive scan confirms the shortened journal is readable. An isolated
POSIX fault model passed GCC/Clang, ASan, UBSan and Clang static analysis;
the old policy failed the expected regression. The checked-in storage test,
root make check, full GPX/storage/ride integration and ARM cross-build
are NOT RUN because the private complete checkout remains inaccessible
from the host (github.com DNS). GitHub Actions not invoked (quota).
Physical GT-I5700, microSD power loss, install/recovery stay MANUAL;
WP-1-02 remains PARTIAL pending full-source host verification.

GPS UTC discontinuity segment boundary (2026-10-29):
The GPX codec now inserts a segment break after a forward GPS UTC gap
strictly larger than configured `max_gap_ms` even if the monotonic sample
gap is short; the limit itself is not a break. An actual-source four-point
regression first failed on the pre-change codec and then passed with
GCC 14/Clang 17, Clang ASan/UBSan and Clang static analysis. The local
codec, headers, Makefile, golden fixture and baseline tests matched their
GitHub blob SHAs. The exact reconstructed GPX package `make test` passed
under GCC/Clang/ASan/UBSan. Root `make check`, linked record/storage/ride
tests and ARM cross-build were NOT RUN (full private checkout remains
inaccessible through host DNS); Actions intentionally not run (quota).
GT-I5700, microSD power-loss and install/recovery evidence remains MANUAL.
WP-1-02 stays PARTIAL; next: complete-source cross-module host tests.


GPX invalid-argument output-length guard (2026-10-29):
The GPX header/footer and point encoder now clear non-NULL *written before
any invalid-argument return, preventing a previous fragment length from
masquerading as current output. A nine-scenario deterministic real-codec
regression was added to test_gpx.c; a separate local harness first reproduced
the old stale-length failure, then passed against the exact GitHub-blob-
matched codec source on GCC and Clang, with Clang ASan, UBSan and static
analysis (PASS). The local harness used equivalent reduced service type
declarations, not the complete repository checkout. In-repository make test,
root make check, linked GPX/record/storage/ride tests and ARM cross-build
were NOT RUN (container has no access to private checkout). GitHub Actions
not used (quota). Physical GT-I5700, microSD power-loss and installation/
recovery remain MANUAL. WP-1-02 stays PARTIAL; next: linked host tests.

GPX Makefile incomplete-test artifact cleanup (2026-10-29):
The GPX package now installs its EXIT cleanup trap before compilation
and retains the same shell for compilation and test execution.
A compiler that writes a partial test binary and exits with an error
cannot leave that binary behind. A deterministic 4-case mock compiler
fixture is registered in root make check: success, failure before output,
failure after creating output, and test runtime failure.
Actually executed: bash -n PASS; unmodified main Makefile failed
the new partial-output case as expected, corrected exact Makefile
passed 4/4 mock cases. These checks did NOT compile GPX C source.
Root make check, complete linked GPX/storage/ride/record tests, ARM
cross-build NOT RUN (full private checkout unavailable due to DNS).
GitHub Actions deliberately not run (quota). Physical GT-I5700,
microSD power-loss and install/recovery tests remain MANUAL.
WP-1-02 remains PARTIAL; next: trusted full-source host verification.


Offline synthetic Git isolation (2026-10-29): the transferred source
archive may contain `.gitattributes` that invokes an external clean filter
from host-global Git configuration during `git add` or `git status`.
Host `init.templateDir` can also install executable commit hooks. The
offline verifier now strips inherited global/system and command-injected Git
configuration, uses a private empty template and disables hooks while
rehydrating its synthetic Git snapshot. This isolation is retained by the
nested source-fingerprint verifier. Added a handoff fixture with hostile
global filter, template hook and command-injected filter.
Actually executed: a real local Git two-path reproduction showed both an
external filter and template hook executing with the old Git invocation,
and neither executing under the hardened invocation (PASS).
The new full in-repository handoff fixture, linked recorder tests and root
`make check` were NOT RUN: complete private checkout remains unavailable to
this isolated host (GitHub DNS/network). Cross-build NOT RUN, Actions skipped
(quota), physical GT-I5700/microSD power-loss and install/recovery MANUAL.
WP-1-02 remains PARTIAL; next: complete-source linked host checks and fixes.

Generic recovery stale-offset guard (2026-10-29):
`spica_store_log_recover` now clears a supplied `good_end` before validating
its directory/name, matching the fail-closed scan contract. A stale positive
verified offset can no longer survive INVALID; MISSING still clears the
value, NULL output remains INVALID. Added five focused in-repository
assertions to the real storage suite (not run on complete checkout).
Actually executed: isolated four-case C99 entry-contract regression with
GCC, Clang, Clang ASan, Clang UBSan and Clang static analysis (PASS);
previous entry order reproduced its stale-output failure. This harness
models only the validation entry path, NOT a linked storage test.
Complete `make check`, linked GPX/storage/SpicaBike integration and ARM
cross-build remain NOT RUN because the private checkout is inaccessible
from the test container (GitHub DNS/network); Actions not used (quota).
GT-I5700, microSD power-loss and installation/recovery stay MANUAL.
WP-1-02 remains PARTIAL; next: full-source linked host checks and fixes.

Scan output stale-evidence guard (2026-10-29): `spica_store_log_scan`
now clears its caller-provided verified-prefix offset and record count before
path validation and open. A missing, invalid, symlink or FIFO path can no
longer leave positive counters from a prior scan. The old bug was reproduced by a
standalone test on the GitHub-blob-matched baseline. After modification,
the complete actual storage `make test` package (three binaries, including
the in-repository new regression) was reconstructed from exact GitHub blob
SHA matches and passed with GCC 14 and Clang 17. The standalone test and
the actual `test_storage.c` also passed Clang ASan/UBSan; Clang static
analysis passed. Full ROOT `make check`, linked GPX/ride integration and
ARM cross-build were NOT RUN (full private checkout still unavailable). GitHub
Actions were not invoked (quota). Physical GT-I5700, microSD sudden-power-loss
and installation/recovery remain MANUAL; WP-1-02 remains PARTIAL.

Storage checkpoint terminal-fault guard (2026-10-29): the generic
SRL1 writer now latches `log.failed` when either file or directory fsync
fails, refusing further append/checkpoint on that open handle. The existing
GNU/Linux close-fault fixture also injects file/directory fsync EIO and
checks rejection without additional bytes; its linker flags include
`--wrap=fsync`. An isolated POSIX policy harness passed GCC/Clang C99,
Clang ASan/UBSan and Clang static analysis. The actual in-repository linked
storage test, root `make check`, GPX/ride integration and ARM build are NOT
RUN (private full checkout unavailable from host DNS). GitHub Actions
intentionally skipped (quota). GT-I5700, microSD power-loss, install and
recovery remain MANUAL. WP-1-02 stays PARTIAL; next run full-source linked
tests and repair regressions.

SRL1 read-only scan close-fault subpackage (2026-10-29): a verified
torn tail is not actionable if the scanning descriptor reports close EIO.
The generic storage scan now maps close errors after either a clean scan or
a TORN_TAIL prefix into an IO result and clears the candidate end/count.
Consequently the owner-authorized generic recovery refuses to truncate a
journal after an uncertain prescan. Added an actual-source GNU/Linux
--wrap=close regression for clean/torn scans, no-truncate recovery and
subsequent fault-free inspection; wired it into storage make test. Extended
the storage Makefile's existing fail-fast/cleanup mock to three compiled
tests and seven failure/success scenarios. The exact branch Makefile plus
the mock fixture passed bash -n and 7/7 scenarios on the host; those mocks
do not compile C. Full linked storage and GPX tests, root make check and
ARM cross-build remain NOT RUN because complete private checkout cannot
be accessed from the execution host (GitHub DNS). Actions not requested
(quota). Physical GT-I5700, microSD power-loss, flashing, install and
recovery remain MANUAL. WP-1-02 stays PARTIAL; next run/fix real linked
source suites on a complete checkout.


Recorder close-failure latch (2026-10-29): a failed journal
close now sets `recorder.failed` even after the storage layer invalidates
the descriptor, instead of leaving a nonterminal-looking recorder. A new
temporary-file EBADF host regression checks the terminal fault and one-shot
close. Isolated C99/POSIX extracted-code checks passed GCC, Clang, ASan,
UBSan and Clang analysis; the exact in-repo test, root make check, linked
record/ride/storage suites and ARM cross-build were NOT RUN (private checkout
not accessible locally). Actions skipped (quota); GT-I5700/microSD
durability/install/recovery remain MANUAL. WP-1-02 stays PARTIAL; next:
run linked host tests with a complete trusted-source checkout.

Record host test-runner runtime failure regression (2026-10-29):
the existing Makefile cleanup fixture now checks fail-fast execution
when mock integration/record test binaries themselves fail, not only when
compilers fail. Nine controlled success/failure scenarios verify expected
execution counts, nonzero failure exit and removal of generated artifacts.
Bash -n and 9/9 scenarios passed on a locally reconstructed representative
Makefile; the actual GitHub Makefile was inspected for matching 2/23
compile/run recipes and fail-fast/cleanup controls. This is mock-runner
evidence only: the newly committed fixture was NOT executed with the
real repository Makefile, and no linked C suite, root make check or ARM
cross-build ran (private checkout not accessible in test container).
GitHub Actions deliberately not used (quota); GT-I5700/microSD power-loss,
flashing/installation and recovery remain MANUAL. WP-1-02 stays PARTIAL;
next priority: verified full-source host tests and fixes.

Storage host-test result integrity (2026-10-29): the Gate 0B
storage `make test` target now builds and executes both test binaries in
one fail-fast shell with EXIT cleanup. Previously a failed first binary
could be masked by the passing second binary; an earlier compiler failure
could leave partial generated binaries. Five deterministic mock-compiler
and mock-test scenarios on the exact changed Makefile passed locally:
success, first/second compilation failure and first/second test failure.
The unchanged baseline reproduced a false-positive exit and leaked output.
The new regression is wired into root `make check`, but complete-source
storage/GPX/SpicaBike C tests and ARM cross-build were NOT RUN because the
private checkout is unreachable from the isolated host. GitHub Actions
skipped (quota); physical GT-I5700, microSD power-loss, install/recovery
remain MANUAL. WP-1-02 stays PARTIAL; next: run/fix linked real-source
host suites from an accessible full checkout.

Generic SRL1 writer-name identity subpackage (2026-10-29): writable
journal reopen now verifies its opened single-link inode matches the
caller-relative filename before and after the locked checksum scan. A
hardlink alias or name swapped mid-read is rejected instead of exposing a
writer for an unexpected inode. The storage package adds a deterministic
GNU/Linux wrapped-read swap fixture and hardlink cases. An independent five-case POSIX predicate harness extracted from this
guard passed strict GCC/Clang C99, Clang ASan/UBSan and static analysis.
The checked-in fixture, full host integration, make check and ARM
cross-build remain NOT RUN because a complete
private checkout is unavailable in the isolated container (github.com
DNS). GitHub Actions omitted (quota); physical GT-I5700/microSD and
install/recovery evidence remains MANUAL. WP-1-02 stays PARTIAL.

Generic SRL1 writer lock-before-scan (2026-10-29):
`spica_store_log_open` and `spica_store_log_open_existing` now obtain a
nonblocking exclusive advisory lock on the opened regular-file fd before
checksum scanning. Contending cooperating writers receive BUSY, including
when the current writer has an incomplete tail; lock remains until close.
The GPX resume owner preserves its single-use-on-lock-conflict policy.
Two storage host regressions (clean and torn active journal) are checked in.
An independent POSIX locking fixture passed strict GCC, Clang, Clang ASan,
Clang UBSan and Clang static analysis; this is NOT a linked in-repository
test. The new storage/record test binaries, full make check and ARM build
were NOT RUN (private checkout inaccessible to container). GitHub Actions
skipped due to quota; GT-I5700/microSD/power-loss/install evidence MANUAL.
WP-1-02 remains PARTIAL; next: run the linked tests on trusted sources.

Offline source-archive explicit-root guard (2026-10-29): the bounded
host validator now rejects valid gzip/TAR containers lacking the explicit
`SpicaOS/` directory entry, including empty archives and child-only trees.
A genuine `git archive --prefix=SpicaOS/` still passes. Four deterministic
Python fixtures ran against the main-blob-verified actual validator locally:
two new failures reproduced on the previous code, four tests PASS after
fixing it. The test is registered under root `make check`; full project
`make check`, linked recorder/ride/GPX/storage checks and ARM cross-build
NOT RUN because full private checkout remains unavailable from the test
host. Actions skipped (quota), physical GT-I5700/microSD and installation
remain MANUAL. WP-1-02 stays PARTIAL; next: complete-source linked tests.

Ride-owner rejected-fix checkpoint bridge (2026-10-29): the ride metrics
engine rejects invalid GPS fixes before the GPX recorder receives them, so
the recorder's earlier invalid-fix checkpoint policy could not fire in the
actual owning flow. An invalid fix now supplies its monotonic tick to the
recorder through a NULL (unrecordable) point while the ride was recording.
This can checkpoint earlier accepted pending G1P records at the deadline
without appending the bad sample or moving the accepted anchor. Sync failure
is terminal IO, not a benign INVALID. Stub-owner and real linked integration
regressions (normal, pre-deadline, clean and fsync-fault) are checked in;
they have NOT RUN on full project sources (private checkout unavailable from
container). Full make check and ARM cross-build NOT RUN; GitHub Actions skipped
(quota); physical GT-I5700/microSD durability and installation remain MANUAL.
WP-1-02 remains PARTIAL; next run actual linked tests and repair regressions.

Invalid-fix durability checkpoint (2026-10-29): a current invalid in-recording
GPS sample now provides the same opportunity as a GPX-throttled sample to
checkpoint earlier accepted G1P journal records at the configured deadline.
The rejected fix does not append a point or advance the codec anchor; a
successful checkpoint preserves INVALID and an fsync fault reports terminal
IO. Two real-source C regression cases (deadline and fault) are checked in,
but NOT RUN on a complete repository checkout (container cannot resolve
private GitHub). A six-case isolated policy reproduction passed GCC/Clang,
Clang ASan/UBSan and Clang static analysis; the old predicate failed.
Root `make check`, linked record/ride/GPX/storage integration, ARM cross-build
NOT RUN. GitHub Actions skipped (quota); physical GT-I5700/microSD durability
and install/recovery remain MANUAL. WP-1-02 remains PARTIAL until the real
linked integration and root checks are executed.

Stale non-recording clock guard (2026-10-29): A pause/non-recording
GPX call whose monotonic timestamp lies after the last checkpoint but before
the last accepted point previously returned AGAIN and set segment_break,
creating a spurious segment on the next point. The recorder now rejects
this with INVALID before copying/altering codec state; a same-time or newer
pause retains its original behavior. A real-source regression was added to
`test_record.c` (NOT RUN on a complete checkout). A separate five-case
minimal C99 predicate reproduction passed GCC, Clang, Clang ASan/UBSan and
Clang static analysis; this is an isolated model, NOT linked GPX/storage
integration evidence. Full make check and ARM cross-build remain NOT RUN
(private repository not reachable from container); Actions skipped (quota),
GT-I5700/microSD power-loss and installation/recovery remain MANUAL.
WP-1-02 stays PARTIAL; next: complete-source host linked tests.

Filtered-fix pending-checkpoint policy (2026-10-29): the C recorder now uses
an in-recording GPS fix filtered by GPX sampling as a chance to checkpoint
earlier unsynced G1P journal records when the interval is due. No filtered
point is appended; no accepted-point clock is advanced; no repeated fsync
occurs without pending records. Checkpoint faults propagate IO and latch
FAILED. Two deterministic real-source recorder regressions were committed,
but **NOT RUN** against the complete checkout (GitHub DNS unavailable to
the container). An isolated five-check C99 policy model PASS under GCC,
Clang sanitizer and static checks; it does **not** prove linked-module
integration. Full `make check`, linked recorder/storage/SpicaBike tests,
ARM cross-build NOT RUN; Actions skipped (exhausted quota). GT-I5700,
microSD power-loss and recovery/installation remain MANUAL.
WP-1-02 stays PARTIAL; next agent scope is complete-source linked integration
and repair of any regressions.

GPX codec alias-safe in-place reset (2026-10-29): `spica_gpx_init()` now
snapshots an already validated configuration before clearing the writer, so
calling it with `&writer->config` retains the sampling/gap/speed limits
instead of silently replacing them with zeros. A deterministic test first
failed on the exact pre-fix GitHub blob and then passed on the fixed code.
The real checked-in GPX codec suite passed GCC and Clang strict C99,
Clang AddressSanitizer, UndefinedBehaviorSanitizer and Clang static analysis
on a Git-blob-verified six-file host subset. This is GPX codec host evidence
ONLY; full repository `make check`, linked recorder/storage integration and
ARM cross-build remain NOT RUN (no private full checkout due to DNS).
GitHub Actions intentionally not run (quota). Physical GT-I5700/microSD
power-loss, installation and recovery evidence remains MANUAL.
WP-1-02 remains PARTIAL; next agent scope: complete linked recorder suites.



Verified linked recorder-probe host subpackage (2026-10-28):
the *actual* GitHub-main `spica_record_probe.c` and
`spica_storage.c` were compiled and linked with the two checked-in
probe tests on an exact Git-blob-SHA-verified partial checkout.
GCC and Clang strict C99 each passed both tests; Clang ASan and
UBSan each passed both tests, and static analysis passed.
No shims or substitute project headers were used. This is a genuine
two-module linked host result, not full repository integration.
The remaining recorder/GPX/ride/SpicaBike linked suites, root
`make check`, and ARM cross-build are NOT RUN because the full
private checkout remains unavailable to the isolated host.
GitHub Actions skipped (quota). GT-I5700/microSD power-loss,
installation, flash and recovery evidence remain MANUAL.
WP-1-02 remains PARTIAL; next run should extend real linked
host verification to the other modules and fix any failures.


Canonical TAR EOF guard (2026-10-28, WP-1-02): the offline source validator now streams TAR in 512-byte blocks, requires the second 512-byte all-zero end marker, and rejects nonzero decompressed padding rather than merely draining it. Four deterministic archive fixtures cover absent end markers and hidden bytes inside/beyond standard padding. A seven-case isolated real gzip/tarfile host harness passed and reproduced old false acceptance; the newly committed in-repository tests and complete checkout make check were NOT RUN because the private repository remains inaccessible to the host. GitHub Actions omitted (quota), ARM and GT-I5700/microSD evidence remain NOT RUN/MANUAL. WP-1-02 remains PARTIAL; priority next: full linked real-source host integration.

Host source-bundle gzip completion (2026-10-28): archive layout validation now
reads the bounded gzip stream through EOF even when TAR iteration stops at
its end marker. This checks the gzip footer/CRC and rejects excessive hidden
post-TAR padding. Four deterministic regressions cover corrupt/truncated
gzip footers, oversized trailing padding and valid small padding. On a
partial host checkout, exact GitHub-blob-matched validator/test files passed
19/19 Python tests (stream/path/resource fixtures). The unmodified
validator failed three of the new cases.
The complete checkout `make check`, linked GPX/storage/SpicaBike integration
and ARM cross-build remain NOT RUN (private GitHub checkout unavailable from
host DNS); Actions intentionally skipped (quota), and physical evidence is
MANUAL. WP-1-02 remains PARTIAL; next: full-source host integration.

Offline source-archive file-kind guard (2026-10-28, WP-1-02):
the host validator now uses O_NONBLOCK | O_NOFOLLOW and checks fstat
S_ISREG on the same descriptor used for compressed-size preflight and
gzip/tar parsing. A FIFO without a writer previously hung during open;
a final-component symlink previously passed validation. Both cases are
covered by new deterministic in-repository tests. On a local partial
checkout assembled from GitHub-blob-matched validator and existing test
files, 18/18 host Python tests passed (including two new scenarios);
Python syntax compilation passed. This is only archive-parser evidence,
NOT complete checkout make check, linked GPX/storage/SpicaBike tests or
ARM cross-build. The full private checkout remains unavailable to the
execution host (GitHub DNS). Actions intentionally omitted (quota).
Physical GT-I5700/microSD power-loss, installation and recovery remain
MANUAL. WP-1-02 stays PARTIAL; next: complete-source host integration
and regression repair.

Offline source-archive input consistency (2026-10-28, WP-1-02):
the host bundle validator opens the gzip archive exactly once and uses
fstat on that same descriptor before streaming decompression. The old
stat(path) followed by gzip.open(path) could check one file but parse a
replacement inode; a deterministic pathname-swap fixture now covers this
boundary and is wired into root make check. An isolated host copy of the
validator logic and 15 existing archive path/stream/resource fixtures plus
the new swap case passed 16/16; the original two-open implementation failed
the new swap case as expected. These checks did NOT execute the complete
in-repository checkout or linked GPX/storage/SpicaBike integration.
Fresh-checkout make check and ARM cross-build remain NOT RUN because this
host cannot resolve the private GitHub checkout. Actions omitted (quota).
GT-I5700, microSD sudden power loss, installation and recovery are MANUAL.
WP-1-02 remains PARTIAL; next is full-source linked host integration.

Offline source archive pathname bounds (2026-10-28): the host-only
WP-1-02 bundle validator now rejects member paths above 4096 UTF-8
bytes or 128 path components before its parent-chain checks.
This prevents PAX-supplied long/deep names from causing pathological
validation cost; no target device paths or filesystem assumptions changed.
Five deterministic tar/PAX cases are wired into root make check.
On an isolated host subset, exact GitHub blob-matched validator and
existing resource/stream fixtures plus the new cases passed 15/15;
the three new rejection cases failed against pre-change code.
Full checkout make check, linked GPX/storage/SpicaBike tests and ARM
cross-build were NOT RUN (github.com remains unreachable from this host).
GitHub Actions deliberately omitted (quota). GT-I5700, microSD power
loss and install/recovery remain MANUAL. WP-1-02 remains PARTIAL;
next: full trusted-source host integration and regression repair.

Host exporter post-link journal revalidation (2026-10-28): the Python GPX
export path now rechecks the source snapshot after *both* output directory
fsyncs. If a concurrent append/replacement invalidates the journal after
linking its GPX, the result is PublicationUncertain, not confirmed success.
Pending evidence survives when this is detected at the first sync; no
automatic retry is authorized. Two deterministic checked-in fault fixtures
cover both boundaries. A separate four-case POSIX reproduction PASS (not the
full checked-in suite). Full make check, ARM and physical GT-I5700/microSD
evidence remain NOT RUN/MANUAL due to private checkout DNS restrictions;
GitHub Actions omitted (quota). WP stays PARTIAL; next: trusted full-source
host integration and regression repair.

C GPX/ride-summary output hardlink-count guard (2026-10-28, WP-1-02):
Both C no-clobber publishers now verify that the visible destination has two
links after its first directory fsync and exactly one after pending-name
removal and final directory fsync. A competing hardlink creation at either
boundary is DURABILITY_UNKNOWN rather than false success; staging evidence
is preserved if detection precedes unlink. GNU/Linux wrapped-fsync fixtures
for GPX and summary cover both boundaries. Executed: an isolated four-case
POSIX hardlink/identity harness on GCC/Clang C99, Clang ASan/UBSan and
Clang analysis (PASS); the checked-in linked fixtures and full make check
are NOT RUN because the execution host cannot fetch the private checkout.
Actions skipped (quota); ARM and physical GT-I5700/microSD evidence remain
separate MANUAL. WP-1-02 stays PARTIAL; next is full-source host checks.

Host GPX hardlink-count publication guard (2026-10-28, WP-1-02):
The Python no-clobber exporter now requires exactly two links to the
published inode before removing its own staging name and exactly one after
the final directory fsync. An unexpected external hardlink at either sync
boundary returns PublicationUncertain rather than success; a pre-cleanup
fault retains pending evidence. Two deterministic directory-fsync injection
regressions are checked into tests/test_gpx_journal_pending_swap.py.
Host verification: a two-boundary POSIX reproduction showed the old
false-success behavior. The exact extracted publisher functions were matched
to the GitHub text fragment by length and FNV32, and passed 3/3 host cases
(normal publish, extra link at first and at second directory fsync) plus
Python syntax compilation. The full checked-in suite and make check remain
NOT RUN: GitHub DNS is unavailable to the host container. No ARM cross-build or physical
GT-I5700/microSD power-loss evidence; GitHub Actions omitted (quota).
WP-1-02 remains PARTIAL; the next priority is complete-source host tests.


Post-link ride-summary GPX-source revalidation (2026-10-28, WP-1-02):
the sidecar writer now rechecks the original GPX source descriptor and its
caller-relative filename after each directory fsync once the sidecar link
exists. Same-inode append, replacement or disappeared GPX between the last
pre-link source check and publication can no longer yield a successful
summary tied to stale ride metadata. Such cases report
SPICA_STORE_DURABILITY_UNKNOWN, retaining pending evidence if still present;
no automatic summary retry or source repair occurs. The existing GNU/Linux
wrapped-fsync suite adds three source-change cases alongside its five
destination/pending cases. Executed in this run: a five-state standalone
POSIX source-snapshot harness using the same stat predicate: strict GCC
and Clang C99, Clang ASan/UBSan and Clang static analysis PASS.
The new checked-in linked fixture, complete source integration, root
make check and ARM cross-build remain NOT RUN: the execution container
cannot resolve github.com to fetch the private checkout. GitHub Actions
omitted (quota). Physical GT-I5700, microSD power-loss, install and
recovery remain MANUAL. WP-1-02 stays PARTIAL; next is full trusted-source
host integration and regression repair.


Post-link GPX ride-summary publication verification (2026-10-28, WP-1-02):
the C sidecar publisher now checks the published summary's inode, size and
mtime after both directory syncs, and checks that the fsynced pending filename
still names the original two-link inode before unlinking it. Destination
modification, replacement, disappearance or foreign pending-name swaps return
SPICA_STORE_DURABILITY_UNKNOWN instead of false success; foreign names and
available pending evidence are retained for inspection. Four deterministic
GNU/Linux linker-wrapped fsync regression scenarios and a clean-success case
are checked into the record package. Executed here: exact GitHub-blob-matched
modified C publisher and checked-in C regression fixture together on host,
with minimal substitute type declarations and an errno adapter (not the full
dependency graph): 5/5 PASS GCC/Clang strict C99, ASan, UBSan, Clang static
analysis. The exact unmodified main publisher failed the new regression as
expected (exit 134). A separate five-case POSIX policy harness also passed.
The complete checkout record integration, root make check and ARM cross-build
remain NOT RUN (private checkout cannot be fetched: github.com DNS).
GitHub Actions skipped (quota). GT-I5700/microSD power-loss and
install/recovery remain MANUAL; WP-1-02 remains PARTIAL, with full trusted
source integration next.


Late-close GPX publication metadata (2026-10-28): a previously successful
hard-link and directory sync could populate the caller's source/ride metadata,
then a staged/source descriptor close failure changed the return code to
DURABILITY_UNKNOWN without clearing that metadata. All non-OK publisher
returns now clear the result info, while SPICA_STORE_OK preserves it. The
in-repository post-link close regression checks both close faults, an ordinary
successful publication, and pre/post-link failures. Executed in this run:
4/4 scenarios in a standalone C99 finalization-policy harness with GCC,
Clang, Clang ASan, UBSan and Clang static analysis (PASS). That is NOT
execution of the changed real publisher or its checked-in tests. Root
make check, linked record/storage/ride integration and ARM cross-build remain
NOT RUN (private GitHub DNS inaccessible to this host). GitHub Actions skipped
(quota). GT-I5700/microSD power-loss and install/recovery remain MANUAL.
WP-1-02 stays PARTIAL pending trusted complete-source host verification.


Post-link GPX pending-name ownership guard (2026-10-28):
The C99/POSIX GPX publisher now rechecks the still-open staged inode and its
pending pathname after the first directory fsync, before unlinking staging.
A disappeared, symlink-replaced or foreign-regular-file pending name returns
SPICA_STORE_DURABILITY_UNKNOWN; the already-linked GPX is left for inspection
and foreign pending entries are never deliberately removed. Exact dev/inode,
regular-file, size/mtime and expected two-link count are required. A GNU/Linux
--wrap=fsync in-repository fixture now injects both symlink and regular-file
pending replacements after the output link; the preceding code would delete
those foreign entries and report success. The checked-in fixture and full
make check were NOT RUN: the private checkout remains unavailable in the host
container (github.com DNS failure). A separately compiled five-scenario
POSIX predicate/ownership harness passed GCC, Clang, Clang ASan, UBSan and
Clang static analysis; this is isolated host-policy evidence, NOT a linked
SpicaBike/GPX/storage integration test or cross-build. GitHub Actions skipped
(quota). There is still an unavoidable final check/unlink race in an untrusted
writable directory; callers must supply a controlled directory. GT-I5700,
microSD power-loss and install/recovery evidence remain MANUAL. WP-1-02
remains PARTIAL; next: actual linked host suites on a trusted complete
checkout, regression repairs and DoD reassessment.

C GPX publisher post-link destination validation (2026-10-28):
The target-neutral C99/POSIX publisher now checks the destination's regular-file
identity, size and mtime after BOTH directory fsync boundaries, before returning
SPICA_STORE_OK. A disappeared, replaced or appended output instead returns
SPICA_STORE_DURABILITY_UNKNOWN without treating publication as safe to retry.
An altered destination detected before pending-name cleanup retains the owned
pending inode; a late change after cleanup cannot restore that name.
Three GNU/Linux directory-fsync fault-injection cases are checked into the
publisher test, wired through its Makefile. These checked-in tests and full
make check were NOT RUN (private checkout cannot be obtained on the isolated
host due to GitHub DNS). The extracted stat predicate passed a separate
four-case POSIX guard harness with GCC, Clang, ASan, UBSan and Clang analysis;
this is NOT full linked C integration. No ARM or physical GT-I5700/microSD
power-loss evidence is claimed; Actions intentionally skipped (quota).
WP-1-02 remains PARTIAL; next is full trusted-source host suites, regression
fixes and reassessment. This check does not lock an untrusted writable directory.

Post-link GPX destination snapshot (2026-10-28): host `publish_new`
now checks the published destination's regular-file identity, size and mtime
both before removing the owned staging name and after its final directory
sync. An in-place append, destination replacement or disappeared GPX name
after the link raises `PublicationUncertain` instead of reporting success;
before cleanup the staged inode is retained as inspection evidence and a
foreign destination is never removed. Three deterministic first/second
directory-fsync fault cases were added to the checked-in Python tests.
An isolated POSIX Python reproduction of the publication function passed
4/4 scenarios; the prior function returned false success in all three
injected races. The new checked-in suite and root `make check` were NOT
run because this execution host cannot resolve github.com to obtain the
complete private checkout. Linked C GPX/storage/SpicaBike and ARM cross-build
NOT RUN; GitHub Actions intentionally skipped (quota). GT-I5700, microSD
power-loss and install/recovery evidence remain MANUAL. This guard is not
an atomic guarantee against an adversarial concurrent writer. WP-1-02
remains PARTIAL; next: complete real-source host test/integration and fixes.

Post-link host exporter staging-name outcome (2026-10-28): after the
no-clobber GPX link is visible, disappearance or foreign replacement of the
staging pathname no longer counts as clean success. The exporter reports
PublicationUncertain and does not unlink foreign entries; callers must
inspect output and pending evidence before retry. Two in-repository POSIX
fault-injection regressions were added. The exact branch-blob-matched checked-in
test file passed 17/17 tests against the real modified publication functions
extracted from the branch, with a small import/error compatibility wrapper.
Python syntax checks passed. A standalone four-case POSIX policy model passed,
and the old policy reproduced two false-success outcomes. These isolated host
runs do NOT establish a full-source/linked integration test. Full `make check`,
linked C GPX/storage/SpicaBike integration and ARM cross-build remain NOT RUN
(private GitHub DNS unavailable); GitHub Actions omitted (quota); physical
GT-I5700, microSD power-loss and install/recovery remain MANUAL.
WP-1-02 stays PARTIAL; next: complete trusted-source host test execution.

Host canonical-grammar test alignment (2026-10-28): a separate
CLI regression suite retained three obsolete expected-success cases from
before PR #129 (signed-zero longitude and two illegal elevation forms).
That suite is wired into make check, so these assertions would fail against
the now-stricter exporter. Its writer-compatible boundary matrix now
checks nine rejected and five accepted checksum-valid G1P spellings, with
no journal edits or failed-export output files. A standalone extraction
of current POINT and _writer_decimal passed all 14 expectations, but
the actual checked-in suite and complete-repository make check have NOT
RUN: private GitHub checkout is inaccessible to the execution host
(DNS/network). Actions intentionally skipped (quota); ARM cross-build,
physical GT-I5700/microSD durability and install/recovery remain unverified
or MANUAL. WP-1-02 remains PARTIAL; next run trusted linked host suites.

Host GPX exporter/C probe numeric agreement (2026-10-28): the Python
`scripts/gpx_journal.py` exporter used to accept checksum-valid G1P values
that the C read-only probe refused: signed-zero coordinates, redundant
elevation leading zeros/negative zero, and elevation beyond the writer's
rounded endpoints. The exporter now checks bounded integer-scaled values
after lexical parsing, without host-dependent float comparisons. Eight
rejected and six accepted writer-grammar cases were added to the checked-in
host CLI fixtures, for completed and explicit tail-recovery paths. These
checked-in tests were NOT RUN on the complete private checkout (github.com
DNS failure). An isolated Python reproduction of the token grammar passed
5 valid and 7 invalid cases and Python syntax compilation, reproducing
seven old false acceptances; this is not the linked project suite. Root
make check, record-package integration and ARM cross-build NOT RUN; Actions
deliberately omitted (quota), GT-I5700/microSD/power-loss/install evidence
MANUAL. WP-1-02 remains PARTIAL; next: full trusted-source host tests,
regression fixes, and reassessment.



Canonical GPX coordinate replay (2026-10-28): the read-only G1P probe
now rejects signed zero (-0.0000000) for either coordinate. The GPX
writer rounds to seven decimal places before applying the sign and
cannot produce that spelling; legal near-zero negatives and geographic
endpoints remain valid. Eight deterministic checksum-correct in-repo
cases were added to test_probe.c (five accepted, three rejected);
these committed tests are NOT RUN on a full checkout (github.com DNS).
An isolated extract of the actual coordinate parser and its token
helpers reproduced predecessor acceptance, then passed strict GCC/Clang,
Clang ASan, UBSan and static analysis with the new guard. This is NOT
linked GPX/storage/SpicaBike integration. Full make check and ARM
cross-build NOT RUN. GitHub Actions skipped (quota); GT-I5700/microSD
power-loss/install/recovery remain MANUAL. WP-1-02 stays PARTIAL; next
agent work is trusted complete-source host integration and regression fixes.


Inner SRL1 pre-acquisition consensus (2026-10-28): both GPX recorder
entrypoints now reject an apparently idle object if the underlying journal
still retains a borrowed dirfd or has a failed storage latch. No new file
is created and an existing journal is not reopened/checkpointed in these
states. Added deterministic in-repository begin/resume regressions; those
committed fixtures have NOT RUN without a complete private checkout.
A separate six-case host C99 predicate model reproduced two predecessor
false acceptances and passed GCC, Clang, ASan, UBSan and Clang static
analysis; this is not linked-project evidence. Both modified recorder entrypoint C modules were then reproduced byte-exactly
from GitHub (blob SHA matched) and executed with contract-compatible mocked
storage/codec/probe adapters and real POSIX fd/fsync operations: four rejected
inner-state cases and two healthy smoke cases PASS under strict GCC and Clang,
Clang ASan, UBSan and static analysis. This real-module isolated harness is
NOT full project-linked integration; checked-in suites remain NOT RUN. Root make check, real
record integration and ARM cross-build remain NOT RUN (GitHub DNS).
Actions skipped (quota); GT-I5700, microSD/power-loss and install/recovery
evidence remain MANUAL. WP-1-02 is PARTIAL.

Failed continuation consumes an acquired recorder (2026-10-28):
`spica_record_resume` now sets the single-use flag immediately after a
successful open of an existing journal, not only after returning success.
An exclusive-lock refusal, a changed semantic snapshot, or an initial
checkpoint failure can close the temporary handle without making the same
object safe to reuse. Pre-acquisition probe/validation failures remain
non-consuming. In-repository host regressions cover lock contention,
snapshot change and explicit reinitialization; these committed suites were
NOT RUN because the full private checkout cannot be fetched (GitHub DNS).
The byte-verified actual resume C module passed isolated GCC/Clang C99,
Clang ASan, UBSan and Clang static analysis with contract-equivalent
storage/probe mocks and real POSIX file/lock syscalls; its predecessor
was reproduced and verified in the same harness. Root `make check`, full
linked GPX/storage/SpicaBike tests, ARM cross-build and physical GT-I5700/
microSD checks remain NOT RUN; physical durability, install and recovery
remain MANUAL. GitHub Actions omitted (quota). WP-1-02 is PARTIAL; next:
run the complete trusted-source host suites and repair any regressions.

Recorder instance single-use (2026-10-28): both fresh begin and clean
resume now retain a consumed-object flag after journal acquisition.
Closing a recorder no longer permits silent reuse of the same instance to
start another ride or re-open an unfinished one. Existing fresh-start and
resume test fixtures add rejected-reuse/no-new-file cases, including both
entrypoints after close. Byte-exact GitHub copies of both real C entrypoint
modules reproduced the two predecessor defects against host codec/storage/
probe stubs. After correction both modules passed strict GCC and Clang,
Clang ASan, UBSan and static analysis in that isolated fixture; NOT actual
linked project GPX/storage/SpicaBike integration. The checked-in tests,
root `make check` and ARM cross-build were NOT RUN (private checkout
inaccessible via github.com DNS). GitHub Actions skipped (quota), physical
GT-I5700/microSD and install/recovery MANUAL. WP-1-02 remains PARTIAL;
next: full trusted-source linked host tests.


Canonical GPX elevation replay (2026-10-28): the read-only SRL1/G1P
probe previously accepted checksummed <ele> values outside the GPX writer's
representable range, redundant leading zeros and negative zero. Probe
validation now accepts only writer-compatible tenths and bounded magnitudes
(including exact rounded -10000.0/100000.0 boundaries). A checked-in
deterministic host regression covers six valid and seven rejected values.
The isolated 15-case C99 predicate reproduction passed GCC, Clang, UBSan
and Clang static analysis; seven predecessor false acceptances reproduced.
The checked-in fixture, linked GPX/storage/SpicaBike tests, make check
and ARM cross-build remain NOT RUN without a complete private checkout
(github.com DNS unavailable). Actions intentionally skipped due to quota;
GT-I5700/microSD/power-loss/install recovery remain MANUAL. WP stays
PARTIAL; next: real-source linked integration on a trusted checkout.


Exact closed-descriptor sentinel (2026-10-28): the service-backed startup
rollback, failed-first-frame and stop policy previously treated every
negative SRL1 journal fd/dirfd as closed. Only -1 is the defined closed
sentinel; other negative values indicate inconsistent in-memory state and
must not authorize service teardown or a fresh start after FAILED. The
guard now requires both descriptors to be exactly -1 before considering
the writer released. A checked-in mock service-loop test extends the
previous positive-descriptor scenarios with six malformed-negative
scenarios (file fd and directory fd across ordinary stop, failed service
start and failed first frame). The added repository tests are NOT RUN:
the container cannot resolve the private GitHub checkout. A separate
12-case C99 contract reproduction confirmed two misses in the old
predicate and passed strict GCC/Clang, Clang ASan/UBSan and static analysis
after the change; this is NOT linked GPX/storage/SpicaBike evidence.
Full make check, linked real-source suites and ARM cross-build remain
NOT RUN. GitHub Actions skipped (quota); GT-I5700/microSD/power-loss and
install/recovery evidence remain MANUAL. WP-1-02 stays PARTIAL; next:
complete-source host integration and regression repair.

Inner SRL1 handle teardown consensus (2026-10-27): the host-backed
service loop's startup rollback, failed-first-frame path and stop gate now
treat a retained GPX journal fd or directory fd as unresolved journal
ownership even if runtime and owner are FAILED and recorder.open is false.
Previously these contradictory states could stop adapters or allow a
fresh start despite a still-owned SRL1 handle. The mocked service-loop
fixture initializes closed handles to -1 and adds six descriptor-only
startup/stop/retry scenarios (file fd and dirfd, with simulated independent
closure). No actual fd, phone storage or journal is modified by the fixture.
An isolated seven-scenario C99 predicate reproduction failed against the
old guard and passed strict GCC, Clang, Clang ASan, UBSan and Clang static
analysis. In-repository fixture, linked GPX/storage/SpicaBike tests,
root make check and ARM cross-build remain NOT RUN because private
github.com is not resolvable in the host container; Actions intentionally
skipped (quota). GT-I5700/microSD power-loss and install/recovery evidence
remain MANUAL. WP-1-02 stays PARTIAL; next: trusted full-source host tests,
fix regressions and reassess DoD.


Journal storage-handle consensus (2026-10-27): live GPX
runtime checks now include the actual SRL1 journal descriptor, caller
directory handle and storage-failed latch, not just recorder.open/finished/
failed. Active rides require valid handles; completed and interrupted
rides require both handles reset to -1. Startup, live event dispatch,
terminal transitions and read-only metrics fail closed on contradictions.
A committed mocked-owner test exercises missing/retained fd, lost dirfd
and storage failure without calling device I/O; in-repository tests were
NOT RUN without a complete private checkout. Nine isolated C99 negative
policy cases reproduced previous acceptance and passed GCC, Clang,
ASan, UBSan and Clang static analysis; this is not GPX/storage integration.
Full make check, linked host recorder tests and ARM cross-build remain
NOT RUN. GT-I5700/microSD power-loss and install/recovery are MANUAL.
Actions skipped due to exhausted quota. WP-1-02 remains PARTIAL; next:
run/fix real-source host integration, then reassess DoD.

Live GPX recorder lifecycle fail-closed (2026-10-27): a RECORDING
runtime with ACTIVE ownership could still dispatch tick/fix/pause/resume/
stop/interrupt to a closed, already finalized or failed recorder, despite
the dashboard snapshot rejecting those same states. The runtime now checks
writer lifecycle before dispatch, after delegated operations, and after
successful startup. Terminal COMPLETE and INTERRUPTED also require a
closed writer with the appropriate finalization flag. Contradictions
latch FAILED/IO and forbid repeat dispatch; a pre-dispatch mismatch reports
DURABILITY_UNKNOWN and does not mutate or close the journal. A checked-in
mock-owner fixture adds 36 deterministic scenarios (18 pre-dispatch,
one lost owner, 12 post-dispatch, two terminal, three startup); this
in-repository fixture is NOT RUN without a full private checkout. An
independent 36-case C99 policy model reproduced the old acceptance bug
(assertion failure) and passed GCC, Clang, ASan, UBSan and Clang static
analysis after the guard. This standalone model is NOT linked GPX,
storage, ride or SpicaBike integration; root make check and ARM cross-build
remain NOT RUN (GitHub DNS unavailable in host container). GitHub Actions
deliberately skipped (quota). Physical GT-I5700, microSD/power-loss and
installation remain MANUAL. WP-1-02 stays PARTIAL: next is complete-source
linked host integration, regressions and DoD reassessment.

Offline tar type/path agreement (2026-10-27): the source bundle member
checker previously accepted a type-0 regular file whose name ended in
a slash. Python tarfile interpreted it as a file, while GNU tar treated
the suffix as directory syntax and exited with a header error after
creating a directory. The checker now rejects regular-file members with
trailing slashes before extraction. A committed regression covers one
and multiple trailing slashes; legitimate directory names and genuine
Git archives remain accepted. Actual byte-verified checker and fixture
were run locally: the predecessor failed the new regression as
expected, and the updated suite passed 17/17 with Python syntax checks.
An independent malformed GNU tar extraction failed (exit 2), confirming
the parser/extractor mismatch. This is host archive-validation evidence,
not GPX/storage/SpicaBike integration. Full repository `make check`,
real linked C integration and ARM cross-build remain NOT RUN (the
container cannot resolve github.com); Actions intentionally skipped
(quota). GT-I5700, microSD/power-loss and install/recovery tests
remain MANUAL. WP-1-02 is PARTIAL; next is full trusted-source host
integration and regression repair.


Recorder control timestamp ordering (2026-10-27): the most
recent accepted GPX point can be newer than the last fsynced checkpoint.
The record adapter now refuses a checkpoint or STOP timestamp older than
that point, and STOP validates the clock *before* appending the final
G1F record. Explicit owner interruption uses the later of the trusted
checkpoint time and most recent accepted point, so a service fault can
still flush pending GPX data without obtaining a new clock value. New
in-repository recorder and owner-mock C regressions check non-mutating
rejections, interrupted flush and later valid completion; they remain
UNEXECUTED on the complete sources because the private checkout cannot
be cloned via DNS.
An isolated C99 model reproduced the old failure and passed GCC, Clang,
UBSan and Clang static analysis with the new predicate. These checks do
NOT establish the linked GPX/storage/SpicaBike suite, make check,
ARM cross-build or physical microSD durability. GitHub Actions omitted
(quota); phone/power-loss/recovery remain MANUAL. WP remains PARTIAL,
with full-source host integration as the next actionable sub-scope.

GNU PAX sparse-v1 source archive guard (2026-10-27): the previous
archive whitelist rejected legacy sparse type S, but accepted GNU PAX
sparse v1.0 entries whose outer tar type is ordinary regular (0).
Python tarfile exposed the sparse map and GNU.sparse.* metadata while
GNU tar would extract the member using a different format contract.
The checker now rejects any sparse map or GNU.sparse.* extension even
when the member type says regular. A genuine GNU tar --sparse
--format=pax fixture reproduced the acceptance defect (expected
failure on the old checker); the fixed exact-source and test blobs passed
all 16 host tests, including ordinary long PAX names and a real Git
archive. Python syntax compile also passed, using Python 3.13.5,
GNU tar 1.35 and Git 2.47.3. This is actual host archive-parser evidence,
NOT a linked GPX/record/storage/SpicaBike result. Full checkout
make check/integration and ARM cross-build were NOT RUN (container has
no GitHub network access); Actions intentionally skipped (quota).
GT-I5700, microSD power loss and install/recovery evidence remain MANUAL.
WP-1-02 stays PARTIAL; next run full-source host suites and repair.

Offline archive snapshot race guard (2026-10-27): the transferred
bundle pathname could change after SHA/provenance/member validation but
before `tar -xzf`, so the host could test a different source tree than the
one recorded in evidence. The offline verifier now captures one private,
regular-file, size-bounded (64 MiB) snapshot, then hashes, checks the Git
commit, validates member layout and extracts ONLY that snapshot. A new
deterministic tar-shim fixture swaps the original pathname at extraction;
it must still extract the validated first commit, and reject oversized
copies without running tests. An initial isolated real-Git/POSIX harness reproduced the old runner's
wrong-source extraction (expected failure) and passed the snapshot,
swap, checksum and size-limit scenarios. Follow-up validation ran the
exact Git-blob-matching committed
`tests/test_verify_wp_1_02_offline_bundle.sh` (PASS) against the exact
candidate runner, exporter, host verifier, Git-header reader and
archive checker, each independently matched to its GitHub blob SHA.
The fixture exercised normal hand-off, simulated integration failure,
source mutation, checksum tampering, wrong commit, extraction-time swap
and oversized input. Bash syntax and Python syntax checks also passed.
These are actual offline hand-off fixture tests with synthetic Make
targets, NOT the real linked record/SpicaBike suites. Full `make check`, real-source integration
and ARM cross-build remain NOT RUN (private checkout unavailable through
container DNS); Actions omitted (quota). GT-I5700/microSD/power-loss and
install/recovery evidence remain MANUAL. WP-1-02 stays PARTIAL; next:
run and fix complete-source host suites when accessible.

Offline bundle tar-member whitelist (2026-10-27): the host archive
checker previously accepted GNU sparse (type S) and contiguous (type 7)
entries because Python tarfile.isfile() calls both regular files.
Only ordinary regular-file (0/NUL) and directory (5) member types are
now accepted before GNU tar extraction; PAX metadata remains stream-bounded
and normal Git archives stay valid. Two deterministic actual-parser
regressions failed against the old checker and pass after the change;
the complete checked-in structural suite passed 14/14 on the exact
updated Python source and tests, including a genuine Git archive.
Python syntax compile passed. This is host tooling evidence only:
full private-repository make check, linked GPX/storage/SpicaBike
integration and ARM cross-build were NOT RUN (GitHub DNS restriction).
Actions skipped (quota); GT-I5700/microSD power-loss and installation
remain MANUAL. WP-1-02 remains PARTIAL; next is a complete-source
host integration run and regression repair.

Read-only recorder-lifecycle telemetry contract (2026-10-27): the existing
ride metrics snapshot now rejects contradictory journal state. RECORDING
requires an open, unfinished, non-failed recorder; COMPLETE requires a
closed, finished, non-failed recorder before exposing published odometry.
Mock-owner startup/terminal transitions and six new negative snapshot
assertions exercise missing/failed/unfinished writer states. A separate
12-case C99 contract reproduction failed against the original predicate and
passed GCC, Clang, ASan, UBSan and Clang static analysis; the committed
in-repository test_runtime.c and linked real-source suites were NOT run
because this container cannot resolve github.com for the private checkout.
GitHub Actions intentionally skipped (quota). WP-1-02 stays PARTIAL until
complete-source record integration and root make check pass; ARM and physical
GT-I5700/microSD power-loss evidence remain MANUAL.

Non-GPS live-event outcome classification (2026-10-27):
clock ticks, stop and interrupt no longer tolerate unexpected AGAIN/INVALID
with ACTIVE ownership; PAUSE/RESUME reject AGAIN but keep INVALID as a
harmless invalid-mode response. GPS FIX alone permits benign AGAIN and
invalid GPS samples. Unexpected outcomes latch FAILED/IO without retries,
while original storage diagnostics survive. The mocked-owner fixture adds
ten control cases (eight errors, two invalid-mode no-ops) and two GPS
controls. An independent 12-case C99 policy harness reproduced the previous
defect (baseline abort) and passed with GCC, Clang, UBSan and Clang static
analysis. The committed fixture and linked real-source tests have NOT run
because the complete private checkout is inaccessible (GitHub DNS);
root make check and ARM cross-build remain unavailable. Actions skipped
(quota). Physical GT-I5700/microSD and power-loss evidence remains MANUAL.
WP-1-02 stays PARTIAL; next: run actual linked host suites on complete
sources, fix failures, then reassess DoD.


Startup error cannot orphan inconsistent live owner (2026-10-27):
service-start rollback and first-frame failure now use the same
runtime RECORDING / owner ACTIVE / recorder.open liveness predicate
as guarded stop. Previously a FAILED public runtime could cause a
retryable start or adapter teardown despite a still-open GPX journal.
Four in-repository mocked lifecycle scenarios assert the start latch,
no retry and no stop until externally inspected owner/fd closure.
An isolated eight-case C99 policy harness (not the linked module)
passed GCC, Clang, ASan, UBSan and Clang static analysis.
The modified in-repo test, complete record integration, root make check
and ARM cross-build were NOT executed: private source checkout remains
unavailable in the host container (github.com DNS). GitHub Actions skipped
(quota); physical GT-I5700/microSD and durability evidence remain MANUAL.
WP-1-02 stays PARTIAL. Next: full trusted-source host integration and fixes.

Failed-runtime service teardown must preserve an open journal (2026-10-27):
`spica_record_service_loop_stop` now refuses shutdown not only for runtime
RECORDING but also for owner ACTIVE or recorder.open even if runtime is
FAILED after a contradictory event. An in-repo mocked service-loop
regression covers these independent liveness flags and the normal fully
closed case; it is committed but NOT RUN without a complete checkout.
An independently built C99 function-contract reproduction failed the old
predicate and passed the corrected one on GCC/Clang, Clang ASan, UBSan and
static analysis. Full linked real-source record integration and root make
check remain NOT RUN (github.com DNS); Actions skipped (quota). No automatic
close/retry or phone write. WP stays PARTIAL; next linked host tests and
repair, physical GT-I5700/microSD evidence MANUAL.


Live-owner invalid status fail-closed (2026-10-27): delegated
tick/fix/pause/resume/stop/interrupt calls returning END, UNAVAILABLE or
NOT_STARTED with an ACTIVE owner and OK storage now force runtime FAILED/IO
instead of allowing a retry. An 18-case mocked-owner regression was
added to the repository. A separate C99 contract reproduction failed with
the old predicate and passed with the corrected rule on GCC, Clang, UBSan
and static analysis, but the committed test and full record/GPX/storage
integration were NOT RUN: the test container cannot clone the private
source checkout (GitHub DNS). Actions intentionally skipped (quota).
WP-1-02 remains PARTIAL; next: full trusted source host integration and
root make check. ARM cross-build and physical GT-I5700/microSD evidence
remain separate MANUAL work.

Host GPX pending evidence on uncertain publication (2026-10-27):
the host-only SRL1 exporter now retains its fsynced pending GPX when a
reported link failure may have installed the destination, destination
inspection is itself uncertain, or directory sync fails after link.
Confirmed pre-link failures and normal two-sync success still clean
owned pending names. Host fault fixtures now assert the pending inode is
retained, including an unreadable destination lookup. A standalone
six-case Python/POSIX copy-out harness passed; committed repository tests,
linked C integration and full make check were NOT RUN without the
private checkout (github.com DNS). Actions skipped (quota); ARM and
GT-I5700/microSD evidence remain MANUAL. WP-1-02 stays PARTIAL.


Ambiguous hardlink publication safeguard (2026-10-27): both the GPX
publisher and versioned ride-summary publisher now inspect their destination
after `linkat` reports failure. If the destination aliases the staged inode,
or the destination cannot be inspected, the result is
DURABILITY_UNKNOWN, and the pending name is retained for manual inspection
rather than removed as a supposedly safe pre-link failure. A confirmed
missing or different destination preserves the original error and safe
owned-pending cleanup. Existing GNU linker fixtures were extended with
post-link and pre-link synthetic EIO for both outputs. An isolated four-case
C99 classification harness passed GCC/Clang with UBSan and Clang static
analysis; committed full-source fixtures, linked recorder integration and
root make check remain NOT RUN without a complete checkout. GitHub Actions
intentionally skipped (quota); ARM and physical GT-I5700 microSD/power-loss
evidence remain MANUAL. WP-1-02 stays PARTIAL.

Host-only journal export allocation bounds (2026-10-27): the read-only
Python SRL1->GPX exporter now refuses journals larger than 64 MiB and more
than 1,000,000 verified records before unbounded record/XML allocation.
It checks the initial fstat size and in-stream byte/record budgets while
preserving an explicitly approved torn-header recovery at the exact size
boundary. Oversize files fail without writing a GPX or changing the SRL1
source; the C target-side journal writer is **not** restricted by these
host export safeguards. The exact committed predecessor source and
original test fixture were reconstructed locally with matching Git blob
SHAs. The modified exact source and fixture passed Python 3.13 syntax
compilation and 17/17 actual-module host tests (12 existing + 5 new
size/count/boundary/normal-publication cases). Root make check, linked
recorder/GPX/storage/SpicaBike C integration, ARM cross-build and physical
GT-I5700/microSD evidence were NOT RUN; Actions deliberately skipped due
to exhausted quota. WP-1-02 remains PARTIAL; next: complete-checkout
real-source linked host suite, fixes and review of repository DoD.

Lost live-owner consistency (2026-10-27): the runtime previously
allowed delegated tick/fix/pause/resume/stop/interrupt calls to return
benign statuses while unexpectedly reverting the owner to NEW, leaving
the public runtime RECORDING. The post-dispatch guard now treats an
owner that is neither ACTIVE nor the action's expected terminal state
as IO and latches FAILED; it preserves original storage diagnostics and
refuses further events. A deterministic mock-owner regression covers
six operations and five benign codes (30 cases). An independent 9-case
C99 state-policy reproduction failed against the former logic and passed
with the guard under GCC/Clang, Clang ASan, UBSan and static analysis.
This isolated model is NOT a full repository build; in-repo tests,
linked integration, root make check, ARM cross-build and GT-I5700/microSD
acceptance remain NOT RUN. Actions intentionally skipped (quota).
WP-1-02 remains PARTIAL; next is full-source host integration and repair.


Post-publication metadata consensus (2026-10-27): a reported successful
recovered GPX publication could previously return BUSY if the returned
source/finished/recovered metadata contradicted the last verified snapshot,
even though the GPX output name might already have been linked. Likewise,
normal ride stop previously returned INVALID with an apparently OK storage
result after a publisher metadata mismatch. Both terminal paths now report
inspection-required failure: recovery returns SPICA_STORE_DURABILITY_UNKNOWN;
the ride owner fails with SPICA_ERR_IO and that same storage code. No summary
is written and no automatic retry is allowed. The two existing stub fixtures
now cover these mismatches and no-retry behavior. An exact Git-blob-matching
recovery source built with contract stubs passed 7 host scenarios on GCC and
Clang, separate ASan and UBSan, plus Clang static analysis; the old BUSY
classification failed the new local assertion. This is only partial host
evidence: in-repository linked tests, full make check, ARM cross-build and
physical GT-I5700/microSD acceptance were NOT RUN. Actions skipped (quota).
WP-1-02 stays PARTIAL; next: execute actual linked host suites from a full
checkout, address failures and reassess DoD. Hardware evidence remains MANUAL.


Read-only GPX probe short-read classification (2026-10-27): an unexpected
`read()` EOF while consuming the initially `fstat`-bounded journal could
inherit a stale `errno` (e.g. ENOSPC or ENOENT) and misreport a missing file
or exhausted storage rather than a changed/truncated source. The bounded
read helper now sets EIO on premature EOF, while preserving genuine read
errors and EINTR retry. Two deterministic GNU-linker `--wrap=read` regressions
cover header/payload EOF with unrelated stale errno; output is cleared and
no journal mutation occurs. Isolated GCC/Clang control-flow tests pass;
full linked source `make test`, `integration`, root `make check`, and ARM
cross-build remain NOT RUN without a complete checkout. Physical GT-I5700
and microSD durability evidence remain MANUAL. WP-1-02 stays PARTIAL.

Archive provenance pipefail fix (2026-10-27): the former
`gzip -dc | git get-tar-commit-id` command in both source exporter and
offline verifier returned exit 141 (SIGPIPE) for valid large Git archives:
the Git command reads only the first 1024 tar bytes then closes stdin.
Both entrypoints now share a bounded 1024-byte gzip header helper, and
the existing export + offline runner fixtures now contain deterministic
512 KiB hard-to-compress files to exercise both real code paths. An isolated
genuine large Git tar archive reproduced the original failure and passed
with the bounded helper. Full repo make check/linked C integration and ARM
cross-build remain NOT RUN here; physical GT-I5700/microSD stays MANUAL.
WP-1-02 remains PARTIAL.

Offline archive decompression cap (2026-10-27): the existing compressed
size and visible-member limits did not account for hidden PAX/GNU tar
extension data. A compressed 197-byte valid fixture with 8 KiB of PAX
metadata was accepted by the previous checker. The streaming gzip/tar
validator now bounds all decompressed parser input (including extension
headers) to 320 MiB before tarfile may allocate a huge header. Four new
actual-parser regressions and the previous 18 structural/resource cases
passed on an isolated local copy of the byte-verified Python checker and
tests. The new four cases are wired into root make check. Full repository
make check, linked GPX/storage/SpicaBike tests and ARM build remain NOT RUN;
physical GT-I5700/microSD acceptance stays MANUAL. WP-1-02 is PARTIAL.

Offline archive resource bounds (2026-10-27): the external member checker
now fails before unpacking when a bundle exceeds 64 MiB compressed,
64 MiB for a regular member, 256 MiB aggregate regular payload, 20,000
members, or includes a directory carrying file payload. Six deterministic
actual-parser regressions passed locally; a real minimal Git archive passed.
The six checks are included in root `make check` but the full private
checkout and linked record/GPX/storage tests have **not** run. The source
bundle limits are host-side only, not ARM/device evidence. WP-1-02 remains
PARTIAL; continue with real-source host integration when available.

Archive member safety preflight (2026-10-27): the offline WP-1-02
bundle runner now checks the complete tar member layout with an external
Python host-only parser before extraction. It refuses symlink/hardlink entries,
special files, traversal/outside-root paths, Git metadata, duplicate names and
file-as-parent collisions; basename+SHA-256+embedded Git commit validation is
unchanged. A hermetic 12-case suite includes a genuine Git archive with a
tracked symlink. The Python suite passed locally; two isolated end-to-end smoke cases of
the exact checked-in runner and checker using genuine Git archives and a
mock verifier also passed (valid bundle, Git-tracked escaping symlink refused
before evidence allocation). Repository make check and
linked GPX/record/storage execution remain NOT RUN because a full private
checkout is unavailable in the DNS-blocked test container. No CI/ARM/physical
device evidence is implied. WP-1-02 remains PARTIAL.

Offline bundle execution with a synthetic host Git snapshot (2026-10-27):
`scripts/verify-wp-1-02-offline-bundle.sh` consumes the previously
exported `SpicaOS-<40-hex-commit>.tar.gz` plus its SHA-256 sidecar on
an offline Linux host. It validates the archive hash and embedded Git commit
ID before unpacking into a fresh private run directory, initializes a
*local synthetic Git commit* for the existing source-fingerprint verifier,
then runs the real recorder integration and repository `make check`
(the latter includes recorder unit tests). It retains separate source and
synthetic snapshot commit IDs, verifier logs, and explicit not-run evidence
for Actions, cross-build and physical device. The synthetic Git commit is
**not** the original source commit, and the checksum file alone is not a
cryptographic authenticity guarantee. A hermetic fixture added to root
checks covers successful handoff, propagated integration failure,
source mutation rejection, checksum tampering and mismatched archive
commit. **Actually run this cycle:** Bash syntax and a standalone
fixture against simulated Make targets and a local substitute verifier
(PASS); the committed fixture with the actual full-source verifier,
recorder host integration and root `make check` remain NOT RUN because
the private checkout is unavailable in the execution container.
WP-1-02 stays PARTIAL pending a full offline host suite and any fixes;
ARM/GT-I5700/microSD physical acceptance remains MANUAL.
Usage from a trusted checkout: `bash scripts/verify-wp-1-02-offline-bundle.sh
/path/to/SpicaOS-COMMIT.tar.gz /private/output-directory`.


Offline, committed-source verification hand-off (2026-10-27): added
`scripts/export-wp-1-02-source-bundle.sh` to package only tracked HEAD
contents via deterministic Git archive/gzip, embed the Git commit ID and
publish a SHA-256 manifest without overwriting an existing bundle.
A dirty tracked checkout is rejected; untracked files, .git and generated
outputs are never exported. `tests/test_export_wp_1_02_source_bundle.sh`
is wired into root `make check` and uses a disposable local Git fixture
to test archive identity, byte-for-byte repeatability, exclusions, staged
and unstaged edits, checksum validation, and no-clobber refusal.
**Actually executed:** Bash syntax checks and the standalone local-Git
fixture PASS. These are *host tooling* tests, not recorder/GPX/storage
integration evidence. A complete private checkout is still unavailable
inside this execution container, so real `make -C apps/bike/record test`,
`integration` and root `make check` remain NOT RUN. Transfer the archive
from an owner-controlled clean checkout to an offline Linux host to perform
those checks and retain their results. GitHub Actions skipped (quota);
ARM, GT-I5700 and microSD durability remain unverified/MANUAL. This is a
coherent verification-enabling subpackage, **WP-1-02 remains PARTIAL**.


Runtime storage-fault propagation (2026-10-26): during a live ride,
non-OK storage results now fail closed even when a delegated owner returns
AGAIN/END/UNAVAILABLE/INVALID; INVALID/INVALID from GPS validation remains
nonterminal. NEW/CONTINUE with a deceptively benign result plus an ACTIVE or
FAILED owner or storage fault also returns IO without retry, preserving
storage diagnostics. Added 24 startup and 36 live mock-contract regressions;
the in-repository tests are unexecuted pending full private checkout. A
separate 58-assertion C99 policy model passed GCC/Clang, ASan/UBSan and Clang
analysis. GitHub Actions skipped (quota); no ARM/GT-I5700/microSD evidence.
WP-1-02 remains PARTIAL, next: real-source integration and root make check.

Runtime terminal-owner consistency (2026-10-26): runtime events
now accept an OK return only when storage is OK and the delegated owner is
ACTIVE for FIX/TICK/PAUSE/RESUME, COMPLETE for STOP, or INTERRUPTED for
INTERRUPT. Unexpected terminal transitions or terminal errors are surfaced
as IO and latch FAILED, avoiding false GPX publication and unsafe retry.
A mock-owner fixture checks conflicting STOP/INTERRUPT success, unexpected
FIX completion, terminal AGAIN, OK with READ_ONLY storage and preservation
of benign rejected-GPS semantics. An isolated 13-case C99 policy harness
passed GCC, Clang, ASan, UBSan and Clang analysis; **the committed suite
and full linked integration were not run** because a private checkout
cannot be obtained from the DNS-blocked container. Actions skipped (quota).
ARM/physical GT-I5700/microSD evidence remains MANUAL; WP stays PARTIAL.

Startup hand-off consistency guard (2026-10-26): after an approved NEW or
CONTINUE, the runtime now exposes RECORDING only when the delegated owner
is ACTIVE and the storage status is OK. A contradictory apparent success
is returned as IO, with original storage diagnostics retained, and the
one-shot runtime is latched FAILED (no automatic second start). A mock-owner
regression covers both start paths and state/storage contradictions; an
isolated eight-combination C99 policy test passed GCC, Clang, UBSan and Clang
static analysis. The committed in-repo test, linked suite and root make check
remain unexecuted because the complete private checkout is unavailable (DNS).
No GitHub Actions, ARM cross-build, GT-I5700 or microSD physical evidence.
WP-1-02 remains PARTIAL.


Host Makefile cleanup on build failure (2026-10-26): the record
package's `test` and `integration` targets now wrap every compiler/test
command in an EXIT cleanup, including early compiler errors that formerly
left partially built hidden test binaries behind. Root `make check` now
includes a four-case mock-compiler GNU Make regression. On the exact
GitHub-blob-matching branch Makefile and fixture, both successful targets
and both injected compiler failures left no hidden binaries (PASS).
The pre-fix Makefile correctly failed the regression with a lingering
`.spica-integration-test`. The fixture uses mock executables and does
NOT establish a passing real-source build or integrated runtime; those
and root `make check` remain unexecuted without a complete checkout.
No GitHub Actions, ARM or GT-I5700 evidence. WP-1-02 remains PARTIAL.


Terminal runtime result normalization (2026-10-26): a delegated ride
owner in FAILED or an uncertain-storage outcome now forces IO for **every**
non-IO code, including END, UNAVAILABLE and NOT_STARTED; the original
storage status/errno remains attached. Mock-owner in-repo regression cases
cover those statuses plus END alongside unknown durability. An isolated C99
model reproduced the old leak (assertion failure) and passed 21 healthy/
failure combinations plus 2 completed/interrupted transitions under GCC,
Clang and UBSan, with Clang static analysis PASS. Actual in-repository
test_runtime, linked integration, root make check and cross-build remain
unexecuted while the complete private checkout is unavailable; no Actions
or physical-phone evidence. WP-1-02 stays PARTIAL.


Index-aware host evidence subpackage (2026-10-26): the host verification
fingerprint now includes the staged Git index blob IDs, modes and stages
in addition to on-disk tracked/untracked bytes and symlink targets.
Changing a staged entry of an already-dirty file during verification no
longer leaves apparently attributable PASS evidence when HEAD and
porcelain status remain unchanged. A hermetic mock-Git regression was
added; an isolated real-Git fixture reproduced the prior blind spot and
verified the revised index-aware fingerprint. The in-repository reporter
self-test and full linked real-source `make check` remain unexecuted
without a complete private checkout. No Actions, ARM or phone evidence.
WP-1-02 stays PARTIAL.

Runtime terminal outcome boundary (2026-10-26): when the delegated ride
owner has FAILED or reports uncertain storage durability, runtime event
methods now convert deceptively benign OK/AGAIN/INVALID results to IO
while preserving the original storage diagnostics. A deterministic mock-owner
fixture tests fail-closed behavior, no repeat dispatch and durability warnings.
An isolated contract-equivalent C99 reproduction confirmed the previous bug;
fixed policy passed GCC/Clang, ASan/UBSan and Clang analysis. The committed
in-repository test and linked/full `make check` remain unexecuted because a
complete private checkout is unavailable (github.com DNS). No Actions,
ARM, GT-I5700, microSD power-cut or recovery evidence is claimed.
WP-1-02 stays PARTIAL.


Read-only runtime metrics snapshot subpackage (2026-10-26): a bounded
copy-out accessor now exposes live RECORDING/PAUSED and successfully finalized
STOPPED ride-engine data without reading hardware or touching storage. It
preserves the owner-provided full-trip/session-only provenance and distinguishes
a completed GPX+summary publication from an in-memory live view. Recovered,
interrupted, failed and inconsistent states fail closed with a cleared output;
mock-runtime fixtures cover those states. An isolated contract-equivalent C99
harness passed GCC, Clang, Clang ASan, UBSan and static analysis. The full
in-repo mock fixture and linked integration remain unexecuted (private checkout
DNS unavailable). No Actions, ARM, GT-I5700, microSD power-loss or installation
evidence; WP-1-02 remains PARTIAL.

Host service-loop terminal result guard (2026-10-26): the synchronous
SpicaBike loop now treats a ride-runtime STOP or periodic TICK that
reports an innocuous OK/AGAIN while transitioning into FAILED as an
I/O fault. The error is latched before another GPS/input poll; a completed
or failed ride is not silently treated as a running one. Added four
deterministic synthetic owner-state regressions to the service-loop fixture.
An isolated C99 transition-policy harness passed GCC/Clang, ASan, UBSan and
Clang analysis; the full in-repository fixture, actual linked modules and
`make check` could not be run without a complete private checkout (GitHub
DNS unavailable). GitHub Actions skipped (quota); ARM and phone evidence
remain MANUAL. WP remains PARTIAL.

Host-only subpackage (2026-10-26): after an ambiguous `os.link` error,
the read-only SRL1 exporter checks whether the new GPX name already aliases
its staged inode and reports `PublicationUncertain` instead of implying a
safe retry. Pending cleanup, no-clobber, and pre-link error behavior retain
separate regression cases. Four isolated Python host policy tests PASS;
committed in-repo tests, complete `make check`, and cross-module integration
still require a full checkout. WP remains PARTIAL; ARM/device durability is
separate MANUAL evidence.

Scope:
- GPX track points from accepted GPS fixes,
- periodic flush/checkpoint behavior,
- recovery after interrupted write where feasible,
- final ride summary metadata,
- host tests for partial/corrupt tail handling.

Repository progress (2026-10-23, first coherent subpackage): allocation-free
bounded GPX 1.1 point encoder with strict fix/time validation, UTC timestamps,
explicit pause/gap segment splitting, implausible-jump filtering, golden XML
fixture and deterministic host tests integrated into `scripts/check.sh`.
GCC/Clang C99 host tests, Clang ASan/UBSan and static analyzer passed against
files with matching Git blob SHAs. Full clean-checkout `make check` unavailable
because github.com DNS resolution fails in the host environment.

Second coherent subpackage (2026-10-23): a host-only, read-only exporter
for versioned `G1H/G1P/G1F` GPX fragments stored in checksummed Gate 0B
`SRL1` journal records. It refuses corrupt magic/checksums, malformed GPX,
unknown versions, unwanted output overwrite and post-finalization records;
explicit tail recovery exports a new complete GPX file without modifying the
original journal. Eight deterministic host tests and central `make check`
integration were added. Python 3.9+ host-only tests passed locally; this is
**not** a target-side logger or verified physical persistence.

Third coherent subpackage (2026-10-23): a portable C99/POSIX
`apps/bike/record` writer now creates a new ride journal exclusively, emits
the same G1H/G1P/G1F checksummed records as the host exporter, checkpoints
the header, periodically fsyncs appended points, accepts explicit pause
checkpoints, and fsyncs the completed footer. It rejects existing files,
symlinks, path traversal, clock rollback and additional writes after failure.
The C/GPX/storage integration passed strict GCC/Clang host builds, ASan,
UBSan and Clang static analysis; 3 Python integration tests prove the C
journal is readable by the existing host exporter. Complete repository
`make check` was unavailable because GitHub DNS prevents a fresh checkout.

Fourth coherent subpackage (2026-10-23): a read-only C99/POSIX
`spica_record_probe` now validates the complete GPX SRL1 record stream,
versioned payload ordering, exact point grammar, coordinate and UTC bounds,
ascending timestamps and track segments. It reports the verified prefix,
whether a footer is present and whether the final record is torn; it rejects
checksum/semantic corruption without modifying the source. Host fixtures for
clean, unfinished, torn, corrupt and post-finalization journals were run with
GCC/Clang, ASan and UBSan; Clang static analysis passed. The local probe
used a minimal storage-status shim matching the repository header because
a full checkout was unavailable (github.com DNS); full `make check` and
cross-build were not executed, and Actions were intentionally skipped.
The probe is NOT automatic repair, resume, final GPX publication or phone
microSD evidence.

Fifth coherent subpackage (2026-10-23): `spica_record_resume` now
explicitly resumes a **clean, unfinished** SRL1/G1H/G1P journal from the
same caller-owned directory. It validates GPX semantic state through
read-only probe, uses a nonblocking advisory single-writer lock, verifies
inode/length and a second probe before checkpoint/open, restores counters,
last UTC/coordinates and starts the new monotonic sampling clock with a
forced segment break. Finished, torn-tail, corrupt and changed files are
refused with no implicit truncation. A deterministic real-adapter C test
fixture is wired into the package Makefile. Executed host checks for this
subscope used branch-byte-identical resume code with a dependency-stub
fixture: GCC/Clang C99, Clang ASan/UBSan and static analyzer all passed;
the integrated test translation unit compiled under strict GCC, but full
integration/`make check` remained unexecuted because the private
repository could not be cloned due to github.com DNS failure. GitHub
Actions intentionally not used; no physical evidence is claimed.

Sixth coherent subpackage (2026-10-23): separate opt-in
`spica_record_repair_tail` for a semantically validated, unfinished GPX
journal with only an incomplete final SRL1 record. Owner-supplied verified
prefix and total sizes, re-probing under advisory lock, inode/size/link
checks, explicit ftruncate/fsync and post-repair validation prevent blind
truncation; corruption or finished recordings are refused. A deterministic
integrated test was added to the record Makefile. Strict GCC/Clang C99,
Clang ASan/UBSan and static analysis passed for the new source against a
local dependency-shim fixture; real GPX/storage integration and full
`make check` could not run because github.com DNS blocked the private
checkout. GitHub Actions not used; no ARM/phone evidence claimed.

Seventh coherent subpackage (2026-10-23): a bounded C99/POSIX
no-clobber publisher creates a new GPX from a validated completed SRL1
journal, or an explicitly approved unfinished/torn verified prefix with
synthetic footer. It uses checksum replay, cooperative lock, inode/size/
timestamp rechecks, repeated semantic probe, exclusive pending file,
atomic linkat and file/directory sync. The original journal is unchanged.
GCC/Clang C99, Clang ASan/UBSan and static analysis passed locally with
the repo-blob-identical semantic GPX probe. Complete repository make check
could not run due to GitHub DNS, and Actions/ARM/phone tests were not run.

Eighth coherent subpackage (2026-10-23): a bounded C99/POSIX
`SPICA_RIDE_SUMMARY_V1` writer now publishes a new, versioned
checksummed `.summary` sidecar after a caller-approved GPX publication.
Finished rides consume a STOPPED ride-engine metrics snapshot (distance,
elapsed/moving time and average/max speed). Explicitly recovered rides have
their recording/point/segment/UTC metadata but mark non-durable odometry
`unavailable`; the GPX journal never persisted that ride-engine state.
Existing GPX, journal and summary files are never overwritten: exclusive
pending file, linkat no-clobber, file/directory fsync and source-identity
recheck are used. Local strict GCC/Clang C99 tests, Clang ASan/UBSan and
static analysis PASS against Git-blob-matching new sources/headers/tests,
using contract-only header/status shims. The record Makefile hook is added.
Full repository `make check` remains unavailable due to DNS, Actions are
intentionally skipped and no cross-build/device evidence is claimed.

Ninth coherent subpackage (2026-10-23): a one-shot C99
`spica_ride_owner` coordinator now wires fresh rides to the existing
ride metrics, GPX journal, checkpoint-on-pause, footer/close, no-clobber
GPX publication and versioned summary. Journal begin/checkpoint must
succeed before RECORDING starts; manual and auto-pause break GPX segments.
Any persistence failure fails closed and preserves the journal/output
for explicit inspection, without automatic retry or recovery. A bounded
mock-dependency fault/replay fixture exercises normal flow, pause,
filtered/bad fixes and begin/write/checkpoint/finish/close/publish/summary
failures. GCC/Clang C99, separate ASan/UBSan and Clang analyzer PASSED
on exact Git-blob-matching local sources/tests. The real dependency
chain and full repository `make check` have NOT run because private
GitHub checkout DNS is unavailable; no ARM/phone evidence is claimed.

Tenth coherent subpackage (2026-10-23): an explicit, owner-authorized
GPX recovery coordinator (`spica_record_recovery_inspect` and
`spica_record_recovery_publish`) connects the semantic read-only GPX
probe to no-clobber recovered GPX publication and a versioned
metrics-`unavailable` ride summary. Only unfinished clean journals
or verified torn-tail prefixes qualify; finalized and corrupt
journals are refused. Before output, a caller-approved inspection
snapshot is compared against a fresh probe, and existing summary/
pending names are checked to avoid avoidable half-publication.
The original source is never repaired, truncated or deleted. If GPX
publication succeeds but the summary fails, the caller receives its
publication metadata and must inspect disk rather than retry blindly.
Local GCC/Clang strict C99 tests, separate ASan/UBSan runs and Clang
static analysis PASS against a lightweight contract-equivalent dependency
shim and mocked probe/publisher/summary fault fixture; the source,
header and fixture Git blob IDs match tested bytes. Full fresh-checkout
`make check` and real cross-module tests were NOT executed because
github.com DNS failed. GitHub Actions were intentionally skipped.
No ARM cross-build, device, install or microSD physical evidence is claimed.

Eleventh coherent subpackage (2026-10-23): a read-only
`spica_record_startup` decision boundary now classifies an explicitly
selected GPX journal as absent, finished, clean-unfinished,
torn-unfinished or unsafe. It requires explicit approval to salvage an
unfinished journal or to begin a *separate*, exclusively created ride
while leaving a recoverable previous ride untouched. A selected journal
cannot be silently reused as a new one, and a corrupt/IO inspection
does not authorize either operation. Recovery delegates snapshot
revalidation, locking and no-clobber publication to the prior recovery
coordinator. This is not a device boot hook or automatic clean-journal
continuation. Mock-contract fixture: GCC/Clang C99 PASS, separate Clang
ASan/UBSan PASS, Clang static analysis PASS; full real-module
`make check` unavailable because the container could not resolve
github.com, and Actions were intentionally skipped. No ARM or physical
GT-I5700 evidence is claimed.

Twelfth coherent subpackage (2026-10-23): explicit CLEAN journal
continuation now connects the read-only startup choice to the existing
locked recorder resume and one-shot ride owner. An approved, unchanged
inspection snapshot is required; torn/finished/unsafe journals and stale
selections are refused without repair. Session metrics after reboot are
separate from unavailable full-trip metrics. Final GPX publication saves a
versioned `continued_after_restart` summary with unknown whole-trip
odometry/timers/speeds. Deterministic owner/startup/summary regression cases
are included in the package Makefile, but full fresh-checkout `make check`
was unavailable because the test container could not resolve github.com.
GitHub Actions intentionally not used due to exhausted quota. No ARM or
physical-device evidence is claimed.

Thirteenth coherent subpackage (2026-10-24): a deterministic
**real-source** C99/POSIX fixture was added to the record Makefile,
linking ride, codec, SRL1 storage, recorder, probe, startup/recovery,
publisher and summary. It covers finish, consent-gated clean restart,
unknown earlier metrics, torn-tail salvage, changed snapshot, corrupt
complete record, summary collision and no-clobber publication.
GCC/Clang strict-C99 syntax-only and Clang analyzer passed for the new
test source against a reviewed API declaration shim; Git blob hash matches.
**The all-real-source binary was NOT linked or run** because github.com
DNS/connectivity prevents a full private checkout. Neither complete
`make check` nor GitHub Actions ran.

Fourteenth coherent subpackage (2026-10-24): a one-shot C99
`spica_record_runtime` startup hand-off links read-only startup inspection
to exactly one owner-approved fresh ride, clean continuation or recovered-GPX
publication. It refuses action before scanning, requires approval before
abandoning an unfinished journal, does not continue torn journals, and locks
the decision instance after a successful action or any delegated write
failure (including uncertain durability). No automatic retry, device path,
input binding or target boot hook is introduced. The mock-dependency fixture
in `test_runtime.c` was run locally with strict GCC 14 and Clang 17 C99,
Clang ASan, UBSan and static analysis (all PASS); the exact authored source,
header and fixture were tested against a contract-compatible declaration
shim, not all real project modules. The real-source integration suite and
full checkout `make check` were not run due to unavailable GitHub DNS.
Actions skipped (quota); no ARM or phone acceptance is claimed.

Fifteenth coherent subpackage (2026-10-24): the one-shot host runtime
now forwards normalized GPS fixes, ticks and pause/resume/stop/interrupt
actions to the existing ride owner, reporting COMPLETE/INTERRUPTED after
successful terminal operations and FAILED after IO/storage faults. Invalid
or filtered GPS data does not terminate a valid active recording. The
mock-dependent event fixture covers state transitions and retry refusal.
The real-source POSIX integration target now includes the runtime and
exercises fresh startup, explicit clean restart and torn-tail recovery
through its public entry points. The exact staged runtime C source (Git blob
`0e11a528`) passed strict GCC and Clang C99 compile/run, separate
Clang ASan/UBSan runs and Clang static analysis with a locally authored
12-event mock-contract harness. The committed new mock fixture and
real-source integration binary were not run: private checkout still
fails github.com DNS. No CI, ARM or device evidence is claimed. Physical operations remain MANUAL.

Sixteenth coherent subpackage (2026-10-24): the existing real-module
integration fixture now also injects GPX and summary destination collisions
during live-runtime stop. It asserts a finished intact source journal,
no-clobber behavior for existing destination bytes, clean pending names,
correctly partial GPX+summary outcomes and terminal failure/no blind stop
retry. A standalone `make -C apps/bike/record integration` target enables
focused linked execution on a complete host checkout. The new assertions
passed GCC/Clang C99 syntax validation only against a thin API-compatible
declaration shim; the real-source executable and full `make check` remain
UNEXECUTED because the container cannot access the private checkout over DNS.
No Actions, ARM, microSD or physical phone evidence is claimed. This is an
added regression guard, not a claim that runtime integration has passed.

Seventeenth coherent subpackage (2026-10-24): a portable
`spica_record_flow` drives the real runtime's startup scan and three
explicit actions through logical (not device-bound) input events. For
ABSENT/FINISHED journals it exposes NEW; for CLEAN it offers CONTINUE,
RECOVER and NEW; for TORN it offers only RECOVER and NEW; unsafe scans
offer no action. Fresh, non-repeat CONFIRM is required for all writes;
leaving unfinished data requires a second separate confirmation, which
BACK or option navigation cancels. It never overwrites the former journal,
and a delegated write/recovery attempt is one-shot even after an error.
Host mock-contract tests (GCC/Clang strict C99, Clang ASan, UBSan, analyzer)
passed locally against exact GitHub-matched flow source/header/test bytes.
A real-module integration fixture now includes replayed logical choices
for new ride, clean restart and GPX recovery, but has NOT been linked/run
due to github.com DNS in the execution container. GitHub Actions skipped.

Eighteenth coherent subpackage (2026-10-24): a direct 320x480 RGB565
SpicaBike startup-choice/status page now consumes the existing
`spica_record_flow` and the bounded software renderer. The small
`spica_record_screen_step` drives a normalized logical event and redraws
the selection, second-confirmation warning or terminal/error/recording state.
A continued ride is explicitly labelled SESSION DATA ONLY, never as a
complete-trip metric. The page has no hardware bindings or storage paths and
validates the surface before dispatching any persistent action.
A deterministic replay fixture includes no-scan, clean/torn/unsafe scans,
selection/repeat, BACK cancellation, two-step consent, recovered/new/continued
states, error non-retry, invalid surfaces and RGB565 snapshot hashes.
GCC and Clang strict C99, separate Clang ASan/UBSan and static analyzer
all PASS on 2026-10-24 against the Git-blob-matching real flow/render
implementations and newly authored screen/test, with a small contract-
equivalent runtime/header shim. The complete real dependency chain,
package `make test` and repository `make check` are NOT claimed:
the isolated host cannot resolve github.com to clone the private repository.
GitHub Actions were intentionally not started (quota). This is a simulated
host UI, not a verified framebuffer or GT-I5700 startup path.

Nineteenth coherent subpackage (2026-10-24): a bounded synchronous
`spica_record_service_loop` now attaches the startup-choice RGB565 screen
to abstract clock, logical-input, GPS, storage-information and display
service callbacks. Each call polls at most one event and one GPS sample,
feeds the already-approved live runtime, and redraws only on a changed
screen state. A fresh input press must follow a release before a second
CONFIRM; repeats, read-only/unavailable storage and clock rollback never
authorize a mutation. STOP routes through the existing one-shot ride
runtime; service errors latch a fault rather than repeatedly writing.
No input code, framebuffer path, GPS device or storage filename is guessed.
A deterministic host fixture uses mocked record/runtime and service
callbacks. Exact new Git blob bytes passed GCC/Clang C99 compile+run,
Clang ASan/UBSan and static analysis against an API-equivalent header
shim. The complete in-repository `make test` and real-module integration
still could not execute because private GitHub checkout DNS is unavailable.
Actions omitted (quota); no ARM or physical evidence claimed.

Remaining agent TODO in WP-1-02: run and fix full-source integration and
`make check` on a complete checkout, including this new host loop against
actual service/simulator/record implementations. Service-backed simulator
code is not a phone startup hook: verified GT-I5700 key/framebuffer/GPS/
microSD adapters and ARM/physical power-loss evidence remain MANUAL.
No destructive phone modification is authorized. WP remains PARTIAL.

Twentieth coherent subpackage (2026-10-24): service-backed logical
input uses the validated current service clock for the recorder's
start/continue timestamp, even if a queued key event is older; future
key events remain rejected. The GPS bridge no longer silently accepts
unexpected owner errors or an already-FAILED runtime. Filtered/rejected
GPS samples (INVALID/AGAIN) may still leave a healthy ride recording.
Deterministic queued-consent, future-key and fail-closed GPS regressions
were added to the existing host service-loop fixture. GCC/Clang strict
C99, Clang ASan, UBSan and static analysis passed for the Git-blob-matched
source/fixture using a minimal service/record declaration shim, **not**
the complete repository dependency graph. Full in-repo make test and
make check remain unexecuted because this host cannot resolve github.com;
GitHub Actions intentionally skipped because quota is exhausted. No ARM,
microSD or physical GT-I5700 evidence is claimed. WP-1-02 stays PARTIAL.

Twenty-first coherent WP-1-02 subpackage (2026-10-24): a caller-explicit
service-fault interruption API closes a still-recording unfinished GPX
journal even when normal service-loop event dispatch is latched off. It
never writes a GPX footer, retries after a close error, flashes a device,
or silently discards a recording. A best-effort status redraw may fail
after the close; runtime state retains the interruption outcome. Added
mock-service regression cases for GPS fault, close failure, one-shot guard
and display failure. Only a standalone helper-contract GCC/Clang/ASan/
UBSan/analyzer harness was executed (PASS); full source linkage and
repository `make check` remain unexecuted because github.com DNS prevents
a complete private checkout. Actions omitted due to quota. Next: run and
fix the full real-module integration tests; ARM/device/microSD evidence
remains MANUAL. WP-1-02 stays PARTIAL.

Twenty-second coherent WP-1-02 subpackage (2026-10-24): service teardown
now refuses to stop abstract services while a GPX journal remains RECORDING,
including after a sticky GPS/clock/input/display fault. The caller must
explicitly finish the ride or interrupt its journal first. Failed-startup
service rollback remains independent of this live-ride guard. A previously
void stop API now returns OK, UNAVAILABLE, NOT_STARTED or INVALID; existing
service-loop mock fixtures were updated to close live journals before cleanup
and to test normal/fault-latched shutdown refusal. The exact guarded-stop
function body was exercised in an isolated C99 fixture with GCC, Clang,
Clang ASan/UBSan and static analysis (PASS). The committed complete service
loop fixture and all-real GPX integration were NOT run: github.com remains
unreachable from the isolated host. No Actions, ARM or phone evidence is
claimed. Next: obtain a complete accessible checkout, execute/fix
`make -C apps/bike/record test`, `integration` and root `make check`.
WP-1-02 remains PARTIAL; physical microSD/power-loss evidence is MANUAL.

Twenty-third coherent WP-1-02 subpackage (2026-10-24): the initial
service-backed 320x480 presentation can fail even when a previously
approved recorder is already RECORDING. That failure now preserves the
started service set, marks the loop faulted and refuses polling/service
shutdown until the caller explicitly interrupts the live journal. For a
non-recording startup error, normal service rollback is unchanged. Mock
service regressions cover both persistent and recovered display faults,
including a failed redraw after successful journal interruption. An
isolated contract-equivalent GCC/Clang C99 lifecycle harness passed
strict builds, separate Clang ASan/UBSan and Clang static analysis;
the complete in-repository tests and linked GPX integration remain
UNEXECUTED because the private repo cannot be cloned in the host
container (github.com DNS unavailable). GitHub Actions intentionally
skipped (quota); ARM/GT-I5700/microSD physical evidence remains MANUAL.
WP-1-02 is PARTIAL. Next agent sub-scope: full real-source integration
and root make check as soon as a complete checkout is accessible.

Twenty-fourth coherent WP-1-02 subpackage (2026-10-24): service-loop start now
rejects reentrant calls while already started, including a fault-latched live
journal after initial display failure. It preserves the existing loop, GPX
runtime and service lifetimes instead of resetting them with memset and
starting a second service set. A stopped loop or a non-live startup failure
can still be restarted deliberately. Callers must zero-initialize the loop
before its first start. Deterministic mock-service regressions were committed.
An isolated lifecycle contract fixture (not full repository sources) passed
strict GCC/Clang C99, separate Clang ASan/UBSan, and Clang static analysis.
Complete record make test/integration and root make check remain UNEXECUTED:
private github.com DNS access is unavailable in the host container.
GitHub Actions were intentionally not run (quota); no ARM/physical/microSD
or device evidence is claimed. WP-1-02 stays PARTIAL. Next agent sub-scope:
obtain complete checkout and execute/fix real-source integrated checks.

Twenty-fifth coherent WP-1-02 subpackage (2026-10-24): added a real-source
service-loop integration test that links the ride engine, GPX codec, journal,
publisher, summary, startup flow, RGB565 renderer, Gate 0B services and
simulator in one host executable. The scripted scenarios cover ordinary
GPS-to-GPX completion, a simulated GPS-service failure followed by explicit
interruption and read-only restart/recovery consent, plus read-only storage
refusal. Both `make -C apps/bike/record integration` and package `test`
include the new binary, separate from mock-only tests. Their shell recipes
are now fail-fast (`set -e`) so an earlier failing binary is not concealed
by a later passing one. Strict GCC/Clang C99
syntax checks of the new fixture passed with a contract-equivalent type/API
shim; the linked full-source binary, full package/root `make check`, ARM
cross-build and physical phone tests remain **UNEXECUTED**, since the
container cannot resolve private github.com checkout. GitHub Actions skipped
(quota), hardware and microSD power-loss evidence MANUAL. WP-1-02 remains
PARTIAL. Next: fetch a complete checkout, run/fix all real-module tests,
and only then consider completion of repository-side WP-1-02.

Twenty-sixth coherent WP-1-02 subpackage (2026-10-24): fixed
service-loop classification of `SPICA_ERR_UNAVAILABLE`. A pre-dispatch
missing/read-only storage result remains a safe nonterminal denial, but an
`UNAVAILABLE` returned *after* the one-shot flow has dispatched a write
now latches `faulted` (as do failed error-state redraws). This prevents
continued polling under a misleading recoverable status after potentially
mutating the GPX journal. Deterministic mock-service regression cases were
added for both paths and the redraw-failure case.
GCC/Clang strict C99 compile-and-run, separate Clang ASan/UBSan runs, and
Clang static analysis all PASS on a locally reconstructed real
`spica_record_service_loop.c` with contract-equivalent service/record
header stubs; baseline source and real public loop header matched GitHub
blob SHAs, and the modified source blob matched the tested local file.
The in-repository combined test and root `make check` were NOT run:
container DNS cannot resolve github.com for a private checkout.
Actions skipped (quota); cross-build, GT-I5700 and microSD evidence
remain MANUAL. WP-1-02 stays PARTIAL. Next: execute and repair the
complete real-source integration suite on an accessible checkout.

Twenty-seventh coherent WP-1-02 subpackage (2026-10-24): fixed an
eight-event lifetime limit in the Gate 0B host simulator's incremental
input/GPS queues. A full unconsumed FIFO still rejects pushes with AGAIN;
once entries have been consumed, the next push compacts only the pending
entries and reclaims capacity in FIFO order. No allocation, hardware path or
implicit GPX data mutation was added. The complete real-source service
package was reconstructed locally from GitHub-matched blob SHAs. The
unmodified implementation reproduced an assertion failure when pushing
after consuming four of eight input events. After repair, GCC and Clang
strict C99 package tests, separate Clang ASan and UBSan runs, and Clang
static analysis PASS. The package test covers full backpressure,
pending-order preservation and 100 sequential input/GPS iterations.
The linked SpicaBike/GPX integration fixture now schedules 20 fixes
(above the eight-slot capacity), but that full test was NOT executed:
the isolated host still cannot resolve github.com for the rest of the
private checkout. Root make check, ARM and GT-I5700/microSD tests remain
unexecuted; GitHub Actions skipped (quota), physical evidence MANUAL.
WP-1-02 remains PARTIAL, next requiring real-source linked record
integration and root make check on an accessible full checkout.

Twenty-eighth coherent WP-1-02 subpackage (2026-10-24): extended the
all-real-source, simulated-services GPX integration fixture with explicit
abandonment of a clean unfinished recording. Separate PAGE_NEXT events
select NEW; the first CONFIRM only arms consent; an extra held CONFIRM
does not write; only a release followed by a fresh CONFIRM can start a
distinct new journal. The fixture then records/finalizes the new ride and
asserts that the older journal remains unfinished, with no GPX output
silently published for it. All file operations are inside an isolated
host temporary directory. The GitHub tree and record Makefile were
statically checked: all 33 declared C source paths exist; consent and
cleanup checks were inspected against current real-source policy.
**The linked integration test itself was NOT executed** because the
isolated host cannot resolve github.com for a complete private checkout.
Root make check, ARM, physical GT-I5700/microSD evidence remain unavailable;
GitHub Actions intentionally skipped due to quota. WP-1-02 stays PARTIAL.
Next: obtain a complete checkout, execute and repair all-real-source host
integration and the repository test suite, keeping phone work MANUAL.

Twenty-ninth coherent WP-1-02 subpackage (2026-10-24): extended the
all-real-source host/simulated-service integration test with a separate,
owner-confirmed CONTINUE replay for a clean interrupted GPX journal. It
checks the resumed session uses a fresh monotonic clock epoch, writes one
new point as a separate GPX track segment, finishes the existing SRL1
journal, and publishes a summary explicitly marking whole-trip metrics
unavailable. The original unfinished journal is not automatically
published before the owner's decision. This is a committed deterministic
fixture only; the full C link/run and root `make check` remain UNEXECUTED
because the isolated host cannot resolve github.com to obtain the private
checkout. Source/API cross-checks are static evidence, not host test passes.
Actions intentionally skipped (quota). ARM/GT-I5700/microSD remain MANUAL.
WP-1-02 remains PARTIAL; next: run and fix the full linked host suites.


Thirtieth coherent WP-1-02 subpackage (2026-10-24): a caller-owned
startup flow with an out-of-range `selected` index or impossible
`option_count` could index beyond its bounded three-choice array before
authorizing NEW/CONTINUE/RECOVER. Both selection query and input dispatch
now reject any zero/oversize count or index >= count before touching
consent or persistence. The regression fixture checks malformed indexes,
four-choice/UINT_MAX counts, no write dispatch, and recovery after
restoring valid bounds. The original implementation failed the standalone
bounds reproducer; the corrected `spica_record_flow.c` blob
(`be0b2da21986b06c733057059be1523e3d583628`) passed local strict
GCC/Clang C99 compile-and-run, separate Clang ASan and UBSan runs and
Clang static analysis with a contract-equivalent dependency header/mock
runtime. The committed complete-header `test_flow.c` fixture and root
`make check` were NOT executed because the private full checkout is
unavailable (github.com DNS). Actions deliberately skipped (quota).
ARM/GT-I5700/microSD evidence remains MANUAL, WP-1-02 PARTIAL.
Next: run and repair the complete linked host suite in a full checkout.

Thirty-first coherent WP-1-02 subpackage (2026-10-24): the read-only
GPX journal probe now opens caller-selected files with O_NONBLOCK before
checking regular-file type. A named FIFO with no writer previously blocked
forever in openat(), preventing the scanner from rejecting it. The new
mkfifoat regression fixture enforces prompt CORRUPT refusal with a bounded
alarm; existing regular-file SRL1 behavior is unchanged. A local isolated
POSIX contract reproducer verified the old FIFO block and the new
nonblocking open/fstat behavior with GCC, Clang, ASan, UBSan, and Clang
static analysis (PASS). The **actual in-repository test_probe.c and full
make check were NOT executed**: host DNS cannot reach private github.com.
GitHub Actions intentionally skipped (quota); no ARM, GT-I5700 or microSD
power-loss evidence claimed. WP-1-02 remains PARTIAL. Next agent scope:
run and fix the complete real-source record integration and root checks.

Thirty-second coherent WP-1-02 subpackage (2026-10-24): explicit clean
GPX journal continuation now rejects multiply linked regular files before
writable reopen and rechecks both opened and named inode link counts under
the advisory writer lock. Without this guard, a valid hard-linked journal
could be continued through an alias, modifying the same inode visible from
another name or directory. Added a real-module `test_resume.c` fixture
creating a hard-link alias: continuation must return BUSY without a writer,
leave source bytes unchanged and succeed after the alias is removed.
The actual `spica_record_resume.c` source was reconstructed byte-identical
to main (Git blob 297a1f63), the defect reproduced under GCC against a
dependency-contract shim, and the patched source (Git blob 0d70753a)
passed strict GCC/Clang C99 runs, individual Clang ASan/UBSan runs and
Clang static analysis. These are isolated real-implementation host tests
with shimmed storage/probe/GPX dependencies, NOT execution of the committed
full-header regression, linked C integration suite or root `make check`.
The isolated host still cannot resolve github.com for a complete private
checkout; GitHub Actions skipped (capacity). ARM, GT-I5700 and physical
microSD durability remain MANUAL. WP-1-02 stays PARTIAL; next: run and
repair the complete real-source integration suite on an accessible checkout.

Thirty-third coherent WP-1-02 subpackage (2026-10-24): the fresh GPX
recorder no longer reserves a new journal, closes the O_EXCL descriptor,
then reopens its pathname through the permissive storage log opener.
That gap permitted a renamed/replaced name to redirect writes to an
unintended inode. A dedicated allocation-free C99/POSIX
`spica_store_log_create_new` now atomically creates and retains the
exact original fd, with an exclusive nonblocking cooperative writer
flock and initial single-link regular-file check. `spica_record_begin`
uses that fd directly until close. Both storage and GPX record fixtures
now assert duplicate/symlink refusal, inode identity, flock contention
and lock release. An isolated host POSIX fixture exercising the new
function body passed strict GCC/Clang C99, separate Clang ASan/UBSan
and static analysis; it also demonstrated retained-fd integrity
across a deliberately replaced directory entry. **The actual committed
full-module tests, record integration, root make check and ARM build
were not executed**, because the container cannot resolve github.com
for the private checkout. Actions skipped (quota). GT-I5700/microSD
power-loss and install/recovery evidence remain MANUAL. WP-1-02 is
PARTIAL; next scope is actual real-source host integration and fixes.

Thirty-fourth coherent WP-1-02 subpackage (2026-10-24): generic
SRL1 journal scan, open/reopen and explicit recovery now use
`O_NONBLOCK | O_CLOEXEC | O_NOFOLLOW` while opening caller-selected
existing paths. An unwritten FIFO no longer blocks before the existing
regular-file `fstat` check; ordinary files preserve the original
checksummed-journal behavior. A bounded `mkfifoat` regression was added
to the actual storage test source for scan/open/reopen/recovery.
An isolated Linux/POSIX host contract harness confirmed the pre-fix
blocking FIFO open (terminated by alarm) and nonblocking read/write opens,
with GCC/Clang C99, separate ASan/UBSan and Clang analyzer PASS.
The complete repository storage test, real-source record integration
and root `make check` were NOT executed: github.com DNS still prevents
fetching the private checkout into the host test container.
GitHub Actions skipped (quota); no ARM/GT-I5700/microSD evidence.
WP-1-02 remains PARTIAL. Next: run/fix actual linked GPX and root
host tests when checkout is accessible; phone evidence stays MANUAL.

Additional safe host subpackage (2026-10-24): hardened the generic SRL1
explicit torn-tail recovery used by the recorder's storage foundation.
An active cooperating writer lock or hard-link alias now refuses truncation,
a second checksum scan under an exclusive nonblocking lock plus path/inode
revalidation guards against stale-file recovery, and a file with no verified
record is never wiped to empty. Tests cover locked writers, hardlinks and
all-unverified tails. A separate isolated POSIX contract fixture passed
GCC/Clang strict C99, ASan, UBSan and Clang static analysis. The new
repository test and full make check have **not** run because the private
checkout is inaccessible over DNS; no CI, cross-build or device evidence.
WP-1-02 remains PARTIAL; next step is real-source integrated host execution.

Repository hardening (2026-10-24): explicit owner-approved torn-tail
repair now uses a nonblocking O_NOFOLLOW open after preflight inspection, so
a race replacing the journal name with an unpaired FIFO cannot hang before
the locked inode check. A GNU/Linux host-only, linker-wrapped deterministic
race fixture is included in the record package tests. The real repair C
translation unit passed GCC/Clang, ASan, UBSan and static analysis in an
isolated build with stubbed semantic probe and errno mapper; the original
source was verified against its GitHub blob. The repository-wide tests and
full linked-module integration were **not** run (container cannot resolve
github.com). Actions remain disabled due to quota. This is not ARM/GT-I5700
or physical microSD evidence. WP-1-02 remains PARTIAL.

Thirty-sixth coherent WP-1-02 subpackage (2026-10-25): a live GPX
writer handed to the host service loop was previously stranded if
spica_services_start_all failed: the loop forgot the flow on rollback and
its explicit interruption API rejected the owner as not started. The loop
now retains a fault-latched, non-pollable owner with adapters marked already
rolled back, allows exactly one explicit journal interrupt without a display
redraw, and avoids calling service stop twice. Non-recording failed starts
remain retryable. Mocked-lifecycle and real-source simulated-GPS rollback
fixtures are added. An isolated strict C99 lifecycle reproducer confirmed
the original unsafe gap and the corrected behavior under GCC/Clang, Clang
ASan, UBSan and static analysis (PASS); repository fixtures, linked
integration, full make check and ARM build have NOT run because the private
checkout remains unreachable from the host container (github.com DNS).
Actions intentionally skipped (quota); GT-I5700/microSD evidence MANUAL.
WP-1-02 remains PARTIAL; next: run the complete real-source host suites
on an accessible checkout and fix any failures.


Thirty-seventh coherent WP-1-02 subpackage (2026-10-25): a failed initial
RGB565 frame in a non-recording service loop previously stopped all service
adapters but left the internal services_started flag true. The rollback now
clears the flag before permitting a fresh start. A lifecycle assertion and
two additional **real-source** simulated-service integration scenarios check
(1) non-live first-frame rejection, complete adapter stop and clean retry,
and (2) first-frame rejection while a real SRL1 writer is already active:
the loop must preserve explicit one-shot interruption, leave the journal
unfinished and refuse GPX publication despite an error redraw. Neither
scenario binds a real framebuffer, GPS path or microSD device.

Verification this run: GitHub branch/main SHA and focused source/test
invariant review; the new C scenarios were inspected but were **not linked
or executed**, nor were the existing mock test, full package integration,
root make check or ARM cross-build. The execution container still cannot
resolve github.com for a complete private checkout. GitHub Actions were
not started (quota). WP-1-02 stays PARTIAL pending actual real-source host
test execution and any resulting fixes; device and physical durability
evidence remain MANUAL.


Thirty-eighth coherent WP-1-02 subpackage (2026-10-25): the versioned
ride-summary publisher now checks change time (`ctime`) as well as inode,
link count, size and modification time for both its held GPX descriptor
and final named GPX path. Previously a same-inode rewrite that restored
mtime and length could still produce a sidecar with stale publication
metadata. A deterministic GNU/Linux linker-wrapped `fstatat` fixture
now reproduces that mutation before sidecar linking; it must refuse it
without publishing a summary or leaving a pending file, while unchanged
GPX publication remains successful.

Executed on an isolated host copy: original GitHub `spica_record_summary.c`
(blob `b7b86cba`) and existing `test_summary.c` (blob `85973880`)
were byte-identical to the downloaded repository content. The old code
reproduced the defect (unexpected OK); patched source (blob `f1a92b3f`)
and new regression fixture (blob `db86a402`) passed GCC/Clang strict C99,
Clang ASan/UBSan, and Clang static analysis. Both the existing summary
fixture and the new regression passed in all four compilation modes;
**storage errno handling and imported project type declarations were
supplied by compatible test shims**. These are isolated real-module host
tests, **not** an execution of the linked in-repository target or full
`make check`. Full checkout remains blocked by container github.com DNS;
GitHub Actions were deliberately skipped (capacity). WP-1-02 remains
PARTIAL pending real-source full record/storage integration and root checks.
ARM, GT-I5700, physical microSD and installation/recovery stay MANUAL.

Additional WP-1-02 subpackage (2026-10-25): GPS staleness
now breaks the next GPX track segment even if the service returns no bad
sample and the silence is shorter than the GPX codec's max-gap threshold.
The guard covers both an idle clock tick and the first accepted fix after
an interval with no intervening poll. Exact stale-boundary and monotonic
rollback do not introduce a break. Added owner-stub and full real-module
simulation fixtures; corrected the owner-stub's checkpoint interval/clock
initialization so its pending-durability assertions match the production
recorder. A standalone C99 logic-contract harness (not linked to repo
modules) passed GCC, Clang, Clang ASan, Clang UBSan and Clang analyzer.
The committed fixtures, package make test/integration and root make check
remain UNEXECUTED because a private checkout cannot be obtained in this
runtime (github.com DNS failure). GitHub Actions skipped due to quota;
ARM, physical GT-I5700 and microSD evidence remain MANUAL. WP stays PARTIAL.

Additional WP-1-02 subpackage (2026-10-25): fail-closed pending GPX
output identity checks after the publisher's last source probe and before
linkat, with guarded cleanup that preserves a replaced pending name.
Expanded the existing deterministic GNU/Linux race fixture to replace the
pending name with a symlink and assert no wrong GPX, BUSY and no removal of
the replacement, followed by successful normal publication. An isolated
POSIX fd/path identity harness actually passed GCC C99, Clang C99, ASan,
UBSan and Clang static analysis; the changed real-source fixture and linked
suite were not executed. The complete private checkout still fails GitHub
DNS in the host, and GitHub Actions were skipped due to quota. WP-1-02
remains PARTIAL until actual linked host tests/fixes; physical GT-I5700 and
microSD acceptance remain MANUAL.

WP-1-02 focused GPX pending-content snapshot hardening (2026-10-25):
The C no-clobber publisher already detects a pending path replaced by a
symlink or different inode, but a non-cooperating process could append bytes
to the *same* pending inode between the completed fsync and its final link.
The publisher now remembers the pending inode's post-fsync size, mtime and
ctime and rejects changed contents immediately before linking a new GPX.
The existing GNU/Linux second-probe wrapper regression now injects a
same-inode append and checks BUSY, no GPX and cleanup of only the original
pending name; a fresh new-destination publication remains supported.
An isolated POSIX metadata-contract reproducer (not linked SpicaOS code)
passed strict GCC/Clang C99, Clang ASan, UBSan and static analysis.
**Not run:** the changed in-repository C fixture, record `make test` and
`integration`, root `make check`, ARM cross-build or any GT-I5700/
microSD evidence, because a complete private checkout remains unavailable
to the container (github.com DNS). GitHub Actions skipped (quota). This
metadata guard does not eliminate a malicious final check-to-link race in
an untrusted directory. WP-1-02 stays PARTIAL; next agent action remains
full real-source host integration and root checks on a complete checkout.

Additional GPX probe consistency subpackage (2026-10-25): the public read-only
`spica_record_probe` now rechecks its opened descriptor and caller-selected
pathname against the initial regular-file snapshot after scanning SRL1 records,
before returning an OK or TORN_TAIL result. Inode, mode, link count, size,
mtime and ctime must be unchanged. A concurrent append or atomic name swap
returns BUSY with no accepted probe metadata. This is conservative host
change detection, not an adversarial check-to-use guarantee or a replacement
for cooperative writer ownership. The real in-repo probe fixture now injects
both mutations deterministically using a GNU/Linux `--wrap=read` hook.
An isolated POSIX snapshot-helper contract test passed strict GCC and Clang
C99, Clang ASan, Clang UBSan and Clang static analysis. **The linked modified
GPX probe/record fixtures, full `make test`, `make integration`, root
`make check`, ARM cross-build and GT-I5700/microSD physical tests were NOT
executed**: the isolated container still cannot resolve github.com to obtain
the complete private checkout. GitHub Actions were intentionally skipped due
to exhausted quota. WP-1-02 remains PARTIAL; next: obtain an accessible full
checkout and run/fix all real-source linked host suites before closing it.


Repository follow-up (2026-10-26): the read-only GPX probe no longer accepts
a verified `TORN_TAIL` prefix when `close()` itself reports an I/O error.
It now returns the mapped filesystem error and clears probe metadata, as it
already did for a clean scan. A deterministic GNU/Linux fault-injection
fixture tests successful clean/torn scans, simulated close-EIO rejection and
subsequent successful reinspection, and is wired into the record package
`make test`. The previous implementation failed this regression.
Actual host execution used the modified GitHub-matching probe C and headers
plus an errno-mapping contract shim: GCC/Clang C99, Clang ASan/UBSan and
Clang static analyzer PASS. The complete linked in-repository test,
`make integration` and root `make check` remain **unexecuted** because
the container cannot access the private GitHub checkout (DNS/network).
GitHub Actions deliberately skipped (exhausted quota). No ARM, physical
GT-I5700, microSD power-loss or installation evidence is claimed.
WP-1-02 remains PARTIAL; next: execute/fix full real-source host checks.


Host-only GPX exporter publication-outcome hardening (2026-10-26):
`scripts/gpx_journal.py` now reports an explicitly uncertain publication
(`PublicationUncertain`) when directory fsync/close or owned pending-file
cleanup fails *after* the no-clobber link is created. An operator must inspect
the destination and pending name rather than treating this as a safe failed
export. Three deterministic POSIX fault-injection cases have been added to
the existing host exporter test file (post-link directory fsync, post-link
pending unlink, and pre-link source guard). An isolated copy of the changed
publication function passed all 3 host contract checks after reproducing
two wrong error classifications in the baseline. The committed full Python
module/tests and root `make check` were not executed because private GitHub
checkout remains unavailable (github.com DNS); GitHub Actions skipped
(quota). No ARM, GT-I5700, microSD power-loss or install evidence is claimed.
WP-1-02 remains PARTIAL; next: full real-source `make test`/
`make integration`/`make check` on an accessible checkout and fixes.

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

### ⬜ WP-1-04 — Physical-key-first navigation

Scope:
- all essential ride flows operable through logical key actions,
- start/pause/resume/stop confirmation,
- page switching,
- map/data-page switching,
- touch remains optional convenience rather than a hard requirement.

### ⬜ WP-1-05 — GPX course parser and course geometry

Scope:
- load a course from microSD/file,
- bounded parsing suitable for low RAM,
- distance along route and nearest-segment calculation,
- distance-to-course/off-course threshold,
- deterministic route fixtures.

### ⬜ WP-1-06 — Offline raster map pack and reader

Scope:
- define a Spica-friendly offline tile-pack format,
- host pack/preprocess tool,
- bounded target-side tile lookup/cache strategy,
- north-up rendering first,
- current position/course overlay contract,
- no online map dependency during a ride.

### ⬜ WP-1-07 — Course guidance and off-course UI

Scope:
- draw loaded course on map,
- current position/heading,
- distance to course and bearing/back-to-course guidance,
- off-course warning with hysteresis,
- distance remaining, route progress and estimated time to route end when route data permits,
- distance to next route point/cue when data permits,
- replay/simulated route tests.

### ⬜ WP-1-08 — Elevation profile and climb calculations

Scope:
- GPS altitude displayed with accuracy caveat,
- use course elevation when provided,
- current position on profile,
- ascent remaining from route data,
- simple climb segmentation/calculation,
- no barometric-altitude claim.

### ⬜ WP-1-09 — Settings and local persistence

Scope:
- versioned settings schema,
- units, auto-pause threshold and display preferences,
- safe defaults/migration,
- atomic persistence using Gate 0B storage primitive,
- no cloud/backend dependency.

### ⬜ WP-1-10 — Course selection and ride-storage UX

Scope:
- list/select GPX courses from microSD/local storage,
- explicit free-ride path with no course selected,
- remember the last/recent course without making it mandatory,
- clear handling for missing/corrupt course files and unavailable/full storage,
- deterministic ride-file naming and saved-summary metadata presentation,
- physical-key-first selection flow with touch as an optional convenience.

### ⬜ WP-1-11 — Direct SpicaBike appliance startup

Scope:
- start SpicaBike directly from the minimal userspace once required services are available,
- keep a safe diagnostic/fallback path when the application cannot start,
- do not require a desktop environment or network service,
- preserve bounded startup and low-memory behavior,
- keep the later multi-module SpicaOS launcher optional rather than an MVP dependency.

### 🧑 MANUAL WP-1-12 — SpicaBike physical ride validation

Dependency: verified target adapters from WP-0B-08 plus the repository-side Gate 1 packages used by the ride flow.

Verify on GT-I5700:
- real GPS fixes,
- direct boot/start into the SpicaBike ride flow,
- route selection from microSD and free-ride flow,
- screen/key usability,
- GPX recording to microSD,
- 30+ minute ride stability,
- battery/runtime observations,
- sunlight readability,
- mount/weather practical notes.

---

## GATE 2 — Connectivity and optional sensor expansion

This gate is intentionally post-MVP and non-blocking for the first offline SpicaBike release. Its autonomous packages stay deferred until an offline release candidate has reached Gate 4, unless the user explicitly selects this gate.

### ⏸ WP-2-01 — Wi-Fi/Bluetooth userspace contracts

Scope:
- isolate connectivity state from application domain,
- explicit offline-first behavior,
- bounded reconnect/backoff policy,
- no proprietary blob redistribution,
- host state-machine tests.

### ⏸ WP-2-02 — SpicaBridge protocol

Goal: optional bridge for modern BLE cycling sensors without making the base product dependent on it.

Scope:
- documented protocol for heart rate, speed, cadence and power,
- transport-neutral framing/versioning,
- Bluetooth Classic SPP or Wi-Fi adapter boundary,
- invalid/stale sensor handling,
- replay fixtures and compatibility notes.

### ⏸ WP-2-03 — External sensor data integration

Scope:
- merge optional sensor data into ride model,
- source precedence/fallback rules,
- data pages for HR/cadence/power,
- ride remains usable when bridge disappears,
- no false native BLE/ANT+ claim for GT-I5700.

### ⏸ WP-2-04 — Built-in compass/accelerometer integration

Scope:
- expose optional orientation/motion data behind a small service interface,
- use compass heading only where it improves low-speed/navigation behavior and physical evidence supports it,
- keep accelerometer uses such as wake-on-movement or ride-event markers optional,
- add replay/simulation fixtures,
- do not make motion sensors a dependency for core GPS ride recording.

### 🧑 MANUAL WP-2-05 — Physical connectivity/sensor evidence

- Wi-Fi firmware/NVRAM obtained legally by owner,
- Wi-Fi DHCP,
- Bluetooth/rfkill,
- built-in compass/accelerometer device evidence,
- optional ESP32 bridge test,
- reconnect/power observations.

---

## GATE 3 — Appliance shell and polish

### ⬜ WP-3-01 — Minimal SpicaOS launcher/shell

Scope:
- full-screen 320x480 launcher,
- SpicaBike as primary module,
- status strip for battery/time/connectivity,
- physical-key navigation,
- fast startup and low memory design.

### ⬜ WP-3-02 — Power/outdoor behavior

Scope:
- dim/blank policy,
- screen-off ride recording without losing GPS/log state,
- wake on essential input,
- external USB-power state,
- keep cellular/network radios disabled unless an enabled feature needs them,
- ride-safe prevention of accidental sleep/exit,
- high-contrast mode and burn/power-conscious refresh behavior.

### ⬜ WP-3-03 — Diagnostics and support bundle

Scope:
- safe device report without secrets,
- build/version/source-revision display,
- log-size bounds/rotation,
- export diagnostics to microSD,
- never include personal ride data by default.

### 🧑 MANUAL WP-3-04 — Resource/performance acceptance

Measure on device:
- idle and active RAM,
- startup time,
- GPS+display runtime,
- map rendering responsiveness,
- thermal behavior,
- storage usage.

---

## GATE 4 — Installation and releases

Repository packaging/documentation may proceed before every MANUAL check is complete, but no artifact may be described as a physically verified/flashable SpicaBike release candidate until WP-0A-07 recovery prerequisites and WP-1-12 physical ride validation are complete.

### ⬜ WP-4-01 — Release artifact contract

Scope:
- versioned bundle layout,
- kernel/rootfs/app/build metadata,
- SHA-256 manifest,
- exact pinned source revisions,
- reproducible packaging instructions,
- distinguish experimental build from physically verified candidate.

### ⬜ WP-4-02 — Safe installation/recovery documentation

Scope:
- backup prerequisites,
- restore/recovery decision tree,
- explicit destructive-step warnings,
- no unattended flash command,
- artifact/hash verification before any manual install.

### 🧑 MANUAL WP-4-03 — Installation/upgrade/recovery evidence

Dependency: completed recovery baseline from WP-0A-07 and a physically validated SpicaBike flow from WP-1-12.

Requires owner and actual GT-I5700:
- tested backup,
- tested restore,
- install candidate,
- failed-boot recovery exercise,
- upgrade path with retained user data where applicable.

---

## FUTURE / OPTIONAL APPLIANCE MODULES

### ⏸ WP-FUTURE-01 — Home Assistant/MQTT panel

Only after the base shell and networking are stable.

### ⏸ WP-FUTURE-02 — Network monitor / remote control

Only after the base shell and networking are stable.

### ⏸ WP-FUTURE-03 — Offline media/control module

Only after audio/storage support is physically verified.

### ⏸ WP-FUTURE-04 — Advanced ride/navigation features

Later, after the MVP is stable:
- target-average/pace comparison,
- laps and manual segments,
- richer GPX/TCX course-point instructions,
- host-side generation of simple turn cues.

### ⏸ WP-FUTURE-05 — FIT and service-friendly export

Add FIT or other export formats only after GPX recording/recovery is stable and resource cost is measured.

### ⏸ WP-FUTURE-06 — Vector maps and local-routing experiments

Only after framebuffer/RAM benchmarks exist. Keep raster/offline course navigation as the supported MVP path; local route calculation remains experimental.

---

## ONGOING RULES

### 🔁 WP-X-01 — Documentation/status synchronization

Every functional package updates affected docs and `docs/STATUS.md`.

### 🔁 WP-X-02 — Evidence honesty

Never promote static/host/cross-build evidence to physical-device evidence.

### 🔁 WP-X-03 — Low-resource review

Every target-side feature considers ARMv6 CPU, RAM, storage, startup time and battery impact.

### 🔁 WP-X-04 — Recovery-path protection

No autonomous change may weaken the no-flash/no-destructive safeguards.

---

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
