#!/usr/bin/env bash
# Hermetic hand-off test: actual export, archive identity, local Git snapshot,
# targeted host verifier and fail-closed offline diagnostics; no network/phone.
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
TMP="$(mktemp -d)"
trap 'rm -rf -- "$TMP"' EXIT
REPO="$TMP/repo"
mkdir -p "$REPO/scripts" "$REPO/apps/bike/record" "$REPO/docs" "$TMP/bundles" "$TMP/results"
cp "$ROOT/scripts/export-wp-1-02-source-bundle.sh" \
   "$ROOT/scripts/verify-wp-1-02-host.sh" \
   "$ROOT/scripts/read-git-archive-commit.sh" "$REPO/scripts/"
printf 'agent fixture\n' > "$REPO/AGENTS.md"
printf 'roadmap fixture\n' > "$REPO/ROADMAP.md"
printf 'status fixture\n' > "$REPO/docs/STATUS.md"
cat > "$REPO/.gitignore" <<'IGNORE'
out/
IGNORE
cat > "$REPO/Makefile" <<'MAKE_ROOT'
.PHONY: check
check:
	@printf 'root check executed\n'
MAKE_ROOT
cat > "$REPO/apps/bike/record/Makefile" <<'MAKE_RECORD'
.PHONY: integration
integration:
	@printf 'linked simulation invoked\n'
	@if [ "$${SIMULATE_FAIL_INTEGRATION:-0}" = 1 ]; then exit 23; fi
	@if [ "$${SIMULATE_SOURCE_CHANGE:-0}" = 1 ]; then printf 'changed during tests\n' >> ../../../AGENTS.md; fi
MAKE_RECORD
# Catch the real Git archive SIGPIPE failure that tiny fixtures missed.
# The payload is deterministic across hosts and not private input data.
python3 - "$REPO/large-fixture.bin" <<'PY'
import hashlib
import sys
with open(sys.argv[1], "wb") as stream:
    for n in range(16384):
        stream.write(hashlib.sha256(n.to_bytes(4, "big")).digest())
PY
git -C "$REPO" init -q
git -C "$REPO" add -A
git -C "$REPO" -c user.name=SpicaTest -c user.email=spica@test.invalid commit -qm 'fixture'
SHA="$(git -C "$REPO" rev-parse HEAD)"
bash "$REPO/scripts/export-wp-1-02-source-bundle.sh" "$TMP/bundles" >/dev/null
BUNDLE="$TMP/bundles/SpicaOS-$SHA.tar.gz"
[[ -s "$BUNDLE" && -s "$BUNDLE.sha256" ]]
[[ "$(stat -c %s "$BUNDLE")" -gt 131072 ]]
RUNNER="$ROOT/scripts/verify-wp-1-02-offline-bundle.sh"
bash "$RUNNER" "$BUNDLE" "$TMP/results" > "$TMP/pass.log"
PASS_DIR="$(sed -n 's/^WP-1-02 offline host suite PASS: //p' "$TMP/pass.log")"
[[ -d "$PASS_DIR" ]]
grep -qx "SOURCE_COMMIT=$SHA" "$PASS_DIR/bundle.env"
grep -qx 'OVERALL=PASS' "$PASS_DIR/bundle.env"
grep -q 'RECORD_INTEGRATION=PASS' "$PASS_DIR"/evidence/*/result.env
grep -q 'REPOSITORY_CHECK=PASS' "$PASS_DIR"/evidence/*/result.env
grep -q 'POSTCHECK=PASS' "$PASS_DIR"/evidence/*/result.env
grep -q 'root check executed' "$PASS_DIR"/evidence/*/REPOSITORY_CHECK.log
grep -q 'linked simulation invoked' "$PASS_DIR"/evidence/*/RECORD_INTEGRATION.log
[[ -d "$PASS_DIR/source/SpicaOS/.git" ]]
[[ ! "$(grep '^LOCAL_SNAPSHOT_COMMIT=' "$PASS_DIR/bundle.env" | cut -d= -f2)" == "$SHA" ]]
[[ "$(stat -c '%a' "$PASS_DIR")" == 700 ]]
[[ "$(stat -c '%a' "$PASS_DIR/bundle.env")" == 600 ]]

if SIMULATE_FAIL_INTEGRATION=1 bash "$RUNNER" "$BUNDLE" "$TMP/results" > "$TMP/fail.log" 2>&1; then
  printf 'Expected simulated integration failure to propagate.\n' >&2
  exit 1
fi
FAIL_DIR="$(sed -n 's/^WP-1-02 offline host suite FAIL (exit [0-9]*): //p' "$TMP/fail.log")"
[[ -d "$FAIL_DIR" ]]
grep -q '^OVERALL=FAIL:' "$FAIL_DIR/bundle.env"
grep -q '^RECORD_INTEGRATION=FAIL:' "$FAIL_DIR"/evidence/*/result.env
grep -qx 'REPOSITORY_CHECK=PASS' "$FAIL_DIR"/evidence/*/result.env

if SIMULATE_SOURCE_CHANGE=1 bash "$RUNNER" "$BUNDLE" "$TMP/results" > "$TMP/mutation.log" 2>&1; then
  printf 'Expected source modification to invalidate provenance.\n' >&2
  exit 1
fi
MUT_DIR="$(sed -n 's/^WP-1-02 offline host suite FAIL (exit [0-9]*): //p' "$TMP/mutation.log")"
[[ -d "$MUT_DIR" ]]
grep -qx 'POSTCHECK=FAIL:source-changed' "$MUT_DIR"/evidence/*/result.env
grep -q '^OVERALL=FAIL:' "$MUT_DIR/bundle.env"

