# SpicaOS Bike Computer

## Goal

Turn the Samsung Galaxy Spica GT-I5700 into a self-contained offline bicycle computer, not merely a phone running a cycling app.

The base product should work without a SIM card, cloud account or paired smartphone. Core ride data, route display and recording should continue to work offline.

## Why this target fits the hardware

The GT-I5700 combines several useful components in one enclosure:

- 320x480 color touchscreen;
- physical buttons and D-pad suitable for use while riding;
- built-in GPS;
- compass and accelerometer;
- microSD storage;
- removable battery and microUSB power;
- an 800 MHz ARM11-class application processor.

The main constraints are old Bluetooth, limited memory, an old display that may be difficult in direct sunlight, and the lack of a barometric altimeter.

## Product concept

SpicaBike should boot directly to a high-contrast ride dashboard rather than a general-purpose desktop.

A typical ride flow:

1. Power on.
2. Acquire GPS.
3. Select a saved GPX route or choose free ride.
4. Press START using a physical key.
5. Ride with one-button page switching.
6. Automatically pause when stationary.
7. Record the track to microSD.
8. STOP and save a ride summary.

Touch is useful for setup and map interaction, but every essential riding action should be possible with physical keys.

## Core data fields

### Directly feasible from GPS/time

- current speed;
- average speed;
- maximum speed;
- trip distance;
- elapsed time;
- moving time;
- current coordinates;
- GPS heading/course;
- UTC/local ride time;
- satellite/fix status if exposed by the GPS stack;
- GPS altitude, clearly marked as non-barometric.

Speed should be derived from the GPS receiver's reported ground speed when available, rather than differentiating successive coordinates in userspace.

### Derived metrics

- distance remaining on a loaded route;
- estimated time to route end;
- pace relative to a target average;
- off-course distance;
- bearing to the next route point;
- automatic stop/start;
- laps or manual segments;
- route progress percentage.

## Dashboard pages

### Page 1 - Ride
Large values for:
- speed;
- distance;
- moving time;
- average speed.

### Page 2 - Navigation
- offline map;
- current-position marker;
- GPX route line;
- direction of travel;
- distance remaining;
- off-course warning.

### Page 3 - Route profile
- elevation graph from the loaded route;
- current position on the profile;
- ascent remaining;
- next climb;
- distance to summit.

This page should use route elevation data rather than pretending the phone has a barometric altimeter.

### Page 4 - Ride details
- max speed;
- elapsed vs moving time;
- coordinates;
- GPS fix quality;
- battery level.

## Offline maps

### Recommended first implementation

Use maps prepared on a PC and copied to microSD.

The first implementation should favor simple rendering over generality:
- raster tiles, MBTiles, or a Spica-specific preprocessed tile pack;
- north-up map first;
- a small number of zoom levels around the selected riding region;
- GPX overlay rendered separately from the base map.

This avoids requiring Internet access or expensive on-device OSM parsing.

### Later implementation

A compact vector-map format is realistic once framebuffer performance and available RAM are measured. The source OSM data can be converted on a PC into a format optimized for Spica.

Vector maps would provide:
- smaller regional map packages;
- cleaner zooming;
- dynamic styling;
- possible street/path names;
- track-up rotation without rotating raster images.

Full on-device route calculation should not be an MVP requirement. Following a preloaded GPX route is much cheaper and more reliable on this hardware.

## Navigation

MVP:
- show loaded GPX route;
- snap visual progress to nearest route segment;
- show distance remaining;
- off-route warning;
- arrow/bearing back to the course.

Later:
- course-point instructions from GPX/TCX when available;
- automatically generated simple turn cues during route preprocessing on a PC;
- optional local route recalculation only if benchmarks show it is practical.

## Elevation

The GT-I5700 does not provide a known pressure/barometric sensor, so GPS-derived altitude will be noisy.

A better cycling solution is to preprocess the planned GPX route on a PC using elevation data. The phone can then display:
- route profile;
- ascent remaining;
- current climb;
- climb length;
- distance to summit;
- average gradient for the upcoming section.

For free rides, total ascent should be treated as approximate unless a robust GPS-altitude filter is developed.

## Recording

