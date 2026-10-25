# Architecture

## Strategy

SpicaOS separates the project into four layers:

1. **Boot/kernel layer** - the historical Linux 3.0 GT-I5700/S3C6410 board support.
2. **Minimal userspace** - Buildroot + BusyBox, initially without a desktop environment.
3. **Hardware services** - small interfaces plus host replay/simulation adapters and, only after physical evidence exists, GT-I5700 target adapters for networking, power, GPS, input, display, storage, audio and sensors.
4. **Spica shell** - a full-screen 320x480 UI designed for appliance-style use.

The project deliberately avoids a modern Android framework because memory, CPU and graphics overhead would work against the goal of a responsive dedicated device.

## Why the old kernel first

The `tom3q/spica-3.0` tree contains a dedicated GT-I5700 machine definition and `gt_i5700_defconfig`. It also contains Spica-specific support including battery, Bluetooth control, audio and other S3C6410-era drivers. Preserving that known hardware knowledge is initially more valuable than rebasing immediately onto a modern kernel.

A later kernel-upgrade experiment is allowed, but only after the hardware matrix is understood on the baseline kernel.

## Root filesystem and ABI

Buildroot is used to construct a compact userspace and cross-toolchain. The kernel remains a separate build so compiler compatibility problems are visible and can be solved independently.

The target kernel is from the Linux 3.0 era, so the userspace toolchain must not silently assume a much newer kernel ABI. The initial Buildroot configuration therefore pins Linux 3.0.101 userspace headers and uClibc-ng. This is deliberately separate from the exact device-kernel source revision.

The initial rootfs contains BusyBox plus a tiny diagnostic overlay. Networking daemons, SSH, graphics libraries and application frameworks should be added only when their bring-up package requires them.

## Hardware-service boundary

SpicaBike talks to hardware through small C interfaces for clock, storage, display, logical input, power and GPS. The interface layer owns lifecycle/error semantics while adapters own device-specific I/O.

The repository provides a bounded deterministic host simulator for these services. Replay/simulation can therefore exercise application logic before the physical GT-I5700 paths are known. The simulator is evidence for the interface behavior only; it is not evidence that a phone framebuffer, key, battery, storage or GPS binding works.

Target adapters remain separate and must use only paths/protocols recorded during physical bring-up. No guessed event numbers, sysfs nodes or proprietary GPS assumptions belong in the domain layer.

The first GPS implementation follows that boundary: a bounded NMEA RMC/GGA decoder consumes a generic byte source, fuses position/time/speed/course/altitude/fix-quality fields into the common GPS fix, validates NMEA checksums, and uses the monotonic clock service to flag stale data. The byte source is intentionally not bound to a device node or Samsung library; the physical GT-I5700 binding remains deferred until bring-up records what the phone actually exposes.

The input mapper likewise converts configurable, abstract key IDs and rectangular touch zones into logical key actions. Hold timing, repeats, bounded queue/backpressure and deterministic event replay are pure host-testable logic. The adapter deliberately contains no presumed GT-I5700 event codes, device paths or touchscreen driver assumptions; target binding is reserved for physical bring-up evidence.

## Crash-safe local storage

WP-0B-05 provides host-testable C99/POSIX storage primitives behind the hardware-service boundary. It takes a caller-opened directory handle rather than discovering a presumed GT-I5700 microSD path. For small settings it uses a bounded same-directory pending file, file fsync, atomic rename and directory fsync; a stale pending file requires explicit owner cleanup rather than automatic removal of unknown data. Post-rename directory-sync failure reports uncertain durability.

Ride data uses a single-writer, versioned, checksummed append journal with explicit checkpoints. Scanning distinguishes an incomplete final record from corrupted data: recovery may truncate only a torn tail and must not silently discard checksum/magic corruption. An append without checkpoint is not a durable record. The GPX serialization/ride policy is deferred to WP-1-02; device-specific microSD handling, filesystem flush reliability and power-loss behavior require later physical GT-I5700 evidence.

## Ride domain and metrics

WP-1-01 adds an allocation-free C99 ride-state engine independent of device access. The engine accepts normalized `spica_gps_fix_t` readings and caller-supplied monotonic timestamps; it does not depend on Samsung GPS/clock paths. GPS ground speed drives instantaneous/max speed and movement detection. Trip distance accumulates only from fresh, plausible successive geodesic positions while recording; small jitter, implausible jumps and broken fix sequences are excluded rather than interpolated. Moving time is capped at the configured GPS freshness boundary, while elapsed time includes pauses. An automatic pause uses a dwell threshold and higher-speed resume hysteresis; user-initiated pause never resumes automatically. Host replay is not physical ride evidence. GPX logging remains WP-1-02.

