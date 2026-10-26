#!/usr/bin/env bash
# Capture reproducible *host-only* evidence for the WP-1-02 recorder.
# Never fetches sources, invokes Actions, writes to a phone, or flashes anything.
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
for required in AGENTS.md ROADMAP.md docs/STATUS.md apps/bike/record/Makefile; do
  if [[ ! -f "$ROOT/$required" ]]; then
    printf 'Missing checkout file: %s\n' "$required" >&2
    exit 2
  fi
done

# Verify the source snapshot *before* allocating an evidence directory.
# A failed `git status` must never masquerade as a clean worktree.
if ! HEAD_SHA="$(git -C "$ROOT" rev-parse --verify HEAD)" || [[ -z "$HEAD_SHA" ]]; then
  printf 'Unable to identify checked-out Git commit; evidence not started.\n' >&2
  exit 2
fi
if ! WORKTREE_STATUS="$(git -C "$ROOT" status --porcelain=v1 --untracked-files=normal)"; then
  printf 'Unable to read Git worktree status; evidence not started.\n' >&2
  exit 2
fi
DIRTY=false
UNTRACKED=false
WORKTREE_DIRTY=false
if [[ -n "$WORKTREE_STATUS" ]]; then
  WORKTREE_DIRTY=true
  while IFS= read -r entry; do
    [[ -z "$entry" ]] && continue
    case "$entry" in
      '?? '*) UNTRACKED=true ;;
      *) DIRTY=true ;;
    esac
  done <<< "$WORKTREE_STATUS"
fi


# Porcelain status reports path/state, not content. An already-modified file
# may change bytes during tests without any change to the status text.
# Include index blob IDs/modes/stages as well as tracked and non-ignored
# untracked worktree bytes, paths and symlink targets. A staged index entry
# can change without altering the porcelain status or working file bytes.
# Never follow symlinks or read generated ignored artifacts.
source_fingerprint() {
  (
    cd "$ROOT"
    {
      # A failure to read index entries must invalidate the fingerprint.
      # The final digest covers both the stage-0/unmerged index and worktree.
      git ls-files --stage -z &&
      git ls-files -z --cached --others --exclude-standard |
      while IFS= read -r -d '' pathname; do
        if [[ -L "$pathname" ]]; then
          printf 'link\0%s\0' "$pathname"
          if ! readlink -- "$pathname"; then return 1; fi
        elif [[ -f "$pathname" ]]; then
          if ! digest=$(sha256sum < "$pathname"); then return 1; fi
          printf 'file\0%s\0%s\0' "$pathname" "$digest"
        elif [[ ! -e "$pathname" ]]; then
          printf 'missing\0%s\0' "$pathname"
        else
          printf 'Unsupported Git checkout path: %s\n' "$pathname" >&2
          return 1
        fi
      done
    } | sha256sum | cut -d ' ' -f 1
  )
}
if ! SOURCE_FINGERPRINT="$(source_fingerprint)" || [[ -z "$SOURCE_FINGERPRINT" ]]; then
  printf 'Unable to fingerprint Git checkout sources; evidence not started.\n' >&2
  exit 2
fi

OUTPUT_ROOT="${SPICA_VERIFY_OUTPUT_ROOT:-$ROOT/out/verification}"
mkdir -p "$OUTPUT_ROOT"
OUTPUT="$(mktemp -d "$OUTPUT_ROOT/wp-1-02.XXXXXXXX")"
RESULT="$OUTPUT/result.env"

{
  printf 'WP=WP-1-02\n'
  printf 'EVIDENCE_LEVEL=host-test\n'
  printf 'HEAD_SHA=%s\n' "$HEAD_SHA"
  printf 'SOURCE_FINGERPRINT=%s\n' "$SOURCE_FINGERPRINT"
  printf 'TRACKED_WORKTREE_DIRTY=%s\n' "$DIRTY"
  printf 'UNTRACKED_WORKTREE_PRESENT=%s\n' "$UNTRACKED"
  printf 'WORKTREE_DIRTY=%s\n' "$WORKTREE_DIRTY"
  printf 'GITHUB_ACTIONS=not-run\n'
  printf 'CROSS_BUILD=not-run\n'
  printf 'PHYSICAL_GT_I5700=not-run\n'
  printf 'INSTALL_RECOVERY=not-run\n'
} > "$RESULT"
{
  printf 'Git: %s\n' "$HEAD_SHA"
  printf 'Tracked worktree dirty: %s\n' "$DIRTY"
  printf 'Untracked files present: %s\n' "$UNTRACKED"
  uname -sr
  command -v make
  command -v cc || true
  command -v python3 || true
} > "$OUTPUT/environment.txt"

FAILED=0
run_check() {
  local label="$1"
  shift
  printf 'Running %s...\n' "$label"
  if "$@" > "$OUTPUT/$label.log" 2>&1; then
    printf '%s=PASS\n' "$label" >> "$RESULT"
    printf '  PASS (%s)\n' "$OUTPUT/$label.log"
  else
    local code=$?
    printf '%s=FAIL:%s\n' "$label" "$code" >> "$RESULT"
    printf '  FAIL (exit %s; %s)\n' "$code" "$OUTPUT/$label.log" >&2
    FAILED=1
  fi
}

run_check RECORD_INTEGRATION make -C "$ROOT/apps/bike/record" integration
run_check REPOSITORY_CHECK make -C "$ROOT" check

# Recheck after both suites: the initial SHA and clean-worktree marker are
# evidence only if Git still names the same source tree. Tests must not be
# credited to a commit if another actor changed HEAD or source files.
if ! FINAL_HEAD="$(git -C "$ROOT" rev-parse --verify HEAD)" ||
   [[ -z "$FINAL_HEAD" ]]; then
  printf 'POSTCHECK=FAIL:git-head\n' >> "$RESULT"
  printf 'Unable to recheck Git HEAD after tests.\n' >&2
  FAILED=1
elif ! FINAL_STATUS="$(git -C "$ROOT" status --porcelain=v1 --untracked-files=normal)"; then
  printf 'POSTCHECK=FAIL:git-status\n' >> "$RESULT"
  printf 'Unable to recheck Git worktree after tests.\n' >&2
  FAILED=1
elif ! FINAL_FINGERPRINT="$(source_fingerprint)" || [[ -z "$FINAL_FINGERPRINT" ]]; then
  printf 'POSTCHECK=FAIL:git-sources\n' >> "$RESULT"
  printf 'Unable to recheck Git source content after tests.\n' >&2
  FAILED=1
elif [[ "$FINAL_HEAD" != "$HEAD_SHA" || "$FINAL_STATUS" != "$WORKTREE_STATUS" ||
        "$FINAL_FINGERPRINT" != "$SOURCE_FINGERPRINT" ]]; then
  printf 'POSTCHECK=FAIL:source-changed\n' >> "$RESULT"
  printf 'Git HEAD/worktree changed during verification (including source bytes); results cannot be attributed to starting source snapshot.\n' >&2
  FAILED=1
else
  printf 'POSTCHECK=PASS\n' >> "$RESULT"
fi

if [[ "$FAILED" -ne 0 ]]; then
  printf 'OVERALL=FAIL\n' >> "$RESULT"
  printf 'WP-1-02 host evidence incomplete: %s\n' "$OUTPUT" >&2
  exit 1
fi
printf 'OVERALL=PASS\n' >> "$RESULT"
printf 'WP-1-02 host checks passed: %s\n' "$OUTPUT"
if [[ "$WORKTREE_DIRTY" == true ]]; then
  printf 'NOTE: tracked or untracked worktree changes present; not clean-commit evidence.\n' >&2
fi