In the service-backed startup flow, logical key presses and releases are
ordered by their original monotonic event timestamps per key. A late older
release cannot free a newer held key or count as the release required for
two-step confirmation before leaving an unfinished ride. An unmatched
release is never consent. Permitted actions still execute using the current
validated service clock, not the queued key timestamp. This is a host
input-safety contract, not verified GT-I5700 key behavior.

An explicit timestamped pause establishes a cutoff even before the first
recorded GPS point. Queued earlier/equal-time fixes after such a pause must
not become the first track point; only a strictly later fix can start the
track. This is host GPX serialization policy, not evidence from GT-I5700.

An accepted timestamped pause establishes a monotonic cutoff until the
next GPX point. A buffered GPS fix delivered late with a timestamp at
or before that pause is rejected without adding a journal record, moving
the point anchor or consuming the pending segment break. Older repeated
pause notifications cannot roll back the cutoff. The untimed low-level
segment-break helper still requires the caller to order its events.
This is host serialization policy, not observed GT-I5700 hardware behavior.

For points on the same GPX track segment, plausibility compares displacement
against the shorter elapsed interval reported by the monotonic clock and the
receiver's UTC time. A slowly advancing UTC clock cannot license a spatial
jump. Large gaps in either clock instead start a new track segment. This
is a host-side serialization rule, not tested GT-I5700 GPS behavior.


Out-of-order non-recording notifications are ignored by the GPX codec when
their monotonic time is older than the most recent accepted track point:
INVALID is returned without a segment break or output. A pause at exactly
the last accepted timestamp still marks the following point as a new segment.
This is host-tested serialization policy, not measured GT-I5700 GPS behavior.


The GPX track-point codec treats a forward GPS UTC interval longer than
its configured maximum gap as a track-segment boundary, even when the
host monotonic timestamp has advanced by only one normal sampling tick.
This prevents a GNSS timestamp discontinuity from being drawn as a
continuous ride; a UTC rollback is still rejected. This is deterministic
host codec behavior, not a claim that the GT-I5700 GPS clock was tested.


At the generic SRL1 journal boundary, failure to fsync either the file or
its containing directory now latches a terminal writer fault: the same open
handle cannot append or checkpoint again. A later successful sync is not
evidence that the earlier failed checkpoint was durable. The owner must
close and inspect/recover explicitly. This is a host-side policy, not proof
of sudden-power-loss behavior on the GT-I5700 microSD.

The ride engine can reject malformed or stale GPS data before GPX encoding.
During recording, such rejected fixes still supply their current monotonic
clock to the journal durability policy: previously accepted dirty track
points may be checkpointed when due, but rejected fixes never create points
or move the GPX position anchor. Fsync failure is terminal for the ride owner.
This is a host-side contract, not measured GT-I5700 microSD power-loss safety.

Invalid in-recording GPS fixes are also a chance to checkpoint earlier accepted G1P journal records once the durability deadline passes. A rejected fix is never logged or counted as a new point; successful sync retains the INVALID result, and a failed sync reports terminal IO. This host-only policy does not add a background timer or guarantee electrical power-loss durability on microSD.

Out-of-order pause/no-recording GPX events are rejected before they can
mark a segment boundary when their monotonic time precedes the latest
accepted trackpoint (even if it is later than the last file checkpoint).
Only a current pause is allowed to split the next track segment. This is
host-side recorder policy, not proof of physical GT-I5700 timing; the
checked-in full recorder regression awaits a complete-source test run.

WP-1-02 host recorder now checkpoints pending GPX journal bytes when an
in-recording GPS fix is filtered by the GPX sampling interval and the durability
deadline has elapsed. The filtered fix remains excluded from the GPX track;
a failed file/directory fsync latches the recorder error instead of returning
a harmless AGAIN. No background polling or verified microSD durability is
implied. Deterministic real-module regression cases were added but await
complete-checkout execution; only an isolated host-policy model ran.

C GPX and ride-summary no-clobber publication now validates link counts
across both directory synchronization boundaries: two links while its
pending name exists, and one after removing that name. A competing extra
hardlink yields uncertain durability, never a confirmed saved ride. Two
deterministic host race fixtures per C publisher were added; only an
isolated POSIX predicate harness has run, not the full linked application
or physical microSD power-loss tests.

