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
cat > "$TMP/bin/git" <<'MOCK_GIT'
#!/usr/bin/env bash
if [[ "${1:-}" == 'ls-files' ]]; then
  if [[ "${2:-}" == '--stage' ]]; then
    # A staged blob may be changed while both porcelain and working file
    # bytes stay unchanged. Model the post-test index independently.
    if [[ -f "${MOCK_TESTS_RAN:-/dev/null}" && "${MOCK_MOVE_INDEX:-0}" == 1 ]]; then
      printf '100644 0000000000000000000000000000000000000002 0\tAGENTS.md\0'
    else
      printf '100644 0000000000000000000000000000000000000001 0\tAGENTS.md\0'
    fi
    exit 0
  fi
  printf 'AGENTS.md\0ROADMAP.md\0docs/STATUS.md\0apps/bike/record/Makefile\0'
  if [[ -n "${MOCK_EXTRA_SOURCE:-}" ]]; then
    printf '%s\0' "$MOCK_EXTRA_SOURCE"
  fi
  exit 0
fi
if [[ "${3:-}" == 'rev-parse' ]]; then
  if [[ -f "${MOCK_TESTS_RAN:-/dev/null}" && "${MOCK_MOVE_HEAD:-0}" == 1 ]]; then
    printf 'changed-commit\n'
  else
    printf 'abc123\n'
  fi
  exit 0
fi
if [[ "${3:-}" == 'status' ]]; then
  if [[ "${MOCK_FAIL_STATUS:-0}" == 1 ||
        ( -f "${MOCK_TESTS_RAN:-/dev/null}" && "${MOCK_FAIL_LATE_STATUS:-0}" == 1 ) ]]; then
    printf 'simulated git status failure\n' >&2
    exit 29
  fi
  if [[ -f "${MOCK_TESTS_RAN:-/dev/null}" && -n "${MOCK_POST_DIRTY:-}" ]]; then
    printf '%s' "$MOCK_POST_DIRTY"
  else
    printf '%s' "${MOCK_DIRTY:-}"
  fi
  exit 0
fi
exit 99
MOCK_GIT
cat > "$TMP/bin/make" <<'MOCK_MAKE'
#!/usr/bin/env bash
printf '%s\n' "$*" >> "$MOCK_CALLS"
touch "$MOCK_TESTS_RAN"
if [[ -n "${MOCK_EDIT_SOURCE:-}" ]]; then
  printf 'new source bytes\n' >> "$MOCK_EDIT_SOURCE"
fi
if [[ "$*" == *'integration'* && "${MOCK_FAIL_INTEGRATION:-0}" == 1 ]]; then
  printf 'integration simulated failure\n' >&2
  exit 17
fi
if [[ "$*" == *'check'* && "${MOCK_FAIL_CHECK:-0}" == 1 ]]; then
  exit 19
fi
MOCK_MAKE
chmod +x "$TMP/bin/git" "$TMP/bin/make"
export PATH="$TMP/bin:$PATH" MOCK_CALLS="$TMP/calls" MOCK_TESTS_RAN="$TMP/tests-ran"
export SPICA_VERIFY_OUTPUT_ROOT="$TMP/out"

bash "$TMP/repo/scripts/verify-wp-1-02-host.sh" > "$TMP/stdout"
REPORT="$(find "$TMP/out" -name result.env -type f | head -1)"
[[ -n "$REPORT" ]]
grep -qx 'HEAD_SHA=abc123' "$REPORT"
grep -qx 'RECORD_INTEGRATION=PASS' "$REPORT"
grep -qx 'REPOSITORY_CHECK=PASS' "$REPORT"
grep -qx 'GITHUB_ACTIONS=not-run' "$REPORT"
grep -qx 'PHYSICAL_GT_I5700=not-run' "$REPORT"
grep -qx 'POSTCHECK=PASS' "$REPORT"
grep -qx 'OVERALL=PASS' "$REPORT"
grep -qx 'TRACKED_WORKTREE_DIRTY=false' "$REPORT"
grep -qx 'UNTRACKED_WORKTREE_PRESENT=false' "$REPORT"
grep -qx 'WORKTREE_DIRTY=false' "$REPORT"
[[ "$(wc -l < "$MOCK_CALLS")" -eq 2 ]]

export MOCK_FAIL_INTEGRATION=1 MOCK_DIRTY=' M tracked-file'
rm -f "$MOCK_TESTS_RAN"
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
rm -f "$MOCK_TESTS_RAN"
if bash "$TMP/repo/scripts/verify-wp-1-02-host.sh" > "$TMP/check-failed-out" 2> "$TMP/check-failed-err"; then
  printf 'Expected repository check failure to fail verification\n' >&2
  exit 1
