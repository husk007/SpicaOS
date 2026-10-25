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
if [[ "${3:-}" == 'status' ]]; then
  if [[ "${MOCK_FAIL_STATUS:-0}" == 1 ]]; then printf 'simulated git status failure\n' >&2; exit 29; fi
  printf '%s' "${MOCK_DIRTY:-}"; exit 0
fi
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
grep -qx 'TRACKED_WORKTREE_DIRTY=false' "$REPORT"
grep -qx 'UNTRACKED_WORKTREE_PRESENT=false' "$REPORT"
grep -qx 'WORKTREE_DIRTY=false' "$REPORT"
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
grep -qx 'UNTRACKED_WORKTREE_PRESENT=false' "$FAILED_REPORT"
grep -qx 'WORKTREE_DIRTY=true' "$FAILED_REPORT"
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
# Untracked source files can change the test results and must not count as
# clean-commit evidence, even if all tracked files are unchanged.
unset MOCK_FAIL_CHECK
export MOCK_DIRTY='?? extra-source.c'
bash "$TMP/repo/scripts/verify-wp-1-02-host.sh" > "$TMP/untracked-out" 2> "$TMP/untracked-err"
UNTRACKED_REPORT="$(grep -l 'UNTRACKED_WORKTREE_PRESENT=true' "$TMP"/out/*/result.env | head -1)"
[[ -n "$UNTRACKED_REPORT" ]]
grep -qx 'TRACKED_WORKTREE_DIRTY=false' "$UNTRACKED_REPORT"
grep -qx 'WORKTREE_DIRTY=true' "$UNTRACKED_REPORT"
grep -qx 'OVERALL=PASS' "$UNTRACKED_REPORT"
grep -q 'not clean-commit evidence' "$TMP/untracked-err"
[[ "$(wc -l < "$MOCK_CALLS")" -eq 8 ]]

# A Git status failure must refuse to produce evidence or run any make target.
# Previously, the failed command substitution was silently treated as clean.
unset MOCK_DIRTY
export MOCK_FAIL_STATUS=1
BEFORE_REPORTS="$(find "$TMP/out" -name result.env -type f | wc -l)"
if bash "$TMP/repo/scripts/verify-wp-1-02-host.sh" > "$TMP/status-out" 2> "$TMP/status-err"; then
  printf 'Expected git status failure to stop verification\n' >&2
  exit 1
fi
grep -q 'Unable to read Git worktree status' "$TMP/status-err"
[[ "$(find "$TMP/out" -name result.env -type f | wc -l)" -eq "$BEFORE_REPORTS" ]]
[[ "$(wc -l < "$MOCK_CALLS")" -eq 8 ]]
printf 'WP-1-02 host verification reporter self-test: PASS\n'
