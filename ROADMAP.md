# SpicaOS ROADMAP

The roadmap is an execution queue for small, reviewable work packages. One autonomous runner cycle handles at most one `WP-...` package.

Legend:

- ✅ DONE — repository-side scope completed with truthful evidence
- 🟡 PARTIAL — useful work exists but agent-actionable scope remains
- ⬜ TODO — ready for autonomous work when its gate/dependencies allow it
- 🧑 MANUAL — requires the owner, physical GT-I5700 or destructive/external action
- ⛔ BLOCKED — dependency not yet satisfied
- ⏸ DEFERRED — intentionally later
- 🔁 ONGOING — recurring rule, not a next task

## Selection rule

The generic runner selects the first `⬜ TODO` or `🟡 PARTIAL` package in the earliest open gate that is executable without violating `AGENTS.md`. It does not pick individual checkboxes.

Manual packages do not block selection of a later agent-actionable package when the roadmap explicitly separates repository work from physical evidence. A later gate may start only when its stated repository dependencies are satisfied.

---

## GATE 0A — Repository, safety and reproducible host build

### ✅ WP-0A-01 — Bootstrap and pinned-source baseline

- repository skeleton,
- pinned Linux 3.0 GT-I5700 kernel source,
- pinned historical device/OpenFIMG references,
- Buildroot ARM1176JZF-S baseline,
- source fetch/build/package scripts,
- minimal rootfs overlay and diagnostics,
- initial hardware/architecture/bring-up documentation.

### ✅ WP-0A-02 — Agent governance and incremental execution model

- canonical `AGENTS.md`,
- work-package/gate roadmap,
- `docs/STATUS.md` source of truth,
- one-package-per-run rule,
- safe GitHub write/retry behavior,
- physical/destructive work separated into MANUAL packages.

### ✅ WP-0A-03 — Repository quality/preflight checks

Goal: make mistakes cheap before expensive cross-builds.

Scope:
- extend `make check` to validate pinned-source/config invariants without network access,
- shell syntax/static checks for host scripts where practical,
- validate generated directories stay ignored,
- validate required docs/config paths,
- deterministic test fixtures for version/config parsing,
- document actual checks in STATUS.

### ✅ WP-0A-04 — Buildroot/rootfs reproducibility hardening

Scope:
- audit current Buildroot config for ARMv6/Linux-3.0 compatibility,
- remove accidental target-side dependencies not needed for first boot,
- make rootfs packaging deterministic where practical,
- document artifact layout and hashes,
- add host-side checks that do not require the phone.

### ✅ WP-0A-05 — Legacy kernel toolchain compatibility plan

Scope:
- audit Linux 3.0 build assumptions against the selected compiler/binutils,
- encode known compiler/version constraints,
- prepare minimal compatibility patches only when justified,
- keep each patch attributable and reversible,
- do not silently switch toolchains.

### 🧑 MANUAL WP-0A-06 — Clean host cross-build evidence

Requires Linux/WSL2 build environment with adequate toolchain/network/cache.

Verify:
- `make doctor`,
- pinned source fetch,
- first successful rootfs,
- unmodified `gt_i5700_defconfig` kernel attempt,
- kernel/rootfs artifact hashes and sizes,
- document exact host/toolchain versions.

### 🧑 MANUAL WP-0A-07 — Physical device inventory and recovery baseline

Partial evidence already exists: normal-boot and Download Mode USB enumeration plus the failed Heimdall PIT/protocol handshake are recorded in `docs/BRINGUP.md`. The package remains incomplete.

Before any internal flash:
- current firmware/build,
- recovery and download/USB modes,
- partition/layout evidence,
- known-good stock restore procedure,
- backup checklist and recovery media,
- record exact device observations in `docs/BRINGUP.md`.

---

## GATE 0B — Host-testable hardware-service foundations

Repository-side work in this gate may proceed before physical bring-up when hardware access is abstracted behind interfaces and replay fixtures.

### ✅ WP-0B-01 — Service/API skeleton and simulator boundary

Scope:
- define small interfaces for GPS, input, framebuffer/display, storage, battery/power and clock,
- provide host simulation/replay adapters,
- keep target adapters separate,
- define lifecycle/error semantics,
- add a tiny host harness to exercise services without GT-I5700 hardware.

### ✅ WP-0B-02 — GPS/NMEA service with replay tests

Scope:
- ingest representative NMEA sentences/stream framing,
- expose position, UTC time, speed, heading, altitude and fix quality,
- reject/flag invalid or stale fixes,
- deterministic replay fixtures,
- no Samsung proprietary GPS dependency in the domain API.