BEFORE="$(find "$TMP/results" -mindepth 1 -maxdepth 1 -type d | wc -l)"
cp "$BUNDLE" "$TMP/bundles/SpicaOS-${SHA}.broken" # a tampered copy is not a valid name
printf '\n' >> "$BUNDLE"
if bash "$RUNNER" "$BUNDLE" "$TMP/results" > "$TMP/tamper.log" 2>&1; then
  printf 'Checksum mismatch was accepted.\n' >&2
  exit 1
fi
grep -q 'checksum mismatch' "$TMP/tamper.log"
[[ "$(find "$TMP/results" -mindepth 1 -maxdepth 1 -type d | wc -l)" == "$BEFORE" ]]
# Reconstruct untouched bundle and test misleading file name with matching hash.
mv "$TMP/bundles/SpicaOS-${SHA}.broken" "$BUNDLE"
OTHER="0000000000000000000000000000000000000000"
cp "$BUNDLE" "$TMP/bundles/SpicaOS-${OTHER}.tar.gz"
sha256sum < "$TMP/bundles/SpicaOS-${OTHER}.tar.gz" | awk -v name="SpicaOS-${OTHER}.tar.gz" '{print $1 "  " name}' > "$TMP/bundles/SpicaOS-${OTHER}.tar.gz.sha256"
if bash "$RUNNER" "$TMP/bundles/SpicaOS-${OTHER}.tar.gz" "$TMP/results" > "$TMP/wrong-commit.log" 2>&1; then
  printf 'Wrong archive commit was accepted.\n' >&2
  exit 1
fi
grep -q 'Archive commit does not match' "$TMP/wrong-commit.log"
[[ "$(find "$TMP/results" -mindepth 1 -maxdepth 1 -type d | wc -l)" == "$BEFORE" ]]
# Regression: another process can replace the transfer pathname after the
# checksum/header/member checks but before tar -xzf opens it. A test-only tar
# shim changes the ORIGINAL pathname at that precise point. The verifier must
# still extract its already-validated private snapshot of the first commit.
printf 'attacker substituted payload\n' > "$REPO/AGENTS.md"
git -C "$REPO" add AGENTS.md
git -C "$REPO" -c user.name=SpicaTest -c user.email=spica@test.invalid \
  commit -qm 'swapped archive fixture'
git -C "$REPO" archive --format=tar --prefix=SpicaOS/ HEAD | gzip -n \
  > "$TMP/replacement.tar.gz"
mkdir -p "$TMP/tar-shim"
REAL_TAR="$(command -v tar)"
cat > "$TMP/tar-shim/tar" <<'SWAP_TAR'
#!/usr/bin/env bash
set -euo pipefail
if [[ "${1:-}" == '-xzf' ]]; then
  cp -- "$SWAP_ARCHIVE" "$ORIGINAL_ARCHIVE"
  : > "$SWAP_MARKER"
fi
exec "$REAL_TAR" "$@"
SWAP_TAR
chmod +x "$TMP/tar-shim/tar"
export REAL_TAR SWAP_ARCHIVE="$TMP/replacement.tar.gz" \
  ORIGINAL_ARCHIVE="$BUNDLE" SWAP_MARKER="$TMP/swapped-at-extract"
PATH="$TMP/tar-shim:$PATH" bash "$RUNNER" "$BUNDLE" "$TMP/results" \
  > "$TMP/swap-run.log"
[[ -f "$SWAP_MARKER" ]]
SWAP_RUN="$(sed -n 's/^WP-1-02 offline host suite PASS: //p' "$TMP/swap-run.log")"
[[ -d "$SWAP_RUN" ]]
grep -qx 'agent fixture' "$SWAP_RUN/source/SpicaOS/AGENTS.md"
grep -qx "SOURCE_COMMIT=$SHA" "$SWAP_RUN/bundle.env"
grep -qx 'OVERALL=PASS' "$SWAP_RUN/bundle.env"
[[ "$(tar -xzOf "$BUNDLE" SpicaOS/AGENTS.md)" == 'attacker substituted payload' ]]

# The private snapshot itself is bounded, not merely the subsequent parser:
# reject a sparse 64 MiB + 1 byte transfer before running any test.
BEFORE="$(find "$TMP/results" -mindepth 1 -maxdepth 1 -type d | wc -l)"
truncate -s 67108865 "$BUNDLE"
if bash "$RUNNER" "$BUNDLE" "$TMP/results" > "$TMP/oversize.log" 2>&1; then
  printf 'Oversized archive snapshot was accepted.\n' >&2
  exit 1
fi
grep -q '64 MiB limit' "$TMP/oversize.log"
[[ "$(find "$TMP/results" -mindepth 1 -maxdepth 1 -type d | wc -l)" == "$BEFORE" ]]

printf 'Offline WP-1-02 bundle verification hand-off fixture: PASS\n'
