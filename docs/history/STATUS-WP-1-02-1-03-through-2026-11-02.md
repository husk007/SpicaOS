# STATUS history — WP-1-02 / WP-1-03 sections through 2026-11-02

Archiwum, przeniesione bez zmian z `docs/STATUS.md`. Aktualny stan: [`../STATUS.md`](../STATUS.md).

---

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
