# WP-1-02 — bounded GPX 1.1 codec (first subpackage)

## Pre-first-fix pause cutoff and regression consistency (2026-10-30)

Timestamped pauses now establish a monotonic cutoff even when no GPX point
has yet been recorded. A delayed fix at or before that pause cannot become
the first point after recording resumes. Repeated older pause events do not
roll back the cutoff. A previously stale codec test still expected a fix
at exactly the pause timestamp to be accepted; it now checks the documented
INVALID result and the next strictly later accepted fix.

Verified against the exact baseline GPX implementation/header/service header
(blob hashes matched GitHub) in a targeted real-source C99 harness: the
pre-change implementation failed the pre-first-point test; the changed
implementation passed GCC, Clang, Clang ASan, Clang UBSan and Clang static
analysis. The expanded in-repository codec and recorder test binaries,
combined GPX/storage/ride integration, root make check and ARM cross-build
were NOT executed (complete private checkout unavailable to the host).
GitHub Actions skipped due to exhausted quota. GT-I5700, microSD power-loss
and installation/recovery evidence remain MANUAL.

## Stale pause clock guard (2026-10-29)

When a non-recording GPX event arrives with a monotonic timestamp older
than the last accepted point, the codec returns INVALID instead of marking
a new track segment. A pause at the same timestamp is still accepted.
No output bytes, point counters or accepted anchors change on rejection.
This complements the recorder-owner clock guard without requiring hardware.

Actual GPX source/header, test source, services header and golden fixture
were reconstructed with matching main Git blob IDs. The new regression failed
against the previous codec. After the fix, the real linked GPX package
suite passed on GCC 14, Clang 17, Clang ASan and Clang UBSan; Clang static
analysis passed. Root make check, combined GPX/record/storage/ride integration
and ARM cross-build were not run (private full checkout unavailable to host
DNS). GitHub Actions omitted (quota); physical GT-I5700/microSD durability,
installation and recovery remain MANUAL.

## GPS UTC gap segment boundary (2026-10-29)

A GPX track segment now ends when the interval between successive accepted
GPS UTC timestamps exceeds `max_gap_ms`, even if the host monotonic clock
advanced by less than that threshold. Previously only the monotonic gap and
an explicit pause caused segmentation, which could connect points across a
missing GNSS time interval. UTC rollbacks remain invalid. At exactly the
threshold no additional break is inserted; the next normally spaced point
stays in its new segment.

The real GPX codec, header, service header, package Makefile, existing test
and golden fixture were reconstructed from exact GitHub blob matches.
The existing package suite plus the new four-point boundary regression
passed GCC 14, Clang 17, Clang AddressSanitizer and UndefinedBehaviorSanitizer;
Clang static analysis also passed. The new regression failed against the
previous codec as expected. This verifies the GPX package on a trusted
reconstructed source subset, **not** the root `make check`, full linked
GPX/record/storage/ride integration, ARM target or GT-I5700/microSD.


## Rejected GPX output-length contract (2026-10-29)

Header, footer and point encoding now clear a non-NULL `*written` even
when another argument is invalid (missing output buffer, missing writer
or zero capacity). This prevents a stale length from a previous successful
call from being mistaken for newly encoded GPX. The output buffer itself
is not cleared; callers must consume bytes **only** on `SPICA_OK`.
A deterministic nine-scenario regression is included in `test_gpx.c`.
The source-matched GPX C module passed a separate local nine-scenario test
on GCC, Clang, Clang ASan/UBSan and Clang static analysis; the complete
in-repository `make test` and linked recorder suite remain unexecuted here.
There is no ARM or physical-device evidence from this change.

## Host GPX test cleanup (WP-1-02; 2026-10-29)

The GPX codec `make test` now starts cleanup before invoking the
compiler. A partial output left by a failed compiler is removed,
just as a failed test binary is removed. The root
`tests/test_gpx_make_cleanup.sh` fixture checks four independent
compiler/test outcomes with mock programs.

Verified on the host: unmodified Makefile leaked an incomplete
test binary; corrected Makefile passed 4/4 mock scenarios and
the fixture passed Bash syntax checks. No actual codec C
tests were run by this check; full linked repository tests,
ARM cross-build and physical-device validation remain pending.


This is the **host-only serialization/filtering** portion of WP-1-02. It
accepts normalized `spica_gps_fix_t` samples after the ride engine has
processed them, and emits bounded GPX 1.1 XML fragments into caller-owned
buffers. No heap, threading, filesystem I/O, guessed microSD path or Samsung
userspace dependency is involved. Header and footer are emitted separately.
The caller must choose durable recording storage and serialize GPX fragments in
order; no `.gpx` file is persisted by this codec yet.

- Only valid, non-stale fixes while recording are encoded. Invalid coordinates,
  speed, pre-2000/out-of-range UTC, timestamp rollback and duplicates are rejected.
- Configurable monotonic sampling interval, plausible-jump filter, and segment
  breaks after GPS gaps or when the caller reports pause/resume. Rejected
  samples do not modify the last accepted anchor.
- UTC output uses a Gregorian integer conversion, avoiding the 32-bit `time_t`
  limit around 2038. Negative coordinates and GPS elevation (only with nonzero fix quality) use
  bounded decimal formatting. No user-controlled XML strings are interpolated.
