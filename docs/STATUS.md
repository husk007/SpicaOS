# SpicaOS implementation status

Last updated: 2026-10-30

## Project state

SpicaOS is in repository/bootstrap and host-build preparation. No physical-device SpicaOS boot, flash or ride test is claimed.

The primary product target is the offline `SpicaBike` bicycle computer. Repository work should prefer host-testable domain logic and hardware abstractions so progress can continue safely before the GT-I5700 bring-up is complete.

## Implemented in the repository

- pinned public GT-I5700 Linux 3.0 kernel baseline and defconfig reference,
- pinned OpenFIMG and historical device-tree references,
- Buildroot ARM1176JZF-S rootfs baseline,
- source-fetch, rootfs, kernel and packaging script skeletons,
- minimal rootfs overlay with boot message and `spica-info`,
- hardware, architecture, bring-up and bike-computer design notes,
- canonical agent rules and package-based ROADMAP,
- Buildroot reproducibility setting, post-configuration guard, and rootfs build hash manifest,
- explicit Buildroot ARM EABI + VFPv2 post-configuration guards and negative fixtures,
- explicit GCC 12.x/binutils 2.40 Buildroot toolchain pinning for the first legacy-kernel attempt,
- deterministic kernel-toolchain selection and `out/kernel/TOOLCHAIN.txt` fingerprinting,
- host-testable SpicaBike service contracts plus a bounded deterministic simulator.
- host-testable RGB565 320x480 software renderer with clipped primitives, bitmap/text drawing and deterministic snapshot fixture.
- crash-safe bounded local storage primitives with deterministic journal tests,
- host-testable battery/power normalization and advisory display policy with replay fixtures.
- host-testable ride state/metrics engine with GPS replay and bounded auto-pause policy.
- bounded GPX 1.1 codec, host-only read-only journal exporter/recovery tool, and portable journal-backed C writer with periodic/explicit checkpoints (WP-1-02 remains PARTIAL).

WP-1-02 original **linked recorder/GPX/storage core** evidence (2026-10-30): Eight GitHub `main` `34353c80` source, header and test blobs matched their Git SHA-1. The unchanged repository `test_record.c` executed against the **real linked** record, GPX and storage C implementations under GCC 14.2, Clang 17, Clang ASan and Clang UBSan: all **PASS** (original test output observed four times). Clang analysis of the three implementations **PASS**; original `--emit` generated both SRL1 fixtures. This is stronger than standalone package/model evidence but **not** full recorder `make test`, linked SpicaBike/owner/ride integration, root `make check`, ARM build or physical GT-I5700/microSD testing. GitHub Actions skipped due quota; physical durability/installation/recovery still MANUAL. [Exact manifest and commands](evidence/WP-1-02-record-core-current-main-2026-10-30.md). WP-1-02 **PARTIAL**.

WP-1-02 C GPX post-link journal source guard (2026-10-30): The publisher
now checks the held and named SRL1 source after each directory fsync,
returning DURABILITY_UNKNOWN with cleared result metadata when a concurrent
writer changes the journal after the GPX hardlink becomes visible. A
checked-in GNU/Linux --wrap=fsync regression injects valid appended source
points at both sync boundaries, checking whether staging evidence remains
and whether the output is treated as uncertain. The extracted four-case
POSIX stat/snapshot contract passed GCC 14.2, Clang 17, Clang ASan, Clang
UBSan and Clang static analysis. **The modified in-repository publisher
fixture, full record suite, linked SpicaBike integration, root make check
and ARM cross-build were NOT RUN** (complete private checkout unavailable
to this host). Actions skipped due quota; device/microSD power-loss and
install/recovery remain MANUAL. WP-1-02 stays PARTIAL.

WP-1-02 post-link journal pathname replacement regression (2026-10-30):
Expanded the actual GNU/Linux `test_publish_probe_swap.c` fixture to rename
the original locked SRL1 source and place a byte-identical, same-size copy
under `ride.srl` after the first **or** second directory fsync. A successful
publisher must not certify this changed inode: both cases require
DURABILITY_UNKNOWN, cleared publication metadata and the correct staging
evidence. The committed regression cases have **NOT RUN** on the complete
repository because the local execution container cannot fetch the private
checkout. An extracted source-inode replacement helper was compiled and
executed separately: GCC, Clang, Clang AddressSanitizer, Clang
UndefinedBehaviorSanitizer and Clang static analysis **PASS**. This was
**not** the original publisher fixture or linked integration; root `make
check`, cross-build and device tests remain unverified. GitHub Actions
skipped (quota), microSD/power-loss and install/recovery still MANUAL.
WP-1-02 remains PARTIAL.

## Evidence currently available

WP-1-02 current-main SRL1 storage host package evidence (2026-10-30): The real, original six-file storage package at GitHub `main` `eccd8bde` was reconstructed using authenticated file API blobs with six Git SHA checks PASS. Its checked-in Makefile built and executed all **three** storage test binaries with GCC 14.2, Clang 17, Clang ASan and Clang UBSan — all **PASS**; Clang static analyzer PASS; close/fsync fault suite separately executed PASS. These are **host package tests**, not linked GPX/record/ride/SpicaBike tests. Repository `make check`, record integration, ARM cross-build and physical microSD/GT-I5700 remain NOT RUN / MANUAL. GitHub Actions skipped (quota). [Exact source hashes and commands](evidence/WP-1-02-storage-current-main-2026-10-30.md). WP-1-02 **PARTIAL**.


WP-1-02 queued stale input release / unfinished-journal consent (2026-10-30):
The host service-loop ignores logical key events older than the most recently
accepted event for that key. An unmatched release cannot satisfy two-step
confirmation before leaving an unfinished journal. Deterministic mock and
linked real-source replay regressions have been checked in but NOT RUN.
Actually executed: isolated hand-extracted C99 key-edge contract with GCC,
Clang, combined Clang ASan/UBSan and Clang static analysis PASS; old logic
failed the stale-release assertion. This is NOT in-repository linked test
evidence. Full make check, ARM build and GT-I5700 key testing NOT RUN;
Actions intentionally skipped (quota). WP-1-02 stays PARTIAL.

WP-1-02 clean SRL1 recovery in-place rewrite guard (2026-10-30):
A clean scan's verified byte offset is no longer returned when a same-inode,
same-length journal rewrite becomes visible in mtime or ctime before the
final name check. Such a mismatch returns BUSY with zero output, preserving
both records. A deterministic GNU/Linux read-wrapper regression was added
to the existing storage suite; it has NOT RUN in the full checkout.
Actually executed: isolated C99/POSIX timestamp contract with GCC, Clang,
Clang ASan, Clang UBSan and Clang static analysis PASS; old predicate
reproduces the acceptance bug. No complete storage suite, linked
GPX/storage/ride/SpicaBike, repository make check or ARM cross-build ran
(private GitHub checkout blocked by host DNS). Actions skipped (quota),
GT-I5700/microSD power-loss and install/recovery MANUAL. WP-1-02 PARTIAL.

WP-1-02 pause before first GPS point / test coherence (2026-10-30):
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

