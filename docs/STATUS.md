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

## Evidence currently available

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

WP-1-02 GPX stale pause guard (2026-10-29):
A non-recording event older than the last accepted monotonic point no longer
creates a phantom GPX segment. The prior implementation failed the new
deterministic regression; unchanged same-clock pause semantics are covered.
Executed: real linked GPX package on SHA-matched source/header/service-header/
test/golden files: GCC 14 PASS, Clang 17 PASS, Clang ASan PASS, Clang UBSan
PASS, Clang static analysis PASS. This is GPX-only host evidence, NOT
GPX/record/storage/ride integration, root make check or ARM cross-build.
The complete private checkout is inaccessible to host GitHub DNS, and Actions
were intentionally not invoked (quota). GT-I5700/microSD physical durability,
flash/install/recovery remain MANUAL. WP-1-02 stays PARTIAL; next full
trusted-source linked tests and repairs.


WP-1-02 clean recovery journal-name revalidation (2026-10-29):
A clean SRL1 recovery prescan previously accepted the extent of the scanned
file even when another valid journal replaced its pathname during the
read-only descriptor close. `spica_store_log_recover` now rechecks the
initial named single-link inode and size before returning OK; a changed
name returns BUSY with `good_end=0`, leaving both journals untouched.
The added GNU --wrap=close fixture atomically swaps two valid files at the
prescan-close boundary and verifies refusal, independently readable intact
journals and subsequent successful stable recovery.

**Executed:** unmodified original, SHA-matched GitHub storage C source in
a deterministic local GNU-linker test failed the new assertion as expected
(previously returned OK with a stale positive offset). The complete actual
storage package (six GitHub branch blob-SHA-matched C/header/test/Makefile
files) ran its three real linked binaries through `make test`: GCC 14 PASS,
Clang 17 PASS, Clang ASan PASS, Clang UBSan PASS. Static Clang analysis of
the modified storage source and regression fixture PASS. This is full
storage-package host evidence, NOT record/GPX/ride integration evidence.

**Not executed:** combined GPX/record/ride/SpicaBike integration,
root `make check`, ARM cross-build,
or physical GT-I5700/microSD power-loss and installation/recovery tests.
The execution host cannot resolve github.com to obtain the full private
checkout; GitHub Actions intentionally omitted due to exhausted quota.
Physical/destructive acceptance remains MANUAL. WP-1-02 remains PARTIAL,
next: full trusted-source linked host test suite and regression repair.

WP-1-02 invalid GPX output-length guard (2026-10-29):
A failed GPX header/footer/point-encode call now clears caller-provided
*written before validating the other arguments; the caller cannot mistake
the previous successful fragment length for new bytes. Output buffers are
unchanged on rejection. The in-repository deterministic regression covers
nine cases, but was NOT RUN as part of a complete checkout. Instead the
actual GPX C implementation (verified against main Git blob SHA
3eeb716040f023e8d81b449b43416dbff329a275) was compiled with its
unaltered GPX header and equivalent reduced service declarations. The
independent nine-scenario regression failed against unpatched source,
then passed GCC, Clang, Clang ASan, Clang UBSan and Clang static analysis.
This is real-module host evidence for the changed contract, not complete
repository GPX/recorder/storage/ride integration. Root make check, full
package make test, ARM cross-build and physical GT-I5700/microSD tests are
NOT RUN; hardware and install/recovery remain MANUAL. Actions skipped
(quota). WP-1-02 stays PARTIAL; next trusted complete-source integration.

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

WP-1-02 offline verifier Git-configuration isolation (2026-10-29):
A source archive may legitimately contain a tracked `.gitattributes`
declaring a filter that runs a host-configured external command when the
verifier reconstructs its synthetic Git checkout. A host init template
can also plant a post-commit hook. The offline verifier now ignores
global/system and command-injected Git configuration, chooses an empty
private Git template and disables hooks for staging/commit; the nested
host reporter inherits that isolated environment. The handoff fixture
now asserts that hostile filter and hook markers never appear. **Actual
execution:** standalone real-Git baseline reproduced both the filter
and hook execution, then the hardened Git commands blocked both (PASS).
The complete updated handoff fixture, linked recorder/GPX/storage/SpicaBike
tests, root `make check` and ARM cross-build were NOT RUN (private full
checkout cannot be fetched via GitHub DNS/network). Actions omitted
(quota); GT-I5700, microSD power-loss and install/recovery stay MANUAL.
WP-1-02 remains PARTIAL; next: execute trusted complete-source host suites.

WP-1-02 generic recovery invalid-input output guard (2026-10-29):
The generic SRL1 recovery function now zeroes supplied `good_end` before
rejecting invalid directory/name arguments, avoiding stale positive recovery
offsets. The in-repository storage fixture checks invalid directory,
unsafe name, NULL name, missing file and NULL output. **Actual execution:**
isolated four-case C99 entry-control model PASS with GCC, Clang, Clang
ASan/UBSan and Clang static analysis; the old entry order failed as expected.
The changed real storage C and its in-repository test were NOT compiled
or executed together (unavailable full checkout). Root `make check`, linked
record/GPX/SpicaBike suites, ARM cross-build and physical GT-I5700/microSD
power-loss remain NOT RUN/MANUAL as applicable. Actions skipped (quota).
WP-1-02 stays PARTIAL; next: full trusted-source integration and fixes.

WP-1-02 storage scan output evidence guard (2026-10-29):
The generic SRL1 read-only scan now resets both supplied output counters
before checking the directory/name or opening the journal. Missing, invalid,
symlink and FIFO cases cannot return stale positive offsets from an earlier
scan; a started TORN_TAIL scan may still return its verified prefix, never
implicit recovery consent. The original full storage C/header files were
reconstructed with GitHub-blob SHA matches and a standalone real-module
test reproduced the baseline stale-output failure. The complete storage
`make test` suite was then run using all exact GitHub-blob-matched files:
three linked test binaries passed with GCC 14 and Clang 17. The actual
expanded `test_storage.c` and the standalone regression passed Clang ASan
and UBSan, and Clang static analysis passed. Root `make check`, linked
GPX/SpicaBike tests and ARM cross-build were NOT RUN because the full
private checkout is not available to this container. GitHub Actions skipped
(quota), with all GT-I5700/microSD power-loss and install/recovery work
MANUAL. WP-1-02 stays PARTIAL; next execute complete-source linked suites.

WP-1-02 storage checkpoint fault containment (2026-10-29):
A file fsync or directory fsync failure now poisons the generic SRL1
writer for the remainder of that open descriptor's lifetime. Follow-up
append/checkpoint requests are rejected; the owner must close and inspect
instead of silently treating a later sync as durability evidence. GNU/Linux
wrapper regressions for both failures and the normal path were added to
the existing storage fault test. An isolated POSIX contract model passed
GCC/Clang strict C99, Clang ASan/UBSan and Clang static analysis; the new
real-source fixture, root make check and linked GPX/storage/SpicaBike suite
were NOT RUN (no accessible private checkout). No GitHub Actions (quota),
no ARM cross-build and no GT-I5700/microSD power-loss or installation tests.
Those hardware steps remain MANUAL; WP-1-02 is PARTIAL. Next: real linked
host checks and regression repairs.

WP-1-02 generic SRL1 read-only scan close-EIO guard (2026-10-29):
A verified torn-prefix scan used to ignore a failed descriptor close and
return TORN_TAIL with candidate repair offsets. Storage scanning now
treats a close error after either clean or torn scanning as an I/O
failure and clears the verified prefix/count, so generic recovery does
not truncate based on uncertain evidence. A GNU/Linux --wrap=close
regression covering both scan outcomes, preservation of the torn
journal and recovery refusal is checked into the real storage package.
The root storage Makefile runner fixture also handles the third binary.
Actually executed against branch-matched Makefile and fixture: bash -n
PASS; 7/7 simulated compiler/test fail-fast + cleanup scenarios PASS.
Those were mock binaries, NOT actual linked storage tests. The newly
checked-in C fixture, complete-source linked storage/GPX/ride tests,
root make check, ARM cross-build were NOT RUN because the container
cannot retrieve the private GitHub checkout (DNS blocked). Actions
intentionally skipped (exhausted quota). Physical GT-I5700, microSD
power-loss and flash/install/recovery acceptance remain MANUAL.
WP-1-02 remains PARTIAL. Next: run linked real-source tests from
a trusted full checkout and repair regressions.


WP-1-02 terminal close-error state (2026-10-29):
A failed GPX journal close now latches `recorder.failed` after the store
invalidates its fd, avoiding an apparently healthy consumed recorder after
an uncertain close. A deterministic temporary-host EBADF regression is
checked in. An isolated C99 extraction with actual POSIX close passed GCC,
Clang, Clang ASan, Clang UBSan and Clang static analysis; the unpatched
version reproduced a failing assertion. The checked-in test, actual linked
record/ride/GPX/storage suite, full make check and ARM cross-build were
NOT RUN (complete private checkout unavailable to execution container).
GitHub Actions deliberately skipped due to quota. GT-I5700/microSD
power-loss and install/recovery evidence remains MANUAL. WP-1-02 stays
PARTIAL; next is complete-source linked host verification and repair.

WP-1-02 record Makefile runtime fail-fast regression (2026-10-29):
The existing record Makefile fixture now checks test-binary runtime failure
propagation and clean-up, in addition to compiler failures. Nine deterministic
mock cases exercise both test and integration targets, including first,
middle and last test failures, success, and partial compiler outputs.
Actually executed: Bash syntax check PASS; 9/9 mock scenarios PASS against
a local representative Makefile reproducing the GitHub target recipes
(2 integration binaries, 23 test binaries, fail-fast and cleanup traps).
The exact repository Makefile was reviewed statically via GitHub.
The updated checked-in fixture against the exact repository Makefile,
actual linked C modules, full make check, and ARM cross-build were NOT RUN:
the private checkout is still unavailable to the local execution host.
No GitHub Actions were requested (exhausted quota); physical GT-I5700,
microSD sudden-power-loss and install/recovery evidence stays MANUAL.
WP-1-02 remains PARTIAL. Next: full trusted-source host tests and repair.

WP-1-02 storage Makefile fail-fast regression (2026-10-29):
The storage `make test` target now stops at the first compiler or test
failure and removes test binaries even if compilation fails after creating
partial output. Previously, failure of the first storage test was hidden
by a successful second test; a compiler failure left artifacts behind.
A new deterministic mock-compiler/test fixture covers five scenarios and
runs from root `scripts/check.sh`.

Actually executed: the new Bash fixture against the exact checked-in
Makefile text (matching Git blob SHA), all 5 cases PASS; `bash -n` PASS.
Replaying the fixture against the old Git-blob-matched Makefile failed
as expected, revealing both leftover output and a falsely successful
first-test failure. This is evidence for test-runner behavior only:
mock binaries were used and NO actual storage C source was compiled.
Complete checkout `make check`, linked storage/GPX/SpicaBike tests and
ARM cross-build NOT RUN (private GitHub checkout inaccessible to the
execution host). GitHub Actions deliberately skipped (exhausted quota).
GT-I5700, physical microSD power-loss, flash/install/recovery evidence
remains MANUAL. WP-1-02 remains PARTIAL; next: real linked host test
execution from a complete trusted source checkout and regression repair.

WP-1-02 generic writer-name identity (2026-10-29):
The SRL1 writable-open APIs now require a single-link regular journal whose
caller-relative path identifies the same opened inode before and after the
locked checksum scan. A name swap or additional hardlink is refused rather
than exposing a writer on the wrong inode. The storage host test target
adds a wrapped-read pathname-swap fixture and link-alias checks.
Evidence: GitHub-source review plus a separate five-case POSIX identity
harness (GCC/Clang strict C99, Clang ASan/UBSan, static analysis: PASS).
The checked-in fixture, real linked storage/GPX/ride integration, root
make check and ARM cross-build remain NOT RUN because the isolated host cannot retrieve the private checkout.
GitHub Actions skipped (exhausted quota), and all physical GT-I5700,
microSD sudden-power-loss and install/recovery tests remain MANUAL.
WP-1-02 remains PARTIAL; next: complete-source linked host test execution.

WP-1-02 pre-scan advisory journal locking (2026-10-29):
The generic SRL1 journal writer APIs now take a nonblocking exclusive lock
on the opened regular-file descriptor before checksum scanning and retain
it until close. Contending writers are rejected as BUSY, even when a live
writer has a partially appended tail. The GPX continuation owner preserves
its existing one-shot semantics on a BUSY lock conflict. In-repository
storage regression cases are checked in but NOT RUN on the complete source
checkout (private GitHub unavailable to execution container). A separate
small POSIX lock contract fixture passed GCC/Clang strict, Clang ASan,
Clang UBSan and static analysis; it did not link SpicaOS source. Full
`make check`, GPX/storage/SpicaBike integration and ARM cross-build NOT
RUN; Actions skipped (quota); phone/microSD/power-loss/installation MANUAL.
WP-1-02 remains PARTIAL; next trusted-source linked host verification.

WP-1-02 offline source-bundle root check (2026-10-29):
The Git TAR validator now requires an explicit `SpicaOS/` directory member.
It formerly accepted an empty TAR or a child-only source tree as structurally
valid. Four tests on a local exact-blob-matched copy of the actual validator
passed, including a genuine Git archive; two new negative cases failed on
pre-change source. The new regression suite is wired to `scripts/check.sh`.
These are real Python parser host tests, NOT GPX/storage linked C tests;
full `make check` and ARM cross-build were NOT RUN (private checkout
unavailable to the test host). GitHub Actions skipped due to quota, and
GT-I5700/microSD power-loss/installation evidence remains MANUAL. WP-1-02
continues as PARTIAL; priority next: linked real-source host integration.

WP-1-02 rejected GPS durability through ride owner (2026-10-29):
Invalid ride-layer GPS events previously returned before the GPX recorder's
invalid-fix checkpoint logic. The owner now forwards a NULL, always-rejected
GPS sample with the monotonic timestamp while recording, permitting earlier
accepted pending journal points to checkpoint when due. A rejected point
is never appended, and a failed file/directory sync faults and closes the
owner rather than falsely returning INVALID. Added deterministic stub-owner
and actual real-module integration regressions covering deadline, no early
or duplicate sync, preservation of point count and directory-fsync error.
These in-repository tests are NOT RUN against a full checkout because the
container cannot resolve private GitHub sources. Full make check, linked
record/ride/GPX/storage suites and ARM cross-build NOT RUN; GitHub Actions
skipped (quota). Device/microSD power-loss/install/recovery evidence remains
MANUAL. WP-1-02 stays PARTIAL until the real-source suites are executed.

WP-1-02 invalid GPS durability deadline (2026-10-29): the GPX journal writer
can now checkpoint pending accepted G1P records when a newer in-recording GPS
fix is rejected as INVALID and the configured deadline is due. It does not
append the rejected point, move its accepted codec anchor, or checkpoint
without pending data. A successful sync returns INVALID; a failed sync is
terminal IO with latched failure. Two deterministic real-source recorder
regressions (normal and directory-fsync fault) are checked in, but have NOT
RUN against the full private checkout because GitHub DNS is unavailable to
this container. An isolated six-case C99 predicate reproducer first failed
with the prior guard, then passed GCC/Clang strict, Clang ASan/UBSan and Clang
static analysis with the changed guard. This is **not** linked repository test
evidence. Full `make check`, recorder/GPX/storage/SpicaBike integration and
ARM cross-build NOT RUN; GitHub Actions intentionally skipped due to quota.
GT-I5700, microSD power-loss and install/recovery evidence remain MANUAL.
WP-1-02 stays PARTIAL; next execute and repair trusted full-source tests.

WP-1-03 out-of-order dashboard input guard (2026-10-29):
The 320x480 page presenter previously accepted delayed input events whose
timestamp preceded a newer processed input. A stale release could rearm a
still-held PAGE_NEXT/PREV key, and a later fresh press could skip a page;
a stale press could also navigate unexpectedly. The presenter now tracks
input-event timestamps separately from service-clock time and ignores
older events without mutating page or held-key state. Equal timestamps
are allowed; future-dated inputs and service-clock rollbacks still fail
closed. Two regressions are checked into the existing presenter fixture,
but that in-repository test and full `make check` have NOT RUN (private
checkout unavailable to the host via GitHub DNS). An independent C99
reproduction using the same input/clock control flow passed GCC and Clang
strict, Clang ASan, Clang UBSan and Clang static analysis; a baseline
reproduction failed as expected on the stale-release assertion. This is
isolated control-flow evidence, NOT a real linked dashboard/record/service
test or ARM build. GitHub Actions deliberately not invoked (quota).
WP-1-03 remains PARTIAL pending complete-source verification and owning
UI integration; physical GT-I5700 key/display evidence remains MANUAL.
WP-1-02 remains PARTIAL pending its separate linked integration evidence.

WP-1-03 host dashboard low-battery warning (2026-10-29):
the 320x480 ride data renderer now labels a fresh, normalized battery
reading of 15% or less as LOW BAT (with visible text in sunlight mode),
unless charging is reported. Its caller-owned, hardware-neutral page
presenter bypasses the normal 500 ms telemetry throttle when the low
warning appears or clears; ordinary percent-only changes remain throttled.
Deterministic dashboard renderer and presenter regressions are checked into
the existing package test target, but those in-repository binaries and
root make check were NOT RUN on a complete checkout (private GitHub clone
remains blocked by host DNS). A separate six-case isolated C99 policy
reproducer passed GCC, Clang, Clang ASan, Clang UBSan and Clang static
analysis; this is NOT linked SpicaOS host-test evidence. GitHub Actions
not run (quota); ARM cross-build and physical GT-I5700 display/battery
verification NOT RUN/MANUAL. WP-1-03 remains PARTIAL; integration with
the owning runtime/UI loop and full-checkout tests remain. Earlier WP-1-02
is still PARTIAL because its full linked verification cannot run without
a complete checkout; its manual microSD/physical checks remain distinct.

WP-1-02 stale non-recording clock guard (2026-10-29):
A pause call with a timestamp older than the latest accepted GPX point
but newer than the last durability checkpoint could previously split a
future GPX segment despite the out-of-order call. Recorder now refuses it
with INVALID without mutating codec state. A real-source test checks the
rejection, point/segment continuity and subsequent valid pause: CHECKED IN,
NOT RUN on the unavailable complete private checkout. Independent minimal
C99 predicate model passed 5 cases on GCC/Clang, Clang ASan/UBSan and
Clang static analysis; no in-repo binary was executed. Full `make check`,
linked GPX/storage/SpicaBike integration, and ARM cross-build NOT RUN.
Actions skipped (quota); physical GT-I5700, microSD power loss and
install/recovery remain MANUAL. WP-1-02 PARTIAL; next: linked host tests.

WP-1-02 filtered-fix durability checkpoint (2026-10-29):
A previously accepted GPX point may remain journal-pending while later valid
GPS fixes are omitted by the GPX sampling interval. Such in-recording filtered
fixes now trigger the existing file+directory checkpoint after its configured
deadline (only when pending data exists), without appending XML or advancing
the last accepted point. A sync failure latches recorder FAILED and returns IO,
not a misleading AGAIN. Two checked-in real-source recorder regressions cover
successful deadline sync, no redundant sync and parent-directory fsync error;
they were **NOT RUN** in the complete repository, which remains unavailable
to the container via GitHub DNS. A separate isolated C99 five-check policy
model reproduced the predecessor's missed sync and passed strict GCC/Clang
sanitizer/static checks; that model is **not** linked GPX/storage/SpicaBike
evidence. Full `make check`, linked integration and ARM cross-build NOT RUN;
GitHub Actions deliberately omitted (quota). Physical GT-I5700, microSD
power-loss, install/recovery remain MANUAL. WP-1-02 remains PARTIAL; next:
run complete-source linked suites and fix regressions.

WP-1-02 GPX codec alias-safe reinitialization (2026-10-29):
`spica_gpx_init()` now copies the validated config before resetting
the writer. In-place reset using `&writer->config` previously returned OK
but zeroed its own sampling, gap and speed constraints. An added regression
first failed on the pre-fix verified GitHub blob, then passed with the fix.
The existing + new real GPX codec tests passed GCC/Clang strict C99 and
separate Clang ASan/UBSan; Clang static analysis passed. Six fetched
source/header/test/fixture/Makefile files matched their Git blob SHAs.
Only this isolated real-source host package was tested: full `make check`,
linked recorder/storage/SpicaBike suites and ARM cross-build NOT RUN due
to the unavailable private checkout (container GitHub DNS). GitHub Actions
skipped (quota); GT-I5700, microSD power-loss, install/recovery MANUAL.
WP-1-02 remains PARTIAL; continue linked recorder host integration.