The host-only GPX exporter now also rejects unexpected additional hardlinks
at publication boundaries: exactly two references (output and pending name)
are expected before pending cleanup and one after final directory sync.
Unexpected link counts return PublicationUncertain rather than certifying a
saved ride. When detected before cleanup, staging evidence is kept; this
is not a lock against concurrent writers and is not physical microSD proof.
An extracted source-matched host function passed three POSIX cases; the
checked-in full-suite regressions have not run on a full checkout.


The host-only journal-to-GPX exporter also rechecks the journal source
after both output directory syncs, not only before linking the new GPX.
A source that changes after the destination becomes visible makes the
publication uncertain, rather than a confirmed export; it preserves the
pending name if the first sync detects the fault. Host POSIX reproduction
covers both boundaries, but linked project and phone tests remain pending.

The C no-clobber GPX publisher additionally rechecks the original SRL1
journal by both its held descriptor and its directory name after each
post-link directory synchronization. If an uncooperative writer appends or
replaces the journal during publication, the output remains visible but its
durability/result cannot be certified: the caller receives
DURABILITY_UNKNOWN, with no confirmed ride metadata and with pending
evidence preserved if the first sync has not yet been cleaned up. The
GNU/Linux host regression for this behavior is checked in but not yet
executed against the complete source tree; this is not phone durability
or a lock against hostile directory races.

Post-link sidecar publication now also rechecks the *source GPX* after
both directory fsyncs, not only the newly published summary name. If the
GPX changes, disappears or is replaced after the sidecar hard link becomes
visible, the result is DURABILITY_UNKNOWN: the sidecar cannot certify the
earlier ride snapshot. The output and remaining staging evidence require
inspection; no automatic retry or recovery is authorized. GNU/Linux host
fault fixtures cover GPX change during both sync boundaries, but full
linked repository execution and physical microSD durability remain pending.


A GPX publisher result is usable as ride metadata only when publication
returns SPICA_STORE_OK. In particular, a post-link descriptor-close error
returns DURABILITY_UNKNOWN and clears the output `spica_record_publish_info_t`;
callers must inspect the existing GPX rather than treating prior metadata as
proof of completed storage. The new in-repository fault regression is pending
execution on a complete host checkout; actual microSD durability remains MANUAL.


The C GPX publisher additionally confirms that the pending name still
belongs to its staged inode after the first directory fsync and before
staging cleanup. If an external actor removes or replaces that pending
name, publication becomes uncertain, foreign entries are preserved, and
the existing GPX must be inspected rather than blindly retried. This
does not eliminate a hostile final check/unlink race in an untrusted
directory. Only isolated host-policy tests have run; the checked-in
linked fault-injection fixture and physical microSD durability are pending.

The C99/POSIX GPX publisher now treats a changed published GPX name as an
unknown outcome, even if its directory fsync calls succeeded: after each
post-link sync it checks for the same regular file, size and modification time
as the staged GPX. A first-sync mismatch keeps the pending hardlink for
inspection; a second-sync mismatch cannot recreate an already removed
pending name. The caller must inspect the published output before retrying.
This is a host-filesystem safety guard and does not prove crash durability
on the GT-I5700 microSD or safety against a malicious concurrent writer.
The new checked-in C fault tests await complete-source host execution.

The host-only GPX journal exporter now enforces the same canonical numeric
contract as the C read-only journal probe: no negative-zero latitude or
longitude; no padded, negative-zero or out-of-range elevation; legal rounded
elevation endpoints and small negative nonzero coordinates remain accepted.
A checksum-valid SRL1 journal is not sufficient evidence for export if its
G1P XML could not have been emitted by the SpicaBike GPX writer. This is
host-side replay validation, not device or microSD durability evidence.



The read-only journal probe accepts only the coordinate spelling
generated by the seven-decimal GPX writer. A zero value must be serialized
as 0.0000000, never as -0.0000000: the writer rounds first, then chooses
the sign. Small representable negative positions remain valid. This
checks canonical GPX journal evidence during host replay and recovery,
not GPS precision or physical microSD durability.