Repository evidence:
- bounded RMC/GGA decoder behind a generic byte-source adapter,
- checksum/framing validation, invalid-fix handling and monotonic stale reporting,
- deterministic host replay fixture covering GP/GN talkers, RMC/GGA field fusion and invalid status,
- no device node, Samsung library or proprietary GPS path is assumed.

### ✅ WP-0B-03 — Input event abstraction

Scope:
- logical actions independent of Linux event-code details,
- touch and physical-key mapping layer,
- host event replay,
- long-press/repeat behavior defined,
- no unverified GT-I5700 key code claimed as physical evidence.

Repository evidence:
- bounded key/touch zone mapping to logical actions, monotonic hold and repeat with queue backpressure,
- deterministic synthetic replay fixture, C99 host tests and host sanitizer checks,
- no claimed physical GT-I5700 input codes, event paths or touchscreen binding; physical evidence remains MANUAL.

### ✅ WP-0B-04 — Framebuffer-compatible rendering core

Scope:
- 320x480 software surface abstraction,
- bitmap/font primitives needed by the appliance UI,
- clipping and bounded drawing,
- host-rendered frame/snapshot fixtures,
- no mandatory heavyweight GUI toolkit.

### ✅ WP-0B-05 — Storage and crash-safe file primitives

Scope:
- atomic replace helper for small settings/state,
- append/checkpoint strategy for ride logs,
- removable-storage error handling contract,
- host failure/interruption tests,
- microSD physical behavior remains MANUAL evidence.

Repository evidence (completed on merge): bounded caller-dirfd C99/POSIX state replacement, exclusive pending file with fsync/rename/parent fsync, versioned checksummed append journal, explicit checkpoints and conservative torn-tail recovery. Deterministic host fixtures and a central `scripts/check.sh` hook are included. GCC, Clang, ASan and UBSan package tests passed on a recovered local bundle with GitHub-matched implementation/header/Makefile; the latest GitHub test source and full fresh-checkout `make check` could not be rerun because github.com DNS was unavailable. No ARM cross-build or physical GT-I5700/microSD evidence is claimed.

### ✅ WP-0B-06 — Battery/power state contract

Scope:
- normalized battery/charging state model,
- stale/unavailable sensor handling,
- policy hooks for dim/blank decisions,
- host fixtures,
- no invented physical battery sysfs paths.

Repository evidence (completed on merge): portable allocation-free C99 battery/power monitor and advisory KEEP/DIM/BLANK display policy with opt-in blanking, deterministic replay/edge-case tests, and `scripts/check.sh` integration. On 2026-10-23, verified branch-matching sources passed GCC and Clang C99 tests, separate ASan/UBSan runs and Clang static analysis. Full fresh-checkout `make check` was unavailable because github.com DNS resolution failed; GitHub Actions were intentionally not run. No ARM cross-build or physical GT-I5700 battery/charging/display test is claimed; physical adapter and runtime evidence remain MANUAL.

### 🧑 MANUAL WP-0B-07 — Physical minimal-OS bring-up

Verify on the actual phone, non-destructively where possible:
- boot/test path,
- early kernel log,
- BusyBox userspace,
- `/proc`, `/sys`, `/dev`,
- framebuffer discovery,
- input discovery,
- microSD/block-device discovery,
- GPS device/protocol/NMEA availability discovery,
- battery/charging/power-supply path discovery,
- RAM usage and startup timing.

### ⛔ BLOCKED WP-0B-08 — Verified GT-I5700 target adapters

Dependency: physical paths/protocols required by each adapter must first be recorded by WP-0B-07. Host/domain work must not guess them.

Scope:
- implement target adapters for the verified framebuffer, input, storage, battery/power, clock and GPS paths,
- keep target bindings behind the Gate 0B service interfaces,
- preserve host simulation/replay adapters,
- fail explicitly when a verified device/service is unavailable,
- add integration checks that can run against captured/replayed device evidence where practical,
- do not hard-code guessed event numbers, sysfs paths or proprietary GPS behavior.

---

## GATE 1 — SpicaBike MVP

Dependency: the host-testable Gate 0B foundations required by each package. Repository-side SpicaBike work may continue while WP-0B-08 is blocked on physical evidence; only physical ride validation (WP-1-12) explicitly requires the verified target adapters.

### ✅ WP-1-01 — Ride state machine and core metrics

Repository evidence: portable C99 ride-state/metrics engine, monotonic elapsed/moving time, GPS ground speed and bounded distance calculation, automatic pause/resume with hysteresis, deterministic replay and invalid/stale/jump/gap cases. Hardware and full cross-build evidence are separate.

