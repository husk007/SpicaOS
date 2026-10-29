#!/usr/bin/env python3
"""Fail-closed layout check for a transferred SpicaOS source Git archive.

No files are extracted by this script. It rejects entries that could write
outside the intended source directory or cause extraction-time surprises.
"""
import contextlib
import gzip
import os
import stat
import sys
import tarfile

# Host-only guardrails for a small source repository. These are intentionally
# much larger than the present SpicaOS source tree, yet bound disk exhaustion
# from truncated, accidental or self-consistently rehashed hostile bundles.
MAX_ARCHIVE_BYTES = 64 * 1024 * 1024
MAX_MEMBER_BYTES = 64 * 1024 * 1024
MAX_UNPACKED_BYTES = 256 * 1024 * 1024
MAX_MEMBERS = 20000
# A PAX pathname can be huge even when file payloads and member count are
# small. Bound byte length and nesting before quadratic parent-path checks.
MAX_PATH_BYTES = 4096
MAX_PATH_COMPONENTS = 128
# Bound tar headers, PAX/GNU extensions and zero-padding too. Counting only
# file members is not enough: a tiny gzip can hold huge PAX metadata that
# tarfile decodes before returning its first ordinary member.
MAX_STREAM_BYTES = 320 * 1024 * 1024


class _BoundedUncompressedStream:
    """A forward-only, bounded gzip reader for tarfile's streaming mode."""

    def __init__(self, source):
        self.source = source
        self.used = 0

    def read(self, size=-1):
        remaining = MAX_STREAM_BYTES - self.used
        if remaining < 0:
            raise ValueError("decompressed source archive exceeds size limit")
        # The extra byte distinguishes an exact-boundary read from overflow;
        # never let the tar parser request an unbounded decompression.
        if size is None or size < 0:
            size = remaining + 1
        data = self.source.read(min(size, remaining + 1))
        self.used += len(data)
        if self.used > MAX_STREAM_BYTES:
            raise ValueError("decompressed source archive exceeds size limit")
        return data


def validate(path):
    seen = {}
    total = 0
    count = 0
    # Preflight and decompression must use one opened inode, not two path
    # lookups: replacing a pathname between stat() and gzip.open() could
    # cause a different archive to be parsed than the one size-checked.
    # r| parses in one direction without seeking/re-reading the compressed
    # input. Every decompressed byte, including hidden PAX headers, crosses
    # the same budget before tarfile may allocate its metadata buffers.
    # Do not block on an attacker-supplied FIFO or follow a final symlink.
    # Use the same descriptor for type, size and decompression checks.
    if not getattr(os, "O_NOFOLLOW", 0):
        raise ValueError("source archive symlink protection unavailable")
    with contextlib.ExitStack() as opened:
        raw = opened.enter_context(open(
            path, "rb", opener=lambda name, flags: os.open(
                name, flags | os.O_NOFOLLOW | os.O_NONBLOCK
            )
        ))
        source_stat = os.fstat(raw.fileno())
        if not stat.S_ISREG(source_stat.st_mode):
            raise ValueError("source archive must be a regular file")
        if source_stat.st_size > MAX_ARCHIVE_BYTES:
            raise ValueError("compressed source archive exceeds size limit")
        source = opened.enter_context(gzip.GzipFile(fileobj=raw, mode="rb"))
        stream = _BoundedUncompressedStream(source)
        # A one-block stream buffer avoids reading opaque post-TAR bytes
        # ahead of the end marker: all trailing bytes remain inspectable.
        archive = opened.enter_context(tarfile.open(
            fileobj=stream, mode="r|", bufsize=tarfile.BLOCKSIZE
        ))
        for item in archive:
            count += 1
            if count > MAX_MEMBERS:
                raise ValueError("too many source archive members")
            name = item.name.rstrip("/")
            if (len(name.encode("utf-8", "surrogateescape")) > MAX_PATH_BYTES or
                    name.count("/") >= MAX_PATH_COMPONENTS):
                raise ValueError("source archive path exceeds length/depth limit")
            parts = name.split("/")
            if not parts or parts[0] != "SpicaOS" or any(
                part in ("", ".", "..") for part in parts
            ):
                raise ValueError("unsafe archive path: {!r}".format(item.name))
            if name == "SpicaOS" and not item.isdir():
                raise ValueError("archive source root is not a directory")
            if ".git" in parts:
                raise ValueError("Git metadata path in archive: {!r}".format(name))
            # tarfile.isfile() also accepts GNU sparse (S) and contiguous (7)
            # entries. Git source archives need only ordinary files and dirs;
            # reject alternate layouts before GNU tar can interpret them.
            if item.type not in (tarfile.REGTYPE, tarfile.AREGTYPE, tarfile.DIRTYPE):
                raise ValueError("nonregular archive entry: {!r}".format(name))
            # GNU tar treats a trailing slash as directory syntax even when
            # the tar header claims a regular file. Reject this mismatch
            # before the offline runner attempts extraction.
            if item.isfile() and item.name.endswith("/"):
                raise ValueError("regular file with directory suffix: {!r}".format(item.name))
            # GNU PAX sparse v1.0 uses an ordinary type-0 header plus
            # GNU.sparse.* metadata. tarfile translates it to a regular item
            # with a sparse map even though GNU tar extracts it specially.
            # Git source bundles cannot contain sparse-format members.
            if (getattr(item, "sparse", None) is not None or
                    any(key.startswith("GNU.sparse.") for key in item.pax_headers)):
                raise ValueError("nonregular archive entry: {!r}".format(name))
            if item.isdir() and item.size:
                raise ValueError("directory with unexpected payload: {!r}".format(name))
            if item.isfile():
                if item.size > MAX_MEMBER_BYTES:
                    raise ValueError("oversized source archive member: {!r}".format(name))
                total += item.size
                if total > MAX_UNPACKED_BYTES:
                    raise ValueError("unpacked source archive exceeds size limit")
            if name in seen:
                raise ValueError("duplicate archive entry: {!r}".format(name))
            seen[name] = "directory" if item.isdir() else "file"
        # tarfile stops after the first zero TAR end block. With its
        # read-ahead limited to one block, the next block MUST exist and be
        # zero too. Otherwise EOF or hidden data could pass validation.
        second_end = stream.read(tarfile.BLOCKSIZE)
        if len(second_end) != tarfile.BLOCKSIZE or any(second_end):
            raise ValueError("source TAR missing second zero end marker")
        # Every remaining decompressed byte must also be zero padding.
        # Drain to EOF to verify the gzip footer/CRC and enforce stream size.
        while True:
            padding = stream.read(64 * 1024)
            if not padding:
                break
            if any(padding):
                raise ValueError("nonzero bytes after TAR end marker")
    # A Git archive with --prefix=SpicaOS/ includes the root directory.
    # Without it an empty or partial transfer could pass the layout check.
    if seen.get("SpicaOS") != "directory":
        raise ValueError("missing SpicaOS root directory")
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
    except (OSError, EOFError, tarfile.TarError, ValueError) as exc:
        print("Unsafe source archive: {}".format(exc), file=sys.stderr)
        raise SystemExit(1)