WP-1-02 linked read-only GPX probe host verification (2026-10-28):
six original source/header/test files from main
`ab2fcaf33345f0c3dfb92a6174f7a425064b682a` were reconstructed
in a partial local checkout; each file's Git blob SHA matched GitHub.
The **actual** `spica_record_probe.c` and `spica_storage.c` were linked
against the checked-in `test_probe.c` (with `--wrap=read`) and
`test_probe_close_fault.c` (with `--wrap=close`), without substitute
project headers or adapter shims. Both binaries executed successfully
on GCC strict C99 (2/2 PASS) and Clang strict C99 (2/2 PASS);
separate Clang AddressSanitizer (2/2 PASS), UndefinedBehaviorSanitizer
(2/2 PASS), and `clang --analyze` (PASS) also completed.
These are **real linked probe/storage host suites**, not just isolated
policy models. They do **not** establish successful root `make check`,
the complete record test/integration suites, ARM cross-build or hardware
acceptance; those checks remain NOT RUN. GitHub Actions were not
invoked (quota). Physical GT-I5700/microSD power-loss, flash, install
and recovery evidence remain MANUAL. WP-1-02 stays PARTIAL; continue
with the remaining complete-source linked recorder and SpicaBike tests.


WP-1-02 canonical TAR end guard (2026-10-28): host offline archive verification now checks a second all-zero TAR end block and all remaining gzip-decoded padding; an explicit one-block tar reader prevents its internal prefetch from hiding malformed trailing bytes. Four deterministic regressions were added. An independent seven-case Python gzip/tarfile model passed (the old behavior accepted all four malformed cases); modified in-repository tests, full make check, linked GPX/storage/SpicaBike tests, and ARM cross-build remain NOT RUN (private repository unavailable to host). GitHub Actions skipped (quota); physical phone/microSD and installation evidence MANUAL.

WP-1-02 source-bundle gzip EOF verification (2026-10-28):
The host archive checker now drains its existing bounded decompression
reader after TAR's end marker, so a CRC-corrupt/truncated gzip footer or
oversized post-TAR padding cannot falsely pass structural validation.
Four real gzip/tar fixtures were added to the existing stream-bound suite.
Executed on a partial local checkout reconstructed byte-for-byte from GitHub
blobs: Python suite 19/19 PASS (stream/path/resource), py_compile PASS.
The exact pre-fix source reproduced three new fixture failures. Updated source and test Git blob hashes match
the GitHub branch. This is host archive-validator evidence ONLY: complete
`make check`, linked GPX/storage/SpicaBike integration and ARM build NOT RUN
(host cannot access private GitHub checkout via DNS). GitHub Actions omitted
(quota); GT-I5700, microSD power-loss and installation/recovery remain
MANUAL. WP-1-02 stays PARTIAL; next execute full trusted-source host tests.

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

WP-1-02 offline archive PAX pathname bounds (2026-10-28): the
source-bundle validator rejects member names above 4096 UTF-8 bytes or
128 path components before parent-chain enumeration. A new checked-in
five-case tar/PAX fixture is hooked into root make check, without
extracting unsafe bundles. On an isolated host subset, actual validator
and two existing test modules matched GitHub Git blob SHAs; 15/15
Python host cases passed, and the pre-fix validator failed all three
new rejection assertions. This is offline parser evidence only.
The full repository make check, linked GPX/storage/SpicaBike tests,
ARM build, physical GT-I5700/microSD and install/recovery were NOT RUN;
hardware/destructive evidence remains MANUAL. GitHub Actions omitted
(quota), and the execution host still cannot access the complete
private checkout due to github.com DNS/network restrictions.
WP-1-02 stays PARTIAL; next actionable work is real-source linked
host test execution and repair from an accessible complete snapshot.

WP-1-02 host GPX post-link source stability (2026-10-28): the exporter
revalidates the SRL1 journal snapshot after both output directory fsyncs,
not only before the no-clobber link. Post-link source mutation becomes
PublicationUncertain; original journal is never repaired and a first-sync
fault retains the linked pending inode for inspection. Two in-repository
source-mutation regression cases are checked in but NOT RUN against a
complete private checkout. A separate four-case POSIX policy reproduction
passed (two prior false-success scenarios reproduced). Full make check,
linked C GPX/storage/SpicaBike integration and ARM cross-build NOT RUN
(github.com DNS unavailable); Actions deliberately skipped (quota).
GT-I5700, microSD power loss, installation and recovery remain MANUAL.
WP-1-02 remains PARTIAL pending trusted-source host tests.

WP-1-02 C GPX + ride-summary publication hardlink guard (2026-10-28):
both destination paths now require exactly two inode links after the first
parent-directory fsync, and exactly one after pending-name removal and the
final fsync. External hardlinks are not classified as verified publication.
Two hardlink-race cases were added to each in-repository wrapped-fsync test.
An isolated real-POSIX four-case C predicate test passed strict GCC/Clang
C99, Clang ASan/UBSan, and Clang static analysis. The *actual committed*
linked publisher regressions, record integration, full make check and ARM
cross-build did NOT run because the host cannot resolve GitHub to obtain
the complete private checkout. Actions skipped (quota). No GT-I5700,
microSD power-loss or install/recovery evidence: MANUAL. WP-1-02 remains
PARTIAL pending trusted-source host integration and regression repair.

WP-1-02 host GPX extra-hardlink ownership (2026-10-28): after no-clobber
publication, the exporter now checks the expected link count (two before
staging removal, one after the final directory sync). An unexpected third
hardlink or an extra hardlink added during final sync cannot be reported as
confirmed success. Two deterministic POSIX directory-fsync fault fixtures
were added to the checked-in Python tests but have NOT RUN on complete
repository sources. A separate local two-boundary POSIX reproduction confirmed the previous
false success and the new predicate's rejection. An extracted publisher
function fragment (7365 bytes, GitHub text FNV32 matched) passed 3/3
real-POSIX host cases including both unexpected hardlink races; its Python
syntax compilation passed. This remains isolated-function evidence, not an
executed full-source exporter regression suite. Full make check,
record integration, ARM cross-build NOT RUN (GitHub DNS unavailable).
Actions deliberately skipped (quota). GT-I5700, microSD power loss,
installation and recovery remain MANUAL. WP-1-02 remains PARTIAL.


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

WP-1-02 — GPX publisher result-info fail-closed (2026-10-28):
A late close error after GPX publication could yield
SPICA_STORE_DURABILITY_UNKNOWN while leaving nonzero source metadata in the
out-parameter. The publisher now clears all result metadata on any non-OK
return, including uncertain outcomes, and preserves it only for confirmed OK.
The in-repo linker-wrapped close/link fault fixture asserts this contract for
both descriptor-close errors, pre/post-link failures, and normal success.
**Executed:** standalone four-case C99 finalization-policy model with GCC,
Clang, Clang ASan, UBSan and Clang static analysis PASS. **Not executed:**
the actual linked modified publisher/fixture, record make test/integration,
root make check or ARM cross-build; this host cannot retrieve the private
checkout (github.com DNS). GitHub Actions skipped (exhausted quota).
Physical GT-I5700, microSD power-loss and install/recovery are MANUAL.
WP-1-02 remains PARTIAL; next is a complete-source host integration run.


WP-1-02 — post-link pending-path ownership (2026-10-28):
After the first GPX output directory fsync, the C publisher now verifies
that the pending filename still references the original staged GPX inode
with the expected link count, file type, size and modification time. Missing,
symlink-replaced or foreign regular pending entries are no longer blindly
unlinked or reported as successful publication; return is
SPICA_STORE_DURABILITY_UNKNOWN and the existing GPX/foreign entry remains
for inspection. The in-repo GNU/Linux fault-injection regression exercises
symlink and regular-file replacement; the earlier implementation would
delete both. **Executed:** standalone five-case POSIX ownership predicate
harness, GCC/Clang strict C99 PASS, Clang ASan PASS, UBSan PASS, Clang
static analysis PASS. This harness is NOT the linked real-module suite.
**Not executed:** new checked-in fixture, package make test/integration,
root make check, ARM cross-build, GT-I5700/microSD power-loss or installation.
The private GitHub checkout is unavailable to the container (DNS);
GitHub Actions intentionally omitted (quota). A hostile directory can
still race the final check and unlink, so only controlled writable directories
are in scope. WP-1-02 stays PARTIAL; next: complete linked host suites.

WP-1-02 — C GPX publisher post-link destination checks (2026-10-28):
A newly published GPX could previously be modified, replaced or removed by
an uncooperative writer while directory fsync returned success, causing
the C publisher to report SPICA_STORE_OK. The publisher now checks the
destination name, regular-file identity, size and mtime immediately after
the first sync and again after the staging-name removal/final sync.
Mismatch or inaccessible destination means DURABILITY_UNKNOWN, never success;
the pending inode is retained if the mismatch occurs before cleanup.
Three GNU/Linux wrapped-fsync regression cases were added to the existing
post-probe test: append and symlink replacement at first sync, disappearance
at second sync. The Makefile enables the wrapper. These checked-in cases
are NOT RUN: isolated execution container still cannot resolve github.com
and has no complete private checkout. The independently extracted C99
snapshot predicate passed a four-condition POSIX harness under GCC, Clang,
Clang ASan, Clang UBSan and Clang static analysis. This is static/isolated
guard evidence only, NOT real publisher integration. Root make check,
record test/integration and ARM cross-build NOT RUN. GitHub Actions not
invoked (quota); GT-I5700 microSD power-loss, flash and recovery MANUAL.
WP stays PARTIAL. Next: full trusted-source host integration and any fixes.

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

Post-link GPX staging-name consistency (2026-10-28, WP-1-02):
host `publish_new` no longer reports success when its staging pathname
has disappeared or was replaced by another file after the destination link
became visible. Such states now raise PublicationUncertain, preserving
foreign entries and requiring manual inspection rather than a blind retry.
Two new checked-in POSIX fault-injection cases inject these races at the
first directory fsync. The exact branch-blob-matched checked-in test source
passed 17/17 cases against the real branch `publish_new` and pending-name
helper functions extracted into a small Python host module with import/error
compatibility shims; Python syntax checks for both copied pieces passed.
A separate four-case POSIX model passed; predecessor behavior produced two
false-success outcomes. This is isolated real-function host evidence,
NOT full repository-linked GPX/storage/SpicaBike integration or root `make check`.
Private checkout cannot be fetched here (github.com DNS/network failure):
root `make check`, full C integration and ARM cross-build NOT RUN. Actions
not invoked (quota). GT-I5700, microSD power-loss and install/recovery
remain MANUAL. WP-1-02 stays PARTIAL; next complete real-source host suites.

Host canonical-grammar regression fixture repair (2026-10-28, WP-1-02):
the independent checked-in CLI test still expected the now-rejected values
-0.0000000 longitude, 999999.9 elevation and -000000.0 elevation to export
successfully. This directly contradicted the canonicalization merged in
PR #129 and would cause the root make check to fail. Replaced those stale
assertions with nine rejected and five accepted writer-boundary examples,
while preserving the test's checksum-valid SRL1 input, no-output and
journal-unchanged checks. An isolated copy of the actual POINT and
_writer_decimal rules passed 9 rejected / 5 accepted examples; the
modified checked-in CLI test itself was NOT RUN (private checkout inaccessible
from the host, github.com DNS/network unavailable). Root make check, full
GPX/storage/SpicaBike integration and ARM cross-build remain NOT RUN.
Actions skipped (quota). Phone, microSD/power-loss and install/recovery
remain MANUAL. WP-1-02 stays PARTIAL; next full trusted-source host tests.

Host exporter GPX numeric canonicalization (2026-10-28, WP-1-02):
`scripts/gpx_journal.py` now aligns its accepted coordinate and elevation
spelling/ranges with the C read-only journal probe and GPX writer.
Checksummed but noncanonical signed-zero coordinates, padded/negative-zero
elevation, and altitude beyond the writer's rounded bounds are rejected
before exporting or publishing. Added eight rejected and six accepted
regressions to the in-repository host CLI tests; these checked-in tests
are NOT RUN against the full private checkout. An isolated Python grammar
extraction reproduced seven predecessor false acceptances and passed
5 valid / 7 invalid cases plus Python syntax compilation. This is not
actual linked GPX/storage/SpicaBike evidence. The complete checkout remains
unavailable in the execution container (github.com DNS); `make check`,
full suite and ARM cross-build NOT RUN. GitHub Actions intentionally omitted
(quota); GT-I5700, microSD power-loss, installation and recovery remain
MANUAL. WP remains PARTIAL; next full trusted-source host tests/fixes.



Canonical GPX coordinate grammar (2026-10-28, WP-1-02): the semantic
journal probe rejects -0.0000000 in both latitude and longitude because
the seven-decimal GPX writer emits 0.0000000 after rounding to zero.
Eight checksum-correct C fixture cases (including valid negative
near-zero values and geographic endpoints) were committed but NOT RUN
against linked project sources. A standalone C99 extraction of the
actual coordinate/token functions reproduced the old failure and passed
14 explicit assertions with strict GCC/Clang, Clang ASan/UBSan and
Clang static analysis after the correction. This isolated parser test
does NOT prove the full GPX/storage/SpicaBike integration. Complete
checkout unavailable due to github.com DNS; make check and ARM
cross-build NOT RUN; Actions omitted due to quota. Physical GT-I5700,
microSD power-loss, installation and recovery are MANUAL. WP remains
PARTIAL; next complete-source linked test run and regressions.


Pre-acquisition SRL1 inner-handle integrity (2026-10-28, WP-1-02):
fresh begin and explicit resume now reject recorders whose journal dirfd is
not the closed sentinel -1 or whose inner log has latched a failure, even
when the outer recorder state claims to be unused. The in-repository C
fixtures cover both bad states at both entrypoints and assert that no fresh
journal appears or existing journal changes. These fixtures were NOT RUN
on complete linked sources (private GitHub checkout unavailable via DNS).
A separate six-case C99 predicate model demonstrated two predecessor false
acceptances; GCC, Clang, ASan, UBSan and Clang static analysis PASS.
Model results are NOT equivalent to in-repository or linked integration
tests. Both modified recorder entrypoint C modules were then reproduced byte-exactly
from GitHub (blob SHA matched) and executed with contract-compatible mocked
storage/codec/probe adapters and real POSIX fd/fsync operations: four rejected
inner-state cases and two healthy smoke cases PASS under strict GCC and Clang,
Clang ASan, UBSan and static analysis. This real-module isolated harness is
NOT full project-linked integration; checked-in suites remain NOT RUN. Root make check and ARM cross-build NOT RUN; GitHub Actions omitted
because quota is exhausted. Physical GT-I5700, microSD/power-loss,
installation/recovery remain MANUAL. WP-1-02 stays PARTIAL.
Next agent step: full trusted-source GPX/storage/SpicaBike integration.

Resume-acquisition single-use fix (2026-10-28, WP-1-02): the clean-GPX
continuation object is now consumed immediately when its journal opens,
even if the subsequent flock, semantic revalidation or checkpoint fails.
An unsuccessful read-only probe before opening does not consume it.
Existing in-repo POSIX lock-contention and swapped-snapshot fixtures now
assert that an acquired-but-failed object rejects both reuse entrypoints,
with an explicit new-object initialization before a later successful retry.
These committed repo tests have NOT RUN on the full sources because the
private checkout remains inaccessible via github.com DNS. The exact
GitHub-blob-matched `spica_record_resume.c` compiled with compatible C
interface stubs and real POSIX file/flock operations: old implementation
reproduced reuse after checkpoint and lock failures; corrected module passed
GCC/Clang strict C99, Clang ASan, UBSan and Clang static analysis.
This is isolated host behavior, NOT full linked GPX/storage/SpicaBike tests.
Root `make check`, ARM cross-build, GT-I5700/microSD power-loss and
installation evidence remain NOT RUN/MANUAL. GitHub Actions skipped
(exhausted quota); status remains WP-1-02 PARTIAL.
Next agent scope: execute linked real-source tests on a complete checkout.

Recorder instance single-use invariant (2026-10-28, WP-1-02): after a
successful fresh journal acquisition or clean journal continuation, the
recorder retains a `used` flag even after close. Fresh begin or resume on
the same closed object is rejected without creating or reopening a
journal; explicit reinitialization/new ownership is required. Checked-in C regressions cover
an unfinished fresh recording and a resumed recording, both entrypoints,
and absence of new journal creation. These new checked-in tests were
NOT RUN on complete sources. Both real C entrypoint modules were copied
byte-exact from GitHub (blob SHAs confirmed) and built against compatible
mock codec/storage/probe stubs: predecessor implementations wrongly
allowed both reuse paths; corrected modules passed strict GCC/Clang,
ASan/UBSan and Clang static analysis. This is isolated host evidence,
NOT linked GPX/storage/SpicaBike integration. Root `make check`, actual
recorder suites and ARM cross-build NOT RUN (GitHub DNS failure).
GitHub Actions omitted (quota). Physical GT-I5700/microSD/power-loss and
installation remain MANUAL. WP-1-02 PARTIAL; next full-source integration.


Canonical GPX elevation probe (2026-10-28, WP-1-02): checked-sum-correct
G1P points with impossible or non-canonical <ele> spellings no longer pass
read-only semantic validation. The codec's tenths rounding endpoints remain
accepted. Added 13 in-repo elevation cases (six accepted, seven rejected);
they are NOT RUN on full sources due to github.com DNS unavailability.
A separate 15-case C99 grammar reproduction passed GCC, Clang, UBSan and
Clang static analysis, confirming seven predecessor false acceptances;
not linked-integration evidence. Full make check, GPX/storage/SpicaBike
integration and ARM cross-build NOT RUN; Actions omitted (quota).
Physical GT-I5700/microSD/power-loss/installation stay MANUAL.
WP-1-02 PARTIAL; next: actual complete-source host integration.


SRL1 closed-descriptor sentinel hardening (2026-10-28, WP-1-02):
the service-loop startup rollback, first-frame error and stop gate now
treat any journal fd or dirfd other than exactly -1 as unresolved, even
if it is an invalid negative number rather than an actual open descriptor.
Previously the >=0 guard would permit teardown/retry with -2 despite the
storage API defining only -1 as closed. The checked-in mocked-loop test
adds six deterministic negative-sentinel regressions (fd and dirfd across
normal stop, service-start failure and first-frame failure); these tests
were NOT RUN against the full private checkout because github.com DNS
resolution is unavailable in the container. An isolated 12-case C99
policy harness reproduced two predecessor misses and passed GCC, Clang,
Clang ASan, Clang UBSan and Clang static analysis after the correction;
this does NOT establish the linked GPX/storage/SpicaBike integration.
Root make check and ARM cross-build are NOT RUN; Actions omitted (quota).
Physical GT-I5700, microSD power-loss and install/recovery evidence stay
MANUAL. WP-1-02 remains PARTIAL; next is trusted full-source linked
host tests and regression fixes.

SRL1 inner-handle service-loop liveness (2026-10-27, WP-1-02):
the service startup/first-frame rollback and stop predicate also checks
journal.fd and journal.dirfd, not just runtime RECORDING, owner ACTIVE and
recorder.open. A half-closed/contradictory SRL1 writer therefore prevents
service teardown and fresh startup after FAILED; no automatic close occurs.
The checked-in mock service-loop fixture now uses -1 as the closed
descriptor sentinel and adds six scenarios across normal stop, failed
service start and failed initial presentation, for both descriptor types.
The new in-repository fixture was NOT RUN in the complete checkout. An
isolated 7-case C99 predicate harness reproduced old acceptance and passed
GCC, Clang, separate Clang ASan/UBSan and Clang static analysis.
This is not linked real-source record/storage/SpicaBike evidence.
Root make check and ARM cross-build remain NOT RUN (github.com DNS blocked
in the execution container); GitHub Actions deliberately skipped (quota).
Physical GT-I5700, microSD power-loss and recovery remain MANUAL.
WP-1-02 stays PARTIAL. Next: complete-source linked host test run/fixes.


Low-level journal descriptor consensus (2026-10-27, WP-1-02):
the runtime now checks both recorder state flags and the underlying SRL1
storage handle. An ACTIVE owner must hold nonnegative journal fd/dirfd and
must not report a storage-log failure; COMPLETE/INTERRUPTED require fd/dirfd
to be -1 and a healthy, closed log. Contradictions before dispatch fail
closed with IO and unknown durability without delegating a storage action;
post-dispatch inconsistencies also latch FAILED. The same gate protects
read-only metrics/published snapshots. The in-repository mock test now
models opening/closing the inner log and adds missing fd/dirfd and
log-failure regressions across startup, six event entrypoints, terminal
events and telemetry; the committed test was NOT RUN on the complete
repository in this environment. An independent nine-negative-case C99
predicate model reproduced prior acceptance and passed GCC, Clang,
Clang ASan, Clang UBSan and Clang static analysis; it is not linked-module
evidence. Full record unit/integration, root make check, ARM cross-build
and physical GT-I5700/microSD power-loss/recovery are NOT RUN; device
acceptance remains MANUAL. GitHub Actions intentionally skipped (quota).
WP-1-02 remains PARTIAL; next: full trusted-source host tests and fixes.

