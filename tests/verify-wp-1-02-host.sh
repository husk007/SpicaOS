#!/usr/bin/env bash
# Hermetic test: mock Git/make, assert reporting never claims device evidence.
set -euo pipefail

ORIGINAL="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)/scripts/verify-wp-1-02-host.sh"
TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT
mkdir -p "$TMP/repo/scripts" "$TMP/repo/docs" "$TMP/repo/apps/bike/record" "$TMP/bin" "$TMP/out"
cp "$ORIGINAL" "$TMP/repo/scripts/verify-wp-1-02-host.sh"
for file in AGENTS.md ROADMAP.md docs/STATUS.md apps/bike/record/Makefile; do
  : > "$TMP/repo/$file"
done
cat > "$TMP/bin/git" <<'SH'
#!/usr/bin/env bash
if [[ "${3:-}" == 'rev-parse' ]]; then printf 'abc123\n'; exit 0; fi
if [[ "${3:-}" == 'status' ]]; then printf '%s' "${MOCK_DIRTY:-}"; exit 0; fi
exit 99
SH
cat > "$TMP/bin/make" <<'SH'
#!/usr/bin/env bash
printf '%s\n' "$*" >> "$MOCK_CALLS"
if [[ "$*" == *'integration'* && "${MOCK_FAIL_INTEGRATION:-0}" == 1 ]]; then
  printf 'integration simulated failure\n' >&2
  exit 17
fi
if [[ "$*" == *'check'* && "${MOCK_FAIL_CHECK:-0}" == 1 ]]; then
  exit 19
fi
SH
chmod +x "$TMP/bin/git" "$TMP/bin/make"
export PATH="$TMP/bin:$PATH" MOCK_CALLS="$TMP/calls"
export SPICA_VERIFY_OUTPUT_ROOT="$TMP/out"

bash "$TMP/repo/scripts/verify-wp-1-02-host.sh" > "$TMP/stdout"
REPORT="$(find "$TMP/out" -name result.env -type f | head -1)"
[[ -n "$REPORT" ]]
grep -qx 'HEAD_SHA=abc123' "$REPORT"
grep -qx 'RECORD_INTEGRATION=PASS' "$REPORT"
grep -qx 'REPOSITORY_CHECK=PASS' "$REPORT"
grep -qx 'GITHUB_ACTIONS=not-run' "$REPORT"
grep -qx 'PHYSICAL_GT_I5700=not-run' "$REPORT"
grep -qx 'OVERALL=PASS' "$REPORT"
[[ "$(wc -l < "$MOCK_CALLS")" -eq 2 ]]

export MOCK_FAIL_INTEGRATION=1 MOCK_DIRTY=' M tracked-file'
if bash "$TMP/repo/scripts/verify-wp-1-02-host.sh" > "$TMP/failed-out" 2> "$TMP/failed-err"; then
  printf 'Expected integration failure to be reported as failure\n' >&2
  exit 1
fi
FAILED_REPORT="$(grep -l 'RECORD_INTEGRATION=FAIL:17' "$TMP"/out/*/result.env | head -1)"
[[ -n "$FAILED_REPORT" ]]
grep -qx 'REPOSITORY_CHECK=PASS' "$FAILED_REPORT"
grep -qx 'TRACKED_WORKTREE_DIRTY=true' "$FAILED_REPORT"
grep -qx 'OVERALL=FAIL' "$FAILED_REPORT"
[[ "$(wc -l < "$MOCK_CALLS")" -eq 4 ]]

unset MOCK_FAIL_INTEGRATION MOCK_DIRTY
export MOCK_FAIL_CHECK=1
if bash "$TMP/repo/scripts/verify-wp-1-02-host.sh" > "$TMP/check-failed-out" 2> "$TMP/check-failed-err"; then
  printf 'Expected repository check failure to fail verification\n' >&2
  exit 1
fi
FAILED_CHECK_REPORT="$(grep -l 'REPOSITORY_CHECK=FAIL:19' "$TMP"/out/*/result.env | head -1)"
[[ -n "$FAILED_CHECK_REPORT" ]]
grep -qx 'RECORD_INTEGRATION=PASS' "$FAILED_CHECK_REPORT"
grep -qx 'OVERALL=FAIL' "$FAILED_CHECK_REPORT"
[[ "$(wc -l < "$MOCK_CALLS")" -eq 6 ]]
printf 'WP-1-02 host verification reporter self-test: PASS\n'