Scope:
- explicit ride states: idle/ready/recording/paused/stopped,
- current/average/max speed,
- trip distance,
- elapsed and moving time,
- moving/stopped detection and configurable auto-pause,
- deterministic GPS replay tests including bad/stale fixes and stop/start sequences.

### ✅ WP-1-02 — Crash-resilient GPX ride recording

**Status: DONE (repository/host scope), 2026-11-02.** Implemented: bounded C99 GPX codec, accepted-GPS / pause / UTC segment policy, versioned checksummed SRL1 ride journal with file and directory checkpoints, read-only semantic replay, explicit owner-approved continuation and torn-tail repair, no-clobber GPX publication, versioned ride summary, post-link source-snapshot guards, and the service-loop integration.

**Acceptance evidence (complete checkout, GCC, 2026-11-02):** `make -C apps/bike/{dashboard,gps,gpx,input,power,record,render,ride,services,storage} test` all PASS, `make -C apps/bike/record integration` PASS, `make check` OK. Two stale test expectations were corrected in the same change (`test_owner.c` reused an invalid fixture; `test_live_integration.c` expected the pre-interrupt checkpoint timestamp). Not claimed: ARM cross-build, GT-I5700/microSD power-loss durability and installation/recovery, which remain MANUAL under WP-0A-06/WP-0B-07/WP-1-12.

**Scope (met):**
- record GPX track points only from accepted GPS fixes;
- checkpoint pending writes periodically and on owner-controlled lifecycle events;
- inspect interrupted journals and recover only with explicit consent, preserving ambiguous evidence;
- publish a complete GPX plus versioned ride summary without overwriting previous data;
- cover malformed, corrupt and torn-tail streams with deterministic host tests.

**Closed to new hardening packages.** Do not open further `WP-1-02` sub-packages (extra source-snapshot, pathname, metadata or evidence-bundle guards). Only a reproducible failing host test or an owner report reopens it. Full historical ledger: [`docs/history/ROADMAP-WP-1-02-1-03-through-2026-11-02.md`](docs/history/ROADMAP-WP-1-02-1-03-through-2026-11-02.md).


### ✅ WP-1-03 — 320x480 ride data pages

**Status: DONE (host/repository scope), 2026-11-02.** Host RGB565 320x480 ride dashboard with prominent km/h, configurable secondary panels, GPS/battery/charging/ride indicators, LOW BAT warning, sunlight (monochrome) palette, invalid telemetry shown as unknown, resumed rides labelled SESSION ONLY, and the device-neutral page presenter with rate-limited refresh. Deterministic label and pixel-FNV64 snapshot fixtures run in `make check`.

**Acceptance evidence (complete checkout, 2026-11-02):** `make -C apps/bike/dashboard test`, `render`, `record` and `record integration` PASS. Real display, key and sunlight legibility on the GT-I5700 are MANUAL (WP-1-12).

**Scope (met):**
- high-contrast full-screen pages,
- current speed prominent,
- configurable secondary fields,
- battery/GPS/recording indicators,
- layout snapshots at 320x480,
- sunlight-friendly mode without relying on color alone.

**Closed to new hardening packages** (same rule as WP-1-02). Page *navigation* belongs to WP-1-04.


### 🟡 PARTIAL WP-1-04 — Physical-key-first navigation

The normalized-key policy and runtime PAUSE/RESUME/STOP bridge can now be
opted into the real recorder service loop **before** the inspected startup
choice is dispatched. Its single live key consumer renders 3 data pages and
the guarded STOP warning, with bounded 500 ms refresh. The default legacy
START_STOP-to-STOP path is still available for callers not yet migrated:
migrate that default only after complete-checkout linked replay passes.
Host mock and real-source integration regression fixtures are checked in,
including a paused-ride STOP-cancel/rearm replay (2026-11-03);
these new fixtures have not been executed here. Needs full-checkout run by owner.
MAP requires WP-1-06, and physical GT-I5700 keys remain MANUAL.


Scope:
- all essential ride flows operable through logical key actions,
- start/pause/resume/stop confirmation,
- page switching,
- map/data-page switching,
- touch remains optional convenience rather than a hard requirement.

### ⬜ WP-1-05 — GPX course parser and course geometry

Scope:
- load a course from microSD/file,
- bounded parsing suitable for low RAM,
- distance along route and nearest-segment calculation,
- distance-to-course/off-course threshold,
- deterministic route fixtures.

