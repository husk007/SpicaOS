#!/usr/bin/env python3
"""Recover GPX fragments from the Gate 0B SRL1 journal, without altering it.

Host utility only. This is not an on-device storage adapter and does not imply
that an actual phone has been tested. The G1* payload format is provisional
until the WP-1-02 target-side writer is connected.
"""

from __future__ import annotations

import argparse
from datetime import datetime
import json
import math
import os
from pathlib import Path
import re
import stat
import struct
import sys
import tempfile
import xml.etree.ElementTree as ET
from typing import Callable

MAGIC = b"SRL1"
HEADER = struct.Struct("<4sHI")
MAX_RECORD = 512
# Host exporter collects verified records and GPX XML in memory. Bound
# exceptionally large/corrupt journals before expanding their payloads.
# The target-side writer has no such artificial ride-length limit.
MAX_JOURNAL_BYTES = 64 * 1024 * 1024
MAX_JOURNAL_RECORDS = 1000000
GPX_HEADER = (
    b'<?xml version="1.0" encoding="UTF-8"?>\n'
    b'<gpx version="1.1" creator="SpicaBike" '
    b'xmlns="http://www.topografix.com/GPX/1/1">\n'
    b'<trk><name>SpicaBike</name><trkseg>\n'
)
GPX_FOOTER = b"</trkseg></trk></gpx>\n"
POINT = re.compile(
    # Mirror spica_record_probe.c: canonical 1-3 digit coordinates without
    # redundant leading zeros, and elevation with at most six integer digits.
    rb'(?:</trkseg>\n<trkseg>\n)?<trkpt lat="(?P<lat>-?(?:0|[1-9][0-9]{0,2})\.[0-9]{7})" '
    rb'lon="(?P<lon>-?(?:0|[1-9][0-9]{0,2})\.[0-9]{7})">'
    rb'(?:<ele>(?P<ele>-?[0-9]{1,6}\.[0-9])</ele>)?'
    rb'<time>(?P<utc>[0-9]{4}-[0-9]{2}-[0-9]{2}T[0-9]{2}:[0-9]{2}:'
    rb'[0-9]{2}\.[0-9]{3}Z)</time></trkpt>\n'
)


class JournalError(ValueError):
    """Invalid journal; never silently repair a checksum or magic error."""


class PublicationUncertain(JournalError):
    """The GPX name may exist after a post-link I/O failure."""


def _unknown_publication() -> PublicationUncertain:
    return PublicationUncertain(
        "GPX publication outcome unknown after link; inspect output and "
        "any pending file before retry")


def fnv1a(data: bytes) -> int:
    value = 2166136261
    for byte in data:
        value = ((value ^ byte) * 16777619) & 0xFFFFFFFF
    return value


def _source_signature(info: os.stat_result) -> tuple[int, ...]:
    """Conservative identity/content-change evidence; not a cryptographic seal."""
    return (info.st_dev, info.st_ino, info.st_mode, info.st_nlink,
            info.st_size, info.st_mtime_ns, info.st_ctime_ns)


def _assert_source_unchanged(path: Path, signature: tuple[int, ...]) -> None:
    if _source_signature(os.stat(path, follow_symlinks=False)) != signature:
        raise JournalError("journal changed during export")


