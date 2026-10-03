# Physical device bring-up

This document is intentionally conservative. No internal-flash operation should be attempted until the inventory and recovery sections are complete.

## Evidence captured from the physical phone

Non-destructive host observations recorded on 2026-09-29:

- normal Android boot enumerated over USB as Samsung `04e8:681c`; a `ttyACM0` device was observed,
- Download Mode enumerated as Samsung `04e8:6601`,
- `heimdall detect` reported `Device detected`,
- Heimdall 2.0.2 `download-pit --no-reboot` failed during protocol initialization with `Unexpected handshake response!`,
- no PIT, partition image or other internal-flash data was read or written.

Interpretation: USB connectivity and Download Mode are real physical evidence, but Heimdall/PIT compatibility is not established for this device/bootloader path. Do not treat Heimdall detection alone as a valid recovery or flashing route. A known-good stock restore procedure still has to be verified before any internal write.


## Stage A - inventory the untouched phone

- [ ] Photograph/record the exact model label and battery compartment markings.
- [ ] Record current Android/baseband/build versions.
- [ ] Record whether recovery mode works and how it is entered.
- [x] Record whether download mode works and how it is entered.
- [x] Record how the phone appears over USB in normal boot and Download Mode; recovery-mode USB remains to be recorded.
- [ ] Confirm battery condition and use external power during experiments where appropriate.

## Stage B - recovery preparation

- [ ] Locate a known-correct stock firmware/recovery package for this exact variant.
- [ ] Verify the restore tool and drivers on the host computer before changing the phone.
- [ ] Save any obtainable partition/configuration backups.
- [ ] Record hashes of backup files.
- [ ] Write a step-by-step restore procedure and test as much of it as possible without erasing data.

## Stage C - first Linux experiment

Preferred order:

1. Temporary/non-destructive boot if the boot chain supports it.
2. Recovery-based test environment if temporary boot is unavailable and recovery is safely restorable.
3. Internal flash only after the previous options are ruled out and restore is verified.

First-boot acceptance criteria:

- kernel reaches userspace;
- boot logs can be captured;
- `/proc`, `/sys` and `/dev` are usable;
- rootfs remains minimal and read-only where practical;
- no modem/radio writes are performed;
- framebuffer/input can be inventoried.

## Test log

- 2026-09-29: non-destructive USB/Download Mode inventory performed. Normal boot `04e8:681c`, Download Mode `04e8:6601`; Heimdall detected the device but failed its PIT/protocol handshake. No write/flash operation was performed.
- No physical-device SpicaOS boot, framebuffer/input/GPS test, internal flash or recovery exercise has been performed yet.
