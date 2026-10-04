# Upstream source map

## Linux kernel

Repository: https://github.com/tom3q/spica-3.0

Starting revision: `7f2697b92994821f5b6eb7723276d79b66978453`

Important paths:

- `arch/arm/configs/gt_i5700_defconfig`
- `arch/arm/mach-s3c64xx/mach-gt_i5700.c`
- `arch/arm/mach-s3c64xx/spica_bt.c`
- `drivers/power/spica_battery.c`
- `drivers/misc/spica_dpram.c`
- `sound/soc/samsung/gt_i5700_ak4671_max9877.c`

The pinned tree identifies itself as Linux 3.0.101. Its GT-I5700 defconfig enables ARMv6, AEABI, VFP, stack protector and ARM unwind support. The ARM build logic uses normal kbuild compiler-option probes; modern-toolchain compatibility still requires a real cross-build.

## OpenFIMG

Repository: https://github.com/tom3q/openfimg

Starting revision: `4721b4cd089c8b695a1049ce6c0cc8c08319f57d`

OpenFIMG is an open implementation of an OpenGL-compatible API for Samsung FIMG-3DSE, historically tested on the Galaxy Spica/S3C6410. It is a later graphics-acceleration option, not a first-boot dependency.

## Historical Android device tree

Repository: https://github.com/voku/sm_android_device_samsung_spica

Starting revision: `77406de77c93a38356134a59556ce17a15b8da8b`

This tree is useful as documentation for board ABI, Wi-Fi firmware names, Bluetooth/GPS integration and old Android partition/image assumptions. It should not be treated as authoritative for a new Linux userspace without physical verification.

## Buildroot

Repository: https://github.com/buildroot/buildroot

Pinned tag: `2024.02.1`

Buildroot 2024.02.1 still exposes the `arm1176jzf-s` target and permits custom Linux 3.0.x userspace headers. SpicaOS pins headers to `3.0.101` and selects uClibc-ng because modern glibc in this Buildroot release requires kernel headers >= 3.2.

For the kernel-build baseline, the Buildroot configuration explicitly selects GCC 12.x and binutils 2.40. In Buildroot 2024.02.1 those choices resolve to GCC 12.3.0 and GNU binutils 2.40. These versions are a reproducible first-attempt baseline, not yet successful-kernel-build evidence.

See `docs/KERNEL_TOOLCHAIN.md` for the compatibility, fallback and patch policy.