WP-1-02 queued GPS fix after pause (2026-10-30):
The GPX codec now retains the monotonic time of the latest accepted pause
until a strictly later GPS point is recorded. Queued pre-pause GPS fixes,
equal-time fixes and backward second pauses are INVALID without emitted
GPX bytes, a changed segment anchor or a new journal record. The codec
and recorder fixtures check these cases and normal resumption.
Actually executed: targeted C99 harness compiled the real GPX implementation
and header reconstructed byte-for-byte from main blobs
1807c23cab9fb437e41a69d222c08d1b74f3cb73 and
306c07008bdef11ada20dcdf35815a7b3a9e375d, using equivalent reduced
service declarations. The original codec failed the regression; the
corrected codec passed GCC, Clang, Clang ASan, Clang UBSan and Clang
static analysis. This is actual GPX-source unit evidence, NOT execution
of the checked-in GPX/recorder fixtures, full GPX-package make test,
linked GPX/storage/ride, root make check or ARM cross-build. Full private
checkout remains inaccessible via github.com DNS; Actions intentionally
skipped (quota). GT-I5700, microSD power-loss and installation/recovery
stay MANUAL. WP-1-02 remains PARTIAL; next run/fix real linked host suites.

WP-1-02 GPS UTC/monotonic motion bound (2026-10-30):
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


WP-1-02 writable journal close outcome (2026-10-30):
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

WP-1-02 resume cleanup-close uncertainty (2026-10-30):
When a locked journal continuation fails snapshot revalidation, a subsequent
close EIO now yields SPICA_STORE_DURABILITY_UNKNOWN, not the earlier BUSY.
The one-shot recorder remains consumed. The GNU --wrap=close in-repository
regression exercises this exact failure after a semantic source mutation,
while keeping the existing ordinary BUSY case. The modified in-repository
fixture and actual linked record/GPX/storage/ride code were NOT RUN in a
complete checkout; a separate real POSIX close-wrapper contract passed
strict GCC, Clang, Clang ASan/UBSan and Clang static analysis. Root make
check and ARM cross-build NOT RUN (private checkout inaccessible to host
DNS), Actions intentionally skipped (quota). Physical GT-I5700/microSD
power-loss and install/recovery tests stay MANUAL. WP-1-02 PARTIAL;
next: full trusted-source linked host verification and regression repairs.


WP-1-02 SRL1 recovery post-truncate close error (2026-10-29):
The generic torn-tail recovery now reports DURABILITY_UNKNOWN and clears its
output if its writable descriptor fails close after truncate and successful
file/directory syncs. Existing checksum/lock/path guards are unchanged.
The in-repository GNU linker fault fixture injects EIO at the second
(recovery write-fd) close, checks that the journal was shortened and that
read-only reinspection succeeds without a destructive retry. The new checked-in
fixture has NOT RUN on the full source checkout. An isolated host POSIX
contract using real truncate/fsync and a wrapped close passed strict GCC,
Clang, Clang ASan, UBSan and static analysis; the old IO classification
failed the regression. This is not linked storage or GPX/ride evidence.
Full root make check, actual storage/record integration and ARM cross-build
NOT RUN (private checkout inaccessible to host DNS). GitHub Actions
intentionally skipped (quota); GT-I5700/microSD power loss, flashing,
install/recovery remain MANUAL. WP-1-02 stays PARTIAL; next full-source
host integration and fixes.

WP-1-02 GPS UTC gap segment boundary (2026-10-29):
The GPX writer now splits a track segment when accepted GPS UTC timestamps
advance by more than `max_gap_ms`, even if the supplied monotonic ticks
are evenly spaced. Before this change the deterministic four-point
regression failed on the third point; after the change, the identical
source-matched GPX package passed GCC 14, Clang 17, Clang ASan and Clang
UBSan `make test`, plus Clang static analysis. The source, headers,
Makefile, existing suite and golden fixture were reproduced locally with
GitHub-matching blob identities. This is actual GPX package host-test
evidence, not linked record/storage/ride integration. Root `make check`
and ARM cross-build were NOT RUN because full private source checkout
cannot resolve github.com from the local execution host. GitHub Actions
skipped due to quota; physical GT-I5700, microSD power-loss and install/
recovery remain MANUAL. WP-1-02 remains PARTIAL; next: full linked host
integration when a complete trusted checkout becomes available.


- Repository/static evidence: present for the checked-in bootstrap/configuration and toolchain policy.
- Host build evidence: the WP-0B-01 service package compiles and its deterministic host test passes; a clean rootfs + kernel cross-build is still not recorded.
- Physical GT-I5700 evidence: limited non-destructive USB evidence exists. Normal Android boot enumerated as Samsung `04e8:681c` with `ttyACM0`; Download Mode enumerated as `04e8:6601`. Heimdall detected the device but its PIT/protocol initialization failed with `Unexpected handshake response!`. No SpicaOS boot is claimed.
- Flash/install/recovery evidence: none; no internal write was performed.

Do not infer a successful build or device boot from the existence of scripts/configuration.

## Current agent-actionable focus

**WP-1-02 (PARTIAL):** The **original GPX package and original storage package** now have source-matched, locally executed host tests documented separately: [GPX evidence](evidence/WP-1-02-gpx-current-main-2026-10-30.md) and [storage evidence](evidence/WP-1-02-storage-current-main-2026-10-30.md). The missing agent-actionable acceptance is still **real linked record/ride/SpicaBike tests on trusted complete sources**: `make -C apps/bike/record test`, `make -C apps/bike/record integration` and repository `make check`. Diagnose and fix any regressions. Attempt `make doctor` and an ARM cross-build only when that environment is available. Do not treat isolated contracts, GPX-only or storage-only tests as evidence of linked behavior.

The current host cannot clone the private full repository due to GitHub DNS; it can retrieve individual blobs through the authenticated connector. This is a transient infrastructure limitation, **not** a reason to stop the runner or mark incomplete tests as passed. GitHub Actions remain intentionally uninvoked (quota). GT-I5700/microSD power-loss and install/recovery are **MANUAL**.

Chronological evidence previously accumulated under this focus heading remains in [the focus history](history/WP-1-02-agent-focus-through-2026-10-30.md). The detailed WP-1-02 status ledger is [archived separately](history/WP-1-02-status-through-2026-10-30.md).

## Current manual dependencies

- clean Linux/WSL2 cross-build evidence,
- remaining physical inventory: firmware/baseband/build, recovery-mode behavior, partition/layout evidence and exact boot/recovery constraints,
- tested stock recovery/restore procedure before any internal flash,
- physical framebuffer/input/GPS/microSD/power evidence,
- verified GT-I5700 target-adapter bindings after that evidence is captured.

## Safety status

There is intentionally no autonomous flash path. Any future operation that writes bootloader, radio, recovery, partition table or internal flash remains owner-controlled and MANUAL.

## WP-0A-03

Status: DONE on merge of PR #4. Offline repository checks, shell syntax validation, generated-directory checks and deterministic version/Buildroot fixtures are implemented. In a fresh local checkout, `make check` passed, including `tests/preflight.sh` and `bash -n`. ShellCheck was unavailable. `make doctor` ran and reported missing `bc` and `cpio`, so no cross-build was attempted. No physical GT-I5700 or install/recovery evidence is claimed.

## WP-0A-04