### ⬜ WP-1-06 — Offline raster map pack and reader

Scope:
- define a Spica-friendly offline tile-pack format,
- host pack/preprocess tool,
- bounded target-side tile lookup/cache strategy,
- north-up rendering first,
- current position/course overlay contract,
- no online map dependency during a ride.

### ⬜ WP-1-07 — Course guidance and off-course UI

Scope:
- draw loaded course on map,
- current position/heading,
- distance to course and bearing/back-to-course guidance,
- off-course warning with hysteresis,
- distance remaining, route progress and estimated time to route end when route data permits,
- distance to next route point/cue when data permits,
- replay/simulated route tests.

### ⬜ WP-1-08 — Elevation profile and climb calculations

Scope:
- GPS altitude displayed with accuracy caveat,
- use course elevation when provided,
- current position on profile,
- ascent remaining from route data,
- simple climb segmentation/calculation,
- no barometric-altitude claim.

### ⬜ WP-1-09 — Settings and local persistence

Scope:
- versioned settings schema,
- units, auto-pause threshold and display preferences,
- safe defaults/migration,
- atomic persistence using Gate 0B storage primitive,
- no cloud/backend dependency.

### ⬜ WP-1-10 — Course selection and ride-storage UX

Scope:
- list/select GPX courses from microSD/local storage,
- explicit free-ride path with no course selected,
- remember the last/recent course without making it mandatory,
- clear handling for missing/corrupt course files and unavailable/full storage,
- deterministic ride-file naming and saved-summary metadata presentation,
- physical-key-first selection flow with touch as an optional convenience.

### ⬜ WP-1-11 — Direct SpicaBike appliance startup

Scope:
- start SpicaBike directly from the minimal userspace once required services are available,
- keep a safe diagnostic/fallback path when the application cannot start,
- do not require a desktop environment or network service,
- preserve bounded startup and low-memory behavior,
- keep the later multi-module SpicaOS launcher optional rather than an MVP dependency.

### 🧑 MANUAL WP-1-12 — SpicaBike physical ride validation

Dependency: verified target adapters from WP-0B-08 plus the repository-side Gate 1 packages used by the ride flow.

Verify on GT-I5700:
- real GPS fixes,
- direct boot/start into the SpicaBike ride flow,
- route selection from microSD and free-ride flow,
- screen/key usability,
- GPX recording to microSD,
- 30+ minute ride stability,
- battery/runtime observations,
- sunlight readability,
- mount/weather practical notes.

---

## GATE 2 — Connectivity and optional sensor expansion

This gate is intentionally post-MVP and non-blocking for the first offline SpicaBike release. Its autonomous packages stay deferred until an offline release candidate has reached Gate 4, unless the user explicitly selects this gate.

### ⏸ WP-2-01 — Wi-Fi/Bluetooth userspace contracts

Scope:
- isolate connectivity state from application domain,
- explicit offline-first behavior,
- bounded reconnect/backoff policy,
- no proprietary blob redistribution,
- host state-machine tests.

### ⏸ WP-2-02 — SpicaBridge protocol

Goal: optional bridge for modern BLE cycling sensors without making the base product dependent on it.

Scope:
- documented protocol for heart rate, speed, cadence and power,
- transport-neutral framing/versioning,
- Bluetooth Classic SPP or Wi-Fi adapter boundary,
- invalid/stale sensor handling,
- replay fixtures and compatibility notes.

### ⏸ WP-2-03 — External sensor data integration

Scope:
- merge optional sensor data into ride model,
- source precedence/fallback rules,
- data pages for HR/cadence/power,
- ride remains usable when bridge disappears,
- no false native BLE/ANT+ claim for GT-I5700.

### ⏸ WP-2-04 — Built-in compass/accelerometer integration

Scope:
- expose optional orientation/motion data behind a small service interface,
- use compass heading only where it improves low-speed/navigation behavior and physical evidence supports it,
- keep accelerometer uses such as wake-on-movement or ride-event markers optional,
- add replay/simulation fixtures,
- do not make motion sensors a dependency for core GPS ride recording.

### 🧑 MANUAL WP-2-05 — Physical connectivity/sensor evidence

- Wi-Fi firmware/NVRAM obtained legally by owner,
- Wi-Fi DHCP,
- Bluetooth/rfkill,
- built-in compass/accelerometer device evidence,
- optional ESP32 bridge test,
- reconnect/power observations.

---

## GATE 3 — Appliance shell and polish

### ⬜ WP-3-01 — Minimal SpicaOS launcher/shell