Recorder runtime lifecycle consistency (2026-10-27, WP-1-02):
successful startup and live dispatch now require the GPX writer's state
to match its owner. RECORDING requires ACTIVE, open, unfinished and healthy;
COMPLETE requires closed/finished; INTERRUPTED requires closed/unfinished.
Every event verifies this before delegating and after return. A mismatch
fails closed with IO; pre-dispatch mismatch also reports unknown durability,
latches FAILED and does not call the journal owner or retry. Existing
read-only ride metrics observation shares the same invariant.
The in-repository mock-owner regression adds 36 scenarios, NOT RUN here.
An independent equivalent 36-case C99 policy model reproduced the former
bug and passed GCC, Clang, Clang ASan/UBSan and Clang static analysis; these
are only isolated host-model checks, not linked GPX/storage/SpicaBike tests.
Complete private checkout remains unavailable through github.com DNS;
root make check, in-repository C tests, linked host integration and ARM
cross-build are NOT RUN. Actions deliberately skipped (quota). GT-I5700,
microSD power-loss and install/recovery remain MANUAL. WP-1-02 remains
PARTIAL; next: obtain trusted full sources, execute integration and repair.

Offline tar directory-suffix type mismatch (2026-10-27, WP-1-02):
the archived-source guard previously accepted a regular type-0 tar
member named with a trailing slash. Python tarfile classified it as a
file, but GNU tar interpreted the trailing slash as directory syntax
and failed extraction after creating a directory. The guard now rejects
any regular-file member ending in a slash, without changing valid Git
source archives or genuine directory entries. Both single and repeated
trailing-slash cases have deterministic regression coverage. For this
change, exact GitHub blob source and fixture were reconstructed locally;
the old code passed its original 16/16 tests but failed the new
regression as expected. The revised exact-file suite passed 17/17;
Python syntax compilation passed; malformed GNU tar extraction exited
2 as expected. No complete repository checkout was available in the
container (github.com DNS failure), so linked GPX/storage/SpicaBike C
integration, root `make check` and ARM cross-build are NOT RUN.
Actions deliberately not invoked due to exhausted quota. Physical
GT-I5700, microSD power-loss and install/recovery evidence is MANUAL.
WP-1-02 stays PARTIAL; next: run full-source host suites and repair
any regressions.


Recorder control clock-order guard (2026-10-27, WP-1-02):
the last accepted GPS point may be later than the last file checkpoint.
Checkpoint and finish now reject earlier monotonic timestamps before any
durability operation or G1F footer append; this prevents a STOP with
clock rollback from creating a footer that cannot be durably committed.
Controlled owner interruption now derives a safe checkpoint timestamp
from the later of the prior checkpoint and latest accepted point, without
calling a potentially failed clock service. The owner mock fixture checks
this accepted-point anchor during a controlled interruption.
A deterministic real-source regression is committed in test_record.c,
but was NOT RUN against the complete private checkout (GitHub DNS
unavailable). An isolated C99 contract reproduced the old defect
(expected assertion failure) and passed strict GCC, Clang, UBSan and
Clang static analysis with the corrected predicate. This is NOT linked
GPX/storage/SpicaBike evidence. make check, actual linked host suites
and ARM cross-build remain NOT RUN; physical GT-I5700, microSD power-cut
and install/recovery remain MANUAL. Actions intentionally omitted (quota).
WP-1-02 remains PARTIAL; next: run full-source linked host suites.

GNU PAX sparse-v1 archive extension guard (2026-10-27, WP-1-02):
a source tar member can be encoded as GNU PAX sparse while presenting a
regular type-0 header to the Python tarfile API. The previous raw type
whitelist accepted such a member and would delegate a different sparse
extraction contract to GNU tar. The offline checker now rejects populated
sparse maps and any GNU.sparse.* PAX keys, without rejecting ordinary PAX
long-path files. A real GNU tar --sparse --format=pax 1 MiB hole-only file
was accepted before the change (regression FAIL as expected) and rejected
after the change. The old exact GitHub blob copies passed 14/14 existing
tests, and the updated exact blobs passed all 16 tests (including
real Git archive and normal long PAX name) and Python syntax compilation.
This is a host parser regression, not all-source GPX/storage integration.
The local container cannot clone the private repository because GitHub
DNS/network access fails; package make integration, root make check, ARM
cross-build and phone/microSD power-loss tests were NOT RUN. GitHub
Actions intentionally not triggered due to quota. Hardware,
installation and recovery evidence remain MANUAL. WP-1-02 is PARTIAL.
Next: execute actual linked C host suites on full trusted sources, fix
failures and reassess DoD.

Offline source snapshot TOCTOU guard (2026-10-27, WP-1-02):
the offline verification script now opens a regular-file transfer without
following a final symlink, copies up to 64 MiB into a private temporary
snapshot and uses that one file for checksum, Git commit header, tar-member
validation and extraction. This prevents a post-validation replacement of
the original pathname from changing the extracted sources while retaining
the old commit/hash evidence. A committed tar-shim regression swaps the
original bundle during extraction; an additional case rejects >64 MiB
input before test execution. An initial isolated real-Git/POSIX fixture reproduced the predecessor's
wrong-source extraction (failed as expected) and passed four checks after
the change. In a subsequent verification, the exact committed test file
`tests/test_verify_wp_1_02_offline_bundle.sh` was executed (PASS) using
Git-blob-SHA-matched copies of the candidate runner and the real exporter,
Git-header reader, host verifier and archive member checker. The fixture
covered normal hand-off, propagated simulated integration failure, modified
source detection, wrong checksum, wrong commit, extraction-time bundle
replacement and >64 MiB input rejection. Shell syntax and Python syntax
checks also passed. The fixture's Make targets are synthetic: **real linked
C recorder/SpicaBike integration and repository-wide make check were not
executed**. No physical or cross-build evidence is implied. Full checkout `make check`,
C integration, and ARM cross-build remain NOT RUN (container DNS cannot
reach the private repo). GitHub Actions not invoked (quota). No GT-I5700,
microSD power-loss or install/recovery evidence; those remain MANUAL.
WP-1-02 remains PARTIAL. Next: run real-source linked suites and root
checks, fix failures, then reevaluate repository-side completion.

Offline source bundle tar-member type hardening (2026-10-27, WP-1-02):
Python tarfile considers legacy GNU sparse (type S) and contiguous
(type 7) entries to be files. The offline archive validator used
isfile() and accepted both, although the extraction contract allows
only ordinary Git archive files and directories. It now explicitly
whitelists regular type 0/NUL and directory type 5, refusing both
alternate on-disk layouts before GNU tar extraction. In an isolated
local copy, the checker and original structural test file matched the
GitHub main blob SHAs before editing; the two new actual-parser tests
failed on the old code and the updated 14-test suite passed (including
a real Git archive and tracked symlink rejection). Python syntax
compilation passed. Full make check, linked real-source GPX/storage/
SpicaBike integration and ARM cross-build remain NOT RUN because
the complete private checkout cannot be fetched (github.com DNS).
GitHub Actions intentionally skipped (quota); GT-I5700/microSD,
physical power-loss and install/recovery evidence remain MANUAL.
WP-1-02 is PARTIAL; next execute linked host tests on trusted full
sources and fix any failures.

Non-GPS delegated no-op results (2026-10-27, WP-1-02):
the runtime now allows AGAIN only for GPS FIX, and INVALID for GPS FIX or
legitimately rejected PAUSE/RESUME mode. Unexpected AGAIN/INVALID from clock,
stop or interrupt, and AGAIN from PAUSE/RESUME, latch FAILED/IO without
redispatch, preserving storage code/errno. Ten mock-owner cases (eight
fail-closed, two benign invalid-mode) plus two GPS controls were added.
An independently modeled 12-case C99 harness reproduced the old defect
(baseline abort) and passed strict GCC/Clang, UBSan and Clang static
analysis. The committed fixture, linked C modules, root make check and
ARM cross-build were NOT run (complete private checkout unavailable:
github.com DNS); Actions deliberately skipped (quota). This is model
verification, not a host integration or physical GT-I5700 result.
WP-1-02 remains PARTIAL; run real-source linked tests next. microSD power
loss, installation and recovery evidence remain MANUAL.


Startup rollback with unresolved journal (2026-10-27, WP-1-02):
service-start and failed-first-frame paths now retain a faulted loop if
runtime RECORDING, owner ACTIVE or recorder.open indicates an unresolved
writer. This matches the independent service-stop liveness guard and
prevents resetting/restarting an inconsistent FAILED owner or stopping
adapters before inspected journal closure. Explicit interrupt still requires
runtime RECORDING; a contradictory FAILED owner/fd requires external
inspection, not an automatic close. In-repository mocked lifecycle
regressions cover four state combinations and no redispatch. An isolated
eight-case C99 policy harness passed GCC/Clang strict C99, Clang ASan,
UBSan and static analysis; this is NOT execution of the committed C test.
Complete linked host integration, root make check and ARM cross-build
remain NOT RUN because github.com DNS blocks the private checkout.
Actions not run (quota). GT-I5700/microSD and power-loss evidence MANUAL.
WP remains PARTIAL; next run must prioritize full real-source host tests.

Failed-runtime open-journal teardown guard (2026-10-27, WP-1-02):
a delegated event can latch the public runtime FAILED while leaving the
underlying ride owner ACTIVE and its journal descriptor open. The service
loop no longer treats a non-RECORDING runtime alone as permission to stop
adapters: it also checks owner ACTIVE and recorder.open independently.
A mocked service-loop regression covers contradictory FAILED/ACTIVE/open
state, the separate still-open check, and an inconsistent COMPLETE/ACTIVE
state. The old predicate failed an independent C99 regression as expected;
the corrected isolated contract passed GCC, Clang, ASan, UBSan and Clang
static analysis. This is **not** execution of the committed in-repository
service-loop test or actual linked GPX/storage integration. Complete
checkout make test, make integration, make check and ARM cross-build remain
NOT RUN (github.com DNS). GitHub Actions intentionally skipped due to
exhausted quota; GT-I5700/microSD durability and safe manual closure are
not verified. No automatic retry, flash, journal delete or mutation was
added. WP-1-02 stays PARTIAL. Next: trusted complete-source host integration
and regression fixes; physical acceptance remains MANUAL.


Active-owner unexpected result normalization (2026-10-27, WP-1-02):
the runtime now rejects END, UNAVAILABLE and NOT_STARTED returned by a
delegated live operation even when the owner still claims ACTIVE and the
storage result is OK. These statuses are not safe queue/no-op outcomes: the
runtime latches FAILED, returns IO, preserves storage diagnostics and
refuses redispatch. Existing OK, AGAIN and INVALID GPS-rejection policy
remains. Eighteen in-repository mocked-owner regression cases (six event
APIs times three invalid live statuses) were added. An independently
reconstructed C99 policy test reproduced the predecessor defect (exit 134)
and passed the corrected logic on GCC, Clang, Clang UBSan and Clang static
analysis; this was NOT compilation of the modified repository source nor
execution of the newly committed test suite. Complete private checkout
still cannot be cloned from the test container (GitHub DNS), so real
record integration, make check and ARM cross-build remain NOT RUN.
GitHub Actions skipped (exhausted quota), and physical GT-I5700/microSD
durability and recovery evidence remain MANUAL. WP-1-02 stays PARTIAL;
next agent-actionable work: run actual linked host suites from a complete
trusted source snapshot and repair any failures.

Host GPX exporter preserves evidence after uncertain publication (2026-10-27,
WP-1-02): the fsynced pending file now remains available after a link error
that may already have created the destination, a failed destination stat,
or an initial directory fsync error after a successful link. Confirmed
pre-link failures still remove the owned staging name; fully successful
publication still unlinks staging and syncs the directory again.
A post-cleanup directory-sync failure can occur after staging removal,
so even then the output must be inspected before retry.
Fault-regression expectations were updated and an unreadable-destination
case was added. A standalone six-scenario Python/POSIX copy-out harness
passed, NOT the committed repo tests. Full make check, linked real-source
integration and ARM cross-build remain NOT RUN (github.com DNS prevents
checkout); Actions skipped (quota). Physical GT-I5700/microSD evidence
remains MANUAL. WP-1-02 is PARTIAL.


Ambiguous GPX and summary hardlink outcome (2026-10-27,
WP-1-02): a reported `linkat` error no longer automatically implies that
nothing was published. Both C99/POSIX publishers compare the named
destination with the fsynced pending inode after failure. When that name
aliases our pending inode, or cannot be inspected, the result is
SPICA_STORE_DURABILITY_UNKNOWN and pending evidence is preserved for
inspection before retry. A confirmed absent or different output retains the
original error with normal owned-pending cleanup. Four GNU --wrap=linkat
cases (post-link EIO and genuine pre-link EIO for GPX and summary) were
added to an existing fixture. An isolated C99 classification harness,
NOT the linked repository implementation, passed four cases using GCC and
Clang with UBSan and Clang analysis. The committed fixture, record
`make test`/`integration`, root `make check`, ARM cross-build and physical
GT-I5700/microSD tests were NOT RUN because the complete private checkout
is unavailable in this container. GitHub Actions skipped (quota).
WP-1-02 remains PARTIAL; next: full trusted source host integration.

Host-only SRL1 journal export resource guard (2026-10-27,
WP-1-02): the Python read-only exporter now caps journal snapshots at
64 MiB and one million records before materializing them in memory.
A size check precedes reads, and a separate in-stream budget covers
concurrent growth. An incomplete header exactly at the size boundary
remains recoverable only with explicit --recover-tail approval.
This changes no target-side recording limits, existing journals or
device paths. Exact Git blob matches were established for the predecessor
module/test and for the patched module/test used locally. Python 3.13
compilation PASS; actual patched-module unittest suite 17/17 PASS,
including all 12 original regression tests plus five new resource/boundary
cases (sparse oversize, record cap, exact torn-tail boundary, one-byte
overrun, normal finished export). Full repository make check, linked
GPX/storage/ride C integration, ARM build and physical GT-I5700/microSD
power-loss evidence were NOT RUN because a complete private checkout is
not accessible from this host. GitHub Actions skipped (quota). WP-1-02
stays PARTIAL; next agent action is full linked host testing and repair
on a complete trusted checkout, while physical evidence remains MANUAL.

GPX journal probe premature EOF (2026-10-27, WP-1-02): `read()` returning
zero before the initially observed file length is reached has no reliable
`errno`. Previously the probe could report an unrelated stale ENOENT/ENOSPC
instead of a read I/O failure. Now the read helper sets EIO for unexpected
EOF; actual negative read errors and EINTR semantics are unchanged. The
existing probe fixture has two deterministic wrapped-read cases (header and
payload), checking IO/EIO and cleared output. In this run an isolated C99
control-flow model passed 7 scenarios with GCC and Clang + UBSan and Clang
static analysis. This is NOT execution of the actual repository probe tests.
The complete private checkout remains inaccessible from the isolated build
host (GitHub DNS); full `make test`, `make integration`, root `make check` and
cross-build are NOT RUN. GitHub Actions are intentionally skipped (quota).
No physical GT-I5700, microSD or installation/recovery test is claimed.
WP-1-02 remains PARTIAL; next agent scope: execute/fix the real linked host
suite from a complete trusted source snapshot.

Offline test hand-off correction (2026-10-27, WP-1-02): on a
genuine large Git archive, the previous full `gzip -dc | git get-tar-commit-id`
pipeline returned 141 under `pipefail` even with a correct commit ID.
The export and offline verify scripts now use one bounded 1024-byte gzip
header reader. Deterministic 512 KiB fixtures cover both source export and
offline verification. The bounded helper passed an isolated real Git archive
smoke test, but repository-wide `make check` and linked recorder/GPX/storage
integration are still NOT RUN without a complete private checkout. No
GitHub Actions, ARM cross-build, GT-I5700, or microSD evidence is claimed.

Repository-side Gate 0A packages are complete through `WP-0A-05`. Gate 0B repository work is complete through `WP-0B-06` (including storage primitives and the host battery/power state contract). `WP-1-02` is PARTIAL: the bounded GPX codec, host-only read-only journal recovery exporter, C99/POSIX journal writer/checkpoints and an explicit clean-journal restart adapter are now implemented. Authorized torn-tail recovery, no-clobber GPX publication, versioned ride summaries and explicit startup/continuation APIs are implemented. A one-shot host event bridge, logical-key chooser and service-backed simulated 320x480 UI loop are available. Full real-source execution and physical acceptance remain open. Its linked-host acceptance is still pending an accessible complete private checkout. An independent host-safe subpackage for WP-1-03 (320x480 dashboard) is now PARTIAL; full runtime integration and real-source suite are pending. Clean cross-build and remaining physical inventory stay separate MANUAL evidence packages.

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


## WP-1-02 — Crash-resilient GPX ride recording (codec subpackage)

Status: PARTIAL. The first small subpackage adds a bounded allocation-free GPX
1.1 point encoder with the hardware-neutral GPS fix type, caller-owned output,
per-fix input validation, configurable monotonic sampling, GPS-jump screening,
pause/gap track-segment splitting and UTC formatting independent of 32-bit
time_t. A deterministic two-point GPX fixture and edge-case unit tests are
included in the repository-wide check hook. This is a codec, not yet a logger:
no persistent GPX file, journal checkpoint, crash recovery or final summary is
implemented or claimed.

Executed host evidence (2026-10-23): `make -C apps/bike/gpx test` with GCC C99
PASS and Clang C99 PASS, standalone Clang AddressSanitizer PASS, standalone
Clang UndefinedBehaviorSanitizer PASS, `clang --analyze` PASS. The implementation,
header, Makefile, test, README and golden fixture on the feature branch were
verified byte-identical to the locally tested content using Git blob SHAs. For
local unit execution only, a compatibility-only copy of the relevant
`spica_services.h` types was used; the actual GitHub service header was read
and its relevant definitions match. Full repository `make check` was not
executed: git checkout in the host container could not resolve github.com.
GitHub Actions remain deliberately unused due to capacity limits.

Remaining WP-1-02 agent work: integrate existing versioned checksummed Gate 0B
append journal with explicit periodic checkpoints, resume/replay after torn
tails, refuse non-tail corruption, GPX file finalization and atomic versioned
ride summary, and test interrupted writes deterministically. No ARM cross-build,
physical GT-I5700 GPS/microSD/power-loss test, or flash/install evidence is
claimed.

## WP-1-02 — GPX journal export/recovery host subpackage (2026-10-23)

The versioned GPX codec from the first subpackage remains in place. This run
added `scripts/gpx_journal.py` and eight fault-injection host fixtures covering
completed GPX export, explicit interrupted-tail salvage, checksum/magic/length
corruption rejection, unknown payload rejection, malformed XML, point bounds,
post-finalization records, source non-mutation, and no-clobber output. The
`G1H:/G1P:/G1F:` prefix format is checksummed inside the existing `SRL1`
record envelope and is documented in the GPX README. The exporter does not
modify the source journal, invent an on-device path or silently correct a
corrupted complete record. Metadata printed after successful export is not
the final ride-summary schema.

Executed **in this run**: `python3 -m unittest discover -s
/mnt/data/spicaos-wp-1-02/tests -p test_gpx_journal.py -v`:
8/8 PASS; `python3 -m py_compile` for both new Python files PASS. Both
new GitHub-committed files were checked against the same tested local bytes via
Git blob hashes. The complete checkout `make check` could not run locally:
`git ls-remote` failed DNS resolution for `github.com`; the project script
has nevertheless been updated to invoke these eight tests. GitHub Actions were
not run due to exhausted quota. No ARM cross-build, physical GT-I5700, real
microSD durability, or flash/recovery test was performed.

WP-1-02 remains PARTIAL: a target-side C journal writer using this versioned
payload schema, periodic fsync/checkpoints, restart/replay handling, durable
finalization and a versioned ride metrics summary are still TODO. The tool is
host-only and not proof that a GPX was recorded on the physical phone.


## WP-1-02 — Durable C journal writer subpackage (2026-10-23)

Added `apps/bike/record` with an allocation-free C99/POSIX adapter joining
the existing GPX point encoder to the Gate 0B checksummed SRL1 append journal.
It exclusively creates new, caller-dirfd-relative journals (never overwrites
existing files or follows symlinks), checkpoints the GPX header, appends only
accepted fixes, handles pause segment breaks, performs checkpoint fsync on
an elapsed monotonic interval or explicit request, and finalizes with an
fsynced GPX footer. Failure preserves storage code/errno and stops further
writes; codec anchor is advanced only after a successful journal append.
The journal is not silently repaired and unfinished close adds no footer.

Evidence actually executed this run: `make -C apps/bike/record test` with
GCC C99 and Clang C99 PASS (strict warnings); independent Clang ASan and
UBSan host runs PASS; `clang --analyze` for the new writer PASS; Python
syntax compilation PASS. Three Python integration tests passed, reading the
**actual compiled C writer's output** with the previously committed read-only
host journal exporter, including explicit incomplete recovery and corrupted
complete-record refusal. The baseline GPX/storage/service source and headers
in the isolated local build were Git-blob-SHA identical to the GitHub `main`
versions. The newly authored writer and fixtures were checked against their
newly created GitHub blobs. A full fresh-checkout `make check` could not be
run because the host cannot resolve github.com. GitHub Actions were
intentionally skipped due to the quota.

