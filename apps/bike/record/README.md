# WP-1-02 - durable GPX journal writer (third subpackage)

This C99/POSIX single-writer adapter connects the existing bounded GPX codec
to the Gate 0B checksummed `SRL1` append journal. It uses the established
`G1H:`, `G1P:` and `G1F:` payloads consumed by
`scripts/gpx_journal.py`. No heap, threads, guessed microSD path, device
firmware, or Python target runtime dependency is introduced.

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
segment. Accepted fixes append one checksummed record each. Automatic
checkpoints happen after an accepted fix once the interval elapses.
Call `spica_record_checkpoint` explicitly on pause/suspend or before
anticipated power loss; recording gaps with no accepted fixes do not trigger
a background fsync.

`spica_record_finish` appends exactly one footer and checkpoints it.
`spica_record_close` releases the journal but does NOT invent a footer.
Only a successful checkpoint reports durability at the OS/filesystem API
boundary, not verified microSD persistence through electrical power failure.
Storage errors retain Gate 0B status and errno, mark the instance failed,
and prohibit further recording. After failure use a new recorder and
separately inspect/recover the prior journal; do not blindly re-append.

## Verification

Run `make -C apps/bike/record test`. Strict C99 tests cover filtering,
pause-induced segmentation, checkpoint cadence, explicit checkpoint,
exclusive name/symlink protection, interrupted tails, checksum corruption,
clock rollback, lifecycle and directory-fsync failure. Python integration
tests invoke the *actual compiled C writer* and decode its journal with the
existing read-only exporter, including unfinished explicit recovery and
checksum rejection.

## Still outstanding in WP-1-02

No automatic on-device restart/replay, safe final GPX publication, versioned
ride-metrics summary, or verified physical storage durability is claimed.
Recovery/export is currently the existing explicit host-only tool. A later
small subpackage must complete those features before marking WP-1-02 DONE.
ARM cross-build and GT-I5700/microSD tests are distinct MANUAL evidence.