The C recorder object is single-use once it acquires a GPX journal, whether
started fresh or continued after a clean restart. Closing an unfinished ride
does not authorize reusing the same in-memory recorder for a second journal;
an explicitly initialized new object and owner-controlled recovery are required.
Rejected reuse performs no journal creation, continuation or storage mutation.
Acquisition also consumes the object if an attempted continuation later
fails the advisory writer lock, re-probe or initial checkpoint: a closed
failed-attempt handle does not authorize an immediate retry of that object.
A refusal during read-only validation before opening a journal does not
consume the object. Reinitializing after inspection is an explicit owner
action, not an automatic retry or repair.
This is host-side lifecycle policy, not physical microSD durability evidence.


The read-only GPX journal probe requires canonical, writer-compatible
one-decimal elevation values. Checksummed records containing out-of-range
altitudes, leading zeros or negative zero are not safe recovery inputs.
The serialized rounded endpoints -10000.0 and 100000.0 remain accepted.
This is host-level semantic validation, not physical GPS accuracy evidence.


The service-loop teardown/startup guard now also checks the inner SRL1
file and directory descriptors, not only the outer recorder OPEN flag and
owner/runtime state. An unexpected retained descriptor prevents service
stop or startup retry after an error; an operator must inspect the state.
No journal is automatically closed, repaired or deleted by this guard.
Host mocks are not proof of actual microSD power-loss behavior.

The live recorder runtime now applies the same in-memory journal
lifecycle invariant to startup and event dispatch as the read-only metrics
snapshot: ACTIVE must have an open unfinished healthy writer; COMPLETE
must have a closed finalized writer; INTERRUPTED must have a closed
unfinished writer. It refuses a new event when those states disagree, and
also detects a delegated operation that leaves contradictory state.
The resulting IO failure latches the runtime rather than issuing a second
journal action or claiming a successful ride. An already inconsistent
state requires explicit inspection; it is not automatically closed or
repaired. These protections do not establish physical microSD durability.

The read-only ride dashboard metrics snapshot also checks recorder lifecycle,
not merely the public runtime state. A live session requires a healthy, open,
unfinished journal; a completed/published session requires a healthy, closed,
finished journal. Inconsistent ownership and file state produces unknown
metrics, not an apparently recorded or saved trip. This is an in-memory
consistency check, **not** proof of a durable microSD flush or a physical ride.

The device-neutral ride runtime fails closed if its recorder reaches FAILED
or reports unknown storage durability: callers see an I/O failure rather
than a success, retry hint, ordinary invalid GPS sample, end-of-stream or
service-unavailable status. This includes contradictory delegated results:
the runtime cannot advertise a harmless queue outcome after its owner has
failed. It retains the original storage code and errno for explicit
inspection, without automatic retry or hardware assumptions.
A live owner returning END, UNAVAILABLE or NOT_STARTED is also treated as a
terminal runtime I/O fault even if the owner still reports ACTIVE and the
storage status is OK; only OK, AGAIN and a genuinely rejected INVALID sample
remain nonterminal. This rule is independent of physical-device evidence. This is
host-policy behavior, not physical GT-I5700 microSD power-loss evidence.

A terminal FAILED runtime is not proof that an unfinished GPX writer has
closed. Service shutdown must also refuse an ACTIVE ride owner or any still-open
recorder, leaving explicit inspection and safe closure to the operator rather
than silently orphaning journal state.

Initial format: GPX.

Requirements:
- append-safe recording;
- periodic flush to microSD;
- recover a ride after power loss;
- timestamped files;
- ride summary stored separately.

FIT export can be added later for easier import into cycling services, but GPX is simpler for initial bring-up.

## Sensors and connectivity

### Built into the phone

Expected useful inputs:
- GPS;
- compass;
- accelerometer;
- physical keys;
- battery status.

Possible accelerometer uses:
- wake screen on movement;
- crash/event marker experiments;
- rough-surface logging experiments.

### Modern external cycling sensors

The phone's Bluetooth generation predates BLE, and it has no native ANT+ radio. Therefore modern BLE/ANT+ heart-rate, speed, cadence and power sensors should not be part of the base MVP.

Optional later solution: **SpicaBridge**.

A small ESP32-class bridge can:
1. pair with BLE heart-rate/speed/cadence/power sensors;
2. normalize the readings;
3. send a tiny telemetry stream to Spica over Bluetooth Classic SPP or Wi-Fi.

Example protocol:

```text
HR,142
CAD,88
SPD,27.4
PWR,214
```

