#!/usr/bin/env python3
"""WP-1-02: refuse stale SRL1 source snapshots before host GPX publication."""

import contextlib
import io
import os
import stat
from pathlib import Path
import struct
import sys
import tempfile
import unittest
from unittest import mock

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
import gpx_journal as exporter  # noqa: E402


POINT = (b'<trkpt lat="52.0000000" lon="21.0000000">'
         b'<time>2026-10-25T09:00:00.000Z</time></trkpt>\n')


def record(payload):
    return struct.pack("<4sHI", exporter.MAGIC, len(payload),
                       exporter.fnv1a(payload)) + payload


class SourceSnapshotTests(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory(prefix="spica-source-snapshot-")
        self.addCleanup(temp.cleanup)
        self.folder = Path(temp.name)
        self.journal = self.folder / "source.srl"
        self.output = self.folder / "finished.gpx"
        self.original = (record(b"G1H:" + exporter.GPX_HEADER) +
                         record(b"G1P:" + POINT) +
                         record(b"G1F:" + exporter.GPX_FOOTER))
        self.journal.write_bytes(self.original)

    def cli(self):
        out, err = io.StringIO(), io.StringIO()
        with contextlib.redirect_stdout(out), contextlib.redirect_stderr(err):
            status = exporter.main([str(self.journal), str(self.output)])
        return status, err.getvalue()

    def assert_no_publication(self):
        self.assertFalse(self.output.exists())
        self.assertEqual(list(self.folder.glob(".spica-gpx-*")), [])

    def test_unchanged_source_publishes(self):
        status, stderr = self.cli()
        self.assertEqual((status, stderr), (0, ""))
        self.assertIn(POINT, self.output.read_bytes())
        self.assertEqual(self.journal.read_bytes(), self.original)

    def test_in_place_change_during_parse_with_mtime_restored(self):
        original_fnv = exporter.fnv1a
        before = self.journal.stat()
        changed = False

        def mutate_after_read(payload):
            nonlocal changed
            result = original_fnv(payload)
            if not changed:
                changed = True
                with self.journal.open("r+b") as stream:
                    stream.seek(-1, os.SEEK_END)
                    stream.write(b"X")
                os.utime(self.journal,
                         ns=(before.st_atime_ns, before.st_mtime_ns))
            return result

        with mock.patch("gpx_journal.fnv1a", side_effect=mutate_after_read):
            status, stderr = self.cli()
        self.assertEqual(status, 2)
        self.assertIn("journal changed", stderr)
        self.assertEqual(self.journal.stat().st_mtime_ns, before.st_mtime_ns)
        self.assert_no_publication()

    def test_source_inode_swapped_after_decode(self):
        original_decoder = exporter.decode_gpx
        old_name = self.folder / "old-source.srl"

        def swap_after_decode(*args):
            answer = original_decoder(*args)
            self.journal.rename(old_name)
            self.journal.write_bytes(self.original)
            return answer

        with mock.patch("gpx_journal.decode_gpx", side_effect=swap_after_decode):
            status, stderr = self.cli()
        self.assertEqual(status, 2)
        self.assertIn("journal changed", stderr)
        self.assertEqual(old_name.read_bytes(), self.original)
        self.assertEqual(self.journal.read_bytes(), self.original)
        self.assert_no_publication()

    def test_source_appended_after_staging_fsync(self):
        real_fsync = os.fsync
        mutated = False

        def append_after_fsync(fd):
            nonlocal mutated
            real_fsync(fd)
            if not mutated and list(self.folder.glob(".spica-gpx-*")):
                mutated = True
                with self.journal.open("ab") as stream:
                    stream.write(record(b"G1P:" + POINT))

        with mock.patch("gpx_journal.os.fsync", side_effect=append_after_fsync):
            status, stderr = self.cli()
        self.assertTrue(mutated)
        self.assertEqual(status, 2)
        self.assertIn("journal changed", stderr)
        self.assertTrue(self.journal.read_bytes().startswith(self.original))
        self.assert_no_publication()

    def _assert_source_change_after_link_is_uncertain(self, boundary):
        """A visible GPX is not a verified export of a changed source."""
        real_fsync = os.fsync
        directory_syncs = 0
        appended = record(b"G1P:" + POINT)

        def append_during_directory_sync(fd):
            nonlocal directory_syncs
            result = real_fsync(fd)
            if stat.S_ISDIR(os.fstat(fd).st_mode):
                directory_syncs += 1
                if directory_syncs == boundary:
                    with self.journal.open("ab") as stream:
                        stream.write(appended)
            return result

        with mock.patch("gpx_journal.os.fsync",
                        side_effect=append_during_directory_sync):
            status, stderr = self.cli()
        self.assertEqual(status, 2)
        self.assertIn("publication outcome unknown", stderr)
        self.assertEqual(directory_syncs, boundary)
        self.assertEqual(self.journal.read_bytes(), self.original + appended)
        self.assertTrue(self.output.is_file())
        self.assertIn(POINT, self.output.read_bytes())
        pending = list(self.folder.glob(".spica-gpx-*"))
        self.assertEqual(len(pending), 1 if boundary == 1 else 0)
        if pending:
            self.assertTrue(os.path.samefile(pending[0], self.output))

    def test_source_appended_during_first_postlink_sync(self):
        self._assert_source_change_after_link_is_uncertain(1)

    def test_source_appended_during_second_postlink_sync(self):
        self._assert_source_change_after_link_is_uncertain(2)

    def test_source_removed_after_decode(self):
        original_decoder = exporter.decode_gpx
        safe_name = self.folder / "renamed.srl"

        def rename_after_decode(*args):
            answer = original_decoder(*args)
            self.journal.rename(safe_name)
            return answer

        with mock.patch("gpx_journal.decode_gpx", side_effect=rename_after_decode):
            status, _ = self.cli()
        self.assertEqual(status, 2)
        self.assertEqual(safe_name.read_bytes(), self.original)
        self.assert_no_publication()


if __name__ == "__main__":
    unittest.main()
