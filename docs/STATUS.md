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
- Buildroot reproducibility setting, post-configuration guard, and rootfs build hash manifest.

## Evidence currently available

- Repository/static evidence: present for the checked-in bootstrap/configuration.
- Host build evidence: not yet recorded as a clean successful rootfs + kernel build.
- Physical GT-I5700 evidence: none for SpicaOS.
- Flash/install/recovery evidence: none.

Do not infer a successful build or device boot from the existence of scripts/configuration.

## Current agent-actionable focus

`WP-0A-04` repository work is complete. The next agent-actionable package is `WP-0A-05`: legacy kernel toolchain compatibility plan.

## Current manual dependencies

- clean Linux/WSL2 cross-build evidence,
- inventory of the actual GT-I5700,
- tested stock recovery/restore procedure before any internal flash,
- physical framebuffer/input/GPS/microSD/power evidence.

## Safety status

There is intentionally no autonomous flash path. Any future operation that writes bootloader, radio, recovery, partition table or internal flash remains owner-controlled and MANUAL.

## WP-0A-03

Status: DONE on merge of PR #4. Offline repository checks, shell syntax validation, generated-directory checks and deterministic version/Buildroot fixtures are implemented. In a fresh local checkout, `make check` passed, including `tests/preflight.sh` and `bash -n`. ShellCheck was unavailable. `make doctor` ran and reported missing `bc` and `cpio`, so no cross-build was attempted. No physical GT-I5700 or install/recovery evidence is claimed.

## WP-0A-04

Repository scope: Buildroot 2024.02.1 configuration remains ARM1176JZF-S, uClibc-ng and Linux 3.0.101 headers. Explicitly enabled its experimental `BR2_REPRODUCIBLE` option and disabled the optional target-side uClibc utilities. The rootfs script checks the effective configuration after `olddefconfig`, rejects lost baseline settings, and writes `out/buildroot/images/BUILD-MANIFEST.txt` only after both expected images exist. The manifest records the Buildroot source commit plus SHA-256 of the input defconfig, effective `.config`, `rootfs.cpio.gz` and `rootfs.tar`. A failed build removes the previous manifest before starting.

Host evidence: `make check` passed, including positive/negative config fixtures and a repeatable manifest test that also rejects a missing image. `bash -n` passed for the host scripts. ShellCheck was unavailable. `make doctor` was run and found missing `bc` and `cpio`; no rootfs cross-build, two-build byte comparison or GT-I5700 test was performed. Buildroot labels reproducibility experimental and limits it to matching output paths. Full build evidence remains in MANUAL WP-0A-06.
