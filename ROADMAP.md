# SpicaOS ROADMAP

The roadmap is divided into packages so work can progress in small, reviewable increments.

## P0 - Research and safety baseline

- [x] Create SpicaOS repository.
- [x] Identify the GT-I5700 Linux 3.0 development tree.
- [x] Pin the initial kernel revision.
- [x] Confirm a GT-I5700 defconfig exists.
- [x] Record the historical Android device tree and OpenFIMG references.
- [ ] Inventory the actual phone: current firmware, recovery, bootloader behavior and USB modes.
- [ ] Document a tested stock recovery/restore path.
- [ ] Create a backup checklist before any internal-flash experiment.

## P1 - Reproducible host environment

- [x] Add dependency checker.
- [x] Add pinned source fetcher.
- [x] Add ARM1176JZF-S Buildroot configuration.
- [x] Add rootfs build script.
- [x] Add kernel build script.
- [x] Add artifact packager.
- [ ] Run and fix `make doctor` on a clean Linux/WSL2 host.
- [ ] Produce the first rootfs successfully.
- [ ] Determine whether the modern Buildroot cross-compiler can build the Linux 3.0 tree.
- [ ] If necessary, pin a legacy GCC toolchain and document it.

## P2 - Kernel baseline

- [ ] Build `gt_i5700_defconfig` without local modifications.
- [ ] Record kernel image size and module set.
- [ ] Add only the minimum compatibility patches needed by the selected host toolchain.
- [ ] Preserve patches as small commits with upstream-source references.
- [ ] Produce reproducible `zImage` + modules artifacts.

## P3 - Minimal root filesystem

- [ ] Boot BusyBox userspace with `/proc`, `/sys` and `/dev` mounted.
- [ ] Confirm RAM usage after idle boot.
- [ ] Confirm physical keys/input devices are visible.
- [ ] Confirm framebuffer device is visible.
- [ ] Add a minimal local diagnostics shell.

## P4 - Non-destructive device bring-up

- [ ] Determine the safest temporary/test boot path available on the GT-I5700.
- [ ] Validate that a failed test does not destroy the stock recovery route.
- [ ] Capture early kernel logs from the physical device.
- [ ] Document exact boot arguments and partition assumptions.

## P5 - Display and input

- [ ] Display a known framebuffer test pattern.
- [ ] Map touchscreen coordinates.
- [ ] Map all physical keys.
- [ ] Add a lightweight input/event abstraction for the future UI.

## P6 - Storage and USB

- [ ] Mount microSD reliably.
- [ ] Measure read/write behavior.
- [ ] Validate USB device modes supported by the kernel baseline.
- [ ] Add safe removable-storage handling.

## P7 - Networking

- [ ] Identify required Wi-Fi firmware/NVRAM files without redistributing proprietary blobs.
- [ ] Bring up Wi-Fi and DHCP.
- [ ] Bring up Bluetooth/rfkill.
- [ ] Add optional SSH/dropbear only after networking is stable.

## P8 - Audio, GPS and sensors

- [ ] Validate audio codec/output/input.
- [ ] Validate GPS path and required userspace pieces.
- [ ] Validate accelerometer/compass.
- [ ] Decide whether camera support is worth maintaining.

## P9 - Spica shell/UI

- [ ] Select the lightest viable rendering path: framebuffer first, accelerated rendering later.
- [ ] Build a 320x480 full-screen launcher.
- [ ] Add touch + physical-key navigation.
- [ ] Add status widgets for battery/network/time.
- [ ] Measure startup time and memory budget.

## P10 - Appliance modules

- [ ] MQTT/Home Assistant panel.
- [ ] Network monitor/remote-control module.
- [ ] GPS logger.
- [ ] Offline media/control module.
- [ ] Define a simple module API so functions can be enabled independently.

## P11 - Installation and releases

- [ ] Define safe install/upgrade strategy.
- [ ] Add explicit backup verification before destructive operations.
- [ ] Produce versioned release bundles with SHA-256 manifests.
- [ ] Write end-user installation and recovery documentation.

## Current next action

Validate P1 on a clean Linux/WSL2 host, then build the rootfs and attempt the unmodified GT-I5700 kernel with the generated cross-toolchain. Do not flash the phone yet.