Repository scope: Buildroot 2024.02.1 configuration remains ARM1176JZF-S, ARM EABI with VFPv2, uClibc-ng and Linux 3.0.101 headers. Explicitly enabled its experimental `BR2_REPRODUCIBLE` option and disabled the optional target-side uClibc utilities. The rootfs script checks the effective configuration after `olddefconfig`, including the ARM EABI/VFPv2 selections, rejects lost baseline settings, and writes `out/buildroot/images/BUILD-MANIFEST.txt` only after both expected images exist. The manifest records the Buildroot source commit plus SHA-256 of the input defconfig, effective `.config`, `rootfs.cpio.gz` and `rootfs.tar`. A failed build removes the previous manifest before starting.

Host evidence: `make check` passed, including positive/negative config fixtures and a repeatable manifest test that also rejects a missing image. `bash -n` passed for the host scripts. ShellCheck was unavailable. `make doctor` was run and found missing `bc` and `cpio`; no rootfs cross-build, two-build byte comparison or GT-I5700 test was performed. Buildroot labels reproducibility experimental and limits it to matching output paths. Full build evidence remains in MANUAL WP-0A-06.

## WP-0A-05

Status: DONE on merge of PR #7.

Audit results:
- the pinned kernel is Linux 3.0.101,
- `gt_i5700_defconfig` enables ARMv6, AEABI, VFP, stack protector and ARM unwind,
- the ARM kbuild logic explicitly selects ARM mode/ARMv6 and uses compiler-option probes,
- Buildroot 2024.02.1 defaults selected for this target resolve to GCC 12.3.0 and binutils 2.40.

Repository changes:
- `config/buildroot_defconfig` now explicitly selects GCC 12.x and binutils 2.40 instead of relying on release defaults,
- preflight rejects loss/change of those selections and fixtures cover the pins,
- `scripts/build-kernel.sh` no longer silently takes an arbitrary first `arm*-gcc`; zero or multiple Buildroot candidates fail loudly,
- an explicit `CROSS_COMPILE` override remains possible but is clearly identified as an override,
- the default Buildroot path verifies ARM target, GCC 12.x and binutils 2.40 and records the exact compiler/linker fingerprint in `out/kernel/TOOLCHAIN.txt`,
- `docs/KERNEL_TOOLCHAIN.md` defines the failure, fallback and minimal-patch policy.

Verification performed for this package: `make check` passed in an isolated local reconstruction using the current branch scripts/config/fixtures and the repository required-path contract; `bash -n scripts/build-kernel.sh` passed. ShellCheck was not available in that environment. No rootfs/kernel cross-build was performed, so GCC 12.3.0/binutils 2.40 remain a reproducible first-attempt baseline rather than proven kernel-build compatibility. No compatibility patch was added because no concrete compiler failure has yet been observed. Cross-build evidence remains MANUAL WP-0A-06.

## Audit 2026-10-03 — ROADMAP/code alignment

A full repository/ROADMAP comparison found and corrected these mismatches:

- the effective Buildroot validator did not enforce the configured ARM EABI and VFPv2 selections; guards and negative fixtures were added,
- the required-path repository check omitted several canonical build/bring-up/overlay files; its inventory was expanded,
- `apps/bike/README.md` still referenced the retired pre-WP roadmap label `P10`,
- physical USB/Download Mode evidence from 2026-09-29 was missing from bring-up/status documentation,
- the roadmap lacked the post-bring-up package that binds host-tested services to verified GT-I5700 device paths,
- the SpicaBike MVP lacked explicit work packages for course selection/storage UX and direct appliance startup,
- design-only later items (built-in motion/orientation sensors, laps/segments/turn cues, FIT export and vector/local-routing experiments) are now tracked as deferred work instead of remaining unowned prose.

Verification performed for that audit: the modified preflight validator was syntax-checked and exercised in a local minimal fixture harness; the valid ARM1176/EABI/VFPv2 configuration passed, while configurations with EABI or VFPv2 removed were rejected. A full repository `make check` was not rerun from the private GitHub checkout in that environment.

No application feature was marked complete by that audit.

## WP-0B-02 — GPS/NMEA service with replay tests

Repository scope is complete: bounded RMC/GGA parsing, checksum/framing validation, GPS fix fields, invalid/stale handling, deterministic replay fixtures and a generic byte-source boundary without GT-I5700-specific assumptions.

Verification: `make -C apps/bike/gps test` was run against this branch implementation and returned `Spica NMEA GPS host tests: OK` using C99 with `-Wall -Wextra -Werror -pedantic -O2`. A fresh full `make check` could not be run later because the local checkout could not resolve `github.com`, so it is not recorded as passed. No cross-build or physical GT-I5700 GPS test was performed.

## WP-0B-03 — Input event abstraction

Repository implementation: key/touch mapping to logical actions, monotonic long-press/repeat, bounded queue with backpressure, synthetic event replay fixture and deterministic tests. Fixture IDs are synthetic, not GT-I5700 key codes.

Executed host checks (2026-10-09): `make -C apps/bike/input test` PASS (C99, `-Wall -Wextra -Werror -pedantic -O2`), `Spica input host tests: OK`; separate UndefinedBehaviorSanitizer and AddressSanitizer runs PASS when run in the package directory. Local verification reconstructed the package from byte-identical GitHub blobs (source, test, fixture, Makefile and both include headers were SHA-verified); full repository `make check` was unavailable because `git ls-remote` failed DNS resolution. No ARM cross-build, physical GT-I5700 input test or install/recovery test was performed. Device-specific key/touch binding and recovery evidence remain MANUAL.


## WP-0B-04 — Framebuffer-compatible rendering core

Repository scope is complete: a portable C99 RGB565 software canvas supports bounded 320x480 caller-owned buffers, clipped drawing, MSB-first 1-bit bitmaps, scaled 5x7 text and deterministic host snapshot verification. It produces the existing display-service frame contract while deliberately avoiding guessed GT-I5700 framebuffer paths, byte order or page-flip behavior.

Verification recorded for the implementation branch: `make -C apps/bike/render test` PASS, `make -C apps/bike/render snapshot` PASS, strict C99 build with `-Wall -Wextra -Werror -pedantic` PASS, and separate AddressSanitizer/UndefinedBehaviorSanitizer runs PASS. The renderer is now wired into the central repository check. GitHub Actions were not used because the project Actions limit is exhausted. No ARM cross-build or physical GT-I5700 display test was performed; physical framebuffer binding/performance remains MANUAL evidence under later bring-up/adapter packages.

## WP-0B-05 — Storage and crash-safe file primitives

Repository scope completed on merge: bounded POSIX/C99 atomic state replacement (exclusive pending file, fsync+rename+directory fsync), versioned checksummed append journal, explicit checkpoint and torn-tail recovery, conservative removable-storage errno mapping, and integration into `scripts/check.sh`. All paths are confined to caller-provided directories and explicitly named regular files; no device autodetection, phone writes, or flashing is implemented.

Host evidence (2026-10-22): `make -C apps/bike/storage test` using GCC and Clang PASS; standalone AddressSanitizer PASS and UndefinedBehaviorSanitizer PASS in an isolated local copy recovered from the package bundle. The C implementation, public header and Makefile matched the GitHub branch blob SHAs; the local test source was an earlier, behavior-equivalent revision rather than byte-identical with GitHub's current test file. GitHub's current tests and the complete repository `make check` could not be executed from a fresh GitHub checkout because DNS lookup for github.com failed in the container. Previous WP branch reports also recorded PASS for its tests; these are separate from the checks performed today. GitHub Actions deliberately not run due to exhausted capacity.