## GPX 1.1 encoding boundary (WP-1-02 partial)

The initial GPX codec is an allocation-free C99 formatter that transforms
validated, recording-state GPS fixes into bounded XML fragments. Its inputs
are the hardware-neutral GPS service type and caller monotonic time; there is
no filesystem access, 32-bit `time_t` dependency, microSD path, or background
process. Sampling, sanity thresholds, explicit pause/resume markers and stale
fixes control track-point and segment output. The caller must emit GPX header,
fragments and footer in order. Only static/golden/replay host evidence exists.

The codec alone does not provide durability. The subsequent C99/POSIX
persistence adapter now uses versioned checksummed Gate 0B journals with
periodic checkpoints, a separate read-only GPX semantic probe and explicit
clean-EOF restart. This **PARTIAL** WP still needs an authorized torn-tail
workflow, safe final/recovered GPX publication, versioned ride summary and
ride-owner startup integration. Actual microSD fsync and sudden power-loss
behavior remain MANUAL phone evidence.

## Host-only journal GPX export/recovery (WP-1-02 partial)

The host script `scripts/gpx_journal.py` defines a small versioned
`G1H:` / `G1P:` / `G1F:` envelope inside the existing checksummed
`SRL1` storage records. Payloads carry the exact XML fragments produced by
the GPX codec. It reconstructs a GPX document only after verifying each
record, its sequence, bounded point grammar, coordinates and complete XML.

Interrupted *tail* records may be ignored **only** on explicit export in
recovery mode; the source journal remains unchanged. A complete record with
bad checksum/magic or an unexpected payload is never silently repaired.
Recovered GPX files are published as new files with fsync and no overwrite;
stdout JSON is recovery metadata, not the ride metrics/summary. The tool is
host-only, uses Python, and is not a phone storage binding. The companion
`apps/bike/record` C99/POSIX adapter now uses an exclusively reserved caller-
relative file to append exactly these three checksummed payload types. It
checks the header and completed footer with file + directory fsync, performs
periodic and explicitly requested checkpoints, and refuses writes after a
store/flush failure. Codec state advances only after successful append, while
partial records remain on disk for explicit inspection rather than silent
repair. This is a host-tested persistence boundary, not verified phone storage
or automatic crash restart: in-device replay/reopen, GPX publication, final
ride summary and physical microSD evidence remain pending.

## Read-only GPX journal replay boundary (WP-1-02 partial)

`apps/bike/record/src/spica_record_probe.c` adds a bounded, allocation-free,
read-only C99/POSIX scanner for caller-relative SRL1 journals. Unlike the
generic storage scan, it validates both checksums and the versioned GPX
fragment grammar, sequence, UTC dates, positions and segment transitions.
It reports a verified prefix, completed versus unfinished track, last UTC
anchor, and whether a final record is incomplete. A torn tail after a
completed footer, a bad complete checksum, invalid point or out-of-order
record is corruption, never silently repaired. No phone storage path or
device hardware is assumed. The returned last UTC anchor is insufficient
by itself to recreate the previous monotonic sampling clock; resume must
start a fresh segment after explicit owner-approved recovery and re-open.
This API performs no mutations and is not itself a working crash restart
or proof of physical microSD durability.

## Battery and display power policy

WP-0B-06 introduces a bounded allocation-free C99 monitor and advisory display policy without interacting with a battery, sysfs, backlight or scheduler. A future verified target adapter supplies battery presence, optional percentage, charging state and external power as explicit values including UNKNOWN. Normalization rejects invalid and out-of-order samples; missing, failed, stale or clock-rollback readings cannot be treated as fresh battery evidence.

The display policy returns only KEEP/DIM/BLANK recommendations with explicit inactivity thresholds and a keep-awake override. Screen blanking is opt-in (disabled by default); low-battery warnings require fresh percentage data and no known external supply. The SpicaBike caller retains control of actual display actions and ride-time safety. Hardware paths, backlight behavior, charging semantics and real battery runtime remain MANUAL GT-I5700 evidence, with physical adapter work gated by WP-0B-07 and WP-0B-08. The coarse power type in the original service contract is not silently reinterpreted as this richer model.

## Graphics

The first UI path is framebuffer-based. OpenFIMG is kept as a later reference for FIMG-3DSE acceleration; accelerated graphics are not a dependency for first boot.

