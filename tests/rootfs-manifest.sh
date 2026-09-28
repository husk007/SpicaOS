#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
mkdir -p "$tmp/buildroot" "$tmp/out/images"
git -C "$tmp/buildroot" init -q
git -C "$tmp/buildroot" -c user.name=Test -c user.email=test@example.invalid commit -q --allow-empty -m fixture
printf 'effective config\n' > "$tmp/out/.config"
printf 'cpio image\n' > "$tmp/out/images/rootfs.cpio.gz"
printf 'tar image\n' > "$tmp/out/images/rootfs.tar"

manifest="$tmp/out/images/BUILD-MANIFEST.txt"
bash "$ROOT/scripts/rootfs-manifest.sh" "$tmp/out" "$tmp/buildroot" "$ROOT/config/buildroot_defconfig" >/dev/null
first="$(sha256sum "$manifest" | cut -d ' ' -f 1)"
bash "$ROOT/scripts/rootfs-manifest.sh" "$tmp/out" "$tmp/buildroot" "$ROOT/config/buildroot_defconfig" >/dev/null
[[ "$(sha256sum "$manifest" | cut -d ' ' -f 1)" == "$first" ]]
(cd "$tmp/out/images" && sha256sum -c <(tail -n 2 BUILD-MANIFEST.txt) >/dev/null)

printf 'changed image\n' > "$tmp/out/images/rootfs.tar"
bash "$ROOT/scripts/rootfs-manifest.sh" "$tmp/out" "$tmp/buildroot" "$ROOT/config/buildroot_defconfig" >/dev/null
[[ "$(sha256sum "$manifest" | cut -d ' ' -f 1)" != "$first" ]]

rm "$tmp/out/images/rootfs.cpio.gz"
if bash "$ROOT/scripts/rootfs-manifest.sh" "$tmp/out" "$tmp/buildroot" "$ROOT/config/buildroot_defconfig" >/dev/null 2>&1; then
  printf 'Expected incomplete rootfs output to fail.\n' >&2
  exit 1
fi
printf 'Rootfs manifest tests: OK\n'
