#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
work="$(mktemp -d "${TMPDIR:-/tmp}/spica-storage-make.XXXXXX")"
trap 'rm -rf -- "$work"' EXIT
mkdir -p "$work/storage/tests"
cp "$ROOT/apps/bike/storage/Makefile" "$work/storage/Makefile"
printf 'keep\n' > "$work/storage/tests/keep.txt"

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
#!/usr/bin/env sh
set -eu
printf '%s\n' "$0" >> "${SPICA_MOCK_RUN_LOG:?}"
case "$0" in
    *storage-name-swap-test) exit "${SPICA_TEST_SECOND_EXIT:-0}" ;;
    *storage-scan-close-fault-test) exit "${SPICA_TEST_THIRD_EXIT:-0}" ;;
    *) exit "${SPICA_TEST_FIRST_EXIT:-0}" ;;
esac
TEST
if [[ "$number" -eq "${SPICA_MOCK_CC_FAIL_AT:-0}" ]]; then
    exit 37
fi
chmod +x "$output"
MOCK
chmod +x "$work/mock-cc"

check_clean() {
    local remaining
    remaining="$(find "$work/storage/tests" -maxdepth 1 -name '.spica-*' -print -quit)"
    [[ -z "$remaining" ]] || { printf 'Leftover test artifact: %s\n' "$remaining" >&2; return 1; }
    [[ "$(cat "$work/storage/tests/keep.txt")" == 'keep' ]]
}

run_case() {
    local name="$1" compiler_fail_at="$2" first_exit="$3" second_exit="$4"
    local third_exit="$5" expected_success="$6" expected_compiles="$7" expected_runs="$8"
    : > "$work/cc.log"
    : > "$work/run.log"
    if SPICA_MOCK_CC_LOG="$work/cc.log" SPICA_MOCK_RUN_LOG="$work/run.log" \
        SPICA_MOCK_CC_FAIL_AT="$compiler_fail_at" \
        SPICA_TEST_FIRST_EXIT="$first_exit" SPICA_TEST_SECOND_EXIT="$second_exit" \
        SPICA_TEST_THIRD_EXIT="$third_exit" \
        make -s --no-print-directory -C "$work/storage" \
             CC="$work/mock-cc" test > "$work/make.log" 2>&1; then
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

run_case success 0 0 0 0 yes 3 3
run_case first-compiler-failure 1 0 0 0 no 1 0
run_case second-compiler-failure 2 0 0 0 no 2 0
run_case third-compiler-failure 3 0 0 0 no 3 0
run_case first-test-failure 0 23 0 0 no 3 1
run_case second-test-failure 0 0 24 0 no 3 2
run_case third-test-failure 0 0 0 25 no 3 3
printf 'Storage Makefile failure propagation and cleanup: PASS (7 mock scenarios; no C source built)\n'
