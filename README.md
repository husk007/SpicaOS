# SpicaOS

SpicaOS is an experimental, lightweight Linux userspace for the Samsung Galaxy Spica GT-I5700.

The goal is not to force a modern Android release onto 2009 hardware. The goal is to reuse the existing Linux board support for the S3C6410 platform and turn the phone into a small, fast, purpose-built Linux device.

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

## Current status

**Phase 0/1 - repository bootstrap and reproducible host build.**

The repository now contains the host-side build skeleton. The next objective is to validate the toolchain and produce the first kernel/rootfs artifacts without flashing a phone.

See [ROADMAP.md](ROADMAP.md) for implementation packages and [AGENTS.md](AGENTS.md) for development rules.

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

## Important safety rule

There is intentionally no `make flash` target. Do not flash generated artifacts until the device inventory, backup and recovery procedure in `docs/BRINGUP.md` has been completed on the actual GT-I5700.

## Possible end uses

After the base system is reliable, SpicaOS can become a dedicated Home Assistant/MQTT panel, network monitor, remote control, GPS logger, offline media player or another lightweight appliance-style device.