This preserves Spica as the display/logger while delegating modern radio compatibility to inexpensive external hardware.

## UI principles

- 320x480 portrait first.
- Very large digits.
- High contrast.
- No small touch targets while moving.
- Physical-key page changes.
- Minimal animation.
- Screen refresh only as often as useful.
- Map rendering and telemetry acquisition must be independent so map lag cannot interrupt ride recording.

## Power

The initial 320x480 ride pages include a readable LOW BAT warning when
a supplied, normalized battery percentage is 15% or lower and the
charger is not reported active. The warning appears or clears immediately
on a threshold/charging transition; other percentage updates use the
normal bounded page-refresh cadence. Unavailable or stale battery values
are shown as unknown, not inferred as low battery. The label is present
in the high-contrast sunlight layout as text (not color alone). This
is host/UI policy only: GT-I5700 battery status bindings and physical
display tests require actual device evidence.

The original battery is small by modern navigation standards and will likely have aged significantly.

Power strategy:
- keep cellular modem disabled unless explicitly required;
- disable Wi-Fi/Bluetooth when unused;
- GPS at a practical update interval;
- reduced display brightness where readable;
- screen-off data recording mode;
- external USB power for long rides.

Actual runtime must be measured on the user's physical battery; estimates should not be treated as product requirements.

## Outdoor limitations

The display is the largest practical risk. Independent historical reviews describe weak sunlight legibility.

Therefore the bike UI should include:
- white/black high-contrast themes;
- very large typography;
- optional mostly-text dashboard;
- map page used when navigation is needed rather than permanently displayed;
- physical buttons so operation does not depend on touchscreen visibility.

Weather resistance and a secure handlebar mount are also hardware tasks, not software problems.

## Roadmap traceability

The product requirements above are tracked explicitly in `ROADMAP.md`:

- GPS/NMEA and host replay: WP-0B-02; verified phone bindings: WP-0B-08 after physical bring-up.
- Ride state, speed, distance and time metrics: WP-1-01.
- Crash-resilient GPX recording and ride summary: WP-1-02.
- 320x480 dashboard and physical-key operation: WP-1-03 and WP-1-04.
- GPX course parsing, offline maps, route progress/off-course guidance and elevation: WP-1-05 through WP-1-08.
- Settings/persistence plus route selection and ride-storage UX: WP-1-09 and WP-1-10.
- Direct appliance-style startup into SpicaBike: WP-1-11.
- Physical ride acceptance: WP-1-12.
- Wi-Fi/Bluetooth, SpicaBridge, external sensors and optional built-in compass/accelerometer use: deferred Gate 2.
- Laps/segments, richer turn cues, FIT export and vector/local-routing experiments: deferred FUTURE packages.

This mapping keeps design ideas from silently becoming untracked requirements.

## MVP definition

SpicaBike v0.1 is successful when the physical GT-I5700 can:

- boot SpicaOS;
- acquire GPS;
- show current speed;
- show distance/time/average speed;
- load a GPX route from microSD;
- display that route over an offline map or simplified map layer;
- show current position;
- record a complete GPX ride;
- save a ride summary;
- perform START/STOP/page changes with physical buttons.

No BLE sensor support, live Internet, route recalculation or barometric altitude is required for v0.1.

## Interrupted-ride startup decisions (repository policy)

When a previously selected ride journal is inspected, the domain API
distinguishes: absent, finished, safely unfinished, verified torn tail,
and unsafe/corrupt. The caller must offer an explicit decision before
recovering an unfinished GPX or abandoning it to begin a *new* ride
with a new filename. Neither choice modifies or deletes the old
journal. Torn records are not silently truncated. If a publish fails,
the operator inspects outputs before choosing another action.

This is presently a host-testable decision API, not a visible 320x480
prompt or GT-I5700 boot integration. Continuing the *same* journal
across reboot remains separate work because old speed/distance/time
metrics were never durably persisted; they must not be reported as
complete-trip statistics.

## Restart continuation and metric provenance (WP-1-02 partial)

