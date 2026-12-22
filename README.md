# SpicaOS

SpicaOS is an experimental, lightweight Linux userspace for the Samsung Galaxy Spica GT-I5700.

The goal is not to force a modern Android release onto 2009 hardware. The goal is to reuse the existing Linux board support for the S3C6410 platform and turn the phone into a small, fast, purpose-built Linux device. The primary appliance target is now an offline bicycle computer named **SpicaBike**.

## Target hardware

- Samsung Galaxy Spica GT-I5700
- Samsung S3C6410 / ARM1176JZF-S (ARMv6 + VFPv2)
- 320x480 display
- touchscreen and physical keys
- microSD
- Wi-Fi, Bluetooth, GPS, audio, camera and sensors as later bring-up targets

## Technical baseline

SpicaOS starts from existing public work rather than reimplementing the board support package from scratch:

- Kernel: https://github.com/tom3q/spica-3.0
  - branch: `android-s3c64xx`
  - pinned starting commit: `7f2697b92994821f5b6eb7723276d79b66978453`
  - contains `arch/arm/configs/gt_i5700_defconfig`
- OpenFIMG: https://github.com/tom3q/openfimg
  - pinned starting commit: `4721b4cd089c8b695a1049ce6c0cc8c08319f57d`
- Historical Android device tree: https://github.com/voku/sm_android_device_samsung_spica
  - branch: `froyo`
  - pinned reference commit: `77406de77c93a38356134a59556ce17a15b8da8b`
- Root filesystem builder: Buildroot `2024.02.1`.
- Userspace ABI baseline: Linux `3.0.x` headers (`3.0.101`) + uClibc-ng, targeting ARM1176JZF-S.

External projects are fetched into `sources/` and are not vendored into this repository.

## Design principles

1. Keep the system small and understandable.
2. Prefer Linux + BusyBox over a modern Android framework.
3. Reuse known-good GT-I5700 hardware support.
4. Pin upstream sources so builds are repeatable.
5. Never make flashing the first test.
6. Preserve a recovery path and a stock-firmware backup before modifying internal flash.
7. Bring hardware up in layers: boot -> console -> framebuffer/input -> storage -> networking -> audio/GPS/sensors -> UI.
8. Keep proprietary firmware blobs separate and document their provenance.
9. Keep SpicaBike domain logic host-testable and hardware I/O behind narrow interfaces.
10. Keep ride recording, course navigation and maps useful offline.

## Current status

**Bootstrap / reproducible-host-build preparation.**

The repository contains the initial build skeleton and design documentation. It does **not** yet claim a successful physical-device SpicaOS boot.

See:
- [docs/STATUS.md](docs/STATUS.md) for the evidence-backed implementation state,
- [ROADMAP.md](ROADMAP.md) for work packages and priorities,
- [AGENTS.md](AGENTS.md) for autonomous-development rules,
- [docs/BIKE_COMPUTER.md](docs/BIKE_COMPUTER.md) for the SpicaBike concept.

The recurring development runner works through one small ROADMAP package at a time. Destructive or physical-device work is explicitly separated as MANUAL.

## Quick start

The bootstrap scripts are intended for Linux or WSL2.

~~~bash
make doctor
make fetch
make rootfs
make kernel
make package
~~~

Generated files go to `out/`; downloaded sources go to `sources/`.

After a successful rootfs build, `out/buildroot/images/` contains `rootfs.cpio.gz`, `rootfs.tar` and `BUILD-MANIFEST.txt`. The manifest records the exact Buildroot checkout commit and SHA-256 hashes for the input/effective configuration and both images. `out/artifacts/SHA256SUMS` records the images copied by `make package`. Run `make check` for offline config and manifest tests. The Buildroot reproducibility setting is experimental; matching hashes across independent builds have not yet been demonstrated.

## Important safety rule

There is intentionally no `make flash` target. Do not flash generated artifacts until the device inventory, backup and recovery procedure in `docs/BRINGUP.md` has been completed on the actual GT-I5700.

## Primary end use: SpicaBike

The intended first complete appliance experience includes:

- GPS speed, distance, moving/elapsed time and auto-pause,
- GPX ride recording,
- physical-key-friendly 320x480 data pages,
- offline course navigation,
- offline maps from microSD,
- course elevation/profile features,
- optional later bridge support for modern cycling sensors.

## Other possible end uses

After the base system is reliable, SpicaOS can also become a dedicated Home Assistant/MQTT panel, network monitor, remote control, GPS logger, offline media player or another lightweight appliance-style device.

---

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="brand/husk/husk-lockup-light.svg">
  <img src="brand/husk/husk-lockup-dark.svg" alt="huSk" width="120">
</picture>

Zrobione przez **huSk**