def read_journal_snapshot(path: Path) -> tuple[list[bytes], int, tuple[int, ...]]:
    """Return verified payloads, trailing bytes and a checked source snapshot.

    An incomplete final record is distinguishable from an invalid complete
    header/checksum. The original journal is opened read-only, never truncated.
    """
    records: list[bytes] = []
    trailing = 0
    fd = os.open(path, os.O_RDONLY | getattr(os, "O_NOFOLLOW", 0)
                 | getattr(os, "O_NONBLOCK", 0))
    try:
        start = os.fstat(fd)
        if not stat.S_ISREG(start.st_mode):
            raise JournalError("journal must be a regular file")
        if start.st_size > MAX_JOURNAL_BYTES:
            raise JournalError("journal exceeds host exporter size limit")
        signature = _source_signature(start)
        consumed = 0
        with os.fdopen(fd, "rb", closefd=False) as stream:
            while True:
                remaining = MAX_JOURNAL_BYTES - consumed
                if remaining < HEADER.size:
                    # At the exact budget boundary, a short torn header is
                    # still recoverable; even one extra byte is not.
                    tail = stream.read(remaining + 1)
                    if len(tail) > remaining:
                        raise JournalError("journal exceeds host exporter size limit")
                    trailing = len(tail)
                    break
                head = stream.read(HEADER.size)
                if not head:
                    break
                consumed += len(head)
                if len(head) < HEADER.size:
                    trailing = len(head)
                    break
                magic, size, checksum = HEADER.unpack(head)
                if magic != MAGIC or not 1 <= size <= MAX_RECORD:
                    raise JournalError("invalid SRL1 magic or record length")
                if consumed + size > MAX_JOURNAL_BYTES:
                    raise JournalError("journal exceeds host exporter size limit")
                if len(records) >= MAX_JOURNAL_RECORDS:
                    raise JournalError("journal exceeds host exporter record limit")
                payload = stream.read(size)
                consumed += len(payload)
                if len(payload) < size:
                    trailing = HEADER.size + len(payload)
                    break
                if fnv1a(payload) != checksum:
                    raise JournalError("SRL1 payload checksum mismatch")
                records.append(payload)
        if _source_signature(os.fstat(fd)) != signature:
            raise JournalError("journal changed during inspection")
        _assert_source_unchanged(path, signature)
    finally:
        os.close(fd)
    return records, trailing, signature


def read_journal(path: Path) -> tuple[list[bytes], int]:
    """Read a verified, stable SRL1 snapshot without modifying the source."""
    records, trailing, _ = read_journal_snapshot(path)
    return records, trailing


def _writer_decimal(raw: bytes, places: int, positive_max: int,
                    negative_max: int) -> bool:
    """Require the exact numeric spellings the C GPX codec can generate.

    POINT already restricts token characters and fractional width. Compare
    scaled integers (not floats) to preserve endpoint behavior across hosts.
    """
    negative = raw.startswith(b"-")
    number = raw[1:] if negative else raw
    integer, fraction = number.split(b".")
    if len(integer) > 1 and integer[0] == ord("0"):
        return False
    scaled = int(integer) * (10 ** places) + int(fraction)
    return not (negative and scaled == 0) and scaled <= (
        negative_max if negative else positive_max
    )


def decode_gpx(records: list[bytes], trailing: int, recover: bool) -> tuple[bytes, dict]:
    if not records or records[0] != b"G1H:" + GPX_HEADER:
        raise JournalError("missing or invalid G1H header")
    chunks = [GPX_HEADER]
    point_count = 0
    last_utc = None
    final = False
    for record in records[1:]:
        if final:
            raise JournalError("records after GPX finalization")
        if record == b"G1F:" + GPX_FOOTER:
            chunks.append(GPX_FOOTER)
            final = True
            continue
        match = POINT.fullmatch(record[4:]) if record.startswith(b"G1P:") else None
        if match is None:
            raise JournalError("invalid GPX payload or unsupported journal version")
        # The host exporter must agree with the on-device read-only C probe.
        # Regex captures token shape; fixed-point checks reject signed zero,
        # noncanonical elevation padding, and out-of-range elevations.
        if (not _writer_decimal(match.group("lat"), 7, 900000000, 900000000) or
                not _writer_decimal(match.group("lon"), 7, 1800000000, 1800000000) or
                (match.group("ele") is not None and
                 not _writer_decimal(match.group("ele"), 1, 1000000, 100000))):
            raise JournalError("noncanonical GPX coordinate or elevation")
        # The C journal probe disallows empty first segments and requires a
        # valid, strictly increasing UTC timestamp across *all* segments.
        if point_count == 0 and record[4:].startswith(b"</trkseg>\n<trkseg>\n"):
            raise JournalError("segment break before first GPX point")
        try:
            point_utc = datetime.strptime(match.group("utc").decode("ascii"),
                                          "%Y-%m-%dT%H:%M:%S.%fZ")
        except ValueError as exc:
            raise JournalError("invalid GPX UTC timestamp") from exc
        if not 2000 <= point_utc.year < 2100 or (last_utc is not None and
                                                point_utc <= last_utc):
            raise JournalError("out-of-range or non-increasing GPX UTC")
        last_utc = point_utc
        chunks.append(record[4:])
        point_count += 1
    if final and trailing:
        raise JournalError("trailing bytes after finalized GPX")
    if not final:
        if not recover:
            raise JournalError("unfinished GPX: explicit --recover-tail required")
        chunks.append(GPX_FOOTER)
    xml = b"".join(chunks)
    try:
        root = ET.fromstring(xml)
    except ET.ParseError as exc:
        raise JournalError("reconstructed GPX is not valid XML") from exc
    ns = "{http://www.topografix.com/GPX/1/1}"
    if root.tag != ns + "gpx":
        raise JournalError("unexpected GPX root element")
    tracks = root.findall(ns + "trk")
    segments = tracks[0].findall(ns + "trkseg") if len(tracks) == 1 else []
    points = [p for segment in segments for p in segment.findall(ns + "trkpt")]
    if len(points) != point_count:
        raise JournalError("GPX point count mismatch")
    for p in points:
        try:
            lat, lon = float(p.attrib["lat"]), float(p.attrib["lon"])
        except (KeyError, ValueError) as exc:
            raise JournalError("invalid point coordinates") from exc
        if not math.isfinite(lat) or not math.isfinite(lon) or abs(lat) > 90 or abs(lon) > 180:
            raise JournalError("out-of-range point coordinates")
    return xml, {
        "format": "SpicaBike-GPX-journal-v1",
        "status": "complete" if final else "recovered-export",
        "points": point_count,
        "segments": len(segments),
        "verified_records": len(records),
        "torn_tail_bytes": trailing,
        "source_modified": False,
    }