WP-1-02 remains PARTIAL: the C writer is not yet an in-device restart/replay
engine and does not publish completed/recovered GPX or a versioned metrics
summary. No ARM/rootfs cross-build, physical GT-I5700, microSD fault/power
loss, or flash/recovery evidence is claimed.

## WP-1-02 — Read-only C journal probe subpackage (2026-10-23)

Added allocation-free `apps/bike/record/src/spica_record_probe.c` with an
independent `spica_record_probe.h` interface. The probe opens a caller-selected
regular journal read-only through a borrowed directory FD and `O_NOFOLLOW`,
validates SRL1 checksums and the canonical G1H/G1P/G1F grammar, checks UTC
dates and increasing timestamps, coordinates and segment transitions, and
reports finished/unfinished state, point/segment counts, last verified GPS
anchor and verified byte offset. A torn final record yields a *read-only*
verified prefix. Corrupt complete records, invalid GPX, duplicate headers,
post-footer data or a post-footer torn tail are rejected. No journal is
truncated or repaired by the probe.

Executed **for this subpackage** on an isolated local harness built from
the GitHub-matched new probe C/header/test sources and a minimal
`spica_store_from_errno` shim using the same enum/header contract:
GCC strict C99 PASS; Clang strict C99 PASS; separate Clang AddressSanitizer
PASS and UndefinedBehaviorSanitizer PASS; `clang --analyze` PASS. The
deterministic fixture tested clean, incomplete, torn, corrupt and finalized
journals, invalid dates/positions/time order, symlink and invalid name
rejection. The newly authored three files were byte-for-byte Git-blob-SHA
identical to the tested local files. The repository Makefile now includes
the probe tests, but the full record `make test` and repository `make check`
were **not** executed on a full fresh checkout because container DNS cannot
resolve github.com. GitHub Actions intentionally not run (quota exhausted).
No ARM cross-build, physical GT-I5700, microSD durability or flashing
evidence exists.

WP-1-02 remains **PARTIAL**: explicit authorized repair of torn tails,
safe append-resume and monotonic GPS anchor recreation, atomic publication
of completed/recovered GPX, versioned final/recovered ride metrics summary,
and fault-injected end-to-end restart tests remain agent TODO.
Physical GT-I5700 and real microSD power-loss tests remain MANUAL.

## WP-1-02 — Conservative clean GPX journal restart (2026-10-23)

Status: **PARTIAL**. Added `spica_record_resume` for an explicit clean-EOF,
unfinished `G1H/G1P*` journal. It performs full semantic probe validation,
nonblocking advisory single-writer locking, inode/size and second-probe
checks, then checkpoints before allowing append. It restores persisted
codec counts, last GPS position and UTC, but resets the monotonic sampling
anchor to the new clock and forces the first new point into a new GPX
segment. Finished, torn-tail, checksum/semantic-corrupt, symlink and
missing/changed files are refused without implicit repair. No automatic
boot-to-ride integration or hardware path is added.

A deterministic integration fixture has been added to
`apps/bike/record/tests/test_resume.c`, including clean restart, double
writer refusal, segment continuity, separate explicit Gate 0B tail recovery,
finished/corrupt/torn refusal and path/symlink validation; the package
Makefile invokes it as part of `make check`. Verification **performed**:
branch-matching `spica_record_resume.c` compiled and passed a local,
dependency-stub C99 host fixture with GCC and Clang, Clang ASan and
UBSan, and Clang static analysis without findings. The new integration
test file compiled to an object with strict GCC against matching API
declarations, but **its real storage/GPX integration was not executed**.
Both authored C files were matched to their GitHub blob SHA.
A complete private checkout/`make check` could not run because
`github.com` DNS lookup failed in the host environment. GitHub Actions
were deliberately skipped due to exhausted capacity.

Remaining agent TODO: explicit authorized torn-tail workflow in C (no
blind truncation), safe GPX final/recovered publication and versioned
persisted ride metrics summary, automatic integration into ride startup,
and comprehensive fault/restart fixtures. ARM cross-build, physical
GT-I5700/microSD power-loss, and install/recovery evidence stay MANUAL;
neither a successful physical restart nor a safely flashable image is
claimed.


## WP-1-02 — Explicit GPX torn-tail repair (2026-10-23)

Status: **PARTIAL**. Added `spica_record_repair_tail`, a separate opt-in
C99/POSIX tail-salvage function for unfinished GPX journals. It requires
owner-supplied matching verified-prefix and whole-file sizes, semantic GPX
probe validation, nonblocking single-writer lock, inode/size stability,
single-link regular file, and post-truncate file/directory fsync with a
clean re-probe. No automatic truncation/resume is added; only the incomplete
trailing record can be dropped after explicit authorization. Failed or
uncertain durability must be re-inspected, not blindly retried.

Evidence **performed in this run**: the new source compiled and its local
dependency-shim fault fixture passed with GCC and Clang in strict C99 mode;
standalone Clang AddressSanitizer and UndefinedBehaviorSanitizer fixtures
passed; Clang static analysis passed. The shim validates lock, size,
inode/link, symlink/name, corruption and deliberate-tail transition behavior,
but **does not exercise the repository's real GPX semantic parser**.
The integrated C writer/probe/repair/restart test `test_repair.c` is added
and wired into `apps/bike/record/Makefile`, but was **not executed** against
real dependencies: the host container cannot resolve `github.com` to fetch
the full private checkout. No repository-wide `make check` was executed.
GitHub Actions deliberately not run due to exhausted quota.

Remaining agent TODO: safe final/recovered GPX publication with no-clobber,
versioned persisted final/recovered ride metrics summary, integration of
record/resume flow into the bike ride owner/startup, and full end-to-end
fault/restart validation. ARM cross-build, physical GT-I5700/microSD
power-loss and installation/recovery evidence remain MANUAL.

## WP-1-02 — Atomic no-clobber GPX publication (2026-10-23)

Status: **PARTIAL**. A seventh coherent subpackage adds the C99/POSIX
spica_record_publish API, converting a validated completed SRL1/G1* log or
an explicitly approved unfinished clean/torn verified prefix into an
independent complete GPX. Journals remain unchanged. The publisher uses
the existing semantic GPX probe, cooperative lock, source identity and
timestamps revalidation, per-record checksums, exclusive pending creation,
atomic linkat no-clobber and file/directory fsync. Duplicate output or
stale pending files cannot be overwritten. A failed post-link fsync
returns uncertain durability, not permission to retry blindly.

Executed locally in an isolated test bundle: strict GCC/Clang C99 builds
and integration fixtures PASS, separate Clang AddressSanitizer and
UndefinedBehaviorSanitizer runs PASS, Clang static analysis PASS.
Tests run with the actual GPX semantic probe implementation and header,
plus the storage header, with exact GitHub blob SHA matches; only
spica_store_from_errno was a compact test shim. Fixtures exercised
finished/unfinished/torn/corrupt logs, source preservation, output and
pending-name collisions, symlinks, hardlinks, advisory lock and path checks.

Full repository make check was not performed: container DNS resolution
prevents a private GitHub checkout. GitHub Actions were deliberately
not used due to exhausted capacity. No ARM cross-build, physical GT-I5700,
microSD power-loss or installation evidence is claimed.

Remaining agent TODO: versioned final/recovered ride metrics summary,
ride-owner/startup integration, comprehensive cross-module crash/restart
and fault-injection checks. Physical evidence remains MANUAL.


## WP-1-02 — Versioned finished/recovered ride-summary sidecar (2026-10-23)

Status: **PARTIAL**. Eighth coherent subpackage adds the allocation-free
C99/POSIX `spica_record_summary_save` API, publishing a versioned FNV-1a
checksummed summary only after a caller-supplied successful GPX publication.
A normally finished ride requires STOPPED ride metrics; recovered GPX logs
mark distance/speed/times explicitly unavailable rather than inventing
crash-lost odometry. Files are created as new regular files through
exclusive pending, `linkat` no-clobber and file/directory fsync, with
symlink/name and duplicate guards. The journal and GPX are never modified.
Durability-unknown post-link errors require inspection before retry.

Executed locally using the new source/header/test with SHA-identical
GitHub blobs: GCC 14 strict C99 host test PASS; Clang strict C99 host test
PASS; separate Clang AddressSanitizer PASS; UndefinedBehaviorSanitizer PASS;
`clang --analyze` PASS without findings. Deterministic host fixtures
covered normal/recovered schema, invalid/unavailable values, duplicate
summary, pending file, bad names, symlinks and missing GPX. The local host
execution used matching contract-only header definitions and a small
`spica_store_from_errno` shim; it did **not** execute the entire repository's
record/storage/ride suite. The new real-header record Makefile hook was
committed but not run on a complete checkout: container DNS still cannot
resolve github.com for the private repository. GitHub Actions were
deliberately not used (exhausted capacity).

Remaining agent TODO: integrate the C journal/probe/restart/publish/summary
flow with the ride lifecycle and add end-to-end interruption/restart tests.
ARM cross-build, actual GT-I5700 and microSD electrical power-loss
durability/install evidence remain MANUAL and are not claimed.

## WP-1-02 — One-shot new-ride owner lifecycle (2026-10-23)

Status: **PARTIAL**. Ninth coherent repository subpackage adds
`apps/bike/record/include/spica_record_owner.h` and
`src/spica_record_owner.c`, a bounded C99 one-shot owner for **new** rides.
It validates caller-provided relative filenames, creates and checkpoints the
SRL1 journal before moving from READY to RECORDING, forwards normalized
GPS to the ride engine and then the GPX writer, preserves GPX segment breaks
and checkpoints on manual/automatic pauses, and handles explicit resume,
monotonic tick, normal stop and interruption. A successful stop orders
ride STOPPED -> GPX footer/checkpoint -> writer close -> no-clobber GPX
publication -> versioned finished metrics summary. The borrowed directory
descriptor remains caller-owned. No target device binding is assumed.

I/O failures fail closed; the original journal and any already-created GPX
or summary are never silently removed or overwritten. In particular, a
post-publication or directory-sync failure requires inspection, not an
automatic second publish attempt. An intentional interruption leaves an
unfinished journal without inventing a footer. Invalid GPS UTC samples may
be rejected by GPX without making previously accepted ride metrics durable.

**Checks actually performed:** locally executed the exact newly authored
header, source and mock-dependency fixture bytes on GCC C99 and Clang C99,
both PASS. Standalone Clang AddressSanitizer and UndefinedBehaviorSanitizer
runs PASS, and Clang static analysis PASS. Git blob SHAs were compared with
the committed feature-branch files (all three equal). The mock fixture
covers new ride, manual and automatic pause, filtered/invalid GPS samples,
normal completion, explicit interruption, output-name validation and
injected failures at journal begin/append/checkpoint/finish/close, GPX
publish and summary. The repository's real package Makefile now compiles
this fixture against the real API headers as part of its `test` target,
but that actual in-repository target was **not executed**. Full
`make check` likewise could not run: the execution container cannot
resolve github.com to clone the private repository. GitHub Actions were
deliberately not run due to exhausted quota. No ARM cross-build, physical
GT-I5700, microSD electrical power-loss or flash/recovery test is claimed.

**Still agent TODO:** connect read-only startup probe, explicit clean
restart and owner-authorized torn-tail recovery to the ride owner's
startup decisions, preserving unknown odometry after a reboot; exercise
real journal + ride + GPX + publisher + summary cross-module restart
and failure fixtures. This module is not an installed appliance entrypoint.
Physical bring-up and durability remain MANUAL.


## WP-1-02 — Explicit GPX recovery publication (2026-10-23)

Status: **PARTIAL**. Tenth coherent repository subpackage adds the portable
`spica_record_recovery` coordinator. It first offers a read-only GPX journal
inspection; on a separately authorized request, it rechecks the exact
unfinished/torn-tail inspection snapshot, rejects changed or corrupt journals
and known summary/pending destination collisions, publishes a new recovered
GPX without truncating the source, and saves a versioned sidecar with
`metrics=unavailable`. Only the proven fragment count, segment count and
last UTC are persisted as recovered metadata; elapsed/moving times, distance
and speeds are NOT invented. The previous ride writer must be stopped.
Failures after GPX creation can leave partial outputs; the coordinator will
not retry or delete them.

**Executed verification:** GCC strict C99 and Clang strict C99 compile/run
of the exact new recovery source/header/mock fixture PASS; Clang ASan PASS;
Clang UBSan PASS; Clang static analysis PASS. The isolated fixture exercises
explicit-consent refusal, valid unfinished/torn recovery, finished/corrupt/
changed-source refusal, unsafe names, real host POSIX summary and pending
name conflicts, publisher durability error, summary failure and mismatched
published metadata. Git blob SHAs matched tested bytes. The dependency
probe, publisher and summary are mocked by a contract-only adapter; their
**real linkage and behavior were not integration-tested** in this run.

**Unavailable verification:** fresh private repository checkout failed DNS
resolution for github.com; full `make check`, actual in-repo target,
cross-module interruption/restart, ARM cross-build and physical GT-I5700/
microSD power-loss acceptance were not run. GitHub Actions deliberately
not used (quota exhausted). No device flash, internal-memory write or
destructive command occurred.

**Remaining agent work:** connect startup decisions/clean-journal
continuation to the ride owner without presenting post-restart odometry
as full-trip metrics; execute real multi-module restart, interruption and
failure-injection fixtures. Phone bring-up and power-loss evidence remain
MANUAL.

## WP-1-02 — Read-only startup choice policy (2026-10-23)

Status: **PARTIAL**. Added `spica_record_startup_scan` with bounded
caller-selected journal names and explicit classification: absent,
finished, clean-unfinished, torn-unfinished and unsafe. It does not
open an existing journal for writing, truncate a torn tail or assume a
GT-I5700 startup path. `spica_record_startup_recover` requires a prior
valid scan and explicit approval; the existing coordinator revalidates
the snapshot under its no-clobber semantics. `spica_record_startup_new_ride`
opens a separate new journal through the existing owner, requiring an
explicit choice to leave behind a recoverable old one. A corrupt/failed
inspection refuses both actions. No journal is discarded by this policy.

Verification executed on exact new source/test Git blobs: strict GCC C99
and Clang C99 mock-contract fixture PASS, separate Clang AddressSanitizer
and UndefinedBehaviorSanitizer fixture runs PASS, and `clang --analyze`
PASS. The mock headers match API signatures but the fixture **does not**
execute the real record owner, probe, publisher or storage modules. The
new `apps/bike/record/Makefile` target is committed but was not run
against a complete checkout: container DNS could not resolve github.com.
Full repository `make check`, cross-module failure/restart tests, ARM
cross-build, real GT-I5700/microSD power-loss acceptance and recovery/
flashing are NOT claimed. GitHub Actions intentionally not used (quota).

Remaining: owner-approved clean-journal continuation with explicit
unknown pre-restart trip metrics, actual cross-module interruption and
restart fixtures, eventual runtime startup integration, and separate
MANUAL physical bring-up/durability evidence.

## WP-1-02 — Explicit clean-session continuation after restart (2026-10-23)

Status: **PARTIAL**. Added a guarded `spica_record_startup_continue` path,
requiring a prior CLEAN unfinished journal inspection and separate approval.
A fresh inspection compares identity, modification time and semantic GPX
prefix before `spica_record_resume` performs its own locked revalidation.
The ride owner now starts a new ride-engine epoch while preserving existing
GPX track history; a forced GPX segment split prevents continuity across the
unknown downtime. `spica_ride_owner_metrics` reports only post-restart
session stats, distinguished by `spica_ride_owner_has_full_trip_metrics`.
On stop, the versioned summary uses `continued_after_restart` with all
full-trip metrics explicitly unavailable. Source journal never undergoes
implicit repair or deletion. A torn tail must use a separate authorized
repair protocol; this API refuses it.

The owner/startup/summary regression fixtures were expanded to cover
consent, changed snapshots, resumed owner lifecycle and summary provenance;
these tests are wired to the existing record Makefile. Repository-wide
`make check` and full real-module integration are **not claimed** because
this runtime has no DNS resolution for github.com; GitHub Actions were not
used due to quota. Physical ARM/GT-I5700/microSD durability and phone
installation/recovery evidence remain MANUAL.

Remaining agent TODO: actual cross-module power-interruption/restart/fault
fixtures and application entrypoint attachment, with no invented hardware
bindings. Continue from WP-1-02; do not advance to WP-1-03 yet.

## WP-1-02 — Cross-module restart/integrity fixture (2026-10-24)

Status: **PARTIAL**. Added `apps/bike/record/tests/test_integration.c`
to the existing record Makefile as a test linked against the **real** C
ride, GPX codec, SRL1 storage, recorder, semantic probe, clean resume,
startup/recovery, GPX publisher and summary modules. Scenarios exercise
normal finish, approved clean restart, separated post-restart statistics,
explicit recovery after a simulated torn tail without source truncation,
changed inspection snapshot, corrupt complete record and no-clobber outputs.
File mutations are limited to isolated host `mkdtemp` directories.

**Actually executed:** strict GCC C99 `-fsyntax-only` PASS; strict
Clang C99 `-fsyntax-only` PASS; Clang static analyzer PASS, for the new
test source against a standalone contract-equivalent API declaration shim.
Committed source Git blob `7856f822c394002784cab2c93004849d596df76d`
matches the locally inspected and syntax-checked file.

**Not executed:** all-real-module link/test, package `make test`,
whole-repository `make check`, integrated ASan/UBSan and cross-build:
a complete private checkout cannot be obtained here due to failed
github.com DNS/network access. GitHub Actions intentionally unused (quota).
Therefore this is new integration coverage, not verified runtime evidence.
Physical GT-I5700, microSD electrical power-loss, flashing and restore
remain MANUAL; no device writes were performed.

Next agent work: execute and fix full-source integration on an accessible
checkout, then attach an explicit startup selection to a host-testable
SpicaBike runtime call site without inventing GT-I5700 hardware bindings.

## WP-1-02 — One-choice SpicaBike startup hand-off (2026-10-24)

Status: **PARTIAL**. Added `apps/bike/record/include/spica_record_runtime.h`
and `src/spica_record_runtime.c`, composing the existing read-only journal
classification with exactly one explicit start-new, clean-continuation or
GPX-recovery decision. Consent denials do not mutate storage; after a
delegated mutation fails, the instance cannot retry without a new scan and
operator inspection. Recovery never starts a ride; continuation retains
unknown pre-restart odometry. No device startup hook or guessed path added.

**Actually executed:** GCC 14 strict C99 host mock fixture PASS; Clang 17
strict C99 fixture PASS; separate Clang AddressSanitizer PASS and
UndefinedBehaviorSanitizer PASS; Clang static analyzer PASS. These local
checks used the exact new authored source/header/test with a small
contract-equivalent startup type/declaration shim and simulated dependencies.
**Not executed:** full source/header compilation from an entire checkout,
real-module linked integration fixture, package `make test`, root
`make check`, ARM cross-build, physical GT-I5700/microSD tests; GitHub DNS
lookup from the test container still fails. GitHub Actions deliberately not
started (exhausted capacity). Next: real-source verification and a host
runtime loop/UI consumer; hardware and flash/recovery evidence stay MANUAL.

## WP-1-02 — Host live-ride event bridge and real-source fixture extension (2026-10-24)

Status: **PARTIAL**. The one-shot runtime now forwards host-supplied clock
ticks, normalized GPS samples, pause, resume, stop and intentional interruption
to the existing ride owner. It exposes COMPLETE and INTERRUPTED terminal
states, refuses actions outside a live recording, and moves to FAILED after
an I/O/storage error. Filtered GPS samples remain non-terminal. No hardware
device mapping or automatic journal selection is introduced.

The mock-dependent runtime fixture now exercises live event transitions,
filtering, one-shot stop, interruption and failure gating. The existing
real-source C99/POSIX integration fixture was extended with runtime-driven
new ride, approved clean restart and explicit torn-tail GPX recovery
scenarios. Its Makefile link list now includes the real runtime source.

**Checks actually executed:** exact staged `spica_record_runtime.c`
Git blob `0e11a528230d35120cc780354fa8ae13509fa7d0` was compiled and
run with a separate local 12-event mock-contract harness under GCC C99
and Clang C99: PASS/PASS. Standalone Clang AddressSanitizer and
UndefinedBehaviorSanitizer runs: PASS/PASS. Clang static analyzer:
PASS. The local harness is not the committed `test_runtime.c` fixture
and does not link the real GPX/storage modules.

**Evidence pending:** running the committed updated mock fixture,
all-real-source integration binary, package `make test` and
repository `make check` on a complete checkout. This container cannot
resolve github.com for private cloning; added integration cases are
not claimed as executed. GitHub Actions remain intentionally unused
because the quota is exhausted. ARM cross-build, GT-I5700/microSD
power-loss and install/recovery evidence remain MANUAL.

## WP-1-02 — live-runtime publication collision regressions (2026-10-24)

