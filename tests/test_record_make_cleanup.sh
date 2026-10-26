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
printf '#!/bin/sh\nexit 0\n' > "$output"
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
    local target="$1" fail_at="$2" expected_success="$3"
    : > "$work/cc.log"
    if SPICA_MOCK_CC_LOG="$work/cc.log" SPICA_MOCK_CC_FAIL_AT="$fail_at" \
        make -s --no-print-directory -C "$work/record" \
             CC="$work/mock-cc" "$target" > "$work/make.log" 2>&1; then
        [[ "$expected_success" == yes ]] || { printf '%s unexpectedly passed\n' "$target" >&2; return 1; }
    else
        [[ "$expected_success" == no ]] || { cat "$work/make.log" >&2; return 1; }
        [[ "$(wc -l < "$work/cc.log")" -eq "$fail_at" ]]
    fi
    check_clean
}

# Both focused integration and full-test recipes must remove partial outputs
# even when an early compiler fails (before test execution begins).
run_case integration 0 yes
run_case integration 2 no
run_case test 0 yes
run_case test 3 no
printf 'Record Makefile success/failure cleanup fixtures: PASS (mock compiler; no C sources built)\n'