WP-0B-04 adds a portable, bounded C99 RGB565 software canvas: caller-owned pixels, width/height/stride validation, clipped primitives, a tiny bitmap font, and deterministic 320x480 host snapshots. The canvas produces the existing `spica_frame_t` value for a future display adapter. It does not open device files, assume the physical framebuffer byte order, or validate phone refresh/page-flipping behavior. Those details remain manual GT-I5700 evidence.

The WP-1-02 host SpicaBike choice page renders the already validated
startup/action policy through the same 320x480 RGB565 canvas. It is a
bounded synchronous consumer of `spica_record_flow`: a logical input event
is passed to the one-shot flow and then the view is redrawn. An invalid
screen surface refuses dispatch before persistent action. The page conveys
non-durable post-restart odometry as SESSION DATA ONLY, warns before leaving
an unfinished journal, and never guesses filesystem or physical key paths.
It does not replace the future service-bound event loop or target adapter.

Hardware-facing paths such as framebuffer nodes, input event devices, battery sysfs entries and GPS protocol/device bindings must come from recorded GT-I5700 bring-up evidence. Domain code and host tests must not depend on guessed Linux device numbers or Samsung-specific userspace behavior.

For the first SpicaBike release, the minimal userspace may start SpicaBike directly. A general multi-module SpicaOS launcher is a later shell/polish feature and is not required to prove the bicycle-computer MVP.

## Artifact policy

Early artifacts are intentionally not branded as flashable firmware. A release becomes flashable only after the exact boot image format, partition map, recovery flow and device backup procedure are tested on the actual phone.

## Conservative GPX journal continuation (WP-1-02 partial)

A restart-aware C99/POSIX adapter now reuses the existing record probe and
Gate 0B append journal for **explicit** continuation of a clean, unfinished
G1H/G1P* stream. It will not infer that a journal is safe from SRL1 checksums
alone: GPX semantics, point order, UTC timestamps and footer state are checked
twice. Reopen validates inode/size, takes a nonblocking advisory writer lock,
and checkpoints before returning a writable recorder. Only cooperating writers
are serialized; the higher-level owner must still enforce a single writer.

Because the monotonic counter cannot be transported across reboots, the codec
restores persisted UTC/position/point/segment state but resets its monotonic
sampling anchor to the new clock and forces a GPX segment boundary for the next
point. Resume does not itself start the ride-state machine or bind to real GPS.
Torn tails and fully corrupt/finished journals remain read-only errors at this
API boundary. Any repair must be a separate, explicit, authorized operation
after a GPX-level probe; only a verified trailing partial record may be
discarded. Safe published GPX, ride-summary persistence and automatic startup
flow are still outstanding. No phone/microSD power-failure durability evidence
is claimed.


## Owner-authorized GPX tail salvage (WP-1-02 partial)

A separate C99/POSIX `spica_record_repair_tail` operation requires a
GPX-semantic `spica_record_probe` result reporting an incomplete final
SRL1 record, plus owner-supplied expected valid-prefix and full-file byte
counts. It refuses corrupt complete records and any finalized ride. It
performs a second validation under a nonblocking advisory writer lock,
requires the entire GPX semantic prefix snapshot to agree between probes,
and compares inode, size, mtime and ctime through a caller-owned directory
before discarding the explicit incomplete tail. These conservative
checks detect many non-cooperating rewrites without replacing the
single-writer requirement. File and directory fsync plus
clean re-probe are required before reporting success; durability failures
require renewed inspection. This is opt-in, never automatic at boot, and
does not establish physical microSD power-loss durability. Concurrent
uncooperative writers remain outside the lock contract.

## GPX no-clobber publication (WP-1-02 partial)

The C99/POSIX publisher converts a semantically validated GPX journal into
a NEW complete or explicitly recovered GPX file in a caller-opened directory.
Bounded checksummed streaming, a nonblocking advisory writer lock, source
identity and semantic re-probe, an exclusive pending file, atomic linkat
(no clobber), and fsync of file and directory keep journal data immutable
and surface uncertain durability. An unfinished export requires explicit
authorization and gets a synthesized footer without modifying source bytes.
Physical microSD power-loss reliability is not established by host fsync.
Ride-owner integration and versioned ride summary remain outstanding.


## Persisted GPX ride-summary boundary (WP-1-02 partial)

After a successful journal-to-GPX publication, an independent C99/POSIX
summary writer stores a versioned `SPICA_RIDE_SUMMARY_V1` sidecar with
checksummed ASCII fields for ride status, source point/segment counts,
last GPS UTC, and (for STOPPED normally finished rides) bounded ride-engine
distance, elapsed/moving time and average/maximum speed. It uses caller-
owned directory descriptors and exclusive pending/atomic no-clobber link
plus fsync; it does not overwrite recorded GPX data. Summary checksums
detect accidental corruption, not malicious modifications.

