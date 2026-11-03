# SpicaOS implementation status

Last updated: 2026-11-03

## Project state

SpicaOS is in repository/bootstrap and host-build preparation. No physical-device SpicaOS boot, flash or ride test is claimed.

The primary product target is the offline `SpicaBike` bicycle computer. Repository work should prefer host-testable domain logic and hardware abstractions so progress can continue safely before the GT-I5700 bring-up is complete.

## Current autonomous package

**WP-1-04 PARTIAL (2026-11-03):** The normalized-key policy has an opt-in,
allocation-free bridge to the real recorder runtime PAUSE, RESUME and
explicitly consented STOP APIs. Only an already active owner may dispatch.
Delegated errors latch a terminal bridge fault without an automatic retry;
a startup-menu event cannot create or recover a journal. Data-page selection
remains device-neutral and MAP remains unavailable. A 320x480 warning overlay
primitive is available for callers to composite before display.present().
The new mocked-runtime/render replay is checked into the keys host suite.

**Still missing:** live wiring into the existing record service loop (whose
legacy START_STOP edge still directly stops a recording), dashboard/page
presentation, STOP banner refresh and original linked integration replay.
Needs full-checkout run by owner. In this run, a locally reconstructed
isolated bridge replay (minimal matching header stubs + copied key policy)
passed GCC/Clang C99, Clang ASan/UBSan and Clang static analysis. The
checked-in test on the complete repository, make check, cross-build and
physical GT-I5700 were NOT RUN. GitHub Actions skipped (quota).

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

**Next package: WP-1-04 — Physical-key-first navigation.** WP-1-02 (crash-resilient GPX recording) and WP-1-03 (320x480 ride data pages) are DONE for the repository/host scope as of 2026-11-02; evidence: all `apps/bike/*` host test suites, `make -C apps/bike/record integration` and `make check` passed on a complete checkout (GCC). No ARM cross-build and no GT-I5700 evidence is claimed.

Do not open new WP-1-02 / WP-1-03 hardening sub-packages. Chronological ledgers: [WP-1-02 focus history](history/WP-1-02-agent-focus-through-2026-10-30.md), [WP-1-02 status ledger](history/WP-1-02-status-through-2026-10-30.md), [WP-1-02/1-03 status through 2026-11-02](history/STATUS-WP-1-02-1-03-through-2026-11-02.md), [roadmap ledger](history/ROADMAP-WP-1-02-1-03-through-2026-11-02.md). Per-run evidence goes to `docs/evidence/`, not into this file.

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

## WP-1-02 / WP-1-03 — closed (2026-11-02)

Repository/host scope DONE; see "Current agent-actionable focus". Physical durability, power-loss and display evidence: MANUAL (WP-0B-07, WP-1-12).