def _assert_pending_unchanged(name: str, staged: os.stat_result) -> None:
    """Check the staged GPX filename and content snapshot before publication."""
    current = os.stat(name, follow_symlinks=False)
    if (not stat.S_ISREG(current.st_mode) or current.st_nlink != 1 or
            (current.st_dev, current.st_ino, current.st_size,
             current.st_mtime_ns, current.st_ctime_ns) !=
            (staged.st_dev, staged.st_ino, staged.st_size,
             staged.st_mtime_ns, staged.st_ctime_ns)):
        raise JournalError("GPX pending file was replaced or modified")


def _assert_published_unchanged(
        path: Path, staged: os.stat_result, expected_links: int) -> None:
    """Check the published destination still names the staged GPX bytes.

    A link changes ctime, so compare identity, size and mtime to the
    pre-link staging snapshot. Require two links before pending cleanup
    and one afterward; unexpected hardlinks mean publication is uncertain.
    This is not a lock against adversarial changes after the final check.
    """
    try:
        current = os.stat(path, follow_symlinks=False)
    except OSError as exc:
        raise _unknown_publication() from exc
    if (not stat.S_ISREG(current.st_mode) or
            current.st_nlink != expected_links or
            (current.st_dev, current.st_ino, current.st_size,
             current.st_mtime_ns) !=
            (staged.st_dev, staged.st_ino, staged.st_size,
             staged.st_mtime_ns)):
        raise _unknown_publication()


def _assert_linked_source_unchanged(
        guard: Callable[[], None] | None) -> None:
    """A changed source after the output link makes publication uncertain."""
    if guard is not None:
        try:
            guard()
        except (JournalError, OSError) as exc:
            raise _unknown_publication() from exc


