#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
source "$ROOT/scripts/lib/preflight.sh"

preflight_validate_versions "$ROOT/tests/fixtures/versions-valid.env"
if preflight_validate_versions "$ROOT/tests/fixtures/versions-invalid.env" >/dev/null 2>&1; then
  printf 'Expected invalid versions fixture to be rejected.\n' >&2
  exit 1
fi

preflight_validate_buildroot "$ROOT/tests/fixtures/buildroot-valid.config"
tmp="$(mktemp)"
tmp_abi="$(mktemp)"
tmp_fpu="$(mktemp)"
tmp_gcc="$(mktemp)"
tmp_binutils="$(mktemp)"
trap 'rm -f "$tmp" "$tmp_abi" "$tmp_fpu" "$tmp_gcc" "$tmp_binutils"' EXIT

sed '/^BR2_REPRODUCIBLE=y$/d' "$ROOT/tests/fixtures/buildroot-valid.config" > "$tmp"
if preflight_validate_buildroot "$tmp" >/dev/null 2>&1; then
  printf 'Expected missing reproducibility option to be rejected.\n' >&2
  exit 1
fi

sed '/^BR2_ARM_EABI=y$/d' "$ROOT/tests/fixtures/buildroot-valid.config" > "$tmp_abi"
if preflight_validate_buildroot "$tmp_abi" >/dev/null 2>&1; then
  printf 'Expected missing ARM EABI selection to be rejected.\n' >&2
  exit 1
fi

sed '/^BR2_ARM_FPU_VFPV2=y$/d' "$ROOT/tests/fixtures/buildroot-valid.config" > "$tmp_fpu"
if preflight_validate_buildroot "$tmp_fpu" >/dev/null 2>&1; then
  printf 'Expected missing VFPv2 selection to be rejected.\n' >&2
  exit 1
fi

sed '/^BR2_GCC_VERSION_12_X=y$/d' "$ROOT/tests/fixtures/buildroot-valid.config" > "$tmp_gcc"
if preflight_validate_buildroot "$tmp_gcc" >/dev/null 2>&1; then
  printf 'Expected missing GCC 12.x selection to be rejected.\n' >&2
  exit 1
fi

sed '/^BR2_BINUTILS_VERSION_2_40_X=y$/d' "$ROOT/tests/fixtures/buildroot-valid.config" > "$tmp_binutils"
if preflight_validate_buildroot "$tmp_binutils" >/dev/null 2>&1; then
  printf 'Expected missing binutils 2.40 selection to be rejected.\n' >&2
  exit 1
fi

if preflight_validate_buildroot "$ROOT/tests/fixtures/buildroot-invalid.config" >/dev/null 2>&1; then
  printf 'Expected invalid Buildroot fixture to be rejected.\n' >&2
  exit 1
fi

printf 'Preflight fixture tests: OK\n'
