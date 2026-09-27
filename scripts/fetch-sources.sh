#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
source "$ROOT/config/versions.env"
mkdir -p "$ROOT/sources"

fetch_pinned() {
  local name="$1" repo="$2" ref="$3" dest="$ROOT/sources/$1"
  if [[ -d "$dest/.git" ]]; then
    current="$(git -C "$dest" rev-parse HEAD)"
    if [[ "$current" == "$ref" ]]; then
      printf '%s already at %s\n' "$name" "$ref"
      return
    fi
    printf '%s exists at %s; resetting to pinned ref %s\n' "$name" "$current" "$ref"
  else
    rm -rf "$dest"
    git init -q "$dest"
    git -C "$dest" remote add origin "$repo"
  fi
  git -C "$dest" fetch --depth 1 origin "$ref"
  git -C "$dest" checkout -q --detach FETCH_HEAD
  test "$(git -C "$dest" rev-parse HEAD)" = "$ref"
}

fetch_tag() {
  local name="$1" repo="$2" ref="$3" dest="$ROOT/sources/$1"
  if [[ -d "$dest/.git" ]] && [[ "$(git -C "$dest" describe --tags --exact-match 2>/dev/null || true)" == "$ref" ]]; then
    printf '%s already at tag %s\n' "$name" "$ref"
    return
  fi
  rm -rf "$dest"
  git clone -q --depth 1 --branch "$ref" "$repo" "$dest"
}

fetch_pinned kernel "$SPICA_KERNEL_REPO" "$SPICA_KERNEL_REF"
fetch_pinned openfimg "$OPENFIMG_REPO" "$OPENFIMG_REF"
fetch_pinned device-spica "$SPICA_DEVICE_REPO" "$SPICA_DEVICE_REF"
fetch_tag buildroot "$BUILDROOT_REPO" "$BUILDROOT_REF"

printf 'Pinned sources fetched successfully.\n'
