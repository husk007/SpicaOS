#!/usr/bin/env bash
# Offline, read-only export of the exact committed SpicaOS source tree.
# The archive can be transferred to an isolated host for real linked tests.
# It never includes Git credentials, .git, ignored build outputs or untracked files.
set -euo pipefail
umask 077

if [[ "$#" -ne 1 || -z "$1" ]]; then
  printf 'Usage: %s OUTPUT_DIRECTORY\n' "${0##*/}" >&2
  exit 2
fi
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
if ! git -C "$ROOT" rev-parse --is-inside-work-tree >/dev/null 2>&1 ||
   [[ "$(git -C "$ROOT" rev-parse --show-toplevel)" != "$ROOT" ]]; then
  printf 'Expected a SpicaOS Git checkout; refusing export.\n' >&2
  exit 2
fi
for required in AGENTS.md ROADMAP.md docs/STATUS.md apps/bike/record/Makefile; do
  if [[ ! -f "$ROOT/$required" ]]; then
    printf 'Missing required checkout file: %s\n' "$required" >&2
    exit 2
  fi
done
HEAD_SHA="$(git -C "$ROOT" rev-parse --verify HEAD^{commit})"
# A dirty tracked file would not be present in git archive. Refuse rather
# than silently handing out a snapshot different from the working sources.
if ! git -C "$ROOT" diff --quiet HEAD --; then
  printf 'Tracked sources differ from HEAD; commit or restore them first.\n' >&2
  exit 2
fi
OUTPUT_DIR="$1"
mkdir -p -- "$OUTPUT_DIR"
OUTPUT_DIR="$(cd "$OUTPUT_DIR" && pwd)"
ARCHIVE="$OUTPUT_DIR/SpicaOS-${HEAD_SHA}.tar.gz"
HASHFILE="$ARCHIVE.sha256"
if [[ -e "$ARCHIVE" || -L "$ARCHIVE" || -e "$HASHFILE" || -L "$HASHFILE" ]]; then
  printf 'Destination already exists; refusing to overwrite: %s\n' "$ARCHIVE" >&2
  exit 2
fi
TMP="$(mktemp "$OUTPUT_DIR/.spica-source.XXXXXXXX")"
trap 'rm -f -- "$TMP"' EXIT
# Git archive includes only committed paths. A fixed gzip header ensures
# repeatable source-bundle bytes for a given Git commit.
git -C "$ROOT" archive --format=tar --prefix=SpicaOS/ "$HEAD_SHA" | gzip -n > "$TMP"
# Extract only Git\x27s provenance header: a full gzip pipeline gets SIGPIPE\n# when get-tar-commit-id finishes reading the first 1024 tar bytes.\nARCHIVED_SHA="$(bash "$ROOT/scripts/read-git-archive-commit.sh" "$TMP")"
if [[ "$ARCHIVED_SHA" != "$HEAD_SHA" ]] ||
   [[ "$(git -C "$ROOT" rev-parse --verify HEAD^{commit})" != "$HEAD_SHA" ]] ||
   ! git -C "$ROOT" diff --quiet HEAD --; then
  printf 'Source snapshot changed during export; refusing publication.\n' >&2
  exit 1
fi
# A hard link is atomic and cannot replace a preexisting path. Keep private
# source artifacts mode 0600 even when the destination folder is shared.
if ! ln -- "$TMP" "$ARCHIVE"; then
  printf 'Could not publish archive without overwrite.\n' >&2
  exit 1
fi
rm -f -- "$TMP"
HASH_TMP="$(mktemp "$OUTPUT_DIR/.spica-hash.XXXXXXXX")"
trap 'rm -f -- "$HASH_TMP"' EXIT
printf '%s  %s\n' "$(sha256sum < "$ARCHIVE" | cut -d ' ' -f 1)" "${ARCHIVE##*/}" > "$HASH_TMP"
if ! ln -- "$HASH_TMP" "$HASHFILE"; then
  printf 'Archive published but checksum publication failed: %s\n' "$ARCHIVE" >&2
  exit 1
fi
printf 'Commit: %s\nArchive: %s\nChecksum: %s\n' "$HEAD_SHA" "$ARCHIVE" "$HASHFILE"