The linked real-module GPX integration fixture now covers a complete journal
after runtime stop when either the target GPX or summary name is already
occupied. Expected invariants: existing destination bytes unchanged;
source SRL1 journal still valid and finished; GPX may exist if only summary
publication is blocked; exclusive pending names cleaned; runtime reports a
terminal write failure and rejects another stop. A standalone
`make -C apps/bike/record integration` target has been added alongside
the existing `make test` / root `make check` integration hook.

Evidence this run: GCC and Clang C99 syntax-only PASS for the newly added
fixture function (identical to the committed code after removing whitespace),
using isolated API-compatible declarations. This is NOT a
successful link or execution with the real in-repo implementations. Git
checkout and full host tests could not run: `github.com` DNS/connectivity
is unavailable in the execution container. GitHub Actions were not
started due to exhausted quota. No ARM cross-build, GT-I5700, microSD or
physical power-loss evidence was collected. WP-1-02 stays PARTIAL;
the next actionable item is executing and fixing the actual linked
real-source integration suite, followed by a simulated SpicaBike flow.

## WP-1-02 — Logical-key startup choice consumer (2026-10-24)

Status: **PARTIAL**. Added `spica_record_flow` as a bounded host-testable
SpicaBike call site. It runs read-only runtime journal inspection and maps
logical CONFIRM/PAGE_NEXT/PAGE_PREV/BACK input events to explicit new-ride,
clean-continuation or GPX-recovery choices. Torn or unsafe journals never
offer continuation. Repeat or release events are ignored. Leaving an
unfinished journal for a different new ride requires a cancellable second
CONFIRM; no old bytes are automatically deleted, truncated or replaced.
A dispatched mutation is one-shot even on failure. A pending consent is
cancelled by BACK or navigation. Callers supply filenames and configurations;
no guessed sysfs, input code, microSD path or phone boot hook is introduced.

**Actually executed:** locally authored and committed flow source, header
and mock-runtime fixture match GitHub blob SHAs; local GCC and Clang strict
C99 host tests PASS, Clang AddressSanitizer PASS, UBSan PASS and Clang static
analysis PASS using a contract-equivalent runtime type/declaration shim.
The mock fixture verifies choice matrix, consent, ignored/repeated input,
one-shot failure gating and clean/torn/unsafe cases.

**Not executed:** committed full-real-module integration fixture (now includes
logical-key flows), complete package `make test`, root `make check` and
cross-build, because the execution container cannot resolve github.com to
obtain the private repository. GitHub Actions intentionally not used due
to exhausted quota. This is a host policy test, not proven 320x480 UI or
physical input/microSD durability. GT-I5700 and flash/install evidence
remain MANUAL. Next: full-source integration verification and safe simulated
SpicaBike UI/loop attachment.

## WP-1-02 — Host-rendered startup-choice page (2026-10-24)

Status: **PARTIAL**. Added a bounded RGB565 320x480 `spica_record_screen`
read-only page and one-event/redraw step on top of the existing
`spica_record_flow`. The UI displays eligible NEW/CONTINUE/RECOVER choices
from the journal category, selected action, a distinct second CONFIRM warning
before leaving an unfinished ride, and no-action/failure/recorded/recovered
outcomes. A continued ride visibly says SESSION DATA ONLY and OLD METRICS
UNKNOWN. Invalid canvas dimensions or choice indices are refused before
delegating any filesystem mutation. The renderer owns no persistent state
or physical device path.

**Actually executed (2026-10-24):** strict GCC C99 host
compile+run PASS; strict Clang C99 compile+run PASS; separate
AddressSanitizer PASS and UndefinedBehaviorSanitizer PASS; Clang
static analyzer PASS. A deterministic mock-runtime replay links the
**real GitHub-byte-identical** `spica_record_flow.c` and
`spica_render.c` (verified blob SHA) with the new screen and test sources.
Tests cover absent/clean/torn/unsafe journal state, PAGE/NEXT input, ignored
repeats/releases, BACK cancellation, two-confirm abandonment, one-shot
non-retry after failed storage action, continuation metric provenance,
invalid framebuffer dimensions, buffer canaries and two locked RGB565
FNV64 snapshots. An RGB565 PPM preview was generated and visually inspected.
The local shim supplies only a contract-equivalent runtime/header boundary;
there were no real filesystem-dependent record-module calls.

**Not executed:** full real-header/linked-record `make -C apps/bike/record
test`, root `make check`, ARM cross-build and physical phone tests:
`github.com` still cannot be resolved from the isolated host, so a full
private checkout is unavailable. GitHub Actions intentionally skipped
because capacity is exhausted. No actual framebuffer/input/GPS/microSD
or recovery evidence is claimed. Next: execute all-real-source tests and
join the rendered host chooser to a service-backed simulated application
loop, keeping hardware work MANUAL.

## WP-1-02 — Bounded service-backed SpicaBike host loop (2026-10-24)

Status: **PARTIAL**. Added `spica_record_service_loop` to bridge the
existing RGB565 320x480 screen and logical choice flow to the abstract
clock, storage, input, GPS and display service interfaces. A single step
polls at most one input and one GPS sample, forwards live fixes/ticks or
a deliberate START_STOP stop, and presents changed screen state only.
Fresh key edges must be separated by releases; held/repeated keys cannot
satisfy a second authorization. Read-only/unavailable storage blocks
CONFIRM. Clock rollback and service I/O faults latch a non-retrying
fault; no device paths or automatic recovery are introduced. The owner
must close/interrupt recording explicitly before tearing down services.

**Actually executed:** GCC and Clang strict C99 build/run PASS; Clang
AddressSanitizer PASS; Clang UndefinedBehaviorSanitizer PASS; Clang
static analyzer PASS. The new header/source/test bytes match the Git
blobs verified for this branch. The deterministic host fixture uses
mock service callbacks and record/runtime/screen functions: it tests
one-event redraws, duplicate key suppression, release-separated consent,
read-only denial, recording GPS/tick/stop, invalid surface, clock rollback,
initial display failure and GPS I/O fault/no retry. This is contract-level
test evidence, **not** linked real-service/record/GPX integration.

**Not executed:** full `make -C apps/bike/record test`, existing all-real
GPX restart/integrity suite and repository `make check` because the
isolated container cannot resolve github.com to clone the private repo.
GitHub Actions intentionally not run (quota). No ARM cross-build, phone
framebuffer/input/GPS adapter, microSD power-loss, GT-I5700 installation
or recovery evidence is claimed. Next: real checkout integration and
repair, keeping physical/destructive acceptance MANUAL.

## WP-1-02 — Service-loop clock provenance / terminal GPS faults (2026-10-24)

Status: **PARTIAL**. The service-backed startup loop now copies a validated
input event and substitutes the authoritative monotonic time returned by its
clock service before dispatching a new/continued ride decision. This keeps
an old queued CONFIRM from backdating an initial journal checkpoint; future
events and clock rollback still fail closed. Recording now exposes unexpected
GPS owner errors or a runtime entering FAILED instead of reporting success
and continuing. Ordinary rejected GPS fixes (INVALID/AGAIN) remain
nonterminal while the runtime itself stays healthy. No new hardware,
storage path, journal format or implicit recovery policy is introduced.

**Actually executed** on an isolated local copy byte-identical to the
new GitHub blob sources/tests: GCC C99 -Wall -Wextra -Werror -pedantic -O2
compile+run PASS, Clang C99 compile+run PASS, independent Clang
AddressSanitizer PASS, UndefinedBehaviorSanitizer PASS, and
clang --analyze PASS. The fixture covers input queued before clock
advancement, release-separated consent, future-key refusal, unexpected
non-I/O GPS failure, a FAILED runtime, a terminal AGAIN-to-IO conversion,
and nonterminal rejected fixes. Only required service/record types
and callbacks were supplied through a locally authored
**contract-equivalent header shim**; the full repository was not compiled.

**Not executed:** full actual-header make -C apps/bike/record test,
all-real-source POSIX GPX/restart integration, repository make check,
ARM cross-build, microSD power-loss or physical GT-I5700 checks. An
attempted git ls-remote could not resolve github.com; GitHub Actions
were intentionally not invoked (quota). The next agent-actionable work
is an actual checkout-based integration run and any fixes it exposes,
without guessing physical adapter paths.

## WP-1-02 — Explicit journal interruption after service faults (2026-10-24)

Status: **PARTIAL**. Added an explicit one-shot service-loop interruption
entry point usable after a sticky clock/GPS/input/display error if the ride
runtime is still RECORDING. It calls the existing recorder close/interrupt
path without GPX finalization, publication, automatic tail repair or device
storage discovery. Service shutdown remains a separate caller action.
After a close failure no retry is allowed; on a redraw error after a
successful close, runtime INTERRUPTED still records the journal outcome.

**Executed locally:** strict GCC and Clang C99 build/run PASS, independent
Clang AddressSanitizer and UndefinedBehaviorSanitizer PASS, Clang static
analysis PASS for a standalone isolated helper-contract harness (not the
complete repository source or real storage modules). Its cases cover
explicit interruption after a fault, one-shot refusal, close error and
post-close display error. The committed `test_service_loop.c` mock-service
fixture adds these cases but was **not run** against the complete repo:
`github.com` DNS is unavailable to the container. Full package `make test`,
linked real-module `integration`, root `make check`, cross-build and
physical GT-I5700/microSD tests are **not claimed**. GitHub Actions were
intentionally not used (quota exhausted). Next: execute and repair the
all-real-source host integration suite, then verify safe service teardown.

## WP-1-02 — Safe service teardown while GPX journal is live (2026-10-24)

Status: **PARTIAL**. The abstract service-loop stop now refuses to shut down
services while the ride runtime remains RECORDING, including when GPS, clock,
input or display errors latched normal dispatch off. It returns UNAVAILABLE
without stopping services. The owner must deliberately finish or explicitly
interrupt the journal before service teardown; failed-startup service cleanup
remains a separate rollback path. This does not repair, publish, truncate or
automatically close any GPX file. A FAILED owner still requires inspection.

**Actually executed:** standalone isolated C99 test of the new stop function
body with contract-equivalent service/flow types: strict GCC compile/run PASS,
strict Clang compile/run PASS, separate Clang ASan and UBSan runs PASS, and
`clang --analyze` PASS. The in-repository mock-service test has new cases for
normal and fault-latched refusal plus explicit interrupt-before-shutdown; it
was **not** executed against the complete repository sources and headers.

**Not executed:** `make -C apps/bike/record test`, real-source GPX integration,
root `make check`, ARM cross-build, physical GT-I5700/microSD power-loss and
installation/recovery. A fresh GitHub checkout still fails because the
container cannot resolve github.com. GitHub Actions intentionally skipped
(quota exhausted). Next: run and fix the complete in-repo integration suite
when a checkout is accessible. No device writes were performed.

## WP-1-02 — Preserve live journal on first-frame startup failure (2026-10-24)

Status: **PARTIAL**. Auditing the service-backed host loop exposed a
lifecycle hole: if a caller supplied a runtime already RECORDING and the
initial 320x480 display presentation failed, startup unwound services
despite the live GPX journal. The first-frame error now leaves the loop
started but faulted, with services still available for explicit one-shot
journal interruption before stop. No normal event/GPS polling or implicit
recovery is allowed after the fault. For AWAITING_CHOICE and other
non-recording states, failed startup still rolls back services. Tests
were added for startup faults with display remaining unavailable or
recovering before explicit interruption; a failed redraw never reverses
the journal's INTERRUPTED state.

**Actually executed locally:** an isolated C99 lifecycle test of the
proposed startup control flow with contract-equivalent service/display
stubs: GCC and Clang strict C99 build/run PASS, separate Clang
AddressSanitizer PASS, UndefinedBehaviorSanitizer PASS and Clang static
analysis PASS. The committed complete service-loop regression fixture
was **not** executed using the complete project headers/sources.
A direct `git ls-remote` still failed to resolve github.com; full
`make -C apps/bike/record test`, `integration`, repository `make check`,
ARM cross-build, GT-I5700 and physical microSD/power-loss tests were
not executed. GitHub Actions were intentionally skipped due to exhausted
capacity. No device writes occurred.

Next: obtain a complete accessible checkout, link/run the real-module
integration and simulated services/loop tests, then fix failures
before closing WP-1-02. ARM and physical evidence remain MANUAL.

## WP-1-02 — Guard reentrant SpicaBike service start (2026-10-24)

Status: **PARTIAL**. A second `spica_record_service_loop_start` on an
already-started loop now returns `SPICA_ERR_UNAVAILABLE` before clearing
the loop or starting services again. This includes the fault-latched
first-frame failure path with a live GPX journal; its recorder, service
lifetime, and one-shot interruption path remain intact. Explicitly stopped
loops and rolled-back non-recording startup failures may be started again.
The caller must zero-initialize the loop before first use. The in-repo
`test_service_loop.c` adds deterministic scenarios for live double-start,
faulted live double-start, and safe retry after non-live rollback.

**Actually executed locally:** an isolated, contract-equivalent C99 startup
lifecycle fixture covering these three states: strict GCC and Clang
compile/run PASS, separate Clang AddressSanitizer and UBSan PASS, and
Clang static analyzer PASS. This fixture is **not** the complete
`spica_record_service_loop.c` compiled against the actual project headers.
The committed mock-service test additions were not executed in a full
checkout.

**Not executed:** actual-source `make -C apps/bike/record test`,
`integration`, repository `make check`, ARM cross-build and physical
GT-I5700/microSD power-loss tests. A direct GitHub clone still fails on
host DNS resolution; GitHub Actions were deliberately skipped (quota).
There are no automatic device writes or invented hardware bindings.
Next: obtain a full checkout, execute and repair integrated tests, and
keep ARM/device/recovery evidence MANUAL.

## WP-1-02 — Real-source service-loop host replay fixture (2026-10-24)

Status: **PARTIAL**. A new `test_live_integration.c` targets the complete
host-linked recording path, from abstract Gate 0B simulated input/GPS and
RGB565 display through flow, runtime, ride metrics, SRL1 writer, GPX
publisher and summary. Fixtures cover normal finish (GPX + complete metrics),
explicit interrupt after a GPS-service failure and separate owner-selected
recovery (unknown metrics), and denial of writes on read-only storage.
`apps/bike/record/Makefile` now builds this executable in both `integration`
and `test`, without mocking any in-project recording implementation.
All filesystem mutations in this test use isolated temporary host folders.

**Actually executed:** GCC C99 and Clang C99 `-Wall -Wextra -Werror
-pedantic -fsyntax-only` on the new fixture with an isolated declaration
shim reflecting the GitHub service/flow/record API signatures (PASS).
This is a syntax-level check, **not** a real-header compile/link or runtime
host integration result. Reviewed Makefile source membership, no target paths
or physical device operations were added. The integration/test shell
recipes now use `set -e`; a separate local POSIX shell reproduction
confirmed a `false; true` sequence exits 0 without fail-fast and 1
with fail-fast. This checks failure propagation semantics, **not** the
linked GPX test executables. A direct container `git ls-remote`
failed with `Could not resolve host: github.com`.

**Not executed:** linked `make -C apps/bike/record integration`, full record
`test`, root `make check`, host sanitizer runtime checks, ARM cross-build,
GT-I5700 and microSD/power-loss/installation/recovery. Do not treat the
new integration scenarios as passed. GitHub Actions intentionally skipped
(quota exhausted). Next: run/fix the actual all-real-source suite on a
complete checkout; keep physical/destructive acceptance MANUAL.

## WP-1-02 — Terminal unavailable after dispatched GPX action (2026-10-24)

Status: **PARTIAL**. The service loop distinguishes a missing/read-only
storage preflight denial (no dispatched operation; safe to retry on a fresh
key edge) from the same `SPICA_ERR_UNAVAILABLE` code returned after
dispatch. The latter now latches the loop, including if rendering the
failure screen also fails. A dispatched action is one-shot and may have
already changed the journal. Regression scenarios were added to the
repository's mock-service fixture. No implicit GPX recovery, file deletion
or physical device operation was added.

**Actually executed:** verified the original `spica_record_service_loop.c`
and its public loop header matched GitHub `main` blob SHAs. An isolated
reproducer compiled the real, complete implementation against only
contract-equivalent dependent types/callback stubs and reproduced a
previously failing assertion: dispatched `UNAVAILABLE` had left
`loop.faulted=false`. After the change (modified source Git blob SHA
`42c9199e2818795f51845513a15895945227295c`), strict GCC C99
compile/run PASS, strict Clang C99 compile/run PASS, standalone Clang
AddressSanitizer PASS, UndefinedBehaviorSanitizer PASS, and Clang static
analysis PASS. Fixtures cover nonterminal read-only denial, terminal
post-dispatch unavailable, and failure to redraw the error state.
These are **isolated actual-implementation tests with mocked dependencies**,
not the full repository suite.

**Not executed:** committed complete-header `test_service_loop.c`,
real-source recording `integration`, root `make check`, ARM cross-build,
GT-I5700 or microSD/power-loss tests. `git ls-remote` still reports
`Could not resolve host: github.com` for the private checkout. GitHub
Actions deliberately not run (quota exhausted). Next actionable scope:
execute and fix full linked GPX/SpicaBike tests on an accessible checkout;
physical and destructive evidence remains MANUAL.

## WP-1-02 — Bounded incremental replay capacity (2026-10-24)

Status: **PARTIAL**. The eight-slot host simulator had an unintended
**lifetime** capacity limit: after eight total input events or GPS fixes,
new pushes returned AGAIN even if all older entries were consumed. The
repaired input/GPS push paths compact only consumed entries when the
backing buffer fills, keep unconsumed FIFO ordering, preserve full-queue
backpressure, and allow long streaming/replay sequences without allocation
or device assumptions. The service fixture now covers initial full queues,
partial consumption, pending-order preservation and 100 subsequent
incremental pushes/polls of both types. The real-source SpicaBike/GPX
integration fixture additionally requests 20 GPS fixes across one ride;
that **linked** fixture is committed but remains **UNEXECUTED**.

**Actually executed:** reconstructed the complete Gate 0B service
package source, public headers, original test, source Makefile and service
manager from GitHub; each original blob SHA matched. On the original
simulator, an isolated replay reproduced a failed assertion on the first
push after four of eight consumed input events. On the branch-identical
fixed simulator (blob 06b61af3836caa3015dd32526127db31c3a7a75e)
and updated service test (blob c0ffef27aa766f2783cd21e27ec8f2a98a57c314),
the **actual full service package test** PASSED using strict GCC C99 and
Clang C99, separate Clang AddressSanitizer and UndefinedBehaviorSanitizer
runs, and Clang static analyzer. No dependencies were stubbed in this
service-package check; it used the real service manager/simulator
and public declarations. This is host+simulation evidence only.

**Not executed:** the expanded linked make -C apps/bike/record integration
fixture, complete record package test, repository-root make check,
ARM cross-build or physical GT-I5700/microSD power-loss and installation
checks. The isolated host still fails git ls-remote with
Could not resolve host: github.com; this does not block other
agent-safe work. GitHub Actions were intentionally skipped due to the
exhausted quota. Next: execute and repair all-real-module GPX/SpicaBike
integration on an accessible full checkout, leaving ARM/phone evidence
MANUAL.

## WP-1-02 — Separate-consent unfinished-ride host integration (2026-10-24)

Status: **PARTIAL**. Extended `apps/bike/record/tests/test_live_integration.c`
with a full-module host replay for leaving an explicitly interrupted,
clean unfinished journal. Navigation to NEW needs two release-separated
PAGE_NEXT presses; the first CONFIRM requests consent, an unreleased second
press cannot dispatch the new ride, and a released fresh CONFIRM writes
only a separate `fresh.srl` journal. The scenario verifies the old journal
is still unfinished, a new GPX journal is finalized, and no old GPX was
silently published. All files are confined to an isolated temporary host
folder, not the GT-I5700.

**Actually performed:** checked the current `main` SHA and open PR/working
branches via the GitHub connection; compared recent historical branches
with `main`; read current AGENTS/ROADMAP/design documents. Statically
verified the exact changed test blob and GitHub recursive file tree:
all 33 C source paths named by record-package Makefile source variables
exist, the release-separated consent fixture is registered in main(),
the old/new journal assertions and cleanup names are present, and the
current real loop/flow implementation contains the expected one-shot
consent guards. This is **static/repository evidence only**, not a C
compile or runtime test.

**NOT executed:** `make -C apps/bike/record integration`,
`make -C apps/bike/record test`, `make check`, sanitizer runtime,
ARM cross-build or GT-I5700/microSD physical test; the isolated host
reports `Could not resolve host: github.com`, preventing a complete
private checkout. GitHub Actions were not started or awaited because the
quota is exhausted. No phone operations were performed. Next: execute
and repair the complete linked C99 real-source suite when a checkout
is available; keep physical and destructive evidence MANUAL.

## WP-1-02 — Live simulated-service clean continuation (2026-10-24)

Status: **PARTIAL**. Added a real-module host integration scenario to
`apps/bike/record/tests/test_live_integration.c` for an owner-approved
CONTINUE after explicitly interrupting a one-point ride. The fixture
reopens the clean unfinished journal after resetting the simulated
service clock, records one more fix, then stops and verifies a finished
two-point, two-segment journal. It also checks the new GPX exists and
the summary reports `status=continued_after_restart` with
`metrics=unavailable`, rather than claiming whole-trip odometry.