A caller may explicitly resume an *unchanged clean, unfinished* GPX journal
after read-only inspection; the former recording process must be stopped.
The previous GPX points remain intact and the new session begins with a track
segment break and a fresh monotonic clock. Speed, duration and distance shown
by the current session cannot be advertised as full-trip totals after a
restart. Completed GPX output gets a summary with
`status=continued_after_restart` and `metrics=unavailable`. Torn tails
require an independent, authorized repair; automatic boot-to-resume is not
implemented. Device input, screen and microSD paths remain unverified.

## Host startup decision hand-off (WP-1-02 partial)

Even if a delegated NEW/CONTINUE call reports success, the public runtime
must see an ACTIVE ride owner and an unambiguously OK storage outcome before
advertising a running ride. Contradictory responses fail closed as I/O faults,
preserving storage diagnostics and refusing blind re-dispatch; the caller
inspects any potentially created journal before restarting. This check is a
host-tested contract guard, not proof of persistence on GT-I5700.


The one-shot `spica_record_runtime` API now lets a host simulation or a
future 320x480 chooser display the scanned journal category and dispatch
exactly one explicitly approved action. Successful continuation hands back a
ride owner with only post-restart session metrics; recovery publishes a GPX
plus metrics-unavailable summary without starting a new ride. No automatic
selection, device input mapping or physical startup binding exists yet.

## Logical-key startup replay (WP-1-02 partial)

The host-side `spica_record_flow` consumer now translates normalized
logical input events into an explicit startup decision after inspecting
one caller-selected journal. It offers only policy-safe options: NEW for
absent/finished, CONTINUE/RECOVER/NEW for clean unfinished, RECOVER/NEW
for torn unfinished, and none for unsafe/corrupt. An unfinished old ride
is preserved when starting a different new journal and requires two
separate confirmations. Key-release/repeat cannot authorize a write;
BACK or selection changes cancel pending abandon consent. Once dispatched,
failed storage operations are not retried in that instance.

The record flow is now shown by a host-testable 320x480 high-contrast
RGB565 startup-choice/status screen. It renders NEW/CONTINUE/RECOVER
options as available, clearly distinguishes unfinished and torn journals,
shows a highlighted selection and a separate confirmation warning when
starting an independent new ride, and reports errors without encouraging
blind retries. Continued-ride output displays SESSION DATA ONLY, never
unproven whole-trip distance/speed/time. A bounded one-event/redraw step
supports logical-key replay; the existing small RGB565 renderer requires
no new GUI framework or runtime allocation.

This is still a simulated display/input consumer, **not** a service-backed
hardware loop, verified physical buttons, microSD path or SpicaOS phone
startup. Values from a continued ride describe only its post-restart
session. Hardware mapping, cross-build and physical proof stay MANUAL.

The caller-owned startup-choice state is bounded to at most three
options. Both read-only selection inspection and key-driven dispatch
refuse an impossible option count or out-of-range index before
authorizing any GPX operation. This is a host-level fail-closed guard,
not evidence of physical button mapping or storage durability.

## Synchronous service-backed startup loop (WP-1-02 partial)

A host loop now connects the 320x480 startup chooser to the common
clock/input/display/GPS/storage service contract. It uses a caller-owned
RGB565 canvas and caller-selected journal; no automatic scan, filename
selection, recovery or hardware probing is performed. Repeated key
presses are ignored until a release, and a second consent confirmation
cannot be generated from a held key. During recording, a normalized
GPS sample and clock tick advance the current ride session, while a
fresh START_STOP press explicitly stops it. Display redraws follow
state changes rather than every GPS sample. Missing/read-only storage
blocks authorization and service failure stops further autonomous
mutations. This is host simulation behavior only, not on-phone evidence.

The host service loop timestamps confirmed startup actions with the
current validated service clock, not a potentially older queued key
timestamp. Recording faults are surfaced as terminal instead of silently
accepting failed GPS owner operations; ordinary filtered fixes are
nonterminal. This remains host-tested policy, not a device binding.

If the very first display presentation fails while an already-approved
ride journal is RECORDING, the loop reports a sticky fault but deliberately
keeps the abstract services started. The caller must explicitly interrupt
and close the journal before stopping services; a failed initial screen is
not consent to abandon a live recording. For a non-recording startup error,
normal service rollback still applies. Display failure during the explicit
close may return an error even though the recording is safely INTERRUPTED.
This behavior is simulated and does not establish hardware display or
microSD durability evidence.

