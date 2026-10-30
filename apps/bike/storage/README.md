# WP-0B-05 — Bounded local storage primitives

Portable C99/POSIX file helpers for future SpicaBike settings and ride logging. They are **host-tested primitives**, not a physical GT-I5700 microSD adapter or the final GPX recorder (WP-1-02).

## Atomic settings replacement

`spica_store_atomic_replace(dirfd, name, data, len)` accepts an already-open directory and a single simple filename (maximum 60 ASCII characters, no paths or traversal). It writes at most 4096 bytes into an exclusive `.<name>.pending` file (0600), fsyncs it, renames it inside the same directory and fsyncs the directory. It rejects non-regular destinations and does not follow symlinks. If a pending file exists, the operation returns `BUSY` without touching the previously committed destination; callers may explicitly inspect/discard only that regular pending file via `spica_store_discard_pending`.

An error on the final directory fsync returns `DURABILITY_UNKNOWN`: the rename may be visible, but persistence across power loss is not proven. Filesystem support for directory sync and real device behavior still require physical testing.

## Append/checkpoint ride journal

The single-writer, allocation-free journal uses versioned records: `SRL1` magic, little-endian 16-bit payload length, little-endian 32-bit FNV-1a payload checksum, and a payload of at most 512 bytes. These records are not GPX; later code will supply its own payload schema. `spica_store_log_append` does not guarantee durability; callers must invoke `spica_store_log_checkpoint` (fsync of file and directory) at a deliberate interval. A failed append invalidates that writer until it is closed and recovered.

`spica_store_log_scan` provides the last verified byte offset and record count. When both output pointers are provided, it clears both before path validation/open, so a missing journal, invalid path, symlink or non-regular node does not leave stale positive evidence from a previous scan. A started torn/corrupt scan can still expose its verified prefix; callers must decide by status and the explicit GPX repair policy, never by an offset alone. The complete actual storage `make test` suite (three compiled binaries) passed with GCC and Clang on a locally reconstructed package whose source, header, test files and Makefile were individually verified against GitHub blob SHAs; the new cases also passed ASan/UBSan in the main storage test binary. This is host evidence, not the unavailable root `make check`, GPX integration or ARM/device evidence. `spica_store_log_open` refuses damaged journals. Explicit `spica_store_log_recover` truncates **only an incomplete final record** and syncs the result; magic/checksum corruption is reported as `CORRUPT` and is not silently discarded. Multiple concurrent writers are not supported.

A `scan` result is trusted only if the read-only descriptor closed without an error. A close error after either a clean scan or a verified `TORN_TAIL` prefix returns the mapped storage error and clears the reported prefix/count; explicit generic recovery must not truncate a journal after this uncertain prescan. The host-only GNU ld `--wrap=close` regression covers the clean and torn cases, recovery refusal, and a later un-faulted scan. This is a fault-injected host contract, **not** GT-I5700/microSD durability evidence.

A clean result from `spica_store_log_recover` is only accepted after
rechecking that the caller-relative journal name still identifies the
original single-link regular inode and unchanged file size. A concurrent
rename between the initial lookup and the read-only checksum scan's close
returns `BUSY` with `good_end=0` instead of exposing the old journal's
verified extent as evidence for the replacement. The deterministic
GNU/Linux close-wrapper regression swaps two *valid* journals at precisely
that boundary and checks both are preserved; normal stable clean recovery
continues to work. The complete six-file storage package was reconstructed from exact
GitHub branch blob SHAs; its three real linked binaries passed
`make -C apps/bike/storage test` with GCC 14, Clang 17, Clang ASan
and Clang UBSan. Clang static analysis of the modified source and
fault-injection fixture also passed; the original source reproduced the
stale-extent failure. This is host evidence only: root `make check`,
linked GPX/record/ride integration, ARM build and physical microSD
durability remain unverified.
This last check does not provide an adversarial directory-entry lock.

## Clean recovery snapshot and in-place rewrites (WP-1-02; 2026-10-30)

A read-only `spica_store_log_recover` that finds a clean SRL1 journal must not
return its previously inspected offset if another writer rewrote the *same*
regular inode without changing its filename or byte length. In addition to
single-link inode and size checks, the clean-scan revalidation now compares
nanosecond mtime and ctime. A mismatch returns `BUSY` with `good_end=0`,
without truncation or automatic retry. The existing helper also protects
pre- and post-lock torn-tail recovery snapshots. This guard detects
observable metadata changes, but cannot defeat an adversary that restores
metadata or writes inside the final check-to-use window.

