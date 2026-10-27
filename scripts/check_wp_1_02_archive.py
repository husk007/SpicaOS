#!/usr/bin/env python3
"""Fail-closed layout check for a transferred SpicaOS source Git archive.

No files are extracted by this script. It rejects entries that could write
outside the intended source directory or cause extraction-time surprises.
"""
import sys
import tarfile


def validate(path):
    seen = {}
    with tarfile.open(path, mode="r:gz") as archive:
        for item in archive:
            name = item.name.rstrip("/")
            parts = name.split("/")
            if not parts or parts[0] != "SpicaOS" or any(
                part in ("", ".", "..") for part in parts
            ):
                raise ValueError("unsafe archive path: {!r}".format(item.name))
            if name == "SpicaOS" and not item.isdir():
                raise ValueError("archive source root is not a directory")
            if ".git" in parts:
                raise ValueError("Git metadata path in archive: {!r}".format(name))
            if not (item.isfile() or item.isdir()):
                raise ValueError("nonregular archive entry: {!r}".format(name))
            if name in seen:
                raise ValueError("duplicate archive entry: {!r}".format(name))
            seen[name] = "directory" if item.isdir() else "file"
    for name in seen:
        parents = name.split("/")
        for length in range(1, len(parents)):
            parent = "/".join(parents[:length])
            if seen.get(parent) == "file":
                raise ValueError("file used as parent path: {!r}".format(parent))


if __name__ == "__main__":
    if len(sys.argv) != 2:
        raise SystemExit("usage: check_archive.py SOURCE.tar.gz")
    try:
        validate(sys.argv[1])
    except (OSError, tarfile.TarError, ValueError) as exc:
        print("Unsafe source archive: {}".format(exc), file=sys.stderr)
        raise SystemExit(1)