Scope:
- full-screen 320x480 launcher,
- SpicaBike as primary module,
- status strip for battery/time/connectivity,
- physical-key navigation,
- fast startup and low memory design.

### ⬜ WP-3-02 — Power/outdoor behavior

Scope:
- dim/blank policy,
- screen-off ride recording without losing GPS/log state,
- wake on essential input,
- external USB-power state,
- keep cellular/network radios disabled unless an enabled feature needs them,
- ride-safe prevention of accidental sleep/exit,
- high-contrast mode and burn/power-conscious refresh behavior.

### ⬜ WP-3-03 — Diagnostics and support bundle

Scope:
- safe device report without secrets,
- build/version/source-revision display,
- log-size bounds/rotation,
- export diagnostics to microSD,
- never include personal ride data by default.

### 🧑 MANUAL WP-3-04 — Resource/performance acceptance

Measure on device:
- idle and active RAM,
- startup time,
- GPS+display runtime,
- map rendering responsiveness,
- thermal behavior,
- storage usage.

---

## GATE 4 — Installation and releases

Repository packaging/documentation may proceed before every MANUAL check is complete, but no artifact may be described as a physically verified/flashable SpicaBike release candidate until WP-0A-07 recovery prerequisites and WP-1-12 physical ride validation are complete.

### ⬜ WP-4-01 — Release artifact contract

Scope:
- versioned bundle layout,
- kernel/rootfs/app/build metadata,
- SHA-256 manifest,
- exact pinned source revisions,
- reproducible packaging instructions,
- distinguish experimental build from physically verified candidate.

### ⬜ WP-4-02 — Safe installation/recovery documentation

Scope:
- backup prerequisites,
- restore/recovery decision tree,
- explicit destructive-step warnings,
- no unattended flash command,
- artifact/hash verification before any manual install.

### 🧑 MANUAL WP-4-03 — Installation/upgrade/recovery evidence

Dependency: completed recovery baseline from WP-0A-07 and a physically validated SpicaBike flow from WP-1-12.

Requires owner and actual GT-I5700:
- tested backup,
- tested restore,
- install candidate,
- failed-boot recovery exercise,
- upgrade path with retained user data where applicable.

---

## FUTURE / OPTIONAL APPLIANCE MODULES

### ⏸ WP-FUTURE-01 — Home Assistant/MQTT panel

Only after the base shell and networking are stable.

### ⏸ WP-FUTURE-02 — Network monitor / remote control

Only after the base shell and networking are stable.

### ⏸ WP-FUTURE-03 — Offline media/control module

Only after audio/storage support is physically verified.

### ⏸ WP-FUTURE-04 — Advanced ride/navigation features

Later, after the MVP is stable:
- target-average/pace comparison,
- laps and manual segments,
- richer GPX/TCX course-point instructions,
- host-side generation of simple turn cues.

### ⏸ WP-FUTURE-05 — FIT and service-friendly export

Add FIT or other export formats only after GPX recording/recovery is stable and resource cost is measured.

### ⏸ WP-FUTURE-06 — Vector maps and local-routing experiments

Only after framebuffer/RAM benchmarks exist. Keep raster/offline course navigation as the supported MVP path; local route calculation remains experimental.

---

## ONGOING RULES

### 🔁 WP-X-01 — Documentation/status synchronization

Every functional package updates affected docs and `docs/STATUS.md`.

### 🔁 WP-X-02 — Evidence honesty

Never promote static/host/cross-build evidence to physical-device evidence.

### 🔁 WP-X-03 — Low-resource review

Every target-side feature considers ARMv6 CPU, RAM, storage, startup time and battery impact.

### 🔁 WP-X-04 — Recovery-path protection

No autonomous change may weaken the no-flash/no-destructive safeguards.

---

## Current next autonomous package

`WP-1-04 — Physical-key-first navigation` is the next agent-actionable package. WP-1-02 and WP-1-03 are DONE for the repository/host scope (2026-11-02). Physical packages (WP-0A-06, WP-0A-07, WP-0B-07, WP-1-12) remain MANUAL; the runner must not flash the phone.

## Runner environment limits (read before choosing a package)

The scheduled runner may have **no complete checkout** (private repository, no GitHub DNS) and only per-file API access. If a package's acceptance needs `make` on a complete checkout and you cannot obtain one, do **not** add another "NOT RUN" sub-package to the same WP. Implement the code and tests, state exactly what was not run, set the status to `🟡 PARTIAL` with the single sentence "needs full-checkout run by owner", and move on to the next package next cycle. Never mark a package ✅ without executed evidence.