fi
FAILED_CHECK_REPORT="$(grep -l 'REPOSITORY_CHECK=FAIL:19' "$TMP"/out/*/result.env | head -1)"
[[ -n "$FAILED_CHECK_REPORT" ]]
grep -qx 'RECORD_INTEGRATION=PASS' "$FAILED_CHECK_REPORT"
grep -qx 'OVERALL=FAIL' "$FAILED_CHECK_REPORT"
[[ "$(wc -l < "$MOCK_CALLS")" -eq 6 ]]

# Untracked source files can change test results, and remain only dirty evidence.
unset MOCK_FAIL_CHECK
export MOCK_DIRTY='?? extra-source.c'
rm -f "$MOCK_TESTS_RAN"
bash "$TMP/repo/scripts/verify-wp-1-02-host.sh" > "$TMP/untracked-out" 2> "$TMP/untracked-err"
UNTRACKED_REPORT="$(grep -l 'UNTRACKED_WORKTREE_PRESENT=true' "$TMP"/out/*/result.env | head -1)"
[[ -n "$UNTRACKED_REPORT" ]]
grep -qx 'TRACKED_WORKTREE_DIRTY=false' "$UNTRACKED_REPORT"
grep -qx 'WORKTREE_DIRTY=true' "$UNTRACKED_REPORT"
grep -qx 'OVERALL=PASS' "$UNTRACKED_REPORT"
grep -q 'not clean-commit evidence' "$TMP/untracked-err"
[[ "$(wc -l < "$MOCK_CALLS")" -eq 8 ]]

# Failed initial Git status: do not allocate output or run any test.
unset MOCK_DIRTY
export MOCK_FAIL_STATUS=1
rm -f "$MOCK_TESTS_RAN"
BEFORE_REPORTS="$(find "$TMP/out" -name result.env -type f | wc -l)"
if bash "$TMP/repo/scripts/verify-wp-1-02-host.sh" > "$TMP/status-out" 2> "$TMP/status-err"; then
  printf 'Expected git status failure to stop verification\n' >&2
  exit 1
fi
grep -q 'Unable to read Git worktree status' "$TMP/status-err"
[[ "$(find "$TMP/out" -name result.env -type f | wc -l)" -eq "$BEFORE_REPORTS" ]]
[[ "$(wc -l < "$MOCK_CALLS")" -eq 8 ]]

# A changed HEAD after test execution invalidates even all-PASS test outputs.
unset MOCK_FAIL_STATUS
export MOCK_MOVE_HEAD=1
rm -f "$MOCK_TESTS_RAN"
if bash "$TMP/repo/scripts/verify-wp-1-02-host.sh" > "$TMP/head-out" 2> "$TMP/head-err"; then
  printf 'Expected a changed HEAD to invalidate host evidence\n' >&2
  exit 1
fi
grep -q 'Git HEAD/worktree changed during verification' "$TMP/head-err"
HEAD_REPORT="$(grep -l 'POSTCHECK=FAIL:source-changed' "$TMP"/out/*/result.env | head -1)"
[[ -n "$HEAD_REPORT" ]]
grep -qx 'RECORD_INTEGRATION=PASS' "$HEAD_REPORT"
grep -qx 'REPOSITORY_CHECK=PASS' "$HEAD_REPORT"
grep -qx 'OVERALL=FAIL' "$HEAD_REPORT"
[[ "$(wc -l < "$MOCK_CALLS")" -eq 10 ]]

# A newly untracked source during tests also invalidates source provenance.
unset MOCK_MOVE_HEAD
export MOCK_POST_DIRTY='?? new-module.c'
rm -f "$MOCK_TESTS_RAN"
if bash "$TMP/repo/scripts/verify-wp-1-02-host.sh" > "$TMP/dirtied-out" 2> "$TMP/dirtied-err"; then
  printf 'Expected a changing worktree to invalidate host evidence\n' >&2
  exit 1
fi
POST_REPORT="$(grep -l 'POSTCHECK=FAIL:source-changed' "$TMP"/out/*/result.env | tail -1)"
[[ -n "$POST_REPORT" ]]
grep -qx 'OVERALL=FAIL' "$POST_REPORT"
[[ "$(wc -l < "$MOCK_CALLS")" -eq 12 ]]