The existing GNU/Linux `--wrap=read` storage regression now replaces one
fully checksummed 15-byte record with another at the scan boundary, while
preserving inode and length, and checks rejection and subsequent fresh scan.
Only a standalone real-POSIX metadata contract was executed here: GCC,
Clang, Clang ASan, Clang UBSan and Clang static analysis PASS; the previous
predicate incorrectly accepts the rewrite. The checked-in storage test,
linked GPX/storage/ride/SpicaBike, root `make check` and ARM cross-build
were NOT RUN (private checkout unavailable over host DNS). GitHub Actions
not run (quota); physical microSD/power-loss and GT-I5700 evidence MANUAL.

## Writable journal close uncertainty (WP-1-02; 2026-10-30)

A failed close of an acquired SRL1 writable descriptor is reported as
`DURABILITY_UNKNOWN`, not as an ordinary mapped IO outcome. Some filesystems
report delayed writeback errors on close, so neither an earlier checkpoint
nor a host-only readback proves the latest bytes are power-loss durable.
The descriptor is consumed exactly once, including on error; callers must
inspect the journal through a fresh read-only scan instead of retrying close.
The recorder's existing close-fault latch preserves the same terminal policy.

The GNU-linker `--wrap=close` host fixture now injects an EIO after real
close for both a checkpointed journal and an uncheckpointed pending append.
The in-repository fixture has not yet run against the full source checkout;
an isolated two-case extracted C99/POSIX close-contract harness passed GCC,
Clang, Clang ASan/UBSan and Clang static analysis. ARM cross-build and
physical GT-I5700/microSD durability evidence remain unavailable/MANUAL.

## Removable-storage error contract

Status values preserve `sys_errno`. `ENOSPC`/`EDQUOT` map to `NO_SPACE`; `EROFS`/`EACCES`/`EPERM` to `READ_ONLY`; `ENODEV`/`ENXIO`/`ENOMEDIUM`/`ESTALE` to `UNAVAILABLE`; `ENOENT` to `MISSING`. Others remain `IO`. Hot unplug can also surface as generic `EIO` or `ENOENT`, and even successful fsync may not prove a microSD card honors cache flushes.

Run `make -C apps/bike/storage test` for deterministic host tests of interrupted pending writes, truncated journal header/payload, checksum corruption, invalid paths/symlinks and errno classification. No physical microSD, ARM cross-build, phone flash, recovery or destructive device operation is claimed.

## Existing-only journal reopen for WP-1-02

`spica_store_log_open_existing` shares the same full checksum scan and
regular-file safeguards as `spica_store_log_open`, but omits `O_CREAT`.
A crashed/renamed-away source cannot be silently replaced with a new empty
journal during restart. It does not repair a torn tail or prove GPX-specific
semantics; the caller must first use `spica_record_probe` and enforce a
single-writer/revalidation contract. This support API is not evidence of
microSD power-failure durability or a target adapter.

## Exclusive new journal descriptor for WP-1-02

`spica_store_log_create_new` uses a single `openat(O_RDWR|O_CREAT|O_EXCL|
O_NOFOLLOW|O_CLOEXEC)` and retains that exact descriptor throughout the
fresh recording. It does not reserve a name, close it, and later reopen the
path. A nonblocking exclusive `flock` remains held until
`spica_store_log_close`; a different cooperating opener cannot acquire its
own writer lock while recording. Failure after exclusive creation may leave
an empty file for explicit inspection; it is never automatically removed or
replaced. Existing permissive `spica_store_log_open` callers are unchanged.

Both storage and GPX record test files contain regression checks for the
single-inode lock and existing-name/symlink refusal. The new helper body
passed a local POSIX contract fixture (GCC/Clang C99, Clang ASan/UBSan,
static analyzer); **the committed actual storage/record package test
binaries and root `make check` have not run** because the isolated host
cannot resolve the private GitHub checkout. Advisory locks assume
cooperating writers; they do not defend against a malicious external
process changing directory entries. ARM and phone microSD evidence remain
MANUAL.

## Nonblocking type checks for journal paths (WP-1-02)