**Actually performed:** fetched the current `main`, AGENTS, roadmap,
status and area documentation through the connected GitHub API; verified
no open PR; compared the prior working branch against `main`; checked
the new fixture's API usage against current record/flow/resume/GPX sources
and recorded the exact branch diff. This is **static source review only**.
A direct container `git ls-remote` failed with
`Could not resolve host: github.com`.

**NOT executed:** the new linked C fixture, package `integration`/`test`,
root `make check`, sanitizers, ARM cross-build or any GT-I5700/microSD
power-loss/installation tests. GitHub Actions deliberately not run
(exhausted quota). Next: obtain an accessible checkout and run/repair
the complete real-source host integration suite. Physical evidence
remains MANUAL; no phone commands or destructive writes occurred.

## WP-1-02 — Startup-choice index/bounds fail-closed (2026-10-24)

Status: **PARTIAL**. The caller-owned startup decision flow now rejects
zero or oversized option counts and out-of-range selected indices before
dereferencing options, navigating, arming abandonment consent, or
dispatching an action that can change a GPX journal. A deterministic
regression was added to `apps/bike/record/tests/test_flow.c`: invalid
selected index, four-option count, UINT_MAX count, no dispatch, and
normal dispatch after restoring valid state. No GPX format, data or
hardware adapter changes were introduced.

**Actually executed:** reproduced a failing assertion against the
pre-fix full `spica_record_flow.c` implementation reconstructed from
GitHub source, then strict GCC and Clang C99 compile/run PASS, separate
Clang AddressSanitizer PASS and UndefinedBehaviorSanitizer PASS, and
Clang static analyzer PASS with dependency type declarations and
mock runtime callbacks. The corrected GitHub source blob SHA is
`be0b2da21986b06c733057059be1523e3d583628`, matching the
locally tested implementation. This is actual flow-implementation
host evidence **with dependency shims**, not a real full-header or
full-record/GPX integration run.

**NOT executed:** the in-repo full-header `test_flow.c` fixture,
`make -C apps/bike/record test` / `integration`, root `make check`,
cross-build or actual GT-I5700/microSD tests. The host still cannot
resolve github.com to fetch a full private checkout. GitHub Actions
intentionally skipped due to exhausted capacity. Next: run and repair
the complete real-source host integration suite on an accessible
checkout; hardware/destructive evidence remains MANUAL.


## WP-1-02 — Nonblocking read-only journal type inspection (2026-10-24)

Status: **PARTIAL**. A caller-selected name could resolve to a FIFO with
no writer. The read-only `spica_record_probe` previously called blocking
`openat(O_RDONLY | O_NOFOLLOW)` before `fstat` could reject nonregular
files. It now uses `O_NONBLOCK | O_CLOEXEC` as well, preserving symlink
protection and ordinary regular-file SRL1 validation. Added a `mkfifoat`
regression to the actual probe unit test: a three-second alarm ensures
an older blocking implementation reports test failure rather than hanging
an unattended host run. The FIFO is created and removed only inside that
fixture's temporary host directory; no device storage is touched.

**Actually executed in this run:** isolated POSIX host contract reproducer
(`/tmp/spica_fifo_contract.c`) with GCC C99 PASS, Clang C99 PASS,
Clang AddressSanitizer PASS, Clang UndefinedBehaviorSanitizer PASS and
`clang --analyze` PASS. It verified that a no-writer FIFO blocks with
plain `O_RDONLY`, while `O_NONBLOCK` returns immediately and `fstat`
identifies the nonregular type. These are **POSIX syscall contract tests,
not execution of the repository's modified probe module**.

**Not executed:** committed `tests/test_probe.c`, real-source linked
record `make test` / `make integration`, root `make check`, ARM cross-build,
physical GT-I5700/microSD or installation/recovery. `git ls-remote` in
the isolated container still fails DNS resolution of `github.com`.
GitHub Actions intentionally not triggered (quota exhausted). No flash
or destructive commands were run. Next agent-safe work: run and repair
the real-source record and full host checks on an accessible checkout.

## WP-1-02 — Clean restart single-link journal guard (2026-10-24)

Status: **PARTIAL**. Explicit `spica_record_resume` continuation previously
accepted a valid, clean GPX journal even when it had two hard links.
The recorder could then append through one name and modify the same inode
visible through another. Restart now rejects `st_nlink != 1` before opening
the writable log and checks both the opened and named inodes again after
taking the nonblocking advisory writer lock. There is no truncation,
automatic repair, new hardware path or phone operation. The in-repository
`test_resume.c` regression creates a hard-link alias, expects BUSY with
no recorder opened and unchanged source length, removes the alias and then
checks ordinary clean restart.

**Actually executed:** the original `spica_record_resume.c` was copied
byte-for-byte from current GitHub main (blob
`297a1f6301e86b862e593b157965157fe5469c4b`). An isolated POSIX host
fixture with contract-compatible GPX, semantic-probe and storage shims
reproduced the defect: the unpatched implementation incorrectly accepted
the hard-linked journal (assertion failure, exit 134). The patched source
matches the committed Git blob
`0d70753ae223d0e9e6c68b22707c99c48477c7a6`.
Strict GCC C99 PASS, Clang C99 PASS, separate Clang AddressSanitizer PASS,
UndefinedBehaviorSanitizer PASS and Clang static analysis PASS. The fixture
also confirms ordinary single-link restart remains accepted.

**NOT executed:** the committed `test_resume.c` against real in-repo
dependencies, `make -C apps/bike/record test` / `integration`,
repository `make check`, ARM cross-build or GT-I5700/microSD tests.
The isolated execution container still reports
`Could not resolve host: github.com`, so a complete fresh private checkout
remains unavailable. GitHub Actions were intentionally not run (quota).
Next agent scope: complete actual linked host tests and fix any failures.
Physical and destructive evidence remain MANUAL.

## WP-1-02 — Retain exclusive new GPX journal fd (2026-10-24)

Status: **PARTIAL**. The fresh recorder previously created a journal
exclusively, then closed and reopened the name through
`spica_store_log_open`. A rename or replacement between those operations
could redirect writes to a different inode. Added the POSIX storage
`spica_store_log_create_new` entry point: single O_EXCL creation, retained
read/write fd, no reopening of the name, nonblocking cooperative writer
`flock` held until close, and basic inode/link validation. The new
recording path uses this API instead of reserve/close/reopen. It neither
changes recovery decisions nor erases, truncates or flashes device data.
Storage and recorder regression tests now check exclusive creation,
symlink refusal, descriptor identity and writer-lock lifetime.

**Executed:** a bounded local POSIX contract harness using the same
new helper function body, with contract-equivalent storage declarations,
passed strict GCC C99 and Clang C99 builds/runs, separate Clang AddressSanitizer
and UndefinedBehaviorSanitizer builds/runs, and `clang --analyze`.
The harness exercised duplicate-name refusal, independent flock contention,
descriptor identity, release on close, and a simulated pathname replacement:
writes through the retained fd went to the original inode while the new
name's sentinel bytes stayed intact. This is isolated host/POSIX evidence,
**not** an in-repository storage or GPX integration run.

**Not executed:** committed `tests/test_storage.c` and `test_record.c`
against all project sources, `make -C apps/bike/record test` /
`integration`, root `make check`, ARM cross-build, physical GT-I5700,
microSD durability or install/recovery. `git ls-remote` still fails:
`Could not resolve host: github.com`. GitHub Actions were not run
(exhausted quota). Next agent scope: obtain a complete accessible checkout,
run and repair the real-source record and repository checks; physical
power-loss/adapter/flash evidence remains MANUAL.

## WP-1-02 — Nonblocking generic journal opens (2026-10-24)

Status: **PARTIAL**. `spica_store_log_scan`, generic log open/reopen
and explicit torn-tail recovery now open caller-selected existing names
with `O_NONBLOCK | O_CLOEXEC | O_NOFOLLOW`, then rely on the existing
regular-file check. This closes a host hang where an unwritten FIFO at
the selected name blocks the read-only scan before it can be rejected.
The committed storage regression creates a local FIFO, covers all four
entry points with a three-second watchdog, checks the invalid-type
outcome and verifies the FIFO remains unchanged. No phone storage path,
automatic truncation or new recovery authorization is introduced.

**Executed:** an isolated POSIX/FIFO contract harness (not the repository
storage source): GCC C99 PASS, Clang C99 PASS, separate Clang ASan PASS,
Clang UBSan PASS and Clang static analysis PASS. It verified that the
pre-fix read-only `openat` blocks without a writer (bounded subprocess
alarm), whereas the new flag combinations return immediately and
`fstat` identifies a FIFO.

**Not executed:** the committed `test_storage.c`, actual storage/GPX
module linkage, `make -C apps/bike/record integration`, root
`make check`, ARM cross-build or any physical GT-I5700/microSD tests.
`git ls-remote` fails to resolve github.com in this isolated test
container; GitHub Actions deliberately skipped due to exhausted quota.
Next: obtain a complete accessible checkout, run/fix all real-source
host integration; device, power-loss and install/recovery remain MANUAL.

## WP-1-02 — Cooperative-lock SRL1 torn-tail recovery (2026-10-24)

Status: **PARTIAL**. The generic storage `spica_store_log_recover` could
truncate a journal still held by an active writer or reached through a
hard-link alias, and could erase an entirely unverified short record to
an empty file. Recovery now requires a single-link regular inode, a
nonblocking exclusive cooperative `flock`, unchanged pathname/inode/size,
and a second checksum scan under the lock. It refuses recovery without at
least one verified record. No automatic recovery, device paths or phone
operation were introduced. GPX-specific owner consent and semantic probes
remain separately mandatory.

**Executed:** a disposable-host POSIX fixture for independent-fd advisory
lock contention, hard-link identity and pathname identity with GCC and
Clang strict C99, separate Clang ASan and UBSan runs, and Clang static
analysis (all PASS). This is system-call-contract evidence only; it is
**not** a compiled test of the repository's patched source.

**Not executed:** new in-repository `test_recover_writer_guard`, full
`make -C apps/bike/storage test`, linked GPX/record integration and root
`make check` due to unavailable DNS/private checkout. GitHub Actions
intentionally skipped (quota). No ARM cross-build, GT-I5700/microSD,
flashing or recovery evidence is claimed. Next: run real-source host
checks, resolve failures, then separately collect MANUAL physical evidence.

## WP-1-02 — Explicit tail-repair FIFO name-swap guard (2026-10-24)

Status: **PARTIAL**. The owner-authorized `spica_record_repair_tail` could
block when a formerly verified regular journal filename was replaced with an
unpaired FIFO between `fstatat` and its `O_RDWR` open. Its open now adds
`O_NONBLOCK` alongside `O_NOFOLLOW`; the later exclusive flock and
inode/name/type rechecks still refuse the swapped file and never truncate it.

Added `tests/test_repair_fifo_race.c`, a deterministic GNU/Linux host-only
linker-wrapped `openat` regression: a stub GPX semantic probe reports a
torn tail, then the hook renames the 24-byte journal and replaces its name
with a FIFO immediately before the real repair code opens it. The test
rejects the missing `O_NONBLOCK` guard without hanging and verifies the
original bytes remain intact with the new guard. No actual ride data or
phone storage is used.

**Executed in this run:** the baseline original repair translation unit
was checked byte-for-byte against the GitHub blob, and the race fixture
failed as expected on the old source (assertion). With the modified exact
translation unit and repository headers, isolated fixture compilation and
execution passed under strict GCC C99, Clang C99, Clang ASan, Clang UBSan,
and `clang --analyze` without findings. This is **isolated real-implementation
host evidence with stubbed probe/error dependencies**, not a complete
repository build.

**Not executed:** `make -C apps/bike/record test`,
`make -C apps/bike/record integration`, root `make check`, ARM cross-build,
or physical GT-I5700/microSD/power-loss/recovery acceptance. The execution
container still cannot resolve github.com to obtain the full private
checkout. GitHub Actions were neither launched nor awaited (quota).
Next agent-safe work is a real-source full linked integration run when
a full checkout is accessible; hardware acceptance remains MANUAL.


WP-1-02 service-start rollback safety (2026-10-25): when a live recording
owner already exists but a service adapter fails during startup, the host
service loop retains a fault-latched explicit journal-interruption path.
The common services manager already rolls back partially started adapters;
interrupt now closes the unfinished journal without an unavailable display,
and stop avoids stopping rolled-back adapters again. A non-recording failed
start still permits a fresh retry. Regression fixtures were committed for a
mocked start failure and a real-record/GPX/storage flow with simulated GPS
startup failure. Executed locally: isolated strict C99 lifecycle reproducer
with the original behavior and patched contract, GCC and Clang PASS; Clang
ASan, UBSan and static analysis PASS. The actual repository fixtures,
complete linked integration and root `make check` were NOT executed because
the host environment cannot resolve github.com for the private checkout.
Actions intentionally skipped due to quota. WP-1-02 remains PARTIAL;
cross-build, physical GT-I5700 and microSD durability remain unverified.


## WP-1-02 — First RGB565 frame rollback and real-module replay (2026-10-25)

Status: **PARTIAL**. After the service manager started its adapters, a
failed *first* display presentation with no live recording caused the loop to
stop the adapters but retain services_started=true even though
started=false. The non-recording rollback now clears both flags and keeps
retry semantics consistent. The already-live journal case is intentionally
different: adapters remain running, normal polling remains fault-latched,
and only an explicit interruption can close the unfinished SRL1 writer.

Added a mock lifecycle assertion and two deterministic real-source host
integration scenarios in tests/test_live_integration.c. The first injects
a failed RGB565 presentation through the simulated display adapter before
a recording begins, checks that every service is stopped and a subsequent
startup succeeds. The second starts a real journal, rejects its first frame,
then explicitly interrupts it even while a subsequent error redraw fails;
the journal remains unfinished with no GPX publication. No phone paths,
device flash, automatic recovery or destructive storage action is added.

**Evidence collected:** GitHub API reads of current main, status,
instructions and affected source files; branch-scope assertions (new test
registration and static C brace balance) and a targeted diff review. The
private checkout is unavailable in this execution container:
git ls-remote https://github.com/husk007/SpicaOS.git HEAD fails with
"Could not resolve host: github.com". **No C compilation, mock fixture,
real-source integration, make check, sanitizers or cross-build ran in
this run.** The new tests are committed as regression coverage but have
not been demonstrated passing. GitHub Actions intentionally skipped
(exhausted quota). Full host integration and subsequent fixes remain
agent work once repository checkout becomes accessible. ARM, physical
GT-I5700, microSD durability and installation/recovery remain unverified
MANUAL evidence.



## WP-1-02 — GPX summary same-inode rewrite protection (2026-10-25)

Status: **PARTIAL**. The summary sidecar publisher previously accepted a
same-inode GPX modification made after it opened the source if the writer
restored the old length and mtime. This could attach metrics/point metadata
to changed GPX bytes. It now rechecks inode, single-link count, length,
mtime **and ctime** on the held descriptor and final named GPX before
linking the new sidecar. Mismatch means BUSY with no summary publication;
the caller must re-inspect the GPX rather than blindly retry. A
GNU/Linux-only linker-wrapped deterministic regression rewrites GPX in
place immediately before the final name check, restores mtime and verifies
that sidecar and pending name remain absent. It also tests ordinary success
on an unchanged GPX. No existing ride, phone path or firmware is touched.

**Actually executed on isolated host:** the original production source
(`b7b86cbab50bd39ea1bf89f5e1d497332f45904f`) and original summary
fixture (`8597388086911ad521cfbb8c68cfe2b111130105`) matched GitHub
blob SHA. Before the fix, new regression failed as intended (expected BUSY,
received OK). After fixing, patched production source
(`f1a92b3f6c1805efa44d5ec0ac41202aa1a771ea`) and committed test
(`db86a4027d7f275f30f98fe1b462a2f0305885e8`) matched the locally
tested bytes. Existing original summary tests and new race regression both
PASS under strict GCC C99 and Clang C99, plus separate Clang ASan and
Clang UBSan builds/runs. Clang static analysis for source and new fixture
PASS. The isolated host harness used a compatible local declarations
header and `spica_store_from_errno` shim, **not** the entire GitHub
project dependency graph.

**Not executed:** `make -C apps/bike/record test`, full linked real-source
integration, root `make check`, ARM cross-build, GT-I5700, microSD
power-loss/durability, install or recovery. Complete private checkout is
unavailable in this container because `git ls-remote` reports
`Could not resolve host: github.com`; GitHub Actions were intentionally
not launched or awaited (quota exhausted). Next agent-safe scope remains
running/fixing the complete real-source host suites in an accessible
checkout, followed by separate MANUAL physical evidence.

## WP-1-02 — GPX journal ctime revalidation (2026-10-25)

**PARTIAL.** A single-link unfinished journal is now rejected with BUSY if
its ctime changes while its semantic probe runs, or between the owner's
read-only snapshot and explicit recovery or clean continuation. Earlier
comparisons covered inode, length and mtime but not an in-place edit that
preserves length and restores mtime. The snapshot now includes ctime seconds
and nanoseconds; two committed deterministic host regressions exercise probe,
publication and continuation rejection without authorizing any phone write.

**Host evidence actually executed:** the patched production
`src/spica_record_recovery.c` was fetched from GitHub, with source Git blob
SHA verified as `ffee3e94a6eaeba65b1e9f8ff15ea670f1b453db`, and compiled
and run against isolated POSIX stubs of the record probe, publisher, summary
and dependency declarations: GCC C99 PASS; Clang C99 PASS; separate Clang
AddressSanitizer PASS; separate Clang UndefinedBehaviorSanitizer PASS;
`clang --analyze` PASS. A deterministic ctime mutation preserving original
inode/size/mtime failed as expected against the *original* GitHub source
(`8b09dcf2b344acf3203f2d976ef8a1033edc6eb9`), and passed with the fix.
This is real-implementation isolated host evidence, **not** an integrated
repository suite: the committed regression tests have not been run here.

**Pending:** `make -C apps/bike/record test`, `make -C apps/bike/record
integration`, repository `make check` (private checkout blocked because
github.com DNS is unavailable in the container); no Actions (capacity
exhausted); no ARM cross-build, GT-I5700 physical tests, microSD durability,
power-loss, flash, install or recovery evidence. ctime is not a content hash,
and non-cooperating writers remain outside the advisory-lock guarantee.
Continue WP-1-02 with full real-module integrated host tests when checkout
access is restored, then keep physical acceptance MANUAL.

## WP-1-02 — Invalid GPS/UTC samples split subsequent GPX segments (2026-10-25)

**PARTIAL.** A rejected bad or stale GPS fix invalidates the ride position
anchor, but previously left the recorder GPX anchor unchanged. If a fresh
point followed within `max_gap_ms`, the exported track could join two
accepted points across the missing fix. Likewise, the ride engine could
accept a GPS sample with an invalid UTC timestamp that the GPX codec omitted,
leaving a continuous GPX track across the rejection. The live owner now marks
an in-memory segment break in both cases, preserving prior points and journal
bytes until a subsequent valid point is appended. Automatic/manual pauses
retain their existing segment boundaries. Clock rollback still follows the
separate fail-closed path; no GT-I5700 GPS device path is assumed.

**Repository/static evidence this run:** verified the current `main` SHA,
read the AGENTS/ROADMAP/STATUS and applicable architecture/hardware/bike docs,
checked that there were no open PRs, and added two C test-fixture branches:
owner-stub behavior and real-source GPX/SRL1 integration with bad, stale and
invalid-UTC samples. Source changes and test registration were reviewed
statically. A standalone C99 harness using the changed owner-fix function
body, with mocked ride/recorder calls, actually ran: GCC PASS, Clang PASS,
Clang AddressSanitizer PASS, Clang UndefinedBehaviorSanitizer PASS and
`clang --analyze` PASS. This is an isolated decision-contract test, **not**
linked execution of repository modules. The checkout host's `git ls-remote`
and HTTPS attempts failed (github.com DNS/outbound access), so the committed
owner/integration fixtures, full linked suite, root `make check` and ARM
cross-build **were not executed**. The committed tests are pending, not PASS. GitHub Actions were intentionally
skipped (exhausted quota). GT-I5700, microSD/power-loss and install/recovery
evidence remain MANUAL; no phone operation or flashing occurred. Next agent
work: execute and repair full real-source host suites once checkout is
accessible.

## WP-1-02 — Durable GPX checkpoints during GPS silence (2026-10-25)

**PARTIAL.** Existing periodic checkpointing was driven by accepted GPX point
writes. If GPS stopped yielding positions just after an append, the journal
could remain dirty across repeated validated service clock ticks without
another checkpoint. The live ride owner now checkpoints a dirty journal on
the configured monotonic interval even if the GPS service returns AGAIN/END.
The new recorder dirty flag is set by a successful SRL1 append and cleared
only after successful fsync; resume starts clean after its own checkpoint.
Clean idle ticks do not repeatedly sync. A failed timed checkpoint moves
the owner to FAILED and closes the journal for explicit inspection, without
final GPX or summary publication. This is not a target-device background
service or claim of successful microSD power-loss durability.

