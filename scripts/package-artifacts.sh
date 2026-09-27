#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
DEST="$ROOT/out/artifacts"
mkdir -p "$DEST"
rm -f "$DEST"/*

copy_if_present() {
  local src="$1" name="$2"
  if [[ -f "$src" ]]; then
    cp "$src" "$DEST/$name"
  fi
}

copy_if_present "$ROOT/out/kernel/arch/arm/boot/zImage" zImage
copy_if_present "$ROOT/out/buildroot/images/rootfs.cpio.gz" rootfs.cpio.gz
copy_if_present "$ROOT/out/buildroot/images/rootfs.tar" rootfs.tar

if ! find "$DEST" -maxdepth 1 -type f | grep -q .; then
  printf 'No build artifacts found. Build rootfs and/or kernel first.\n' >&2
  exit 1
fi

: > "$DEST/SHA256SUMS"
for name in zImage rootfs.cpio.gz rootfs.tar; do
  if [[ -f "$DEST/$name" ]]; then
    (cd "$DEST" && sha256sum "$name") >> "$DEST/SHA256SUMS"
  fi
done

printf 'Artifacts collected in %s\n' "$DEST"
printf 'These files are build outputs, not yet approved flash images.\n'
