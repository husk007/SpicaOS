#!/usr/bin/env bash
set -euo pipefail

# Offline repository preflight checks.

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"

while IFS= read -r -d '' script; do
  bash -n "$script"
done < <(find "$ROOT/scripts" -type f -name '*.sh' -print0)

grep -qx 'BR2_arm=y' "$ROOT/config/buildroot_defconfig"
grep -qx 'BR2_arm1176jzf_s=y' "$ROOT/config/buildroot_defconfig"
grep -qx 'BR2_TOOLCHAIN_BUILDROOT_UCLIBC=y' "$ROOT/config/buildroot_defconfig"
grep -qx 'BR2_DEFAULT_KERNEL_VERSION="3.0.101"' "$ROOT/config/buildroot_defconfig"
grep -qx 'BR2_PACKAGE_HOST_LINUX_HEADERS_CUSTOM_3_0=y' "$ROOT/config/buildroot_defconfig"

grep -qx 'SPICA_KERNEL_REF=7f2697b92994821f5b6eb7723276d79b66978453' "$ROOT/config/versions.env"

printf 'Repository checks: OK\n'