# A failed final Git status cannot silently yield an overall PASS.
unset MOCK_POST_DIRTY
export MOCK_FAIL_LATE_STATUS=1
rm -f "$MOCK_TESTS_RAN"
if bash "$TMP/repo/scripts/verify-wp-1-02-host.sh" > "$TMP/late-status-out" 2> "$TMP/late-status-err"; then
  printf 'Expected a failed final Git status to invalidate host evidence\n' >&2
  exit 1
fi
grep -q 'Unable to recheck Git worktree after tests' "$TMP/late-status-err"
LATE_REPORT="$(grep -l 'POSTCHECK=FAIL:git-status' "$TMP"/out/*/result.env | head -1)"
[[ -n "$LATE_REPORT" ]]
grep -qx 'OVERALL=FAIL' "$LATE_REPORT"
[[ "$(wc -l < "$MOCK_CALLS")" -eq 14 ]]
# Regression: a dirty tracked file can change without changing porcelain.
unset MOCK_FAIL_LATE_STATUS
export MOCK_DIRTY=' M AGENTS.md' MOCK_EDIT_SOURCE="$TMP/repo/AGENTS.md"
rm -f "$MOCK_TESTS_RAN"
if bash "$TMP/repo/scripts/verify-wp-1-02-host.sh" > "$TMP/same-status-out" 2> "$TMP/same-status-err"; then
  printf 'Expected same-status tracked source rewrite to invalidate evidence\n' >&2
  exit 1
fi
SAME_STATUS_DIR="$(sed -n 's/^WP-1-02 host evidence incomplete: //p' "$TMP/same-status-err" | tail -1)"
[[ -f "$SAME_STATUS_DIR/result.env" ]]
grep -qx 'POSTCHECK=FAIL:source-changed' "$SAME_STATUS_DIR/result.env"
grep -qx 'OVERALL=FAIL' "$SAME_STATUS_DIR/result.env"
[[ "$(wc -l < "$MOCK_CALLS")" -eq 16 ]]

# Repeat with untracked content: pathname remains ?? but bytes differ.
printf 'original\n' > "$TMP/repo/untracked.fixture"
export MOCK_DIRTY='?? untracked.fixture'
export MOCK_EXTRA_SOURCE='untracked.fixture' MOCK_EDIT_SOURCE="$TMP/repo/untracked.fixture"
rm -f "$MOCK_TESTS_RAN"
if bash "$TMP/repo/scripts/verify-wp-1-02-host.sh" > "$TMP/untracked-rewrite-out" 2> "$TMP/untracked-rewrite-err"; then
  printf 'Expected same-status untracked source rewrite to invalidate evidence\n' >&2
  exit 1
fi
UNTRACKED_DIR="$(sed -n 's/^WP-1-02 host evidence incomplete: //p' "$TMP/untracked-rewrite-err" | tail -1)"
[[ -f "$UNTRACKED_DIR/result.env" ]]
grep -qx 'POSTCHECK=FAIL:source-changed' "$UNTRACKED_DIR/result.env"
grep -qx 'OVERALL=FAIL' "$UNTRACKED_DIR/result.env"
[[ "$(wc -l < "$MOCK_CALLS")" -eq 18 ]]
unset MOCK_DIRTY MOCK_EXTRA_SOURCE MOCK_EDIT_SOURCE

# Index changes are invisible to porcelain when a path remains MM and the
# working file is unchanged. Reject attribution to a stale staged blob.
export MOCK_DIRTY='MM AGENTS.md' MOCK_MOVE_INDEX=1
rm -f "$MOCK_TESTS_RAN"
if bash "$TMP/repo/scripts/verify-wp-1-02-host.sh" > "$TMP/index-rewrite-out" 2> "$TMP/index-rewrite-err"; then
  printf 'Expected changed staged index blob to invalidate evidence\\n' >&2
  exit 1
fi
INDEX_DIR="$(sed -n 's/^WP-1-02 host evidence incomplete: //p' "$TMP/index-rewrite-err" | tail -1)"
[[ -f "$INDEX_DIR/result.env" ]]
grep -qx 'POSTCHECK=FAIL:source-changed' "$INDEX_DIR/result.env"
grep -qx 'RECORD_INTEGRATION=PASS' "$INDEX_DIR/result.env"
grep -qx 'REPOSITORY_CHECK=PASS' "$INDEX_DIR/result.env"
grep -qx 'OVERALL=FAIL' "$INDEX_DIR/result.env"
[[ "$(wc -l < "$MOCK_CALLS")" -eq 20 ]]
unset MOCK_DIRTY MOCK_MOVE_INDEX

printf 'WP-1-02 host verification reporter self-test: PASS\\n'