Evidence not claimed: ARM/rootfs cross-build, real microSD removal/fault injection, fsync durability under actual power loss, physical GT-I5700 and install/recovery. Filesystem-specific behavior stays MANUAL. WP-1-02 owns actual GPX serialization and ride persistence policy.

## WP-0B-06 — Battery/power state contract

Repository scope completed for WP-0B-06: a portable allocation-free C99 battery/power sample normalizer, explicit unknown/present/absent and charging states, bounded monotonic-timestamp monitor with stale/unavailable and clock-rollback handling, plus advisory KEEP/DIM/BLANK display policy. Blanking is opt-in and the module performs no device I/O. Deterministic replay and edge-case fixtures, package README/Makefile and integration into the repository `scripts/check.sh` are present. Physical target adapters remain gated by WP-0B-07/WP-0B-08.

Verified host evidence (2026-10-23): `make -C apps/bike/power test` PASS with GCC C99 and Clang C99; separate Clang AddressSanitizer and UndefinedBehaviorSanitizer runs PASS; `clang --analyze` PASS without findings. The tested implementation, header, Makefile, README, tests and fixture were verified byte-identical to the GitHub branch using Git blob SHA checks. `bash -n scripts/check.sh` validates shell syntax; a fresh full repository `make check` was not run because `git ls-remote` could not resolve github.com in the execution container. GitHub Actions were deliberately not run due to exhausted capacity.

Not claimed: ARM/kernel/rootfs cross-build, physical GT-I5700 battery, external supply, charging, backlight timing, runtime/power draw, flash or install/recovery evidence. Those require owner-controlled device bring-up and MANUAL validation.

## WP-1-01 — Ride state machine and core metrics

Repository/host scope completed on merge: bounded allocation-free C99 idle/ready/recording/paused/stopped engine, current/average/maximum ground speed, trip distance, elapsed and moving time, configurable auto-pause/resume hysteresis and explicit manual pause. Distance is calculated only between fresh, plausible GPS coordinates during recording; invalid/stale fixes, clock rollback, implausible jumps and GPS gaps cannot silently add distance. Elapsed time is monotonic and moving time is bounded by GPS freshness; no GT-I5700 hardware binding is assumed.

Host evidence (2026-10-23): isolated package replay from the authored source with GCC C99 and Clang C99 PASS; separate Clang AddressSanitizer PASS, UndefinedBehaviorSanitizer PASS and `clang --analyze` PASS without findings. Fixture covers stop/start, auto-pause/resume, invalid/stale data, position outliers, clock rollback, long gaps and configuration validation. The same authored C/header/test/fixture content is committed and integrated in `scripts/check.sh`. Full repository `make check` was unavailable because the container could not resolve `github.com` for a checkout; GitHub Actions intentionally not run due to exhausted capacity.

Not claimed: ARM cross-build, real-world GPS accuracy, physical GT-I5700 ride or install/recovery validation. GPX persistence is separate WP-1-02; hardware evidence remains MANUAL.


## WP-1-02 — Crash-resilient GPX ride recording

**Current status: PARTIAL.** Implemented repository-side contracts include bounded GPX 1.1 serialization, sampling/UTC/pause segment controls, checksummed SRL1 journaling and checkpoints, read-only semantic validation, explicit owner-controlled restart or partial-tail repair, no-clobber GPX/summary publication and host-simulated ride-owner/startup/service flow.

**New in-place rewrite guard (2026-10-30):** Clean SRL1 recovery rechecks mtime/ctime as well as single-link inode and size; the new GNU/Linux fault-injection regression is checked in but has not been executed on the complete repository. Isolated POSIX metadata checks passed GCC/Clang/ASan/UBSan/static analysis. No new linked test evidence is claimed.

**Evidence distinction:** Past focused source-matched GPX and storage package tests, selected POSIX fault injections and standalone model checks are recorded in the unmodified historical ledger. They do **not** constitute a successful current linked GPX/storage/ride/SpicaBike integration run. Full repository `make check` and ARM cross-build are still unverified on a complete current checkout. No extra host suites were executed for this history-only reorganization. GitHub Actions intentionally remain unused (exhausted quota).

**New current-source host evidence (2026-10-30):** Reconstructed the complete GPX host package from six exact current-`main` GitHub blobs (code, headers, test, fixture and Makefile), individually SHA-verified before running its original compiled C test suite. `make -C apps/bike/gpx test`: **PASS** with GCC 14.2, Clang 17, Clang AddressSanitizer and UndefinedBehaviorSanitizer; Clang static analyzer: **PASS**. This is actual real-source *GPX package* execution, not an isolated policy model. See [command and blob manifest](evidence/WP-1-02-gpx-current-main-2026-10-30.md). The reconstructed subset contains **no** complete recorder/storage/ride/simulation link, therefore storage/record tests, linked integration, full `make check` and cross-build are **NOT RUN**. The earlier evidence ledger remains unchanged and WP-1-02 is **PARTIAL**.

**Outstanding:** Execute the actual package/integration suites from a complete trusted snapshot; fix any failures and record precise evidence levels. Physical GT-I5700, microSD sudden-power-loss, boot, installation and recovery require separate MANUAL evidence. Never infer those from emulator or host tests.

**Historical evidence preserved verbatim:** [WP-1-02 status ledger through 2026-10-30](history/WP-1-02-status-through-2026-10-30.md), [former agent-focus ledger](history/WP-1-02-agent-focus-through-2026-10-30.md), [ROADMAP WP-1-02 ledger](history/WP-1-02-roadmap-through-2026-10-30.md).

## WP-1-03 — Host 320x480 ride dashboard (2026-10-26)

**PARTIAL.** Added allocation-free C99 ride-dashboard view above the existing
RGB565 canvas API. Current speed (km/h) is prominent; the caller configures
two distance/time/average/maximum speed fields. The screen displays explicit
GPS availability/staleness, ride mode, battery percent/charging and a
monochrome high-contrast sunlight mode. Resumed rides report SESSION ONLY
without claiming whole-trip metrics. No hardware path or storage operation.

**Actually executed:** authored source and tests compiled/reran under strict
GCC C99 and Clang C99: mock-renderer contract fixture PASS, 320x480 pixel
FNV64 snapshot fixture PASS (normal and sunlight modes). Clang static
analyzer of dashboard source PASS. Git blob SHAs of the tested dashboard
source/header/test/Makefile matched the GitHub objects. The pixel run used
an equivalent local copy of the Gate 0B software renderer, not a fully
verified fresh-checkout GitHub build; therefore this is host-isolated
rather than complete-source integration evidence.

**Not executed:** complete checkout make -C apps/bike/dashboard test,
root make check, WP-1-02 linked recorder integration, cross-build and
physical GT-I5700/microSD/UI acceptance. Private GitHub checkout remains
unavailable to the local container (DNS/network). GitHub Actions deliberately
skipped (quota). Next agent-safe WP-1-03 step: real-source linked verification
and host ride-runtime snapshot/data-page integration when a complete checkout
is accessible. WP-1-02 remains PARTIAL, unchanged by this UI subpackage.