Regression coverage committed: owner clock/dirty/failure fixture, real
storage-recorder dirty-flag assertions and an end-to-end simulated-service
clock-without-GPS fixture using real ride/GPX/SRL1 modules.
**Executed on isolated host:** baseline tick policy failed the new
checkpoint assertion (expected), and corrected tick code passed GCC C99,
Clang C99, Clang ASan, Clang UBSan and Clang static analysis using mocked
ride/record dependencies. These are NOT passes for the committed fixtures.
**Not executed:** linked record `make test`/`make integration`, root
`make check`, ARM cross-build, physical GT-I5700/microSD power-loss or
install/recovery verification. Container cannot obtain complete private
GitHub checkout, so those tests remain outstanding. GitHub Actions skipped
(quota exhausted); the runner is not stopped for this limitation.
Next agent-actionable work remains WP-1-02 complete host integration and
fixes; physical testing stays MANUAL.

## WP-1-02 — GPS silence expiry splits GPX segments (2026-10-25)

**PARTIAL.** When the ride engine marks a GPS position stale after a
clock-only timeout, the existing GPX recorder must not connect a later
valid point to the last pre-outage point merely because the GPX codec's
`max_gap_ms` is longer. The owner now marks a segment break on the
fresh-to-stale transition in `spica_ride_owner_tick` and, if the first
new fix itself detects the timeout, before passing that fix to the codec.
Neither situation invents track points or modifies old journal records.
A rejected backward clock is not considered GPS expiry.

Regression fixtures added to the existing owner mock and real service-loop
integration suite cover exact timeout boundary, clock-only expiry, direct
arrival after silence and two-point/two-segment published GPX. The owner
mock now captures checkpoint interval/initial timestamp, matching real
recorder initialization; its previous zero-value checkpoint setup could
misrepresent timed-sync behavior.

**Actually executed:** GCC strict C99, Clang strict C99, standalone Clang
ASan, standalone Clang UBSan and Clang static analyzer PASS for an isolated
policy-contract harness exercising both split paths and clock rollback.
**Not executed:** the newly committed full-source tests, `make -C
apps/bike/record test`, `make -C apps/bike/record integration`, repository
`make check`, ARM cross-build or physical GT-I5700/microSD durability.
The container still fails resolving github.com for a complete private
checkout. GitHub Actions deliberately not started (exhausted quota).
The next agent-actionable scope is real-source integration execution/fixes
once checkout access is available; hardware/installation remains MANUAL.

## WP-1-02 — Post-probe GPX publication snapshot guard (2026-10-25)

**PARTIAL.** Added an extra source-identity/mtime/ctime/length check on both
the held GPX journal fd and its filename immediately after the publisher's
second semantic probe, before linking the pending no-clobber output. A
non-cooperating writer's completed GPX point appended after that probe now
makes publication reject the stale snapshot with BUSY. Original journal
bytes remain untouched; a failed pre-link operation removes only its own
new temporary file. The check narrows a race but cannot make advisory file
locks mandatory or eliminate changes that occur after the final stat.

Registered a new deterministic GNU/Linux `--wrap=spica_record_probe` host
regression; it appends a well-formed record after the final probe, requires
no output publication, then checks that a fresh authorized attempt includes
all points. Repository blob/Makefile registration and exact guard ordering
were reviewed statically. An **isolated POSIX snapshot-contract reproducer**
(not linked to SpicaOS modules) was compiled and executed: GCC C99 PASS,
Clang C99 PASS, Clang ASan PASS, Clang UBSan PASS and Clang static analyzer
PASS. **The committed real-source regression has not been executed.** The full private repository cannot be cloned by this host
(github.com DNS unavailable), so `make -C apps/bike/record test`,
`integration`, root `make check` and a clean cross-build remain
UNEXECUTED. GitHub Actions intentionally skipped due to exhausted quota.
There is no physical GT-I5700, microSD power-loss, flash, install or
recovery evidence from this change. Next agent action is the complete
real-source host test/integration run and any corrections; phone work
remains MANUAL.


## WP-1-02 — Explicit interruption checkpoints pending GPX points (2026-10-25)

**PARTIAL.** The live owner interruption previously closed an unfinished
SRL1 journal regardless of whether accepted GPX points remained pending
their next checkpoint. This could claim an orderly interrupted ride even
though those newly appended records had not been fsynced. The owner now
performs a file-and-parent-directory checkpoint for a dirty journal before
releasing the writer. A clean journal closes without an extra sync.
The known last checkpoint clock anchor is used; no fresh GPS/clock/display
service is required after a fault. A failed checkpoint or close is terminal,
with no implicit retry, GPX footer, publication or recovery. Original source
data is not deleted.

Repository regression coverage: updated the existing mock owner fixture
for dirty/clean interruption, injected checkpoint and close errors and
one-shot guards. The linked real-source service-loop fixture now checks
that an accepted point which was still dirty before a simulated GPS-service
failure has been checkpointed after the owner explicitly interrupts. The
record Makefile already registers both fixtures, but these modified
in-repository tests were **not executed** in the current environment.

**Evidence actually executed:** an isolated C99 contract harness mirroring
this interruption boundary with mocked record dependencies: original
close-without-checkpoint contract failed an expected assertion; patched
contract passed GCC 14 C99, Clang 17 C99, separate Clang ASan and UBSan,
and Clang static analysis. This is **not** full-source GPX/storage/linkage
or a clean-checkout test result. The complete private repository cannot be
cloned here (`Could not resolve host: github.com`); `make -C
apps/bike/record test`, `make -C apps/bike/record integration`,
root `make check` and ARM cross-build were NOT run. GitHub Actions were
not run or awaited because the quota is exhausted.

Durability here means POSIX fsync at the host/filesystem contract level.
No physical GT-I5700, microSD electrical-power-loss or flash/recovery
evidence is claimed. Next executable work remains obtaining an accessible
complete checkout to run and fix the linked host suites. Hardware proof
remains MANUAL, and WP-1-02 stays PARTIAL.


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

## WP-1-02 — Guard second consent against duplicate key-down (2026-10-25)

**PARTIAL.** The record startup policy had a gap between its displayed
`CONFIRM AGAIN` warning and actual consent: two direct pressed events
could authorize NEW while a previously unfinished GPX journal exists,
without an intervening CONFIRM release. The policy now requires the
actual (non-repeated) key-up to be observed by `spica_record_flow_input`
after the first warning; a later new key-down may then dispatch once.
BACK and page navigation invalidate pending approval. The host
service-loop now forwards CONFIRM releases when warning is active.
Unfinished source journals remain untouched and the runtime is one-shot.

A local test exercised the byte-identical modified `spica_record_flow.c` with contract-compatible startup/runtime mocks: GCC C99 PASS, Clang C99 PASS, Clang ASan PASS, Clang UBSan PASS, Clang static analysis PASS. The pre-fix source (Git blob be0b2da21986b06c733057059be1523e3d583628) reproduced an assertion failure on duplicate pressed events. These are isolated tests, NOT full in-repository builds.

The committed flow/screen/service-loop regression suites, real GPX/storage linkage, `make -C apps/bike/record test`, `make -C apps/bike/record integration`, root `make check`, and ARM cross-build were NOT run: full private checkout still fails DNS (`Could not resolve host: github.com`). GitHub Actions intentionally skipped (quota). GT-I5700/microSD/power-loss/recovery evidence is MANUAL.
Remaining WP-1-02 agent scope is running/fixing the complete linked
host test/integration suite. Physical power-loss and GT-I5700 evidence
remain MANUAL. Do not claim CI/flash/physical verification.

## WP-1-02 — Pending GPX name-swap rejection (2026-10-25)

**PARTIAL.** After exclusive creation, write and fsync of the GPX publisher's
pending output file, a non-cooperating process could replace its name with a
symlink before linkat. The previous implementation checked the source journal
but not this pending output name, and unconditional error cleanup could also
remove the foreign replacement. The publisher now compares the held pending
file descriptor with the path (regular file, single link, matching device and
inode) immediately before publishing. Error cleanup retains the fd until its
own identity check, and only removes the pending path if still owned.

The already-registered `test_publish_probe_swap.c` now injects a pending
symlink swap after the second semantic probe and asserts BUSY/no published
GPX/preserved replacement, then a new successful publication. This modified
real-source regression and the package/root test suites were **not run**.
An isolated host POSIX descriptor/path-identity contract fixture ran: GCC
C99 PASS, Clang C99 PASS, Clang ASan PASS, Clang UBSan PASS and Clang static
analysis PASS. This evidence is not linked execution of SpicaOS modules.
Host checkout still fails `Could not resolve host: github.com`; no ARM
cross-build, GT-I5700, microSD power-loss or install/recovery evidence.
GitHub Actions intentionally not started due to exhausted quota. This check
narrows but cannot close a malicious check-to-link/unlink race in an untrusted
directory. Next agent task: execute/fix full real-source `make test`,
`make integration`, `make check` when checkout is available.

## WP-1-02 — Host GPX journal exporter safety parity (2026-10-25)

**PARTIAL.** The host `scripts/gpx_journal.py` exporter now rejects POSIX
FIFO sources without blocking (nonblocking open followed by regular-file
validation). In the validated G1P stream it rejects impossible calendar dates,
UTC outside 2000–2099, repeated/backward timestamps across segments, and
a segment break before the first accepted point. These checks align the
host-only export policy with the existing C GPX journal semantic probe;
they do not change the on-device recorder, publish existing files, or
authorize any GPX source repair.

**Executed host evidence:** the original exporter and original host test
were reconstructed byte-identically from GitHub main (verified Git blob
SHAs), then patched. The patched blobs match the files tested locally.
Python 3 unittest discover: **12/12 PASS**; `python3 -m py_compile`
both files: **PASS**; Python `-X dev` unittest: **12/12 PASS**.
New regressions fail against the original exporter (including a child
timeout when opening a FIFO with no writer); existing 8 tests pass on the
original. Tests run on these exact isolated files, **not** on a complete
checkout. `make -C apps/bike/record test`, `integration`, root
`make check` and ARM cross-build remain **UNEXECUTED** because the host
cannot resolve `github.com` to retrieve the full private repository.
GitHub Actions intentionally skipped (exhausted quota). No microSD
power-loss, physical GT-I5700, flash or install/recovery evidence claimed.

Next WP-1-02 step is the full linked host suite once a checkout is
accessible. Physical and destructive validation remain MANUAL.

## WP-1-02 — Host GPX staging filename integrity (2026-10-25)

**PARTIAL.** The standalone Python journal exporter now validates the
pending GPX output's filename against the held file descriptor after fsync
and before no-clobber publication. A swapped symlink/regular file is refused;
error cleanup only unlinks its own original pending inode. Publication
explicitly does not follow a substituted symlink, though a hostile
check-to-use race still requires a trusted output directory.

**Executed locally:** two deterministic name-swap failures reproduced on
the original main-source implementation; patched standalone exporter plus
original 12 tests and new 3 tests: Python unittest **15/15 PASS**,
`python3 -X dev` unittest **15/15 PASS**, `py_compile` PASS.
The starting exporter and test files matched GitHub blob SHAs before
modification. These are isolated host Python tests, not a linked C or
complete-checkout run. `scripts/check.sh` includes the new regression.
Full `make -C apps/bike/record test`, `integration`, root `make check`,
ARM cross-build and phone/microSD power-loss evidence remain **NOT RUN**:
the container still cannot resolve github.com for full checkout.
GitHub Actions skipped (quota exhausted). No GT-I5700 device operation.

## WP-1-02 — Host exporter source snapshot consistency (2026-10-25)

**PARTIAL.** The read-only Python SRL1 exporter now refuses stale output
when its source is modified during record inspection, replaced or removed
after decoding, or appended to while the output is being staged. The
inspection compares the held file descriptor and pathname, including
device/inode, size, file type/link count, mtime and ctime, then rechecks
before the no-clobber GPX publication. Failure leaves the source unchanged
by the exporter and removes only its own staging file; no repair/retry or
automatic recovery is authorized. These metadata guards do not lock out
non-cooperating writers or provide a cryptographic content seal.

**Executed in an isolated exact-source host reconstruction:** the modified
`scripts/gpx_journal.py` matches its GitHub branch blob; the two existing
test files match their original main blob SHAs, and the five new regression
cases match the new branch blob. Python 3.13 unittest discovery:
**20/20 PASS**; `python3 -X dev` unittest: **20/20 PASS**;
`py_compile` on the three test modules and exporter: **PASS**;
`bash -n scripts/check.sh`: **PASS**. A full checked-out repository
was unavailable due to `github.com` DNS failure, so real linked
record/storage/GPX tests and root `make check` were **NOT RUN**.
GitHub Actions intentionally skipped (quota exhausted).
ARM cross-build, microSD power-loss, physical GT-I5700 and
installation/recovery evidence remain MANUAL.

Next agent-actionable scope: run and repair real-source
`make -C apps/bike/record test`, `integration` and root `make check`
on an accessible complete checkout; WP-1-02 stays PARTIAL.

## WP-1-02 — Host-exporter GPX numeric grammar aligned with C probe (2026-10-25)

Status: **PARTIAL**. Compared the real checked-in
`apps/bike/record/src/spica_record_probe.c` parser against the host
`scripts/gpx_journal.py` G1P regex. The host exporter accepted
noncanonical coordinates with redundant leading zeros and arbitrary-length
integer portions, plus elevation integer portions over six digits. The C
probe rejects these values. The exporter now applies the same numeric
grammar before publishing a new GPX: canonical one-to-three-digit coordinate
integer portions without leading zeros, seven decimal places; at most
six elevation integer digits, one decimal place. Signed zeros and boundary
coordinates accepted by the C grammar remain allowed. No journal repair,
file overwrite or hardware path is introduced.

**Actually executed** on the patched **real Python exporter** and exact
new regression source (not a mock of its decode logic): normal host Python
`unittest discover` **3/3 PASS**, `python3 -X dev` **3/3 PASS**,
`py_compile` **PASS**. The three test methods contain ten negative
cases and three accepted values; each runs the SRL1-to-GPX CLI function,
checks that source bytes were preserved, and checks staging cleanup.
Reinstating the old regex reproduced ten expected failing assertions.
Original exporter reconstructed locally matched `main` blob
`07f28cf9eb82e6610a32c1a27448b06ea0ef05c4`;
modified exporter/test matched the GitHub branch blobs
`c1776441dfd04a02a05b87577364f6ca41a45a52` and
`9dcbbad91b8925fd4f679008a4e938fee2e58788`.
The test is registered in `scripts/check.sh`.

**Not run:** a full clean checkout and existing repository Python test
suite, real-linked C GPX/record/storage `make test` and
`make integration`, root `make check`, ARM cross-build, electrical
microSD power-loss tests, physical GT-I5700 or flash/restore work.
The test container still cannot resolve/retrieve private github.com for
a complete checkout. GitHub Actions were intentionally not started due
to exhausted quota. No physical or cross-build evidence is claimed.

Next WP-1-02 agent-actionable task: obtain a full accessible checkout,
execute/fix complete real-module host record/simulator tests and
`make check`. The phone/install/recovery evidence remains MANUAL.

## WP-1-02 — Same-inode pending GPX content changes after fsync (2026-10-25)

**PARTIAL.** The target-side C no-clobber publisher now records the pending
GPX file's size and mtime/ctime immediately after a successful file fsync.
After its final semantic journal probe, it rejects publishing if those
attributes or pending inode identity changed before the atomic link. This
closes the identified same-inode append gap in the existing symlink/name
identity check. On a detected modification the caller receives BUSY, no
new GPX is linked, and only the original pending name is eligible for
cleanup. The source SRL1 journal remains unchanged. Cooperative-writer
and trusted-directory assumptions still apply: there is a bounded
check-to-link race and no cryptographic content guarantee.

The existing `tests/test_publish_probe_swap.c` GNU/Linux wrapper (already
registered in `apps/bike/record/Makefile`) was extended to append to the
held pending inode after the second semantic probe. It verifies refusal,
absence of published/staged output, and successful fresh publication.
**The changed real-source test was NOT executed.**

**Actually executed:** an isolated POSIX stat/descriptor contract model
reproducing the previous inode-only false acceptance and exercising the
new size/timestamp comparison: GCC C99 PASS, Clang C99 PASS, Clang
AddressSanitizer PASS, Clang UndefinedBehaviorSanitizer PASS, and
Clang static analyzer PASS. The model does not link project modules.
The container still cannot resolve github.com to obtain a complete
private checkout, so full `make -C apps/bike/record test`, `integration`,
root `make check` and ARM cross-build are UNEXECUTED. GitHub Actions were
not started/awaited (exhausted quota). GT-I5700, physical microSD
power-loss, flash and recovery evidence remain MANUAL. Next agent-safe
scope: obtain accessible checkout, run and repair the complete linked
SpicaBike recorder/GPX/storage and repository checks.


## WP-1-02 — Ride-summary pending output snapshot guard (2026-10-25)

**Status: PARTIAL.** In the C99/POSIX sidecar writer, the `.summary.pending`
inode is now captured after writing/fsync and checked against its name just
before `linkat`. Both must be a matching single-link regular inode;
size/mtime/ctime must be unchanged since `fsync`. A foreign replacement is
not unlinked during error handling: cleanup compares the still-held fd with
the pending name. This prevents deterministic symlink substitutions and
in-place append from being published in the tested POSIX model, without
modifying the journal or the source GPX.

The pre-existing real-module `test_summary_source_change.c` fixture,
already wired in the record Makefile, now injects pending symlink swap and
same-inode append after staging, asserting BUSY, no final summary and
correct ownership of pending cleanup. **Actual execution evidence:**
isolated POSIX helper-contract GCC/Clang strict C99 compile/run PASS,
Clang AddressSanitizer PASS, UndefinedBehaviorSanitizer PASS and
static analysis PASS. These tests did **not** compile/link the full
modified summary module and committed fixture together. The full
private repository checkout and its `make test`/`integration`/
root `make check` remain unexecuted due to GitHub DNS/network failure
from the container; GitHub Actions deliberately skipped due exhausted
quota. No ARM cross-build, physical phone/microSD power-loss or
install/recovery evidence is claimed. This assumes a trusted containing
directory and cannot seal against a malicious final check/use race.

Next: run and repair the complete real-module SpicaBike recording,
storage, GPX and simulator suites on an accessible checkout.

## WP-1-02 — Late host GPX staging mutation after source check (2026-10-25)

**PARTIAL.** The Python SRL1 journal exporter checked its fsynced pending
output **before**, but not **after**, its final journal-source callback.
A pending-name symlink swap or append to the original pending inode during
that callback could therefore be linked into the published GPX. The host
exporter now repeats the unchanged regular-single-link inode, size, mtime
and ctime check after the callback and before the no-overwrite hardlink.
Failure never edits or repairs the source; staging cleanup retains the
prior ownership check and preserves a foreign replacement. This narrows
the replayable window, not a hostile filesystem check-to-use race.

**Executed:** exact GitHub-main-matched Python module and existing test
were reconstructed locally (original blobs
`c1776441dfd04a02a05b87577364f6ca41a45a52` and
`6d079429f94a1dfd86bf4f69888ce144dc9626c7`).
Two newly added regression cases failed on the original module (a late
symlink swap and same-inode append), then **6/6 PASS** after the fix,
including successful unchanged-source publication and prior swap cases.
`python3 -X dev` also **6/6 PASS** and `py_compile` **PASS**.
The patched module and test were confirmed byte-identical with feature-
branch Git blobs `295e0d669a261945148cd0e28b6bb6fa985bce31`
and `1365b3517099f7924a428b21d3067b3a906c0a70`.
This is verified Python host-only scope, **not** linked C integration.

**Not run:** full repo `make test`, `make integration`, `make check`
and ARM cross-build: clone remains blocked by
`Could not resolve host: github.com` from the test container.
GitHub Actions intentionally skipped because of exhausted quota.
Real GT-I5700, physical microSD power-loss and flash/recovery evidence
remain MANUAL. No device operation was performed.
Next: execute and fix the complete real-module record/storage/GPX/
SpicaBike integration suite once a checkout is reachable.

## WP-1-02 — Stable decimal serialization of persisted metrics (2026-10-25)

Status: **PARTIAL**. The versioned final-ride summary now formats
distance and speed with a locale-independent ASCII decimal point using
bounded unsigned whole/fraction values (three digits, carry on rounding),
rather than locale-dependent `%.3f` conversions. Implausibly large
values above 1e12 are refused before a staging file is created.
No change to recovered/continued-unavailable values or to the checksum
and no-clobber publication design. The committed summary regression now
checks the FNV-1a line against the preceding bytes, decimal carry and
range refusal. It additionally checks a comma-decimal locale if installed,
and otherwise reports that optional case as SKIP.

