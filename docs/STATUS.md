# SpicaOS implementation status

Last updated: 2026-09-28

## Project state

SpicaOS is in repository/bootstrap and host-build preparation. No physical-device SpicaOS boot, flash or ride test is claimed.

The primary product target is now the offline `SpicaBike` bicycle computer. Repository work should prefer host-testable domain logic and hardware abstractions so progress can continue safely before the GT-I5700 bring-up is complete.

## Implemented in the repository

- pinned public GT-I5700 Linux 3.0 kernel baseline and defconfig reference,
- pinned OpenFIMG and historical device-tree references,
- Buildroot ARM1176JZF-S rootfs baseline,
- source-fetch, rootfs, kernel and packaging script skeletons,
- minimal rootfs overlay with boot message and `spica-info`,
- hardware, architecture, bring-up and bike-computer design notes,
- canonical agent rules and package-based ROADMAP.

## Evidence currently available

- Repository/static evidence: present for the checked-in bootstrap/configuration.
- Host build evidence: not yet recorded as a clean successful rootfs + kernel build.
- Physical GT-I5700 evidence: none for SpicaOS.
- Flash/install/recovery evidence: none.

Do not infer a successful build or device boot from the existence of scripts/configuration.

## Current agent-actionable focus

The current package remains `WP-0A-03`: repository/preflight checks are implemented and host-verified, but PR #4 has not yet merged into `main`. Subsequent autonomous work should begin `WP-0A-04` only after that merge.

## Current manual dependencies

- clean Linux/WSL2 cross-build evidence,
- inventory of the actual GT-I5700,
- tested stock recovery/restore procedure before any internal flash,
- physical framebuffer/input/GPS/microSD/power evidence.

## Safety status

There is intentionally no autonomous flash path. Any future operation that writes bootloader, radio, recovery, partition table or internal flash remains owner-controlled and MANUAL.

## WP-0A-03

Status: PARTIAL until PR #4 is merged into `main`. Offline repository checks, shell syntax validation, generated-directory checks and deterministic version/Buildroot fixtures are implemented. A fresh isolated host reconstruction of the current preflight code passed `make check`; ShellCheck was not installed, and no cross-build or physical GT-I5700 evidence is claimed.
