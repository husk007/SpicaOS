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

