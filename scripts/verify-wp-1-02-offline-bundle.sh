#!/usr/bin/env bash
# Verify and run the real WP-1-02 host suites from a Git archive (no network/device).
# The bundle must be produced by export-wp-1-02-source-bundle.sh.
set -euo pipefail
umask 077

if [[ "$#" -ne 2 ]]; then
  printf 'Usage: %s SpicaOS-COMMIT.tar.gz EVIDENCE_DIRECTORY\n' "${0##*/}" >&2
  exit 2
fi
if [[ -L "$1" ]]; then
  printf 'Bundle path must not be a symlink.\n' >&2
  exit 2
fi
BUNDLE="$(realpath -- "$1")"
NAME="${BUNDLE##*/}"
HASHFILE="$BUNDLE.sha256"
if [[ ! "$NAME" =~ ^SpicaOS-([[:xdigit:]]{40})\.tar\.gz$ ]]; then
  printf 'Expected SpicaOS-<40-digit-commit>.tar.gz\n' >&2
  exit 2
fi
EXPECTED_COMMIT="${BASH_REMATCH[1],,}"
if [[ ! -f "$BUNDLE" || -L "$BUNDLE" || ! -f "$HASHFILE" || -L "$HASHFILE" ]]; then
  printf 'Bundle and checksum must be regular files, not symlinks.\n' >&2
  exit 2
fi
if [[ "$(wc -l < "$HASHFILE")" -ne 1 ]]; then
  printf 'Expected exactly one checksum entry.\n' >&2
  exit 2
fi
read -r EXPECTED_HASH HASH_NAME EXTRA < "$HASHFILE"
if [[ ! "$EXPECTED_HASH" =~ ^[[:xdigit:]]{64}$ || "$HASH_NAME" != "$NAME" || -n "${EXTRA:-}" ]]; then
  printf 'Invalid checksum sidecar format.\n' >&2
  exit 2
fi
ACTUAL_HASH="$(sha256sum < "$BUNDLE" | cut -d ' ' -f 1)"
if [[ "${EXPECTED_HASH,,}" != "$ACTUAL_HASH" ]]; then
  printf 'Source archive checksum mismatch. No tests were run.\n' >&2
  exit 2
fi
# Read a bounded header instead of piping the entire gzip stream into a\n# reader that stops early (SIGPIPE with pipefail for real source archives).\nCHECKER_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd -P)"\nif ! ARCHIVED_COMMIT="$(bash "$CHECKER_DIR/read-git-archive-commit.sh" "$BUNDLE")" ||
   [[ "$ARCHIVED_COMMIT" != "$EXPECTED_COMMIT" ]]; then
  printf 'Archive commit does not match its filename. No tests were run.\n' >&2
  exit 2
fi
# Check member *types* as well as paths before tar extraction. A Git archive
# can contain tracked symlinks; a listing of filenames alone cannot detect
# link targets, hardlinks, special files, duplicates or parent-file conflicts.
# Keep the checker outside the untrusted archive.
if ! PYTHONDONTWRITEBYTECODE=1 python3 "$CHECKER_DIR/check_wp_1_02_archive.py" "$BUNDLE"; then
  printf 'Unsafe/invalid archive member layout. No tests were run.\n' >&2
  exit 2
fi
OUTPUT_ROOT="$2"
mkdir -p -- "$OUTPUT_ROOT"
OUTPUT_ROOT="$(cd "$OUTPUT_ROOT" && pwd -P)"
RUN="$(mktemp -d "$OUTPUT_ROOT/wp-1-02-offline.XXXXXXXX")"
mkdir -p "$RUN/source" "$RUN/evidence"
tar -xzf "$BUNDLE" -C "$RUN/source" --no-same-owner --no-same-permissions
ROOT="$RUN/source/SpicaOS"
for REQUIRED in AGENTS.md ROADMAP.md docs/STATUS.md \
  apps/bike/record/Makefile scripts/verify-wp-1-02-host.sh; do
  if [[ ! -f "$ROOT/$REQUIRED" ]]; then
    printf 'Missing bundle source: %s\n' "$REQUIRED" >&2
    exit 2
  fi
done
# Git archive deliberately excludes .git. Rehydrate a local, network-free Git
# snapshot so the existing host verifier can fingerprint staged/worktree bytes.
# This synthetic commit is NOT the original commit ID recorded in the bundle.
git -C "$ROOT" init -q
git -C "$ROOT" add -f -A -- .
git -C "$ROOT" -c user.name=SpicaOfflineVerifier \
  -c user.email=spica-offline@invalid.local -c commit.gpgsign=false \
  commit -qm "Offline source snapshot of $ARCHIVED_COMMIT"
LOCAL_COMMIT="$(git -C "$ROOT" rev-parse HEAD)"
{
  printf 'WP=WP-1-02\n'
  printf 'EVIDENCE_LEVEL=host-test\n'
  printf 'SOURCE_COMMIT=%s\n' "$ARCHIVED_COMMIT"
  printf 'SOURCE_ARCHIVE_SHA256=%s\n' "$ACTUAL_HASH"
  printf 'LOCAL_SNAPSHOT_COMMIT=%s\n' "$LOCAL_COMMIT"
  printf 'GITHUB_ACTIONS=not-run\n'
  printf 'CROSS_BUILD=not-run\n'
  printf 'PHYSICAL_GT_I5700=not-run\n'
  printf 'INSTALL_RECOVERY=not-run\n'
} > "$RUN/bundle.env"

if SPICA_VERIFY_OUTPUT_ROOT="$RUN/evidence" \
   bash "$ROOT/scripts/verify-wp-1-02-host.sh" > "$RUN/verifier.log" 2>&1; then
  printf 'OVERALL=PASS\n' >> "$RUN/bundle.env"
  printf 'WP-1-02 offline host suite PASS: %s\n' "$RUN"
else
  CODE=$?
  printf 'OVERALL=FAIL:%s\n' "$CODE" >> "$RUN/bundle.env"
  printf 'WP-1-02 offline host suite FAIL (exit %s): %s\n' "$CODE" "$RUN" >&2
  exit 1
fi
