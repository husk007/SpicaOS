#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
KERNEL="$ROOT/sources/kernel"
OUT="$ROOT/out/kernel"
HOSTBIN="$ROOT/out/buildroot/host/bin"

if [[ ! -f "$KERNEL/Makefile" ]]; then
  printf 'Kernel source missing. Run make fetch first.\n' >&2
  exit 1
fi

if [[ -n "${CROSS_COMPILE:-}" ]]; then
  CROSS="$CROSS_COMPILE"
else
  compiler="$(find "$HOSTBIN" -maxdepth 1 \( -type f -o -type l \) -name 'arm*-gcc' -print -quit 2>/dev/null || true)"
  if [[ -z "$compiler" ]]; then
    printf 'No ARM cross-compiler found. Run make rootfs first or set CROSS_COMPILE explicitly.\n' >&2
    exit 1
  fi
  CROSS="${compiler%gcc}"
fi

printf 'Using compiler: %s\n' "${CROSS}gcc"
"${CROSS}gcc" --version | head -n 1

mkdir -p "$OUT"
make -C "$KERNEL" O="$OUT" ARCH=arm CROSS_COMPILE="$CROSS" gt_i5700_defconfig

set +e
make -C "$KERNEL" O="$OUT" ARCH=arm CROSS_COMPILE="$CROSS" -j"$(getconf _NPROCESSORS_ONLN 2>/dev/null || echo 2)" zImage modules
status=$?
set -e

if ((status != 0)); then
  printf '\nKernel build failed with the selected compiler.\n' >&2
  printf 'This Linux 3.0 tree may require a legacy GCC or small compatibility patches.\n' >&2
  printf 'Do not work around compiler errors by changing the GT-I5700 hardware configuration.\n' >&2
  exit "$status"
fi

printf 'Kernel image: %s\n' "$OUT/arch/arm/boot/zImage"
