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

## P10 - Bike computer module (primary appliance target)

Design details: [docs/BIKE_COMPUTER.md](docs/BIKE_COMPUTER.md)

### P10.1 Core ride computer
- [x] Define bike-computer product scope and hardware constraints.
- [ ] Read position, speed, heading and time from the GPS service.
- [ ] Implement moving/stopped detection and auto-pause.
- [ ] Calculate current, average and maximum speed.
- [ ] Calculate trip distance, moving time and elapsed time.
- [ ] Add configurable ride data pages optimized for 320x480.
- [ ] Operate all essential ride functions with physical keys.

### P10.2 Ride recording
- [ ] Record a ride as GPX on microSD.
- [ ] Make ride logs resilient to sudden power loss.
- [ ] Add ride summary: distance, time, avg/max speed and track.
- [ ] Evaluate FIT export as a later compatibility option.

### P10.3 Offline maps and course navigation
- [ ] Implement a minimal offline map reader from microSD.
- [ ] Start with preprocessed raster/MBTiles or a device-specific compact tile format.
- [ ] Display current GPS position and heading on the map.
- [ ] Load and draw a GPX course.
- [ ] Calculate distance to course and off-course warning.
- [ ] Add distance-to-next course point / cue where route data permits.
- [ ] Evaluate track-up map rotation after basic north-up rendering is stable.
- [ ] Evaluate a compact vector-map format after RAM/CPU measurements.

### P10.4 Elevation and climbing
- [ ] Display GPS altitude with an explicit accuracy caveat.
- [ ] Read elevation profile from GPX/course data when present.
- [ ] Show current position on the route elevation profile.
- [ ] Calculate ascent remaining from precomputed route elevation.
- [ ] Add simple climb detection from course elevation data.
- [ ] Do not claim barometric altitude: GT-I5700 has no known barometric sensor.

### P10.5 External cycling sensors
- [ ] Document Bluetooth 2.1 / no native BLE/ANT+ limitation.
- [ ] Define optional SpicaBridge protocol for modern BLE cycling sensors.
- [ ] Prototype ESP32 bridge: BLE heart-rate/speed/cadence/power -> Bluetooth Classic SPP or Wi-Fi to Spica.
- [ ] Keep the base bike computer fully usable without an external bridge.

### P10.6 Power and outdoor usability
- [ ] Measure GPS + display battery runtime on the actual device.
- [ ] Add adaptive screen blanking/dimming modes.
- [ ] Support external USB power during a ride.
- [ ] Test sunlight readability and define high-contrast UI mode.
- [ ] Design/identify a secure handlebar mount and weather-protection approach.

## P11 - Other appliance modules

- [ ] MQTT/Home Assistant panel.
- [ ] Network monitor/remote-control module.
- [ ] Offline media/control module.
- [ ] Define a simple module API so functions can be enabled independently.

## P12 - Installation and releases

- [ ] Define safe install/upgrade strategy.
- [ ] Add explicit backup verification before destructive operations.
- [ ] Produce versioned release bundles with SHA-256 manifests.
- [ ] Write end-user installation and recovery documentation.

## Current next action

Validate P1 on a clean Linux/WSL2 host, then build the rootfs and attempt the unmodified GT-I5700 kernel with the generated cross-toolchain. In parallel, treat the bike-computer module as the primary application target so GPS, framebuffer, physical keys and microSD receive priority during hardware bring-up. Do not flash the phone yet.