## WP-1-02 — Read-only ride metrics snapshot for future UI (2026-10-26)

**PARTIAL.** Added `spica_record_runtime_metrics_snapshot` to copy a bounded
in-memory ride-engine metrics value from the recorder runtime without I/O.
The accessor accepts only consistent active RECORDING/PAUSED or completed
STOPPED owner/runtime pairs, marks `published` only after successful
GPX/summary finalization and preserves the `full_trip_metrics=false`
provenance of explicitly continued sessions. Failed, recovered, interrupted,
not-yet-started or contradictory states return false and clear the output.
It does not infer previous-session metrics or storage durability.

**Actually executed:** isolated, source-body-equivalent C99 snapshot contract
harness with representative runtime/owner/ride type fields: GCC strict C99
PASS; Clang strict C99 PASS; Clang AddressSanitizer PASS; Clang
UndefinedBehaviorSanitizer PASS; Clang static analyzer PASS. This checks
the new policy function with contract-equivalent declarations, **not** the
committed in-repository mock test or full library linkage. The updated
`test_runtime.c` fixture covers read-only observation, valid live and
published data, resumed-session provenance, inconsistency rejection and
output clearing; it is committed but **not claimed as executed**.

**Not executed:** `make -C apps/bike/record test` or `integration`,
root `make check`, cross-build and physical GT-I5700/microSD power-loss or
installation/recovery tests. This runtime cannot clone the private repository
because `github.com` DNS resolution fails. GitHub Actions intentionally
unused (exhausted quota). Next: run and repair actual real-source suites and
connect the validated read-only snapshot to WP-1-03 display presentation
without guessing target-side hardware paths.


## WP-1-03 — Read-only live ride dashboard hand-off (2026-10-26)

**PARTIAL.** Added a bounded allocation-free adapter from the existing
`spica_record_runtime_metrics_snapshot` to the RGB565 ride dashboard. It
presents only genuine live or successfully saved ride-engine measurements,
preserves SESSION ONLY when a journal was continued after reboot, and never
passes recovered/interrupted/failed results off as valid odometry. An
uninitialized/ready, recovered, interrupted or failed session displays
unknown fields; inconsistent runtime snapshots fail closed. Stale/unavailable
battery readings stay unknown. The dashboard labels recovered GPX and retained
interrupted journals explicitly; no physical adapter is introduced.
Mock-contract adapter fixture and renderer text regressions are in the
dashboard package, with existing pixel golden fixtures retained.

**Executed:** isolated locally authored C99 adapter and a copied
renderer using equivalent project API declarations/test doubles; GCC and
Clang strict builds, Clang ASan, UBSan and static analysis all PASS. This
is isolated host-level evidence, **not** an in-repository linked test.

**Not executed:** full `make -C apps/bike/dashboard test`, the stored
320x480 pixel fixtures, `make -C apps/bike/record integration`, root
`make check`, ARM cross-build, physical phone/GPS/key/display, microSD
or recovery tests. Private checkout DNS was unavailable; GitHub Actions
intentionally skipped (quota). WP-1-02 remains independently PARTIAL
pending full real-source tests. Next: link/run the in-repository suites,
then connect dashboard scheduling to the existing logical input/display
service without inventing hardware paths.

## WP-1-02 — Terminal runtime result normalization (2026-10-26)

Status: **PARTIAL**. The `spica_record_runtime_*` live-event facade
now returns `SPICA_ERR_IO` when an owner enters FAILED, or publication
durability is unknown, but the delegated result misleadingly says
`SPICA_OK`, `SPICA_ERR_AGAIN` or `SPICA_ERR_INVALID`. The original
`spica_store_status_t` is kept unchanged so callers can inspect
`SPICA_STORE_DURABILITY_UNKNOWN` / errno without retrying. Actual
nonterminal rejected GPS fixes remain INVALID and the live session remains
recording. The repository mock-runtime fixture was extended with terminal
success, retryable, invalid and durability-warning cases, plus protection
against redispatch after the terminal result.

**Actually executed:** an isolated C99 contract-policy reproduction failed
against the prior transition logic, then passed after normalization under
GCC, Clang, Clang AddressSanitizer, Clang UndefinedBehaviorSanitizer and
Clang static analysis. This harness models the delegated owner statuses;
the in-repo runtime translation unit and new committed test have NOT been
compiled or executed against all real headers. Full `make test`,
`make integration`, root `make check` and ARM cross-build remain
unexecuted because the container cannot resolve `github.com` to clone
the private repository. GitHub Actions intentionally skipped (quota).
Physical GT-I5700, microSD power-loss and install/recovery are MANUAL;
no destructive device operations were performed.

Next agent-actionable WP-1-02 work: obtain a complete checkout,
run and repair the linked recorder + SpicaBike suites and reassess the
repository-side Definition of Done. Physical proofs remain separate.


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

## WP-1-02 — Staged-index provenance in host evidence (2026-10-26)

**PARTIAL.** The host verifier now fingerprints Git index entries (staged
blob SHA, mode and stage), as well as the existing tracked/untracked worktree
content. A modified file can have unchanged bytes and identical `MM`
porcelain status while its staged blob is replaced with another valid object.
Such an index change must invalidate post-test evidence attribution.

**Actually executed:** an isolated real-Git Bash fixture created an `MM`
tracked file and changed its staged blob via `git update-index --cacheinfo`
without modifying HEAD, worktree bytes or porcelain status. The legacy
fingerprint remained identical; the index-aware fingerprint changed (PASS).
Bash syntax verification of the isolated fixture passed. An in-repository
mock-Git staged-index regression was added but **has not been run** in the
complete project checkout.

**Not executed:** full in-repository verifier fixture, actual linked
`make -C apps/bike/record integration`, root `make check` or cross-build
because the private GitHub checkout cannot be cloned into the test
container. GitHub Actions intentionally not used (quota). Physical
GT-I5700, microSD power-cut and install/recovery remain separate MANUAL
evidence. Next: run and repair the linked real-module test suites from a
complete checkout, then reassess repository-side WP-1-02 completion.


## WP-1-02 — Terminal live-result normalization (2026-10-26)

**PARTIAL.** The live runtime now returns `SPICA_ERR_IO` whenever its
delegated owner has become FAILED, the result reports uncertain storage
durability, or the delegated call itself reports IO. This also covers
END, UNAVAILABLE and NOT_STARTED, which previously leaked through as
apparently harmless statuses in a failed runtime. The storage status and
errno are preserved. No implicit retry, journal mutation or target binding
was introduced. The existing stub-owner test was extended with those
contradictory results and a durability-unknown/END case.

**Actually executed:** an isolated C99 model of the modified terminal
outcome function reproduced the prior leak (old implementation assertion
failure), then passed 21 status-by-failure combinations and two clean
terminal transitions using GCC and Clang with UBSan; Clang static analysis
passed. These are **model** checks, not the in-repository runtime test
or full SpicaBike integration. Reviewed the expected source/doc/test diff.

**Unexecuted:** `make -C apps/bike/record test`,
`make -C apps/bike/record integration`, root `make check` and ARM
cross-build because the complete private checkout remains inaccessible to
the container (github.com DNS/connectivity failure). GitHub Actions
intentionally skipped (exhausted quota). Physical GT-I5700, microSD
power-cut and install/recovery remain MANUAL, not passed.

