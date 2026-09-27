# GT-I5700 hardware notes

## Confirmed from the selected source trees

- Board target: `GT-I5700` / `MACH_GT_I5700`.
- SoC family: Samsung S3C6410.
- CPU build target used by the historical Android tree: `arm1176jzf-s` / ARMv6 with VFP.
- Kernel configuration: `arch/arm/configs/gt_i5700_defconfig`.
- Historical Wi-Fi configuration uses a `dhd` module and external firmware/NVRAM files.
- Historical device configuration declares Broadcom Bluetooth support.
- Historical device configuration references Samsung GPS libraries.
- The Linux 3.0 tree contains Spica-specific battery, Bluetooth and audio support.

## Do not assume yet

- Exact bootloader revision on the user's physical phone.
- Exact partition layout/offsets of the physical phone.
- Whether a temporary/non-destructive boot mechanism is available in the installed bootloader.
- Which proprietary Wi-Fi/GPS/camera userspace blobs are required for a non-Android userspace.
- Whether every driver in the Linux 3.0 tree is complete/stable on this device.

These unknowns block flashing, not host-side development.
