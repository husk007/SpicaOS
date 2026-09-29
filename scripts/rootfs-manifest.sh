#!/usr/bin/env bash
set -euo pipefail

out="${1:?usage: rootfs-manifest.sh OUT BUILDROOT CONFIG}"
br="${2:?usage: rootfs-manifest.sh OUT BUILDROOT CONFIG}"
config="${3:?usage: rootfs-manifest.sh OUT BUILDROOT CONFIG}"
images="$out/images"

for path in "$out/.config" "$config" "$images/rootfs.cpio.gz" "$images/rootfs.tar"; do
  [[ -f "$path" && -s "$path" ]] || {
    printf 'Missing or empty rootfs build input/artifact: %s\n' "$path" >&2
    exit 1
  }
done

revision="$(git -C "$br" rev-parse --verify HEAD)"
[[ "$revision" =~ ^[0-9a-f]{40}$ ]] || {
  printf 'Cannot identify Buildroot source revision.\n' >&2
  exit 1
}

temp="$(mktemp "$images/.BUILD-MANIFEST.XXXXXX")"
trap 'rm -f "$temp"' EXIT
{
  printf 'Buildroot commit: %s\n' "$revision"
  printf 'Buildroot input defconfig SHA-256: %s\n' "$(sha256sum "$config" | cut -d ' ' -f 1)"
  printf 'Effective Buildroot .config SHA-256: %s\n' "$(sha256sum "$out/.config" | cut -d ' ' -f 1)"
  (cd "$images" && sha256sum rootfs.cpio.gz rootfs.tar)
} > "$temp"
mv -f "$temp" "$images/BUILD-MANIFEST.txt"
printf 'Rootfs build manifest: %s\n' "$images/BUILD-MANIFEST.txt"