A recovered journal has no trusted durable ride-engine metrics; its
summary explicitly stores `unavailable` for distance, speed and timers.
The API does not claim reconstructed odometry, bind GPS to phone hardware,
or automatically attach to ride startup. The owner must ensure the GPX
and returned publication metadata belong to the same recording and must
stop writers before saving the sidecar. Post-link durability-unknown
requires inspection, not automatic retry. MicroSD power-loss behavior
still requires physical evidence.

## Fresh-ride ownership (WP-1-02 ninth subpackage)

`spica_record_owner` is a one-shot portable C99 coordinator for a **fresh**
SpicaBike ride; it is not a target boot daemon. The caller supplies the
already-open directory descriptor, three distinct new filename components,
validated ride/GPX configurations and monotonic clock. Creation and durable
checkpointing of the journal precede starting the ride engine. Each GPS fix
is passed to the ride engine first, then the journal/GPX codec, so manual
and automatic pause create track-segment boundaries. Pause checkpoints are
explicit; periodic checkpoints follow the existing accepted-point policy
without adding background polling.

The successful stop order is ride STOPPED, checksummed GPX footer with
checkpoint, writer close, new no-clobber GPX publication, and new versioned
finished-ride summary. Any persistence failure is terminal for this
coordinator. It does not erase an interrupted journal, retry an uncertain
atomic publication, or silently recover a torn tail. The caller retains
ownership of the directory and selects names and destination.

Only new sessions are currently orchestrated. A restarted journal may be
continued explicitly by the lower-level API, but its previous trip metrics
are not durable: a future startup coordinator must never publish partial
post-restart metrics as a complete original ride. Read-only probe,
owner-authorized recovery and real cross-module interruption tests still
belong to the remainder of WP-1-02. No inferred GT-I5700 path or physically
validated device storage behavior is introduced.


## Explicit recovered-ride orchestration (WP-1-02 tenth subpackage)

A small C99 startup-recovery coordinator composes the existing read-only GPX
semantic probe, no-clobber recovered GPX publisher and checksummed summary
writer. A caller must hold an earlier inspection snapshot, explicitly approve
salvage and guarantee the previous writer is closed. The coordinator re-probes
before publication, refuses changed/corrupt/finished journal state, verifies
known summary/pending destination conflicts and then exports only the verified
prefix. It never truncates a torn tail or mutates the original journal.

Because the journal contains no durable ride-engine odometry, only a
`recovered` sidecar with explicitly unavailable ride metrics is legal. GPX
and summary are not a single transaction: partial publication on failure
requires separate inspection, not automatic retry. Actual file identity and
atomic no-clobber durability checks remain with the lower-level publisher and
summary primitives. This is host/domain logic, not a GT-I5700 startup daemon.
The new isolated mock/host POSIX fixture is not a replacement for a
real-module restart/failure test or physical microSD evidence.

## GPX startup-choice boundary (WP-1-02, partial)

The new `spica_record_startup` coordinator acts only on a caller-selected
relative GPX journal in a borrowed directory descriptor. Read-only
inspection classifies missing, completed, clean-unfinished,
torn-unfinished and unsafe journals. Only an explicit owner action may
salvage a recoverable journal or abandon it in favor of an independently
created ride; both use the existing publication/new-ride safeguards.
The scan does not make the old journal safe to overwrite, and approval
does not bypass the recovery coordinator's second probe. Corrupt
journals are left for manual inspection. This boundary has no device
paths, boot hook or implicit clean-journal continuation. Prior trip
odometry cannot be reconstructed from the GPX journal and must not be
represented as complete after restart.

## Explicit clean recording continuation (WP-1-02 partial)

An owner-approved clean unfinished GPX journal can now pass through read-only
startup classification, same-file/same-prefix reinspection, the existing
nonblocking locked `spica_record_resume` and a restarted ride-owner session.
The journal's GPX codec restores persisted point/UTC anchors and splits the
next segment. The ride engine intentionally begins a fresh monotonic epoch,
so its odometry/timers describe only the post-restart session. A finalized
GPX after continuation uses an explicit `continued_after_restart` summary
with unknown full-trip metrics, not guessed historic values. Unknown or torn
sources are never automatically truncated. This is portable host logic,
not a phone boot hook and not evidence of real microSD power-loss safety.

## SpicaBike startup runtime hand-off (WP-1-02 partial)

