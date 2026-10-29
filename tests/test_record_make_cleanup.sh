#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
work="$(mktemp -d "${TMPDIR:-/tmp}/spica-record-make.XXXXXX")"
trap 'rm -rf -- "$work"' EXIT
mkdir -p "$work/record/tests"
cp "$ROOT/apps/bike/record/Makefile" "$work/record/Makefile"
printf 'print("record journal stub: PASS")\n' > "$work/record/tests/test_record_journal.py"
printf 'untouched\n' > "$work/record/tests/keep.txt"

cat > "$work/mock-cc" <<'MOCK'
#!/usr/bin/env bash
set -euo pipefail
: "${SPICA_MOCK_CC_LOG:?}"
printf 'compile\n' >> "$SPICA_MOCK_CC_LOG"
number="$(wc -l < "$SPICA_MOCK_CC_LOG")"
output=""
while (( $# )); do
    if [[ "$1" == '-o' ]]; then
        shift
        output="${1:?missing -o output}"
    fi
    shift
done
[[ -n "$output" ]] || exit 38
mkdir -p "$(dirname "$output")"
cat > "$output" <<'TEST'
#!/bin/sh
set -eu
: "${SPICA_MOCK_RUN_LOG:?}"
printf 'run\n' >> "$SPICA_MOCK_RUN_LOG"
number="$(wc -l < "$SPICA_MOCK_RUN_LOG")"
if [ "$number" -eq "${SPICA_MOCK_TEST_FAIL_AT:-0}" ]; then
    exit 49
fi
exit 0
TEST
if [[ "$number" -eq "${SPICA_MOCK_CC_FAIL_AT:-0}" ]]; then
    # Simulate a compiler that created an incomplete output before failing.
    exit 37
fi
chmod +x "$output"
MOCK
chmod +x "$work/mock-cc"

check_clean() {
    local remaining
    remaining="$(find "$work/record/tests" -maxdepth 1 -name '.spica-*' -print -quit)"
    [[ -z "$remaining" ]] || { printf 'Leftover test artifact: %s\n' "$remaining" >&2; return 1; }
    [[ "$(cat "$work/record/tests/keep.txt")" == 'untouched' ]]
}

run_case() {
    local name="$1" target="$2" compile_fail_at="$3" run_fail_at="$4"
    local expected_success="$5" expected_compiles="$6" expected_runs="$7"
    : > "$work/cc.log"
    : > "$work/run.log"
    if SPICA_MOCK_CC_LOG="$work/cc.log" SPICA_MOCK_RUN_LOG="$work/run.log" \
        SPICA_MOCK_CC_FAIL_AT="$compile_fail_at" \
        SPICA_MOCK_TEST_FAIL_AT="$run_fail_at" \
        make -s --no-print-directory -C "$work/record" \
             CC="$work/mock-cc" "$target" > "$work/make.log" 2>&1; then
        [[ "$expected_success" == yes ]] || { printf '%s unexpectedly passed\n' "$name" >&2; return 1; }
    else
        [[ "$expected_success" == no ]] || { cat "$work/make.log" >&2; return 1; }
    fi
    [[ "$(wc -l < "$work/cc.log")" -eq "$expected_compiles" ]] || {
        printf '%s: unexpected compiler count\n' "$name" >&2; return 1;
    }
    [[ "$(wc -l < "$work/run.log")" -eq "$expected_runs" ]] || {
        printf '%s: unexpected test execution count\n' "$name" >&2; return 1;
    }
    check_clean
}

# The real Makefile currently builds two integration and 23 full-test C
# binaries. Runtime failure must stop at the failing test, return failure,
# and clean even when every compilation has succeeded.
run_case integration-success integration 0 0 yes 2 2
run_case integration-compile-failure integration 2 0 no 2 0
run_case integration-first-test-failure integration 0 1 no 2 1
run_case integration-last-test-failure integration 0 2 no 2 2
run_case test-success test 0 0 yes 23 23
run_case test-compile-failure test 3 0 no 3 0
run_case test-first-test-failure test 0 1 no 23 1
run_case test-middle-test-failure test 0 12 no 23 12
run_case test-last-test-failure test 0 23 no 23 23
printf 'Record Makefile fail-fast and cleanup fixtures: PASS (9 mock scenarios; no C sources built)\n'
