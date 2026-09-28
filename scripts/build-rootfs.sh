#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
source "$ROOT/scripts/lib/preflight.sh"
BR="$ROOT/sources/buildroot"
OUT="$ROOT/out/buildroot"

if [[ ! -f "$BR/Makefile" ]]; then
  printf 'Buildroot source missing. Run make fetch first.\n' >&2
  exit 1
fi

mkdir -p "$OUT"
rm -f "$OUT/images/BUILD-MANIFEST.txt"
cp "$ROOT/config/buildroot_defconfig" "$OUT/.config"
printf 'BR2_ROOTFS_OVERLAY="%s"\n' "$ROOT/rootfs/overlay" >> "$OUT/.config"

make -C "$BR" O="$OUT" olddefconfig
preflight_validate_buildroot "$OUT/.config"
grep -Fqx "BR2_ROOTFS_OVERLAY=\"$ROOT/rootfs/overlay\"" "$OUT/.config" || {
  printf 'Buildroot did not retain the rootfs overlay path.\n' >&2
  exit 1
}
make -C "$BR" O="$OUT" -j"$(getconf _NPROCESSORS_ONLN 2>/dev/null || echo 2)"

bash "$ROOT/scripts/rootfs-manifest.sh" "$OUT" "$BR" "$ROOT/config/buildroot_defconfig"

printf 'Rootfs artifacts:\n'
find "$OUT/images" -maxdepth 1 -type f -printf '  %f\n' | sort