- `SPICA_ERR_AGAIN` means filtered sample or too-small output buffer;
  `*written=0` and the last accepted point is not advanced. The host caller
  must pass the same monotonic clock domain as the ride engine. Explicitly call
  `spica_gpx_break_segment` on manual/automatic pause transitions even if no GPS
  message is delivered while paused.
- The codec's jump limit should be set to match the ride engine's configured
  `max_step_speed_mps`; otherwise recording and ride metrics can disagree.

Verification: `make -C apps/bike/gpx test` or the central `make check` hook.
The golden GPX fixture covers XML prolog, two track points and UTC timestamps;
unit tests cover pauses/gaps, unrealistic jumps, duplicate/invalid fixes,
undersized buffers, coordinates around zero, elevation omission and 2040 UTC.

**Still TODO within WP-1-02:** journal-backed append/periodic checkpoint,
conservative torn-tail recovery, durable GPX finalization and a versioned ride
summary. The pre-existing `apps/bike/storage` journal is the intended
persistence primitive; it refuses checksum corruption and supports explicitly
recovering only torn tails. Do not mark this WP DONE until those capabilities
are implemented and tested. Cross-build and microSD/power-loss evidence remain
separate MANUAL work, and this module does not claim GT-I5700 validation.

## Journal replay/export contract (host-only WP-1-02 subpackage)

`scripts/gpx_journal.py` is a **read-only host recovery/export tool**, not
the on-device recorder. A future C writer must persist complete GPX fragments
inside the existing Gate 0B `SRL1` records (10-byte little-endian
magic/length/FNV-1a checksum header; payload length 1..512), using:

- `G1H:` followed by the **exact** `spica_gpx_header` bytes, once;
- `G1P:` followed by one **exact** `spica_gpx_encode` fragment per accepted fix;
- `G1F:` followed by the **exact** `spica_gpx_footer` bytes, once on finish.

The prefixes are part of the checksummed payload. Never split a single XML
fragment across records. A completed journal is converted with:

```sh
python3 scripts/gpx_journal.py ride.srl recovered.gpx
```

For a journal interrupted before its footer, use explicit
`--recover-tail` to export **only** complete, checksum-verified records.
No journal is modified or truncated by this tool. Checksum/magic corruption,
unknown record versions, invalid GPX or extra records after finalization are
rejected even in recovery mode. An existing destination is never overwritten.
The printed JSON is export/recovery metadata, **not** a full ride-summary record.

Host tests: `PYTHONDONTWRITEBYTECODE=1 python3 tests/test_gpx_journal.py`;
also run by `make check`. Python 3.9+ is required for this host tool only.
The portable POSIX C journal writer with exclusive creation, bounded G1* append,
periodic and explicit fsync checkpoints, and durable footer finalization is
implemented in `apps/bike/record`. Restart/replay after interruption, safe
completed/recovered GPX publication from the device, and a durable versioned
ride summary are **still missing**. No phone/microSD
power-failure guarantee or ARM cross-build evidence is claimed.

## Host exporter numeric consistency with the C probe

The host-only journal replay checks writer-compatible fixed-point coordinate
and elevation tokens, not just well-formed GPX XML and record checksums.
It rejects signed-zero coordinates, noncanonical elevation zero/padding, and
altitude outside the rounded C GPX writer limits (-10000.0 to 100000.0).
Boundary values and nonzero small negatives remain valid. Integer-scaled
range comparisons avoid float boundary ambiguity. Regression fixtures are
in `tests/test_gpx_journal.py`; execution still requires an accessible
checkout. This is not a claim of phone, microSD or cross-build validation.

## Host exporter source-snapshot consistency

The read-only SRL1 exporter now checks that a source journal's inode,
size, mode/link count, mtime and ctime stay unchanged during parsing.
It also rechecks the source pathname after the GPX staging file is
fsynced and before its no-clobber publication. If the source was replaced,
removed, appended to or edited, export fails without publishing a stale GPX;
the journal is never repaired or overwritten. This is a conservative
POSIX metadata check, **not** a cryptographic seal or a lock against
uncooperative concurrent writers. Export into a trusted output directory
and keep other writers stopped for reproducible recovery.

Run the associated deterministic host regressions with
`python3 tests/test_gpx_journal_source_snapshot.py`; `make check` runs
them when a full source checkout is available.

## Current-main compiled GPX host suite (2026-10-30)

The original C99 GPX package test was **actually compiled and run** with
GCC 14.2 and Clang 17: **PASS**. Clang AddressSanitizer and
UndefinedBehaviorSanitizer builds/runs of that same test: **PASS**;
`clang --analyze` on the GPX implementation: **PASS**. All required source,
header, test, golden fixture and Makefile bytes were transferred from the
GitHub `main` at `db70e721` and verified individually against Git blob SHAs;
no GPX code or fixture was changed to run these checks.

The execution host could not clone the full private repository, so this is
**real-source GPX package test evidence**, *not* linked
GPX/storage/record/SpicaBike integration or root `make check` evidence.
Storage/record/linked tests, ARM cross-build, phone and microSD testing are
still not executed here. See the [exact evidence manifest](../../../docs/evidence/WP-1-02-gpx-current-main-2026-10-30.md).
