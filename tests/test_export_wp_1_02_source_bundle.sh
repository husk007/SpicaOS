#!/usr/bin/env bash
# Hermetic Git-archive checks; no network, phone, Actions or project toolchain.
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
TMP="$(mktemp -d)"
trap 'rm -rf -- "$TMP"' EXIT
REPO="$TMP/repo"
mkdir -p "$REPO/scripts" "$REPO/apps/bike/record" "$REPO/docs" "$TMP/a" "$TMP/b"
cp "$ROOT/scripts/export-wp-1-02-source-bundle.sh" \
   "$ROOT/scripts/read-git-archive-commit.sh" "$REPO/scripts/"
: > "$REPO/AGENTS.md"
: > "$REPO/ROADMAP.md"
: > "$REPO/docs/STATUS.md"
: > "$REPO/apps/bike/record/Makefile"
printf 'tracked v1\n' > "$REPO/tracked.txt"
printf 'out/\n' > "$REPO/.gitignore"
# Deterministic, incompressible source makes the tar.gz exceed the pipe
# buffer. The old "gzip -dc | git get-tar-commit-id" fails with SIGPIPE 141.
python3 - "$REPO/large-fixture.bin" <<'PY'
import hashlib
import sys
with open(sys.argv[1], "wb") as stream:
    for n in range(16384):
        stream.write(hashlib.sha256(n.to_bytes(4, "big")).digest())
PY
git -C "$REPO" init -q
git -C "$REPO" add .
git -C "$REPO" -c user.name=SpicaTest -c user.email=spica@test.invalid commit -qm 'fixture'
SHA="$(git -C "$REPO" rev-parse HEAD)"
printf 'untracked private data\n' > "$REPO/untracked.txt"
mkdir "$REPO/out"
printf 'ignored generated data\n' > "$REPO/out/generated.bin"
# Ignored build outputs and private untracked files may not appear in bundle.
bash "$REPO/scripts/export-wp-1-02-source-bundle.sh" "$TMP/a" > "$TMP/export.log"
FILE="$TMP/a/SpicaOS-${SHA}.tar.gz"
[[ -f "$FILE" && -f "$FILE.sha256" ]]\n[[ "$(stat -c %s "$FILE")" -gt 131072 ]]
(cd "$TMP/a" && sha256sum -c "${FILE##*/}.sha256" > /dev/null)
[[ "$(bash "$REPO/scripts/read-git-archive-commit.sh" "$FILE")" == "$SHA" ]]
[[ "$(tar -xzOf "$FILE" SpicaOS/tracked.txt)" == 'tracked v1' ]]
if tar -tzf "$FILE" | grep -Eq '(untracked\.txt|out/generated\.bin|/\.git/)'; then
  printf 'Source bundle leaked untracked/ignored/Git metadata.\n' >&2
  exit 1
fi
bash "$REPO/scripts/export-wp-1-02-source-bundle.sh" "$TMP/b" > /dev/null
cmp "$FILE" "$TMP/b/SpicaOS-${SHA}.tar.gz"
# Overwrite may never happen, including a repeat export of same HEAD.
if bash "$REPO/scripts/export-wp-1-02-source-bundle.sh" "$TMP/a" > /dev/null 2>&1; then
  printf 'Repeat export overwrote existing archive.\n' >&2
  exit 1
fi
printf 'local edit\n' >> "$REPO/tracked.txt"
if bash "$REPO/scripts/export-wp-1-02-source-bundle.sh" "$TMP/dirty" > /dev/null 2>&1; then
  printf 'Dirty tracked checkout was accepted.\n' >&2
  exit 1
fi
[[ ! -e "$TMP/dirty/SpicaOS-${SHA}.tar.gz" ]]
git -C "$REPO" add tracked.txt
if bash "$REPO/scripts/export-wp-1-02-source-bundle.sh" "$TMP/staged" > /dev/null 2>&1; then
  printf 'Staged but uncommitted source change was accepted.\n' >&2
  exit 1
fi
[[ ! -e "$TMP/staged/SpicaOS-${SHA}.tar.gz" ]]
printf 'Offline WP-1-02 committed-source export tests: PASS\n'
