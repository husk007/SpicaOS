#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
KERNEL="$ROOT/sources/kernel"
OUT="$ROOT/out/kernel"
HOSTBIN="$ROOT/out/buildroot/host/bin"

tool_exists() {
  local tool="$1"
  if [[ "$tool" == */* ]]; then
    [[ -x "$tool" ]]
  else
    command -v "$tool" >/dev/null 2>&1
  fi
}

if [[ ! -f "$KERNEL/Makefile" ]]; then
  printf 'Kernel source missing. Run make fetch first.\n' >&2
  exit 1
fi

if [[ -n "${CROSS_COMPILE:-}" ]]; then
  CROSS="$CROSS_COMPILE"
  TOOLCHAIN_SOURCE="explicit CROSS_COMPILE override"
else
  mapfile -t compilers < <(
    find "$HOSTBIN" -maxdepth 1 \( -type f -o -type l \) -name 'arm*-gcc' -print 2>/dev/null | sort
  )
  if (("${#compilers[@]}" == 0)); then
    printf 'No ARM cross-compiler found. Run make rootfs first or set CROSS_COMPILE explicitly.\n' >&2
    exit 1
  fi
  if (("${#compilers[@]}" != 1)); then
    printf 'Ambiguous Buildroot toolchain: found %d ARM gcc candidates.\n' "${#compilers[@]}" >&2
    printf 'Set CROSS_COMPILE explicitly instead of allowing an implicit toolchain switch.\n' >&2
    printf '  %s\n' "${compilers[@]}" >&2
    exit 1
  fi
  CROSS="${compilers[0]%gcc}"
  TOOLCHAIN_SOURCE="pinned Buildroot toolchain"
fi

GCC="${CROSS}gcc"
LD="${CROSS}ld"

for tool in "$GCC" "$LD"; do
  if ! tool_exists "$tool"; then
    printf 'Required cross-tool is not executable: %s\n' "$tool" >&2
    exit 1
  fi
done

gcc_version="$("$GCC" -dumpfullversion -dumpversion 2>/dev/null || "$GCC" -dumpversion)"
gcc_target="$("$GCC" -dumpmachine)"
gcc_banner="$("$GCC" --version)"
gcc_banner="${gcc_banner%%$'\n'*}"
ld_banner="$("$LD" --version)"
ld_banner="${ld_banner%%$'\n'*}"

case "$gcc_target" in
  arm*) ;;
  *)
    printf 'Cross-compiler target is not ARM: %s\n' "$gcc_target" >&2
    exit 1
    ;;
esac

if [[ "$TOOLCHAIN_SOURCE" == "pinned Buildroot toolchain" ]]; then
  case "$gcc_version" in
    12.*) ;;
    *)
      printf 'Pinned Buildroot kernel toolchain must be GCC 12.x; found %s.\n' "$gcc_version" >&2
      printf 'Rebuild the rootfs toolchain from config/buildroot_defconfig.\n' >&2
      exit 1
      ;;
  esac
  if [[ ! "$ld_banner" =~ (^|[[:space:]])2\.40($|[[:space:]]) ]]; then
    printf 'Pinned Buildroot kernel toolchain must use binutils 2.40; found: %s\n' "$ld_banner" >&2
    printf 'Rebuild the rootfs toolchain from config/buildroot_defconfig.\n' >&2
    exit 1
  fi
fi

mkdir -p "$OUT"
{
  printf 'source=%s\n' "$TOOLCHAIN_SOURCE"
  printf 'cross_compile=%s\n' "$CROSS"
  printf 'target=%s\n' "$gcc_target"
  printf 'gcc_version=%s\n' "$gcc_version"
  printf 'gcc_banner=%s\n' "$gcc_banner"
  printf 'ld_banner=%s\n' "$ld_banner"
} > "$OUT/TOOLCHAIN.txt"

printf 'Toolchain source: %s\n' "$TOOLCHAIN_SOURCE"
printf 'Compiler: %s\n' "$gcc_banner"
printf 'Target: %s\n' "$gcc_target"
printf 'Linker: %s\n' "$ld_banner"
printf 'Fingerprint: %s\n' "$OUT/TOOLCHAIN.txt"

make -C "$KERNEL" O="$OUT" ARCH=arm CROSS_COMPILE="$CROSS" gt_i5700_defconfig

set +e
make -C "$KERNEL" O="$OUT" ARCH=arm CROSS_COMPILE="$CROSS" -j"$(getconf _NPROCESSORS_ONLN 2>/dev/null || echo 2)" zImage modules
status=$?
set -e

if ((status != 0)); then
  printf '\nKernel build failed with the selected compiler.\n' >&2
  printf 'Keep the exact failure together with %s before adding compatibility patches.\n' "$OUT/TOOLCHAIN.txt" >&2
  printf 'Do not silently switch toolchains or change the GT-I5700 hardware configuration.\n' >&2
  exit "$status"
fi

printf 'Kernel image: %s\n' "$OUT/arch/arm/boot/zImage"
