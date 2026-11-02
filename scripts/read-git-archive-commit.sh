#!/usr/bin/env bash
# Read only the 1024-byte Git tar provenance header. The Git helper closes
# stdin after its header: piping a whole gzip archive into it raises SIGPIPE
# from gzip (status 141 under pipefail) for real-sized source bundles.
set -euo pipefail
if [[ "$#" -ne 1 ]]; then
  printf 'Usage: %s GIT_ARCHIVE.tar.gz\n' "${0##*/}" >&2
  exit 2
fi
python3 - "$1" <<'PY' | git get-tar-commit-id
import gzip
import sys

with gzip.open(sys.argv[1], "rb") as archive:
    prefix = archive.read(1024)
if len(prefix) != 1024:
    raise SystemExit("Truncated Git archive header")
sys.stdout.buffer.write(prefix)
PY