Existing journal scan, open/reopen and explicit torn-tail recovery open
caller-relative names with `O_NONBLOCK | O_CLOEXEC | O_NOFOLLOW` before
checking for an ordinary file. This prevents an accidental FIFO path
with no writer from hanging a host replay or recovery tool at open time.
A nonregular opened object is rejected by the existing `fstat` guard;
ordinary regular-file journal reads and writes retain their semantics.
The test fixture uses a real local FIFO with a bounded alarm and asserts
that no journal writer is installed or special-file bytes mutated.
This does not add any GT-I5700 device path, change recovery consent or
authorize destructive device operations.

The FIFO-open behavior was confirmed by an isolated POSIX contract
harness under GCC/Clang, ASan, UBSan and Clang static analysis.
That harness did not compile the repository's complete storage source;
the committed regression, complete GPX host integration and root
`make check` still need an accessible checkout.

## Lock-guarded explicit SRL1 tail recovery (WP-1-02)

The generic `spica_store_log_recover` can discard bytes and therefore now
requires a single-link ordinary journal and a nonblocking exclusive
`flock`. It scans the checksum-verified prefix before opening for writing,
then rechecks file identity, path identity, size and the checksum scan under
the lock before truncating only the trailing incomplete record. A held writer
lock or hard-link alias returns `BUSY` and leaves bytes untouched. A torn
file with **zero verified records** is classified as `CORRUPT` rather than
being silently truncated to empty. The caller's `good_end` output is
cleared on failures, including uncertain durability.

If truncation and the two syncs succeed but the writable recovery
descriptor subsequently reports a delayed close error, the result is
`DURABILITY_UNKNOWN` and `good_end` is cleared. The caller must inspect the
possibly shortened journal rather than retrying repair as if nothing changed.
The storage fault-injection suite skips the read-only prescan close and
injects EIO at the writable post-truncation close to exercise this case.
This is a POSIX host fault contract, not physical microSD power-loss evidence.

Locks are cooperative and cannot protect against a deliberately uncooperative
writer. This low-level SRL1 operation checks record checksums, **not** GPX
payload semantics. For SpicaBike recording, use the separate read-only GPX
probe and explicitly authorized GPX repair workflow instead of treating
this generic helper as owner consent. Local POSIX lock/link behavior was
tested with GCC, Clang, ASan, UBSan and Clang analyzer; this repository's
new test case and full `make check` were **not executed** because a complete
private checkout remained unreachable from the execution container.
Physical microSD durability is still MANUAL.

## Lock-before-scan for generic SRL1 writer reopen (WP-1-02)

Both `spica_store_log_open` and `spica_store_log_open_existing` now
acquire a nonblocking, cooperative exclusive `flock` **before** scanning
journal records. The lock stays on the exact opened descriptor until
`spica_store_log_close`. Another cooperating writer gets `BUSY`, not a
potentially misleading checksum/torn-tail diagnosis from a moving source.
A nonregular FIFO/device is rejected before attempting to lock it.
The GPX resume owner preserves its single-use rule for lock contention even
though the conflict is now reported from the storage opener; its later
same-fd `flock` remains an idempotent defensive check.

The added storage regression checks two competing writer APIs, clean reopen
after close, and a competing open while a locked journal has a torn tail.
Only a separate, small host POSIX `flock` contract fixture ran in this
runner (GCC/Clang strict C99, Clang ASan/UBSan and static analysis: PASS).
These checks do **not** establish a pass for the changed in-repository
storage and GPX-resume test binaries, full `make check`, ARM cross-build,
or physical GT-I5700/microSD durability. Locks remain advisory and cannot
serialize deliberately uncooperative writers.

## Writer-name identity guard for GPX journal reopen (WP-1-02)

The two generic writable SRL1 open functions now verify that the opened
regular inode has exactly one link and is still named by the caller-relative
path **before and after** the checksum scan under an advisory lock. They
reject an existing hardlink alias and a path replaced during scanning rather
than installing a writer that would append to a displaced inode. Read-only
scans remain available for diagnosis. A GNU/Linux deterministic wrapped-read
regression is wired into the storage package test target. An independently
compiled five-case POSIX identity helper test passed GCC/Clang strict C99,
Clang ASan/UBSan and static analysis, but the in-repository tests were NOT run: the complete private checkout cannot be
reached from the isolated host (github.com DNS). This guard does not prevent
deliberately malicious name replacement after the final check. No physical
microSD durability or GT-I5700 evidence is implied.

