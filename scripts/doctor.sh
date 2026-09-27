#!/usr/bin/env bash
set -euo pipefail

required=(git make gcc g++ bc perl tar gzip bzip2 xz patch awk sed file rsync cpio unzip sha256sum wget find getconf)
missing=()

for cmd in "${required[@]}"; do
  if ! command -v "$cmd" >/dev/null 2>&1; then
    missing+=("$cmd")
  fi
done

if ((${#missing[@]})); then
  printf 'Missing host tools: %s\n' "${missing[*]}" >&2
  printf 'Install them with your distribution package manager and run make doctor again.\n' >&2
  exit 1
fi

printf 'Host dependency check: OK\n'
printf 'Host: %s\n' "$(uname -a)"
printf 'Git: %s\n' "$(git --version)"
printf 'GCC: %s\n' "$(gcc --version | head -n 1)"
