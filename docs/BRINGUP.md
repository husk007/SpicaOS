# Physical device bring-up

This document is intentionally conservative. No internal-flash operation should be attempted until the inventory and recovery sections are complete.

## Stage A - inventory the untouched phone

- [ ] Photograph/record the exact model label and battery compartment markings.
- [ ] Record current Android/baseband/build versions.
- [ ] Record whether recovery mode works and how it is entered.
- [ ] Record whether download mode works and how it is entered.
- [ ] Record how the phone appears over USB in each mode.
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

No physical-device SpicaOS test has been performed yet.
