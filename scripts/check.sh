#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
source "$ROOT/scripts/lib/preflight.sh"

while IFS= read -r -d '' script; do
  bash -n "$script"
done < <(find "$ROOT/scripts" "$ROOT/tests" -type f -name '*.sh' -print0)

if command -v shellcheck >/dev/null 2>&1; then
  mapfile -d '' shell_files < <(find "$ROOT/scripts" "$ROOT/tests" -type f -name '*.sh' -print0)
  if (("${#shell_files[@]}")); then
    shellcheck "${shell_files[@]}"
  fi
  printf 'ShellCheck: OK\n'
else
  printf 'ShellCheck: not installed; bash -n syntax checks completed.\n'
fi

preflight_validate_versions "$ROOT/config/versions.env"
preflight_validate_buildroot "$ROOT/config/buildroot_defconfig"
preflight_validate_required_paths "$ROOT"
preflight_validate_generated_ignores "$ROOT"
bash "$ROOT/tests/preflight.sh"
bash "$ROOT/tests/rootfs-manifest.sh"
make -C "$ROOT/apps/bike/services" test
make -C "$ROOT/apps/bike/gps" test
make -C "$ROOT/apps/bike/input" test
make -C "$ROOT/apps/bike/keys" test
make -C "$ROOT/apps/bike/render" test
make -C "$ROOT/apps/bike/dashboard" test
bash "$ROOT/tests/test_storage_make_cleanup.sh"
make -C "$ROOT/apps/bike/storage" test
make -C "$ROOT/apps/bike/power" test
make -C "$ROOT/apps/bike/ride" test
bash "$ROOT/tests/test_gpx_make_cleanup.sh"
make -C "$ROOT/apps/bike/gpx" test
bash "$ROOT/tests/test_record_make_cleanup.sh"
bash "$ROOT/tests/test_export_wp_1_02_source_bundle.sh"
PYTHONDONTWRITEBYTECODE=1 python3 "$ROOT/tests/test_check_wp_1_02_archive.py"
PYTHONDONTWRITEBYTECODE=1 python3 "$ROOT/tests/test_archive_required_root.py"
PYTHONDONTWRITEBYTECODE=1 python3 "$ROOT/tests/test_resource_limits.py"
PYTHONDONTWRITEBYTECODE=1 python3 "$ROOT/tests/test_archive_stream_bounds.py"
PYTHONDONTWRITEBYTECODE=1 python3 "$ROOT/tests/test_archive_path_bounds.py"
PYTHONDONTWRITEBYTECODE=1 python3 "$ROOT/tests/test_archive_source_fd.py"
bash "$ROOT/tests/test_verify_wp_1_02_offline_bundle.sh"
make -C "$ROOT/apps/bike/record" test
PYTHONDONTWRITEBYTECODE=1 python3 "$ROOT/tests/test_gpx_journal.py"
PYTHONDONTWRITEBYTECODE=1 python3 "$ROOT/tests/test_gpx_journal_pending_swap.py"
PYTHONDONTWRITEBYTECODE=1 python3 "$ROOT/tests/test_gpx_journal_source_snapshot.py"
PYTHONDONTWRITEBYTECODE=1 python3 "$ROOT/tests/test_gpx_journal_canonical_grammar.py"

bash "$ROOT/tests/verify-wp-1-02-host.sh"

printf 'Repository checks: OK\n'