A host service-loop instance must be zero-initialized before first start.
A second start while already running or fault-latched refuses to reinitialize
the loop, because that could orphan the live GPX writer. Explicit closure
or interruption followed by service stop is required before starting again.
This lifecycle guard is supported by isolated host policy tests, not
physical GT-I5700 evidence.

A storage preflight `UNAVAILABLE` before dispatch is nonterminal: no
journal action was attempted, so a fresh user key edge may retry after
storage becomes writable. After the flow dispatches an operation, even the
same `UNAVAILABLE` status is terminal and latches further polling.
Failure to redraw an error state also latches the loop. This distinction
is verified with a host-only contract stub; no device or microSD behavior
is inferred.

## Host 320x480 ride dashboard groundwork (WP-1-03 partial, 2026-10-26)

The allocation-free SpicaBike RGB565 dashboard is currently a single high-
contrast host-rendered page with prominent km/h, two configurable metric
panels, text-based GPS/ride/battery indicators and optional monochrome
sunlight mode. It accepts normalized values from the caller; it does not
poll actual GT-I5700 peripherals or drive the display. Session-after-restart
values are explicitly labeled SESSION ONLY: previous odometry remains
unknown. The separate startup/recovery screen is not replaced. Full
multi-page selection, service-backed metric snapshots, target bindings
and physical daylight evaluation remain outside this safe subpackage.


## Read-only ride telemetry boundary (WP-1-02 partial, 2026-10-26)

Recorder lifecycle observation now also checks the underlying SRL1
journal handle: an ACTIVE owner needs open, unfinished, healthy recorder
flags, a valid fd/dirfd pair and a healthy storage log. COMPLETE and
INTERRUPTED must have released both descriptors (fd/dirfd = -1).
Contradictions hide metrics and refuse further normal ride operations;
they do not prove physical microSD fsync durability or authorize automatic
cleanup. These checks are backed by mocked-owner fixtures, not verified
phone I/O or a linked host test in this execution environment.

The recorder runtime offers `spica_record_runtime_metrics_snapshot` as a
non-mutating in-memory hand-off for a future SpicaBike dashboard consumer.
It returns values only for a consistent live ride (recording or paused) or
a successfully completed stop (GPX and summary published). The snapshot
keeps the origin flag for session-only continuation and separately marks
successful publication; a live view is not a durable record. Read-only
recovery, interrupted and failed runtime states provide no misleading trip
statistics. Battery and fix-availability still require separate normalized
service data. This is a host-only API, not a physical GT-I5700 display/GPS
adapter, a cross-build or measured microSD durability result.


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

## Exact GPX journal descriptor sentinel (WP-1-02 partial, 2026-10-28)

Only -1 represents a released SRL1 journal file or directory descriptor.
The host service-backed startup/teardown path refuses to abandon a
possibly unresolved ride even if those fields hold malformed negative
values and the public runtime already reports FAILED. This is a
fail-closed in-memory guard, not a claim that a negative value is an
open operating-system file descriptor. The new mocked-loop scenarios
remain unexecuted on the complete repository checkout; only an isolated
C99 predicate reproduction was run. On-device storage and service
behavior, including microSD durability, remain MANUAL evidence.

## Inner journal pre-acquisition guard (WP-1-02 partial, 2026-10-28)

A recorder may start a new GPX journal or continue an inspected unfinished
journal only when its nested SRL1 log is cleanly unowned: both file and
borrowed directory handles use the exact -1 closed sentinel and the inner
storage-failure latch is clear. A contradictory idle object is rejected before
creation or reopening; callers must inspect state and explicitly initialize
a fresh recorder rather than silently discarding unresolved ownership.
The exact modified entrypoint C modules passed a six-case isolated host
harness with mocked adapters under GCC/Clang, ASan, UBSan and static analysis.
In-repository linked host suites, ARM cross-build and physical GT-I5700
storage tests are still unverified; this is not device durability evidence.

## GPX codec in-place reset (WP-1-02 partial, 2026-10-29)

The host-testable GPX encoder permits reinitialization using its existing
`writer->config` as the config argument. The validated configuration is
copied before the writer is reset, preserving sampling interval, segment
gap and maximum point-speed limits. This is a domain-layer contract;
it does not prove durability on microSD or device-specific GPS behavior.
