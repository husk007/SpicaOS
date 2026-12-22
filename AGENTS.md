# AGENTS.md

This file is the canonical working contract for autonomous or AI-assisted development of SpicaOS.

## 1. Read first

Before changing code, read in this order:

1. `AGENTS.md`
2. `docs/STATUS.md`
3. `ROADMAP.md`
4. `docs/ARCHITECTURE.md`
5. `docs/HARDWARE.md`
6. `docs/BIKE_COMPUTER.md` when the change touches the bike-computer path
7. `docs/BRINGUP.md` when the change touches physical-device work

The explicit user request wins over roadmap priority. If it conflicts with a safety invariant, preserve the safety invariant and implement the closest safe interpretation.

## 2. Mission

SpicaOS turns the Samsung Galaxy Spica GT-I5700 into a small purpose-built Linux appliance. The primary application target is a self-contained offline bicycle computer.

The project deliberately favors a small Linux/BusyBox system and host-testable components over a modern Android stack or a large desktop-style UI framework.

## 3. Work-package model

The unit of autonomous work is one complete `WP-...` package from `ROADMAP.md`, not one checkbox.

For an open-ended instruction such as "continue", "run the runner" or an automated execution:

1. Inspect open pull requests first.
2. If an open PR already belongs to the selected WP, continue or repair that PR instead of creating a duplicate.
3. Select the first agent-actionable `⬜ TODO` or `🟡 PARTIAL` package from the earliest open gate.
4. Respect dependencies written in the roadmap.
5. Never select `🧑 MANUAL`, `⛔ BLOCKED`, `⏸ DEFERRED` or `🔁 ONGOING` as the next autonomous package unless that package explicitly contains an agent-actionable sub-scope.
6. Work on one package at a time on a short-lived branch.
7. Finish the coherent safe scope: code, tests/fixtures, docs and status update.
8. Create or update one focused PR for that package.
9. Merge only after the available non-destructive verification is satisfactory and no real blocker remains.
10. After merge, confirm `main` contains the updated package status.

Do not start several packages in parallel merely to increase throughput. "Slowly" means small, reviewable, reversible increments.

### 3a. Closing packages and keeping the ledger small

- A package ends when its stated `Scope` is met with executed host evidence. Then set it to `✅ DONE (repository/host scope)`; remaining physical work stays in the existing `🧑 MANUAL` packages. Do not leave a package `🟡 PARTIAL` when no agent-actionable scope remains.
- **No hardening loops.** After a package is DONE, do not open further sub-packages for it (extra snapshot, pathname, metadata, provenance or evidence-bundle guards). Only a reproducible failing host test or an owner report reopens a package.
- If you have no complete checkout (private repo, no GitHub DNS) you cannot satisfy full-checkout acceptance. Implement and state precisely what was not run, leave the package `🟡 PARTIAL` with the single sentence "needs full-checkout run by owner", and take the next package in the following cycle. Never reconstruct partial sources to claim `✅`.
- Keep `ROADMAP.md` and `docs/STATUS.md` short: they hold current status only. Per-run evidence goes to `docs/evidence/<WP>-<topic>-<date>.md` (at most ~30 lines); superseded narrative goes to `docs/history/`. Do not append dated per-run sections to `ROADMAP.md` or `docs/STATUS.md`.
- One cycle = one PR. If a runner PR cannot be merged because of a real blocker, record it on the package and do not open a second PR for the same package.
- `make host-test` runs every `apps/bike/*` host suite plus the record integration suite; `make check` validates repository invariants.

## 4. Architecture invariants

- Initial kernel baseline: `tom3q/spica-3.0`, `gt_i5700_defconfig`.
- Initial userspace target: ARM1176JZF-S / ARMv6, Linux 3.0 userspace ABI baseline.
- Buildroot and all external source revisions are pinned in `config/versions.env`.
- `sources/` and `out/` are generated and remain untracked.
- Root filesystem stays minimal until real RAM/storage measurements exist.
- The bike-computer domain logic must be separable from hardware I/O so it can be tested on a host.
- Hardware-facing code should expose small interfaces/adapters. Use replay fixtures or simulated input before hardware is verified.
- The first UI/rendering target is direct framebuffer-compatible rendering for 320x480. Do not add a large GUI framework without an explicit architecture decision.
- Offline operation is a primary requirement for ride data, GPX recording, course navigation and maps.

## 5. Safety invariants

These are hard boundaries for autonomous work:

- Never add automatic flashing.
- Never erase, repartition or write bootloader/radio/recovery/internal flash from unattended code.
- Never run a destructive device command from CI or an automation.
- Never mark a physical-device acceptance criterion as passed without actual GT-I5700 evidence.
- Before any internal-flash experiment, require a documented and tested stock backup/recovery route.
- Do not commit proprietary Samsung firmware blobs, modem/radio images, keys, credentials or user data.
- Do not invent hardware support. If a peripheral path is not verified, keep the adapter behind an interface and mark hardware evidence as pending.
- A build artifact is not proof that it is safe to flash.

Any package involving bootloader, partition table, recovery replacement, internal flashing or destructive storage writes is `🧑 MANUAL` unless the owner explicitly changes the rule.