def publish_new(path: Path, content: bytes,
                before_link: Callable[[], None] | None = None,
                after_link: Callable[[], None] | None = None) -> None:
    """Publish once, no overwrite; fsync new file and containing directory.

    Refuse to link a pending name replaced after its descriptor was opened.
    This is a conservative check, not protection against an untrusted parent
    directory's adversarial check-to-link race. A post-link I/O failure
    preserves pending evidence and reports an uncertain outcome. The optional
    after_link guard checks source stability after both directory syncs.
    """
    parent = path.parent
    temp: str | None = None
    owned = None
    linked = False
    preserve_pending = False
    try:
        try:
            with tempfile.NamedTemporaryFile(dir=parent, prefix=".spica-gpx-", delete=False) as out:
                temp = out.name
                owned = os.fstat(out.fileno())
                out.write(content)
                out.flush()
                os.fsync(out.fileno())
                staged = os.fstat(out.fileno())
            _assert_pending_unchanged(temp, staged)
            # Recheck the source after staging/fsync and before publishing.
            # This does not serialize against a non-cooperating later writer.
            if before_link is not None:
                before_link()
                # Reject a late pending-name swap or same-inode edit.
                _assert_pending_unchanged(temp, staged)
            try:
                os.link(temp, path, follow_symlinks=False)
            except OSError as exc:
                # A failed link syscall does not always prove that the
                # destination name was never installed. Inspect the name
                # before suggesting that an export can be retried.
                try:
                    published = os.stat(path, follow_symlinks=False)
                except FileNotFoundError:
                    pass
                except OSError:
                    # Keep staging if destination inspection itself is uncertain.
                    preserve_pending = True
                    raise _unknown_publication() from exc
                else:
                    if (stat.S_ISREG(published.st_mode) and
                            (published.st_dev, published.st_ino) ==
                            (staged.st_dev, staged.st_ino)):
                        linked = True
                        preserve_pending = True
                        raise _unknown_publication() from exc
                raise
            linked = True
            directory_fd = os.open(parent, os.O_RDONLY | getattr(os, "O_DIRECTORY", 0))
            try:
                os.fsync(directory_fd)
            finally:
                os.close(directory_fd)
            # An external writer may have changed the source during the
            # first directory sync. Keep staging if it is now uncertain.
            preserve_pending = True
            _assert_linked_source_unchanged(after_link)
            preserve_pending = False
        except OSError as exc:
            # A name may already be visible even if its directory fsync or
            # close failed. Do not imply that a new export can be retried.
            if linked:
                preserve_pending = True
                raise _unknown_publication() from exc
            raise
    finally:
        # Preserve the fsynced staging inode when publication is uncertain.
        # Confirmed success still removes staging and syncs the directory.
        if temp is not None and owned is not None and not preserve_pending:
            # The pending entry can be intact while the published GPX name
            # was removed, swapped or its inode was modified after link.
            # Do not unlink our staging evidence on an uncertain outcome.
            if linked:
                _assert_published_unchanged(path, staged, 2)
            try:
                current = os.stat(temp, follow_symlinks=False)
            except FileNotFoundError as exc:
                # A visible GPX does not prove the staging name was
                # removed durably by this publisher. Do not claim success.
                if linked:
                    raise _unknown_publication() from exc
            except OSError as exc:
                if linked:
                    raise _unknown_publication() from exc
                raise
            else:
                # Never remove a replacement installed by another actor.
                owned_name = (
                    stat.S_ISREG(current.st_mode) and
                    (current.st_dev, current.st_ino) ==
                    (owned.st_dev, owned.st_ino) and
                    (not linked or current.st_nlink == 2)
                )
                if linked and not owned_name:
                    # Another actor replaced the staging entry after link.
                    # Preserve foreign bytes and fail closed.
                    raise _unknown_publication()
                if owned_name:
                    try:
                        os.unlink(temp)
                        if linked:
                            # The first directory fsync persisted the new GPX
                            # link. Persist removal of the staging name too;
                            # otherwise a crash can resurrect that name.
                            directory_fd = os.open(
                                parent, os.O_RDONLY | getattr(os, "O_DIRECTORY", 0))
                            try:
                                os.fsync(directory_fd)
                            finally:
                                os.close(directory_fd)
                            # A later actor can also change the destination
                            # during the second directory sync.
                            _assert_published_unchanged(path, staged, 1)
                            # Staging is gone, but do not certify stale source.
                            _assert_linked_source_unchanged(after_link)
                    except OSError as exc:
                        # Post-link staging cleanup/sync can fail after the
                        # output has been published. Preserve that ambiguity.
                        if linked:
                            raise _unknown_publication() from exc
                        raise


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("journal", type=Path, help="read-only SRL1 journal")
    parser.add_argument("output", type=Path, help="new .gpx path; never overwritten")
    parser.add_argument("--recover-tail", action="store_true", help="export verified prefix if recording did not finish")
    args = parser.parse_args(argv)
    try:
        records, trailing, source_signature = read_journal_snapshot(args.journal)
        xml, summary = decode_gpx(records, trailing, args.recover_tail)
        if args.output.resolve() == args.journal.resolve():
            raise JournalError("output must differ from source journal")
        def guard_source() -> None:
            _assert_source_unchanged(args.journal, source_signature)

        guard_source()
        publish_new(args.output, xml, before_link=guard_source,
                    after_link=guard_source)
    except (JournalError, OSError) as exc:
        print(f"GPX journal error: {exc}", file=sys.stderr)
        return 2
    print(json.dumps(summary, sort_keys=True))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
