# Legacy kernel toolchain compatibility

This document defines the repository-side compatibility policy for building the pinned GT-I5700 Linux 3.0.101 kernel.

## Pinned baseline

Kernel source:
- repository: `tom3q/spica-3.0`
- revision: `7f2697b92994821f5b6eb7723276d79b66978453`
- kernel version: Linux 3.0.101
- defconfig: `gt_i5700_defconfig`

The pinned kernel configuration enables ARMv6, AEABI, VFP, stack protector and ARM unwind support. The ARM makefile explicitly selects ARM mode and ARMv6 code generation and uses the kernel's normal `cc-option` compatibility probes.

Buildroot 2024.02.1 is the default cross-toolchain producer. Its selected versions are now explicit in `config/buildroot_defconfig`:
- GCC 12.x; Buildroot 2024.02.1 resolves this choice to GCC 12.3.0,
- binutils 2.40,
- uClibc-ng,
- ARM EABI with VFPv2.

The repository pins the Buildroot choice symbols instead of relying on their release defaults.

## Compatibility status

A successful Linux 3.0.101 kernel cross-build with GCC 12.3.0/binutils 2.40 has not yet been recorded. Therefore these versions are the reproducible first-attempt baseline, not a claim that the legacy kernel is already proven compatible with them.

Known risk areas include:
- old kernel C constructs rejected or diagnosed differently by modern GCC,
- assembler/linker behavior that changed since the Linux 3.0 era,
- stack-protector and unwind code paths,
- warnings or generated assembly exposed by newer compilers.

No kernel compatibility patch is justified until an actual pinned-source build failure identifies a concrete cause.

## Toolchain selection policy

`scripts/build-kernel.sh` follows these rules:

1. By default it uses the Buildroot-produced ARM compiler.
2. If zero Buildroot ARM GCC candidates exist, the build stops.
3. If more than one candidate exists, the build stops rather than choosing one arbitrarily.
4. An alternative toolchain is allowed only through an explicit `CROSS_COMPILE` override.
5. The default Buildroot path must report GCC 12.x and binutils 2.40.
6. The target triple must be ARM.
7. Every attempted kernel build writes `out/kernel/TOOLCHAIN.txt` with the compiler/linker fingerprint.

An explicit `CROSS_COMPILE` override is treated as unvalidated evidence. It must never silently become the new repository baseline.

## Failure and patch policy

For the first clean kernel attempt:

1. run `make doctor`,
2. build the pinned Buildroot toolchain/rootfs,
3. run `make kernel` without changing `gt_i5700_defconfig`,
4. preserve the exact compiler/linker fingerprint and first meaningful error,
5. classify the failure before changing compiler or source.

If a source compatibility fix is necessary, use the smallest possible patch and keep it:
- attributable to the exact upstream revision,
- limited to the observed compiler/binutils failure,
- reversible,
- documented with the original error and verification result.

Do not change board configuration to hide a compiler failure. Do not downgrade or replace the toolchain silently. A legacy-toolchain fallback, if ever needed, must be introduced in a separate reviewed change with an exact version/source and a recorded reason.

## Evidence boundary

This policy is repository/static evidence only. A successful cross-build belongs to MANUAL `WP-0A-06`. Physical GT-I5700 boot or flashing evidence is separate and is not implied by a successful kernel build.
