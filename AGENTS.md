# AGENTS.md

This file defines the working rules for autonomous or AI-assisted development of SpicaOS.

## Operating model

1. Read `ROADMAP.md` before changing code.
2. Work on the earliest actionable unchecked item unless the user explicitly chooses another package.
3. Keep one coherent package per branch/PR where practical.
4. Update `ROADMAP.md` in the same change when progress or assumptions change.
5. Prefer small, reversible steps over large rewrites.

## Safety rules

- Never add an automatic flashing step without an explicit user request and a reviewed recovery procedure.
- Never erase or repartition the phone as part of an unattended script.
- Before any internal-flash experiment, require a documented stock-firmware backup/recovery path.
- Device tests that can brick hardware must be clearly marked MANUAL and must not run from CI.
- Do not commit proprietary Samsung firmware blobs, radio images, keys or user data.

## Build rules

- Pin all external source revisions in `config/versions.env`.
- `sources/` and `out/` are generated and must stay untracked.
- Host scripts must use `set -euo pipefail`.
- A build script must fail loudly rather than silently selecting an unverified target, compiler or image layout.
- The initial kernel baseline is `tom3q/spica-3.0` with `gt_i5700_defconfig`.
- The initial userspace target is ARM1176JZF-S/ARMv6 with a Linux 3.0 userspace ABI baseline.
- Keep the root filesystem minimal until memory and storage measurements are taken on real hardware.

## Testing rules

- Run `make check` for every change.
- Run `make doctor` before build work.
- When hardware is unavailable, record device tests as BLOCKED rather than claiming success.
- Record exact artifact hashes for anything tested on a physical phone.
- For each bring-up step, capture the result in `docs/BRINGUP.md` or a dedicated test note.

## GitHub Actions

Do not add recurring GitHub Actions by default. This project should remain buildable locally/under WSL2 and should not consume Actions minutes unless CI is explicitly requested later.

## Documentation

- Keep README focused on setup/status.
- Put architecture decisions in `docs/ARCHITECTURE.md`.
- Put hardware facts and uncertain assumptions in `docs/HARDWARE.md`.
- Put physical-device procedures/results in `docs/BRINGUP.md`.
- Distinguish confirmed facts from hypotheses.

## Definition of done for a roadmap item

An item is complete only when its code/configuration is committed, documentation is updated, and the relevant non-hardware tests pass. Hardware-only acceptance criteria remain open until verified on the actual GT-I5700.
