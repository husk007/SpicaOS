#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BR="$ROOT/sources/buildroot"
OUT="$ROOT/out/buildroot"

if [[ ! -f "$BR/Makefile" ]]; then
  printf 'Buildroot source missing. Run make fetch first.\n' >&2
  exit 1
fi

mkdir -p "$OUT"
cp "$ROOT/config/buildroot_defconfig" "$OUT/.config"
printf 'BR2_ROOTFS_OVERLAY="%s"\n' "$ROOT/rootfs/overlay" >> "$OUT/.config"

make -C "$BR" O="$OUT" olddefconfig
make -C "$BR" O="$OUT" -j"$(getconf _NPROCESSORS_ONLN 2>/dev/null || echo 2)"

printf 'Rootfs artifacts:\n'
find "$OUT/images" -maxdepth 1 -type f -printf '  %f\n' | sort
