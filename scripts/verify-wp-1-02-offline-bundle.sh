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
# The input pathname may be replaced between checksum, layout checks and
# extraction. Capture a private, size-bounded regular-file snapshot once;
# subsequent verification and extraction must consume the SAME bytes.
SNAPSHOT_DIR="$(mktemp -d)"
SNAPSHOT="$SNAPSHOT_DIR/source.tar.gz"
trap 'rm -f -- "$SNAPSHOT"; rmdir -- "$SNAPSHOT_DIR"' EXIT
if ! python3 - "$BUNDLE" "$SNAPSHOT" <<'PY'
import os
import stat
import sys

limit = 64 * 1024 * 1024  # Mirrors check_wp_1_02_archive.MAX_ARCHIVE_BYTES.
flags = os.O_RDONLY | getattr(os, "O_NOFOLLOW", 0) | getattr(os, "O_NONBLOCK", 0)
with os.fdopen(os.open(sys.argv[1], flags), "rb") as source:
    if not stat.S_ISREG(os.fstat(source.fileno()).st_mode):
        raise SystemExit("Source archive is not a regular file")
    with open(sys.argv[2], "xb") as snapshot:
        copied = 0
        while True:
            chunk = source.read(min(1024 * 1024, limit + 1 - copied))
            if not chunk:
                break
            copied += len(chunk)
            if copied > limit:
                raise SystemExit("Source archive exceeds 64 MiB limit")
            snapshot.write(chunk)
PY
then
  printf 'Unable to capture bounded source bundle snapshot. No tests were run.\n' >&2
  exit 2
fi
ACTUAL_HASH="$(sha256sum < "$SNAPSHOT" | cut -d ' ' -f 1)"
if [[ "${EXPECTED_HASH,,}" != "$ACTUAL_HASH" ]]; then
  printf 'Source archive checksum mismatch. No tests were run.\n' >&2
  exit 2
fi
# Read a bounded header instead of piping the entire gzip stream into a
# reader that stops early (SIGPIPE with pipefail for real source archives).
CHECKER_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd -P)"
if ! ARCHIVED_COMMIT="$(bash "$CHECKER_DIR/read-git-archive-commit.sh" "$SNAPSHOT")" ||
   [[ "$ARCHIVED_COMMIT" != "$EXPECTED_COMMIT" ]]; then
  printf 'Archive commit does not match its filename. No tests were run.\n' >&2
  exit 2
fi
# Check member *types* as well as paths before tar extraction. A Git archive
# can contain tracked symlinks; a listing of filenames alone cannot detect
# link targets, hardlinks, special files, duplicates or parent-file conflicts.
# Keep the checker outside the untrusted archive.
if ! PYTHONDONTWRITEBYTECODE=1 python3 "$CHECKER_DIR/check_wp_1_02_archive.py" "$SNAPSHOT"; then
  printf 'Unsafe/invalid archive member layout. No tests were run.\n' >&2
  exit 2
fi
OUTPUT_ROOT="$2"
mkdir -p -- "$OUTPUT_ROOT"
OUTPUT_ROOT="$(cd "$OUTPUT_ROOT" && pwd -P)"
RUN="$(mktemp -d "$OUTPUT_ROOT/wp-1-02-offline.XXXXXXXX")"
mkdir -p "$RUN/source" "$RUN/evidence"
tar -xzf "$SNAPSHOT" -C "$RUN/source" --no-same-owner --no-same-permissions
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
#
# The archive can contain .gitattributes. If host Git configuration is inherited,
# git add/status can execute globally configured external clean filters; git init
# can also install active hooks from init.templateDir. Treat archive content as
# untrusted even after checksum verification. Keep this isolation in the process
# environment so the nested host verifier uses the same safe Git configuration.
unset GIT_CONFIG_COUNT GIT_CONFIG_PARAMETERS GIT_TEMPLATE_DIR
export GIT_CONFIG_NOSYSTEM=1 GIT_CONFIG_GLOBAL=/dev/null
EMPTY_GIT_TEMPLATE="$RUN/empty-git-template"
mkdir -p "$EMPTY_GIT_TEMPLATE"
git -C "$ROOT" init -q --template="$EMPTY_GIT_TEMPLATE"
git -C "$ROOT" -c core.hooksPath=/dev/null add -f -A -- .
git -C "$ROOT" -c user.name=SpicaOfflineVerifier \
  -c user.email=spica-offline@invalid.local -c commit.gpgsign=false \
  -c core.hooksPath=/dev/null \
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
