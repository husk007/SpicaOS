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
if preflight_validate_buildroot "$ROOT/tests/fixtures/buildroot-invalid.config" >/dev/null 2>&1; then
  printf 'Expected invalid Buildroot fixture to be rejected.\n' >&2
  exit 1
fi

printf 'Preflight fixture tests: OK\n'