Evidence **actually executed locally**: the 427-byte `metric_milli`
helper was verified text-identical to the feature-branch source using
FNV-1a `5ce468ac` and compiled/ran in an isolated C99 contract with
GCC strict warnings (PASS), Clang AddressSanitizer + UndefinedBehaviorSanitizer
(PASS), plus Clang static analysis (PASS). This is **only isolated helper
evidence**: the changed real SpicaOS C module, `test_summary.c`,
`make -C apps/bike/record test` / `integration` and the repository
`make check` have not run together. The host container cannot reach
`github.com` to clone the private repository. GitHub Actions were
deliberately skipped because their capacity is exhausted.

Still unverified: ARM cross-build and physical GT-I5700 operation, real
microSD interruption/durability, installation/flash/recovery.
Next agent scope remains complete-checkout linked tests and fixes, not
a claim of hardware readiness or progression to WP-1-03.


## WP-1-02 — Explicit tail-repair snapshot revalidation (2026-10-25)

Status: **PARTIAL**. The opt-in GPX torn-tail repair operation previously
compared only regular-file inode, size and link count, while its second
semantic probe compared only the verified byte offset and torn-tail flags.
A valid same-sized rewrite or same-inode edit with restored mtime could
therefore pass the last check before the owner-authorized `ftruncate`.
The repair now requires the two full GPX semantic snapshots to agree
(point/segment counts, final UTC/position, completion and tail flags) and
requires matching inode, size, mtime and ctime both at locked reopen and
immediately before truncation. The original source data is unchanged on BUSY.

**Actually executed:** GitHub main source was copied byte-for-byte to an
isolated host checkout, verified against the original blob SHA
`aaa81ae1ff92a8c692b2d7d605a2ea912b8dd878`. The old code failed
the deterministic simulated semantic-snapshot regression. The modified
real `spica_record_repair.c` and a test fixture with compatible contract
header shims passed GCC C99, Clang C99, Clang ASan, Clang UBSan and Clang
static analysis (all PASS). The two simulated mutation cases returned
BUSY without truncation; the unchanged fixture allowed repair. This is
isolated actual-module host evidence with a mocked semantic probe, **not**
an execution of the linked repository GPX scanner, existing repair tests,
full `make test`, `make integration` or root `make check`: full private
checkout is unavailable to the container (github.com DNS resolution).
GitHub Actions were deliberately skipped (quota). Cooperative writer
locking is still mandatory; metadata checks cannot guarantee safety
against adversarial check-to-use races. ARM/GT-I5700/microSD power-loss
and installation evidence remain MANUAL. Next executable scope: linked
host record/GPX/storage/SpicaBike suites on a complete checkout.

## WP-1-02 — Read-only GPX probe stable source snapshot (2026-10-25)

Status: **PARTIAL.** A read-only `spica_record_probe` scan previously could
return success after reading a checksum-valid journal even if the opened
inode was appended or its caller-selected name was atomically replaced
during the scan. After the last record, the probe now compares its initial
regular-file identity and content-change metadata (device/inode, mode,
link count, size, mtime and ctime) against both the held descriptor and the
named path. A mismatch returns BUSY and clears the accepted probe result;
no GPX journal is written or repaired. Metadata checks require a trusted
caller-owned directory/cooperative-writer policy and cannot guarantee
protection against adversarial final-check races.

The actual `apps/bike/record/tests/test_probe.c` fixture now triggers an
append and same-content rename after a valid SRL1 payload read via a
GNU/Linux linker `--wrap=read` hook. The ordinary unchanged journal still
uses the original probe API and expectations. **Committed real-module
fixture execution is not claimed.**

**Actually executed locally:** a standalone POSIX contract test containing
the exact new `same_snapshot` comparison logic, with real file descriptors,
append and atomic pathname replacement, passed strict GCC C99 and Clang
C99 compile/run, separate Clang AddressSanitizer and UndefinedBehaviorSanitizer
runs, and Clang static analysis. This validates the isolated predicate,
**not** compilation of the complete changed SpicaOS module or its linked
regression fixture. A full private repository checkout remains inaccessible
in the test container (github.com DNS failure). `make -C apps/bike/record
test`, `integration`, root `make check` and ARM cross-build were **not run**.
GitHub Actions were not run or awaited because capacity is exhausted.
Physical GT-I5700, microSD power-loss, flash/install/recovery evidence
remains MANUAL; no device operation occurred.

Next agent-executable scope: obtain complete checkout, run and repair all
real-source SpicaBike/record/GPX/storage integration and repository checks.

## WP-1-02 — Explicit torn-tail repair: post-mutation outcome guard (2026-10-25)

**PARTIAL.** A post-`ftruncate` failure could previously return BUSY,
CORRUPT or IO despite an already-shortened SRL1 journal. The repair API
now tracks whether the authorized truncation succeeded; any later
verification, filesystem sync or close error is reported as
`SPICA_STORE_DURABILITY_UNKNOWN` to force reinspection and prevent a
caller from assuming the old tail still exists. Before the mutation,
refusal statuses remain unchanged. Normal fully checked repair stays OK.

Two deterministic simulated post-truncate failures have been added to the
existing `test_repair_snapshot_race.c` fixture. **Executed locally:**
the modified real `spica_record_repair.c` compiled and ran against
contract-equivalent probe/storage stubs with strict GCC and Clang C99
(PASS); Clang AddressSanitizer and UndefinedBehaviorSanitizer (PASS);
Clang static analysis (PASS). The prior unmodified code failed the
new post-truncate-status regression; the changed code passes it. The
tests also checked pre-truncate semantic/ctime mismatch (BUSY and no
truncation), stable authorized repair (OK), and post-truncate failures
(DURABILITY_UNKNOWN with the file already shortened). The changed C
source was verified against its committed GitHub blob SHA.

These are **isolated real-module host tests with mocked dependencies**,
not a full compiled repository. The complete linked in-repository C
test fixture, `make test`, `make integration` and root `make check`
remain **unexecuted** while GitHub DNS prevents cloning the private
repository into the test container. GitHub Actions deliberately skipped
due exhausted quota. ARM cross-build, physical GT-I5700/microSD
power-loss and installation/recovery remain MANUAL; no device was changed.

Next agent task: run/fix full-source GPX, recorder, storage and SpicaBike
linked host suites on an accessible checkout, then reassess WP-1-02.

## WP-1-02 — Host verification evidence capture (2026-10-25)

Status: **PARTIAL**. `scripts/verify-wp-1-02-host.sh` provides a
reproducible, host-only two-stage verification path: record real-source
`integration`, then full repository `make check`. It records the exact
HEAD SHA and tracked-worktree dirty flag, stores separate complete logs and
writes an explicit PASS/FAIL per stage. It labels Actions, cross-build,
GT-I5700 and install/recovery as **not run**; it never accesses the phone
or performs any source downloads. Evidence is saved only under ignored
`out/verification/wp-1-02.*`. Usage is documented in the recorder README.
The hermetic reporter self-test is wired into root checks.

**Actually executed:** Bash syntax check on both scripts (PASS);
hermetic tests with fake Git/make for a complete PASS, failed integration,
and failed root check (PASS). These are verification-tool tests **only**,
not the real recorder or linked SpicaBike tests. Complete private checkout
is still inaccessible due to github.com DNS failure; record `make test`,
`make integration`, root `make check` and ARM cross-build were **not
executed here**. GitHub Actions deliberately skipped due quota. Physical
GT-I5700/microSD/recovery evidence remains MANUAL. Next: run full-source
host checks using the bundle, inspect failures and make targeted fixes.

## WP-1-02 — Host verification fails closed on Git status (2026-10-26)

**PARTIAL.** The `scripts/verify-wp-1-02-host.sh` reporter previously
could silently interpret a failing `git status` command substitution as a
clean working tree; it also ignored untracked files that can affect tests.
Now a status-query failure aborts before an evidence directory is created.
The report separately labels tracked modifications, untracked paths and
combined worktree dirtiness, without misrepresenting an uncommitted run as
clean-commit verification. The compiler/test commands remain unchanged.

**Actually run:** `bash -n` on both changed scripts (PASS), hermetic
Git/make reporter self-test covering five outcome scenarios (PASS), plus
three real-Git provenance scenarios using a stub `make` (PASS). Initial
script/test source copies were Git-blob-identical to current main before
patching. **Not run:** real-source `make -C apps/bike/record test`,
`integration` or root `make check` on a complete checkout (private
GitHub host inaccessible to the container). The reporter tests are not
SpicaBike integration evidence. Actions intentionally unused (quota).
ARM cross-build, physical GT-I5700/microSD power-cut behavior and
installation/recovery are unverified and remain MANUAL.

Next agent-actionable scope: execute and fix complete linked host tests,
then reassess WP-1-02 status before advancing to WP-1-03.

## WP-1-02 — Verify checkout stability after host tests (2026-10-26)

**PARTIAL.** The WP-1-02 evidence reporter now re-reads Git HEAD and the
full porcelain tracked/untracked status when both independent make stages
finish. It sets `POSTCHECK=FAIL:git-head`, `git-status` or
`source-changed` plus `OVERALL=FAIL` if Git becomes unreadable or
the checkout changes, including moved HEAD or new source files. A
per-stage PASS is then preserved as that command's exit outcome but is
**not** reported as valid evidence for the original source snapshot.
No Actions/phone/flash operations are involved.

**Actually executed:** `bash -n` on the two modified scripts (PASS),
`bash tests/verify-wp-1-02-host.sh` in an isolated equivalent layout
with eight fake Git/make cases (PASS), and four additional temporary
**real-Git** scenarios using a stub make (clean PASS; late untracked,
tracked modification, changed committed HEAD correctly rejected).
The exact modified scripts on the GitHub branch match the locally
executed files by Git blob hash. The test commands inside the fixture
are mocked, not a record/GPX/storage integration suite.

**Not executed:** real complete-repository `make -C apps/bike/record test`,
`integration`, root `make check`, ARM cross-build or physical GT-I5700
and microSD/installation/recovery checks. The execution container cannot
connect to github.com to clone the private repository. GitHub Actions
deliberately skipped (exhausted quota). A stable local test fixture is
not physical or integration evidence. Next agent task: obtain the full
checkout, execute and repair real linked host tests, then reassess WP-1-02.

## WP-1-02 — Late GPX change before sidecar publication (2026-10-26)

**PARTIAL.** `spica_record_summary.c` now rechecks the held source GPX and
its named path after the pending summary is validated, immediately before
no-clobber publication. An additional `test_summary_source_change.c`
scenario appends to the source after the former last GPX check, during pending
sidecar inspection; the expected outcome is BUSY, with no published or
orphaned own pending summary. This is a cooperative-writer defense, not a
claim that an adversarial final time-of-check/time-of-use race is eliminated.

**Run here:** isolated POSIX snapshot-guard contract with GCC C99, Clang C99,
Clang AddressSanitizer, Clang UndefinedBehaviorSanitizer and Clang static
analysis (all PASS). **Not run:** the edited module and regression fixture
linked together, full record `make test`/`integration`, root `make check`,
ARM cross-build, physical phone or real microSD power-loss. The private
GitHub checkout remains inaccessible to this container due to DNS/network;
GitHub Actions were deliberately skipped (quota). WP-1-02 remains PARTIAL.

## WP-1-02 — Fail closed after a torn-tail probe close error (2026-10-26)

**PARTIAL.** A checksum-valid, read-only GPX probe previously returned
`SPICA_STORE_TORN_TAIL` with usable verified-prefix metadata even when
closing the source file descriptor failed. The same close error already
invalidated a clean `OK` scan. The probe now maps close failure to a
filesystem error for both outcomes and clears result metadata. It does not
modify the journal or authorize a repair.

A deterministic GNU/Linux close-error fixture was added to
`apps/bike/record/tests/test_probe_close_fault.c` and to the package
`make test` target. It injects EIO after closing a real descriptor and
checks clean/torn scans, fail-closed metadata clearing and later ordinary
reinspection. The former unmodified module failed the new torn-tail case.

**Actually executed here:** Git-blob-matching real `spica_record_probe.c`,
matching public headers, and the exact committed fixture compiled and ran
with GCC strict C99 PASS, Clang strict C99 PASS, Clang AddressSanitizer PASS,
Clang UndefinedBehaviorSanitizer PASS; Clang static analyzer PASS. The
`spica_store_from_errno` dependency was supplied by a local contract
copy, not the full storage module. This is isolated real-module host evidence,
**not** an executed in-repository linked test.

**Not executed:** record `make test`/`make integration` or root
`make check` on a complete checkout (isolated container still cannot
resolve/reach github.com). GitHub Actions intentionally not run or awaited
(quota). ARM cross-build, GT-I5700, microSD power-loss and
installation/recovery evidence remain MANUAL. Next agent step: run and
repair complete real-source host suites and reassess WP-1-02.

## WP-1-02 — Post-link GPX/summary close outcome (2026-10-26)

**PARTIAL.** The GPX and ride-summary publication APIs previously could
return ordinary `SPICA_STORE_IO` after successful `linkat`, solely because
a final source/pending descriptor `close(2)` failed. The output name was
already published, so a caller must not interpret this as retry-safe.
Both functions now promote any post-link non-OK outcome to
`SPICA_STORE_DURABILITY_UNKNOWN`, preserving the original errno. Before
publication they keep the existing error contract. Headers and recorder
documentation are updated.

A GNU/Linux real-source regression fixture has been added to recorder
`make test`: it arms simulated EIO only after the output link succeeds,
then injects it on the first or second final close for the GPX writer and
the summary writer. It expects uncertain durability, existing output and
no leftover owned pending file; immediate retry of the same name must be
BUSY. **This added in-repository regression was not executed in this run.**

**Actually executed here:** a small, isolated C/POSIX contract for the
post-link classification with an existing destination, under strict GCC C99,
strict Clang C99, Clang ASan, Clang UBSan and Clang static analysis: all PASS.
This is not a linked test of the changed SpicaOS modules. `git ls-remote`
still fails because github.com DNS is unavailable in the host container, so
the full recorder unit/integration suites, root `make check` and ARM
cross-build were not run. No GitHub Actions were started or awaited (quota).
No GT-I5700 operations occurred; physical microSD durability, power-cut
and install/recovery evidence remains MANUAL. Next: run full linked host
checks on an accessible checkout, repair any real failures, then reassess
WP-1-02 before advancing to WP-1-03.

## WP-1-02 — Probe invalid-input metadata reset (2026-10-26)

**PARTIAL.** `spica_record_probe` now resets a non-NULL result before
validating its name and directory arguments. An INVALID result no longer
leaves a previous successfully verified journal prefix visible in the output
structure. NULL result pointers still return INVALID without dereference.
The in-repository `test_probe.c` fixture was extended with invalid-name,
invalid-dirfd, NULL-name, NULL-output and missing-journal assertions; no
storage mutation or device binding was added.

**Actually executed:** a standalone C99 host test of the corresponding
copied probe implementation, with compatible mock storage header and errno
mapping: baseline regression FAILED as expected before fix, then GCC C99,
Clang C99, Clang AddressSanitizer, UndefinedBehaviorSanitizer and
`clang --analyze` all PASS after fix. The copied source was not shown to
have an exact Git blob match and the committed `test_probe.c` was not run in
a complete checkout. Root `make check`, recorder `make test`/`integration`,
ARM cross-build and GT-I5700/microSD power-loss/install evidence remain
unexecuted because the host container cannot resolve github.com for a
private checkout. GitHub Actions intentionally not used (quota). Next:
execute the full real-source linked host suites and repair failures;
WP-1-02 remains PARTIAL until repository-side evidence is complete.


## WP-1-02 — Host GPX exporter post-link outcome guard (2026-10-26)

**PARTIAL.** After no-clobber `os.link` has published a new output name,
`scripts/gpx_journal.py` now distinguishes directory-fsync/close or
owned pending-name cleanup errors from errors before publication: it raises
`PublicationUncertain` and instructs the operator to inspect destination and
pending files before retrying. The source journal is never modified.
A pre-link source-guard fault remains an ordinary non-publication error.

**Actually executed:** 3 isolated Python POSIX fault-injection contract
tests of the copied publication function (directory fsync error after link,
pending-name unlink error after link, source-guard error before link): 3/3
PASS after the change; both post-link cases failed under the prior contract
because they emitted a generic `OSError`. Python syntax compilation of
the isolated contract implementation/tests PASS. This is *not* execution of
the full committed `gpx_journal.py` or the in-repository tests.

**Not executed:** full exporter Python suite, linked recorder
`make test`/`make integration`, root `make check`, ARM cross-build,
physical GT-I5700 or microSD power-loss tests, and install/recovery.
A complete private checkout cannot be fetched in this environment
(`Could not resolve host: github.com`); GitHub Actions were intentionally
not used due to quota. Next: execute the real-source host suites from an
accessible checkout and fix any failures before reassessing WP-1-02.


## WP-1-02 — Host exporter staging-cleanup directory sync (2026-10-26)

**PARTIAL.** The host-only SRL1-to-GPX exporter now performs a second parent
-directory `fsync` after unlinking its own temporary name, after the first
successful directory sync has published the no-clobber GPX link. A failure
of the second sync reports `PublicationUncertain` because the GPX may already
be visible and retries require inspection. This aligns the host exporter with
the C GPX publisher's two-directory-sync publication ordering. It neither
touches the source journal nor makes a claim about real microSD durability.

**Actually executed:** isolated Python 3 POSIX test run on byte-for-byte
GitHub-main source and in-repository pending-output tests (original Git blob
SHAs `e14eb7daf6c70bdf37cf132a4cd9912efae6d183` and
`76087d08b47e263f7ebaa3a6b443678b592503bd`): 9 existing tests PASS;
two new regression tests failed against the old implementation, then the
changed files passed **11/11** (including double directory sync and injected
failure of the second sync). `python3 -m py_compile` PASS for both modified
files. The resulting Git blob SHAs matched the branch content after upload.

**Not executed:** full Python exporter test suite, linked recorder
`make test`/`make integration`, root `make check`, ARM cross-build,
physical GT-I5700, microSD sudden-power-loss or install/recovery checks.
A complete private checkout remains unavailable in the execution container:
`git ls-remote` reports `Could not resolve host: github.com`. GitHub
Actions intentionally skipped (quota). Continue WP-1-02 with complete
real-source integration evidence and repair of any linked failures; physical
and destructive acceptance remain MANUAL.


## WP-1-02 — Host GPX ambiguous-link publication (2026-10-26)

Status: **PARTIAL**. The host-only SRL1 GPX exporter now inspects the
destination name after a failed `os.link`: if the returned error accompanies
a newly installed hardlink to the verified staged inode, it reports
`PublicationUncertain` and does not present the operation as safe to retry.
Failed post-error inspection is also treated conservatively. Plain pre-link
errors and existing unrelated outputs remain non-clobbering; added deterministic
regression fixtures cover the three distinctions and staging cleanup.

Evidence executed in this run: one isolated pre-fix Python reproduction
confirmed that the output was present despite an ordinary I/O exception.
After the fix, the isolated POSIX/Python function harness passed four tests:
successful no-clobber publication, link-created-then-error classification,
pre-link error preservation, and foreign-output no-clobber. A Python syntax
compile of that harness passed. This fixture mirrors the modified function;
it is **not** the full GitHub module or the committed regression suite.

Unavailable: complete private checkout (github.com DNS failure); latest
in-repository `tests/test_gpx_journal_pending_swap.py`, `make test`,
`make integration`, and `make check` were **not run**. GitHub Actions were
deliberately skipped (exhausted quota). No ARM cross-build, GT-I5700,
microSD power-loss, flash or recovery evidence is claimed. Next agent scope:
real complete-checkout host verification/fixups for WP-1-02, then evaluate
whether the repository-side package can close.

## WP-1-02 — Service-loop terminal STOP/TICK guard (2026-10-26)

**PARTIAL.** The host-testable SpicaBike service loop previously checked a
FAILED ride-runtime state after GPS FIX, but could accept a STOP or TICK
returning OK/AGAIN even if that call had entered FAILED. This could report a
successful stop/healthy tick after a terminal owner fault. STOP now converts
such inconsistent outcomes to SPICA_ERR_IO; TICK also checks FAILED before
accepting OK/AGAIN. Normal completion and benign still-recording ticks keep
their existing behavior. The sticky service fault prevents further polling
or retries and the journal still requires explicit owner inspection.

Four state-inconsistency regressions (STOP/TICK each returning OK/AGAIN while
transitioning to FAILED) were added to the existing in-repository host
service-loop fixture. **Actually executed:** an isolated contract-equivalent
C99 transition-policy harness reproduces the baseline assertion failure and
then passes 9 guard cases under strict GCC and Clang, Clang ASan, UBSan,
and Clang static analysis. This harness does not compile/link the modified
SpicaOS source or the committed fixture. **Not executed:** real recorder
`make test`/`make integration`, root `make check`, ARM cross-build or
physical GT-I5700/microSD/installation. The container still cannot resolve
`github.com` for a complete private checkout; GitHub Actions deliberately
not run (exhausted quota). No device operations occurred.

Next agent scope: run the full real-source host suites from a complete
checkout, fix any linked regressions and reassess WP-1-02 before WP-1-03.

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