**Next:** obtain a complete checkout, run linked real-module recorder/GPX/
storage/SpicaBike tests, fix any failures and reassess the repository-side
WP-1-02 Definition of Done. Do not infer physical durability from host
evidence.

## WP-1-03 — Device-neutral live data pages and refresh presenter (2026-10-26)

**PARTIAL.** Added `apps/bike/dashboard/include/spica_dashboard_loop.h`,
`src/spica_dashboard_loop.c` and a deterministic mocked host fixture. This
caller-driven adapter reads the real recorder's already-defined runtime
snapshot through `spica_dashboard_from_runtime`, chooses one of three
speed-first secondary-field layouts and presents RGB565 frames through
`spica_display_service_t.present`. It does not take ownership of services
or touch GPX/storage. Normalized logical PAGE_NEXT/PAGE_PREV events require
fresh pressed edges (releases re-arm; repeats/held presses ignored).
START_STOP and other ride-control actions remain for their owner.

Only changed telemetry is eligible for redraw at 500 ms intervals; page,
theme, ride state, lost/stale GPS, battery availability and charging warnings
update immediately. An unchanged displayed snapshot is not repainted.
The last-presented snapshot is committed only after successful display.present;
render/display failure, inconsistent runtime snapshot, future event or
monotonic rollback latches a presenter fault rather than retrying blindly.
Continued journals retain their session-only provenance through the existing
runtime adapter; no whole-trip metrics are invented.

**Actually executed in this run:** GCC strict C99 host fixture PASS; Clang
strict C99 PASS; separate Clang AddressSanitizer PASS and UndefinedBehaviorSanitizer
PASS; Clang static analysis PASS. The fixture covers the initial data page,
unchanged frames, telemetry throttle, immediate warnings, page edge/repeat/
release behavior, sunlight toggle, delegation of START_STOP, future event,
clock rollback, failed present without frame commit, failed render/snapshot
and invalid framebuffer dimensions. Authored C/header/test file SHA-1 Git
blob hashes were cross-checked with their GitHub branch objects. The
locally executed fixture used contract-equivalent mocked dependencies,
not the full in-repository header/dependency graph.

**Not executed:** complete-checkout `make -C apps/bike/dashboard test`,
linked recorder/render service loop, `make -C apps/bike/record integration`,
root `make check`, ARM cross-build, and any real GT-I5700 screen, keys,
power/GPS, microSD, install/recovery or power-loss test. The container
cannot resolve/connect to GitHub for a private full checkout. GitHub Actions
deliberately not run because the quota is exhausted. No phone action
was performed. WP-1-02 remains independently PARTIAL awaiting full linked
host test evidence; its unavailable complete checkout is why this run used
an independent WP-1-03 host-only scope.

**Next executable WP-1-03 sub-scope:** integrate the presenter with a
caller-owned device-neutral UI state machine and run true linked tests once
the checkout can be accessed. Physical key mapping and framebuffer drivers
remain gated by actual device bring-up evidence, never guessed.

## WP-1-02 — Host Makefile failure cleanup (2026-10-26)

**PARTIAL.** The record package now wraps the **entire** `make -C
apps/bike/record test` and `integration` recipes in an EXIT cleanup,
including compiler failures before test execution. A failed compiler cannot
leave an earlier hidden `tests/.spica-*` binary in the checkout. Both
targets retain nonzero exit codes on failure. Root `make check` invokes
`tests/test_record_make_cleanup.sh` before compiling the real record suite.

**Executed host evidence:** reconstructed the exact branch Makefile and
test script byte-for-byte (Git blob SHA matching GitHub), checked the Bash
fixture with `bash -n`, and ran the four GNU Make fixture cases using a
mock compiler: successful `integration`, failed second integration
compile, successful `test`, and failed third test compile — all PASS.
The fixture asserts no hidden test executables remain and an unrelated
sentinel survives. Repeating it against the former Makefile reliably FAILS
because `.spica-integration-test` remains after an interrupted build;
restoring the branch Makefile passes. `make -n integration` also displayed
the expected guarded compile/run commands. These checks execute the real
Makefile but **do not compile/link or run actual C modules**; their test
executables are mock shell scripts.

**Not executed:** real-source record/ride/GPX/storage integration, root
`make check`, ARM cross-build, or physical GT-I5700/microSD power-loss
acceptance. Private repository checkout still fails `github.com` DNS
resolution in the host container. GitHub Actions intentionally skipped due
to exhausted quota. No device operation occurred. Next: run the actual
`make -C apps/bike/record integration`, `test` and root `make check`
on a complete checkout, fix any real-source failures, and then reassess
repository-side WP-1-02 completion. Device/recovery acceptance stays MANUAL.

## WP-1-02 — Startup owner/storage consistency (2026-10-26)

**PARTIAL.** The device-neutral runtime previously trusted a delegated
NEW/CONTINUE result code of OK without checking whether the ride owner had
actually entered ACTIVE or the returned storage outcome was unequivocally
OK. An inconsistent response could make the public runtime appear RECORDING
despite a nonactive owner or uncertain journal write. Both startup paths
now normalize such a result to IO, preserve the original storage status and
errno, and latch FAILED before any fix/tick/re-dispatch. The runtime does not
guess whether journal files were created and does not automatically retry or
delete them.

Added four mock-owner regression cases (NEW/CONTINUE × inactive-owner or
durability-unknown status) to the existing runtime test file; the *committed*
test was **not** run because a complete private checkout is unavailable.
A separate policy-equivalent eight-combination C99 test ran successfully with
GCC and Clang under UBSan; Clang static analysis passed. This is **isolated
host evidence**, not linked runtime/GPX/storage evidence. Full
`make -C apps/bike/record test`, `make integration`, `make check` and
cross-build remain unavailable. GitHub Actions intentionally skipped (quota).
Physical GT-I5700, microSD power-loss, install and recovery evidence remain
MANUAL. Next agent-actionable WP-1-02 work: obtain full source checkout,
run the real linked suites and fix any regressions before considering DONE.

## WP-1-02 — Runtime terminal-owner consensus (2026-10-26)

**PARTIAL.** The runtime now rejects an apparent OK response when owner
state or storage status contradicts the operation: ACTIVE is required for
fix/tick/pause/resume, COMPLETE for stop, INTERRUPTED for interrupt.
Unexpected terminal states or non-OK terminal results are IO and latch
FAILED without retries. Storage diagnostics are preserved; no GPX journal
is repaired, retried, overwritten or deleted by this change.

A deterministic mock-owner regression was committed for false STOP and
INTERRUPT success, a FIX that unexpectedly finalized the owner, terminal
AGAIN, OK+READ_ONLY and a benign rejected GPS sample. **Executed:** an
isolated contract-equivalent 13-case C99 policy harness: GCC C99 PASS,
Clang C99 PASS, Clang ASan PASS, UBSan PASS, static analyzer PASS. This
was not a compilation or execution of the committed test with real
repository headers. The container's direct git ls-remote failed DNS
resolution of github.com, preventing a full private checkout. Thus actual
record-package test/integration, root make check and ARM cross-build were
**not** executed. GitHub Actions intentionally skipped (quota exhausted).
Physical GT-I5700, microSD power-cut, install and recovery remain MANUAL.
Next agent scope: run and fix linked real-source record/GPX/storage/SpicaBike
host suites on an accessible full checkout.