A one-shot `spica_record_runtime` holds a read-only startup inspection and
exposes distinct, explicit caller-driven actions: start a separate ride,
continue an unchanged clean unfinished journal or recover a GPX with unknown
whole-trip metrics. It never guesses an old monotonic clock or launches a
ride automatically. After a delegated mutation error, its state becomes
FAILED so a UI cannot silently retry a potentially half-published file.
No event loop, hardware adapter or device-specific boot path is present.

## Host-driven ride event bridge (WP-1-02 partial, 2026-10-24)

The one-shot `spica_record_runtime` also accepts normalized host-supplied
clock ticks, GPS fixes, pause, resume, stop and interruption once the
operator has selected a ride. It exposes COMPLETE and INTERRUPTED terminal
states and fails closed after storage errors, so a future UI can distinguish
a successfully published GPX from a still-unfinished journal. Ordinary
invalid/filtered telemetry does not become an implicit destructive retry.
The caller still owns the borrowed directory descriptor and must preserve it
for the full recording. Tests cover transitions with mocks and add real-source
startup-to-finish/recovery scenarios to the integration target. There is no
boot hook, GT-I5700-specific input or storage path, or claim of verified
physical durability.

## Logical input choice boundary (WP-1-02 partial)

`spica_record_flow` is a small static C99 consumer above the one-shot
`spica_record_runtime`. It translates only normalized logical input
events, never physical keycodes, into explicitly approved choices. A
replayable projection (`options`, `selected`, `confirm_abandon`) can
feed a future renderer without coupling crash-safe recording to UI or
GT-I5700 adapters. Unfinished-journal abandonment uses a second consent;
failed storage operations require a new inspection before a later retry.
This is not a device boot hook or a completed screen implementation.

## Service-backed startup/replay bridge (WP-1-02 partial)

The bounded `spica_record_service_loop` composes the existing
`spica_record_flow` and RGB565 status screen with the hardware-neutral
Gate 0B service table. It starts and stops those services, polls one
normalized key event and one GPS fix per host step, reads monotonic
time, and presents a frame only after a meaningful screen transition.
Inputs must include a release between fresh presses; read-only or
unavailable storage prevents explicit CONFIRM. Faulted service state
does not retry mutations; a new inspected flow is required for later
decisions. The caller supplies all directories, filenames and pixels.
Stopping services is not a GPX commit: the caller must explicitly
stop or interrupt any live recording first. None of this establishes
a verified GT-I5700 display, keypad, GPS or microSD binding.

The service-backed startup loop uses a validated monotonic clock sample
for a confirmed ride action, even when its logical input event sat in a
host/input replay queue. It rejects events claiming a future timestamp,
and its GPS bridge distinguishes benign rejected samples from an actual
FAILED runtime or unexpected error; those faults stop further dispatch.
This change does not strengthen microSD durability or establish a
device-specific service implementation.

## Explicit service-fault interruption boundary (WP-1-02 partial)

The service-backed host loop latches normal input/GPS dispatch after a
service failure, but exposes a separate owner-requested
`spica_record_service_loop_interrupt` operation while the runtime is still
RECORDING. It invokes the one-shot recorder interruption without publishing,
truncating or repairing a journal, then best-effort redraws the status page.
A recorder close error is terminal. A display error can be returned after the
journal has already closed, distinguished by INTERRUPTED runtime state.
Service teardown remains caller-owned. This is host-service policy, not
physical GT-I5700 fault/durability evidence.

## Idle-GPS journal checkpoint semantics (WP-1-02)

The SRL1 GPX recorder now tracks whether a successful append is still pending
a file-and-directory checkpoint. The running SpicaBike service loop invokes the
ride owner on every validated monotonic clock tick, even without a new GPS fix.
If the journal is dirty and the checkpoint interval has elapsed, that tick
calls the same explicit journal checkpoint operation used by point writes.
A successful checkpoint clears the dirty flag; a quiet, clean journal never
repeatedly fsyncs. Sync failure remains terminal for the live owner: close
the unfinished journal without inventing a GPX footer or publication and
require explicit inspection/recovery. This is a host/POSIX durability policy,
not proof of GT-I5700 microSD power-loss persistence or a target GPS binding.

## Host GPX exporter staging safety (WP-1-02 partial)

The host-only `scripts/gpx_journal.py` exporter publishes verified GPX via
an exclusive temporary output, file fsync, same-directory no-clobber hardlink,
and directory fsync. The temporary filename is checked against its held
descriptor (regular file, single link, device/inode, size, mtime and ctime)
after writing and before linking. Link creation does not dereference
source symlinks; failed output cleanup only removes its own staged inode.
This guards deterministic pending-name substitutions but **does not make
an untrusted writable output directory race-free**. It is not a GT-I5700
target-side adapter or physical microSD persistence evidence.
