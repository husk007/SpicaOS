#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
work="$(mktemp -d "${TMPDIR:-/tmp}/spica-gpx-make.XXXXXX")"
trap 'rm -rf -- "$work"' EXIT
mkdir -p "$work/gpx/tests"
cp "$ROOT/apps/bike/gpx/Makefile" "$work/gpx/Makefile"
printf 'keep\n' > "$work/gpx/tests/keep.txt"

cat > "$work/mock-cc" <<'MOCK'
#!/usr/bin/env bash
set -euo pipefail
: "${SPICA_MOCK_CC_LOG:?}"
printf 'compile\n' >> "$SPICA_MOCK_CC_LOG"
output=""
while (( $# )); do
    if [[ "$1" == '-o' ]]; then
        shift
        output="${1:?missing -o output}"
    fi
    shift
done
[[ -n "$output" ]] || exit 38
if [[ "${SPICA_MOCK_CC_FAIL_BEFORE:-0}" == 1 ]]; then exit 37; fi
mkdir -p "$(dirname "$output")"
cat > "$output" <<'TEST'
#!/bin/sh
set -eu
printf 'run\n' >> "${SPICA_MOCK_RUN_LOG:?}"
exit "${SPICA_MOCK_TEST_EXIT:-0}"
TEST
if [[ "${SPICA_MOCK_CC_FAIL_AFTER:-0}" == 1 ]]; then
    # Compiler failed after creating an incomplete test binary.
    exit 37
fi
chmod +x "$output"
MOCK
chmod +x "$work/mock-cc"

run_case() {
    local name="$1" before="$2" after="$3" test_exit="$4"
    local expected_success="$5" expected_runs="$6"
    : > "$work/cc.log"
    : > "$work/run.log"
    if SPICA_MOCK_CC_LOG="$work/cc.log" SPICA_MOCK_RUN_LOG="$work/run.log" \
       SPICA_MOCK_CC_FAIL_BEFORE="$before" SPICA_MOCK_CC_FAIL_AFTER="$after" \
       SPICA_MOCK_TEST_EXIT="$test_exit" \
       make -s --no-print-directory -C "$work/gpx" \
         CC="$work/mock-cc" test > "$work/make.log" 2>&1; then
        [[ "$expected_success" == yes ]] || {
            printf '%s unexpectedly passed\n' "$name" >&2; return 1;
        }
    else
        [[ "$expected_success" == no ]] || {
            printf '%s unexpectedly failed\n' "$name" >&2;
            cat "$work/make.log" >&2; return 1;
        }
    fi
    [[ "$(wc -l < "$work/cc.log")" -eq 1 ]] || {
        printf '%s: wrong compiler count\n' "$name" >&2; return 1;
    }
    [[ "$(wc -l < "$work/run.log")" -eq "$expected_runs" ]] || {
        printf '%s: wrong test count\n' "$name" >&2; return 1;
    }
    [[ ! -e "$work/gpx/tests/.spica-gpx-test" ]] || {
        printf '%s: leftover test artifact\n' "$name" >&2; return 1;
    }
    [[ "$(cat "$work/gpx/tests/keep.txt")" == keep ]]
}
run_case success 0 0 0 yes 1
run_case compiler-fails-before-output 1 0 0 no 0
run_case compiler-fails-after-output 0 1 0 no 0
run_case test-program-fails 0 0 42 no 1
printf 'GPX Makefile cleanup: PASS (4 mock cases; no C source built)\n'