## WP-1-02 — Runtime storage-fault propagation (2026-10-26)

**PARTIAL.** Corrected two device-neutral error boundaries. During active
recording, storage failures (missing, read-only, no-space, unavailable,
busy, IO, torn, corrupt, durability unknown) now return IO even when an owner
returns AGAIN, END, UNAVAILABLE or INVALID. Rejected GPS INVALID/INVALID
remains benign. NEW/CONTINUE with an apparently retryable result and an
already ACTIVE or FAILED owner, or with a real storage fault, also becomes
IO and latches FAILED. Original storage status/errno survives; the runtime
never blindly repeats a possibly mutated operation.

The committed mock-owner fixture adds 24 startup and 36 active-ride cases;
the **committed in-repository tests are not executed** because a full
private checkout remains unavailable (container cannot resolve github.com).
A separate 58-assertion contract-equivalent C99 policy model passed GCC,
Clang, AddressSanitizer, UndefinedBehaviorSanitizer and Clang static
analysis. This is isolated model evidence, **not** compiled project code
or linked GPX/storage integration. Root `make check`, real-module
integration, ARM cross-build and physical GT-I5700/microSD power-loss
evidence are not claimed. GitHub Actions intentionally skipped (quota).
Next agent task: obtain complete checkout, execute and repair real-source
record integration and root checks, then reassess WP-1-02 DoD.

## WP-1-02 — Offline exact-source host bundle (2026-10-27)

**PARTIAL.** Added `scripts/export-wp-1-02-source-bundle.sh` as a
non-destructive workaround for the isolated test runner's inability to
download the complete private repository. On an owner-controlled clean
checkout, run `bash scripts/export-wp-1-02-source-bundle.sh /path/to/output`.
It produces `SpicaOS-<commit>.tar.gz` plus `.sha256` alongside it.
The Git archive is tied to committed HEAD, compressed reproducibly, and
rejects uncommitted changes to tracked sources or an existing output name.
The archive excludes .git metadata, secrets kept outside Git, ignored
generated files and untracked inputs. It does not fetch anything, run
Actions, flash a phone, or include proprietary firmware.

On a separate trusted Linux host, check the SHA-256 sidecar, extract the
archive and run `make -C apps/bike/record integration`,
`make -C apps/bike/record test`, and `make check`. Archive creation is
not evidence that any of those commands pass; preserve full command
output, exit status, toolchain versions and commit SHA when they are
actually executed.

**Actually executed in this run:** `bash -n` for the exporter and its
regression test: PASS; `bash tests/test_export_wp_1_02_source_bundle.sh`:
PASS against a disposable real local Git repository. Scenarios cover
tracked versus untracked/ignored paths, .git exclusion, embedded HEAD
commit ID, SHA-256 verification, deterministic repeat export to different
output folders, refusal to overwrite and refusal of staged or unstaged
source changes. The tested script/test bytes were matched against GitHub
blob SHAs on the working branch.

**Not executed:** repository-wide `make check`, in-repository linked
recorder/GPX/storage/SpicaBike suites, full fresh-checkout validation,
ARM cross-build, device testing, microSD power-loss, flashing or recovery.
The container still cannot fetch the full private checkout through GitHub
DNS. GitHub Actions were deliberately not used due to exhausted quota.
Physical and destructive evidence remain MANUAL, never inferred from
host tooling. WP-1-02 is still PARTIAL. Next: run and fix the linked
record suite from a complete matching source snapshot; when impossible
in this environment, continue only safe, scoped agent work while retaining
the outstanding verification evidence explicitly.

## WP-1-02 — Offline source-bundle execution (2026-10-27)

Status: **PARTIAL**. The exported source archive deliberately omits
`.git`, but the existing host verification reporter requires a Git
checkout for reliable before/after fingerprints. Added
`scripts/verify-wp-1-02-offline-bundle.sh` to validate the archive
SHA-256 sidecar and embedded original commit, extract to a new private
directory and reconstruct an isolated *synthetic local Git snapshot*
without network access. The original GitHub source SHA and the synthetic
snapshot SHA are recorded separately in `bundle.env`. The wrapper runs
the existing host reporter, which executes actual recorder integration
and root `make check` (including recorder tests), and retains individual
logs. Source mutations and failing suites cannot produce PASS evidence.

The standalone handoff fixture was written for root `make check` and
covers successful and failing simulated make runs, changes to tracked
source contents, checksum corruption, and mismatched Git archive commit.
**Actually executed in this cycle:** `bash -n` on the new runner and
fixture (PASS); local fixture using a disposable real Git repository,
real Git archive and mocked make commands/substitute verification script
(PASS). The in-repository fixture with the actual source verification
script, recorder `make test`/`integration`, full `make check` and ARM
cross-build were **not run**: direct GitHub checkout still failed DNS
resolution. GitHub Actions were not used (quota). No GT-I5700, microSD
power-cut, flashing or install/recovery evidence is claimed; those remain
MANUAL. Next: execute the offline archive suite from a trusted exported
complete main checkout, inspect logs, repair real failures, and reassess
repository-side WP-1-02 Definition of Done.

## WP-1-02 — Offline source archive member safety (2026-10-27)

Status: **PARTIAL**. Offline verification now inspects tar member types and
paths before extracting a transferred source bundle. Checksum and embedded
commit verification alone did not prevent symlinks, hardlinks, FIFOs,
duplicate entries, path traversal or parent-file collisions in a malformed
archive. The checker runs outside the bundle and rejects unsafe layouts
without creating an evidence run. Existing archive integrity checks remain.

**Actually executed:** 12 standalone Python 3 host regression tests PASS,
including genuine local Git archive accept/reject cases, and Python syntax
parsing PASS. Two additional isolated end-to-end smoke cases PASS with
byte-identical checked-in runner/checker, a real local Git archive and a
mocked host verifier (valid bundle accepted, tracked symlink refused before
allocating evidence). Bash syntax of the checked-in runner PASS. The available GitHub tree was checked for symlinks (none).
**Not executed:** repository root `make check`, in-repo shell hand-off
fixture, linked C recorder/GPX/storage integration, ARM cross-build, physical
GT-I5700/microSD or install/recovery checks. The container cannot resolve
github.com for a complete private checkout; Actions skipped (quota).
Next: execute the full host test suite from a complete, verified source bundle
and repair failures; physical evidence remains MANUAL.

## WP-1-02 — Offline source archive resource limits (2026-10-27)

Status: **PARTIAL**. The host-only archive member validator now rejects
source bundles larger than 64 MiB compressed, regular members larger than
64 MiB, a cumulative regular-file payload above 256 MiB, more than 20,000
entries, and directories with nonzero payload. These deliberately generous
limits protect the offline verification host from accidental or malicious
resource exhaustion **before extraction**. The existing path/link/duplicate
checks remain in place; no device-specific assumptions were added.

