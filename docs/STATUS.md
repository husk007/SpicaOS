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

`WP-0A-03` repository/preflight checks are complete in PR #4. The next agent-actionable package after merge is `WP-0A-04`: Buildroot/rootfs reproducibility hardening.

## Current manual dependencies

- clean Linux/WSL2 cross-build evidence,
- inventory of the actual GT-I5700,
- tested stock recovery/restore procedure before any internal flash,
- physical framebuffer/input/GPS/microSD/power evidence.

## Safety status

There is intentionally no autonomous flash path. Any future operation that writes bootloader, radio, recovery, partition table or internal flash remains owner-controlled and MANUAL.

## WP-0A-03

Status: DONE on merge of PR #4. Offline repository checks, shell syntax validation, generated-directory checks and deterministic version/Buildroot fixtures are implemented. In a fresh local checkout, `make check` passed, including `tests/preflight.sh` and `bash -n`. ShellCheck was unavailable. `make doctor` ran and reported missing `bc` and `cpio`, so no cross-build was attempted. No physical GT-I5700 or install/recovery evidence is claimed.