## 6. Bike-computer priorities

When multiple agent-actionable packages are available at the same gate, prioritize work that unlocks the bicycle-computer path:

1. host-testable GPS/NMEA contract and replay,
2. ride metrics and auto-pause,
3. crash-resilient GPX recording,
4. 320x480 data pages and key navigation,
5. GPX course parsing/navigation,
6. offline map tooling/reader,
7. elevation/profile logic,
8. optional connectivity and external sensors.

Do not claim barometric altitude; no verified barometric sensor is known for this device.

## 7. Build and code rules

- Host shell scripts use `set -euo pipefail` when written for bash.
- Fail loudly rather than silently selecting an unverified compiler, target or image layout.
- Pin external revisions instead of relying on floating branches/tags.
- Prefer portable C/C++ and small POSIX utilities for target-side components unless a package documents another choice.
- Keep target dependencies conservative enough for ARMv6 and the selected userspace.
- Avoid runtime allocation and background polling when a bounded/static design is practical.
- Keep data formats versioned once persistent user data exists.
- Sudden power loss must be considered for ride logs and settings.
- New host tooling may use a modern language only when it does not become a target runtime dependency.

## 8. Verification and evidence

For every change:

- run `make check` when the execution environment is available;
- run package-specific host tests/linters when available;
- run `make doctor` before real build work;
- inspect the diff and generated-data boundaries;
- add deterministic fixtures for parsers/calculations where practical.

If the current execution environment cannot run the command, do not report it as passed. Record the verification as unavailable and rely only on checks actually performed.

Evidence levels must stay distinct:

- static review / repository invariants,
- host unit/integration test,
- cross-build,
- emulator/simulation/replay,
- physical GT-I5700,
- destructive/install/recovery evidence.

A lower level never implies a higher one.

## 9. GitHub Actions and autonomous runner

The recurring development runner is external to this repository. Do not create a scheduled GitHub Action that writes code or opens PRs.

GitHub Actions may later be used for bounded CI/build checks, but they are not a prerequisite for autonomous progress while Actions capacity is unavailable. Do not rerun or wait for exhausted Actions merely to unblock a package.

Lack of Actions is not proof that code is correct. When CI is unavailable:

- perform every available static/repository check;
- add tests even if they cannot run in the current environment;
- never claim an unexecuted build/test as successful;
- keep cross-build or physical evidence in a separate manual/evidence package where appropriate.

## 10. Documentation ownership

Update documentation in the same WP when behavior or assumptions change.

- `README.md`: setup and high-level state.
- `docs/STATUS.md`: implemented state, evidence and current blockers.
- `ROADMAP.md`: future work, dependencies and package status.
- `docs/ARCHITECTURE.md`: architectural boundaries/decisions.
- `docs/HARDWARE.md`: hardware facts versus hypotheses.
- `docs/BIKE_COMPUTER.md`: bike-computer product/technical design.
- `docs/BRINGUP.md`: physical-device procedures and evidence.

Do not rewrite historical evidence to make the project look more complete.

## 11. Definition of done

An agent-actionable WP may become `✅ DONE` only when:

- its coherent implementation/configuration scope is committed;
- relevant deterministic tests/fixtures exist;
- every verification actually available to the agent has been performed and recorded truthfully;
- docs and `docs/STATUS.md` are synchronized;
- `ROADMAP.md` reflects the real state;
- no non-manual acceptance criterion remains hidden inside the package.

Hardware/store/destructive evidence belongs in separate `🧑 MANUAL` packages so repository-side work can finish without pretending the hardware was tested.

## 12. Error recovery for GitHub writes

Transient connector failures are not code failures.

1. On one failed file write, refetch the target file, refresh its blob SHA and retry once.
2. On PR-creation failure, search for an existing PR from the same branch before retrying once.
3. On a transient mergeability/ref-propagation failure, refetch the PR and retry once if there is no real conflict or protection failure.
4. Never create empty commits just to trigger another attempt.
5. If the write still fails, preserve the branch/PR state and leave the WP `🟡 PARTIAL` for the next run.

## Marka huSk

Właściciel: huSk. Każda aplikacja, strona i dokumentacja w tym repozytorium ma nieść znak autora.

- Jako autora podawaj huSk, nie imię i nazwisko (wyjątek: noty prawne w licencjach).
- Pisownia zawsze **huSk** (wielkie S). Podpis: „Zrobione przez huSk”, po angielsku „Made by huSk”.
- Interfejs: sygnet i podpis w stopce, na ekranie startowym lub w „O aplikacji”. CLI: `<(•)> huSk`. README: lockup na końcu pliku.
- Pliki: `brand/husk/`. Wersja `light` na ciemne tło, `dark` (#0F1318) na jasne. Sygnet min. 16 px, lockup min. 80 px szerokości.
- Nie rozciągaj znaku, nie dodawaj cieni ani gradientów. Znak huSk jest pieczęcią autora: nie zastępuje logo produktu ani klienta.
- Nie przypisuj huSk autorstwa cudzego kodu i materiałów; zachowuj istniejące informacje o autorach i licencjach.