**Actually executed:** six new, deterministic tests using the actual Python
validator and real tar.gz fixtures PASS (compressed, per-member, aggregate,
entry-count and directory-payload rejection plus a valid boundary case).
A separate local Git-archive smoke check passed, as did Python compilation.
The exact modified validator and new test fixture were SHA-matched to the
GitHub blobs before commit. Root `make check` and the existing 12 archive
regressions were not run in the complete private checkout, which cannot be
fetched into the container (DNS). The new six tests are wired into root
`make check` but execution in the target repository is still pending.

**Not executed:** actual recorder/GPX/storage/SpicaBike linked suites,
ARM cross-build, physical GT-I5700/microSD power-loss or installation/recovery.
GitHub Actions remain intentionally unused (quota). Next agent-actionable
step: run the real host integration suite from a verified complete source
snapshot, diagnose failures and reassess WP-1-02 repository DoD.

## WP-1-02 — Bound decompressed tar/PAX metadata (2026-10-27)

Status: **PARTIAL**. The prior offline archive checker counted compressed
bytes and regular-file member payloads, but tarfile eagerly expanded PAX
metadata not visible as ordinary members. A real 197-byte gzip holding
8 KiB of valid PAX comment data passed the old checker with no uncompressed
stream cap. The host-only validator now parses the gzip/tar archive as a
forward-only bounded stream: no more than 320 MiB of decompressed bytes,
including hidden extension headers, can reach the tar parser. Existing
limits on compressed bytes, regular members, total file payload, entry
count, path structure, and link types are unchanged.

**Actually executed:** on a local isolated copy of the exact GitHub Python
checker and byte-matched existing tests, 12 previous archive-safety cases,
6 previous member-size/count cases and 4 new real gzip/tar/PAX cases passed
(22/22 total). The new tests cover compressed PAX expansion, compressed
regular payload expansion, valid bounded PAX input and invalid gzip.
Python syntax compilation passed. The modified Python checker and new test
bytes were matched against the GitHub Git-blob SHAs; the baseline archive
was accepted by the old checker. This is host parser evidence only, not
proof of the real recorder or phone filesystem.

**Not executed:** full fresh-checkout root make check, linked GPX/recorder/
storage/SpicaBike C integration, ARM cross-build, GT-I5700 and microSD
power-loss tests or install/recovery. GitHub Actions intentionally skipped
(exhausted quota). Container still cannot resolve github.com to fetch the
complete private checkout. Next agent scope remains the actual linked host
suite from a complete source snapshot and fixing any failures; physical
hardware evidence remains MANUAL.

## WP-1-02 — Post-publication metadata mismatch classification (2026-10-27)

Status: **PARTIAL**. Two successful-GPX-publication call paths previously
reported misleading errors when the publisher's returned metadata contradicted
the validated source or expected final/recovered state. The recovery coordinator
returned BUSY (usually a pre-publication conflict), despite possible GPX
creation. The normal ride owner returned INVALID with storage status OK.
Now the recovery path reports DURABILITY_UNKNOWN, and the owner reports IO
with DURABILITY_UNKNOWN while latching FAILED. Neither path writes a summary
or retries a GPX name automatically. Existing in-repository stub fixtures
now assert these cases, preservation of publication metadata and no repeat
publication. Relevant C header comments describe inspection-required outcomes.

**Actually executed:** the changed `spica_record_recovery.c` was copied
byte-for-byte from its GitHub branch blob (matching SHA
`f976ca7f64dc794be300efdb9a13bb374bdf6dda`) and compiled against
contract-equivalent test types with mocked GPX probe/publisher/summary.
Seven deterministic cases passed with strict GCC C99, Clang C99, separate
Clang ASan and UBSan, and Clang static analysis. A baseline variant restoring
the old BUSY return failed the mismatch assertion (expected regression).
This is a real recovery implementation with **mock dependencies**, not the
complete linked GPX/storage/ride stack. The changed in-repository owner and
recovery test fixtures were **not executed** in the complete repository.

**Not executed:** `make -C apps/bike/record test`,
`make -C apps/bike/record integration`, root `make check`, ARM cross-build,
GT-I5700 microSD power-loss or installation/recovery. The isolated container
still cannot obtain the complete private checkout (github.com DNS/network).
GitHub Actions intentionally not started due to exhausted quota. Physical
and destructive evidence remain MANUAL. Next: linked host test execution
on a complete checkout, repair any failures, then reassess WP-1-02 DoD.

## WP-1-02 — Unexpected live-owner reset cannot masquerade as benign (2026-10-27)

Status: **PARTIAL**. A delegated event returning AGAIN, INVALID, END,
UNAVAILABLE or NOT_STARTED after unexpectedly resetting an active owner to NEW
previously left the public runtime RECORDING. A consistency guard now treats
any post-dispatch owner that is neither ACTIVE nor the operation's expected
terminal state as an IO failure, latches FAILED and forbids re-dispatch. It
preserves storage code and errno, and does not alter the journal or device.
The mock-owner test adds 30 deterministic cases over six events, including
benign INVALID/INVALID and failed snapshot/no-retry assertions.

**Actually executed:** a separate nine-case C99 control-flow model reproduced
the previous false-benign result (baseline assertion failed) and passed with
the changed guard under strict GCC, strict Clang, Clang ASan, UBSan and Clang
static analysis. This standalone model uses contract-equivalent types, not
real linked record/ride/GPX/storage C sources; the new in-repository fixture
was **not executed** in this environment.

**Not executed:** full record-package tests/integration, root `make check`,
ARM cross-build, GT-I5700, microSD electrical power-loss or install/recovery.
The container cannot resolve github.com to obtain the complete private
checkout. GitHub Actions intentionally not run (quota). Physical evidence
remains MANUAL. Next agent-actionable WP-1-02 work: run and repair the
actual all-real-source host suites on an accessible complete checkout.

## WP-1-02 — Recorder-lifecycle consistency of the read-only metrics snapshot (2026-10-27)

Status: **PARTIAL**. A RECORDING/ACTIVE runtime was previously able to
advertise live odometry even with a closed, failed or already finished GPX
writer. Likewise COMPLETE/COMPLETE with stopped ride metrics could advertise
`published=true` while the recorder remained open, unfinalized or failed.
The device-neutral copy-out observer now requires a live open/unfinished/
healthy recorder, or a complete closed/finished/healthy recorder. Rejected
snapshots clear the output; no journal mutation, retries or hardware paths
were introduced. Existing mocked owner startup/stop/interrupt transitions
were updated to model the recorder handle lifecycle, and six deterministic
failure checks were added to the in-repository runtime fixture.

**Executed:** standalone 12-case C99 contract-equivalent harness (not linked
repository sources): GCC C99 PASS, Clang C99 PASS, Clang AddressSanitizer
PASS, Clang UndefinedBehaviorSanitizer PASS and Clang static analysis PASS.
Reverting the new guard in this standalone harness triggered the expected
assertion failure. **Not executed:** modified in-repository runtime fixture,
record-package test/integration, root `make check`, ARM cross-build and
physical GT-I5700/microSD or power-loss tests. Private source checkout
remains inaccessible to the isolated host due to github.com DNS; GitHub
Actions intentionally skipped because the quota is exhausted. No device or
destructive operation occurred. Next: run real linked host suites from a
complete trusted snapshot, fix any failures and reassess WP-1-02 DoD.
