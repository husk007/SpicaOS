#!/usr/bin/env python3
"""Host-only GPX pending-output identity and cleanup regression fixtures."""

import os
from pathlib import Path
import sys
import tempfile
import unittest
from unittest import mock

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
from gpx_journal import JournalError, publish_new  # noqa: E402


class PendingOutputIdentityTests(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory(prefix="spica-gpx-pending-")
        self.addCleanup(temp.cleanup)
        self.parent = Path(temp.name)
        self.output = self.parent / "ride.gpx"
        self.data = b"<gpx>verified data</gpx>\n"

    def test_normal_publication_and_no_clobber(self):
        publish_new(self.output, self.data)
        self.assertEqual(self.output.read_bytes(), self.data)
        self.assertEqual(list(self.parent.glob(".spica-gpx-*")), [])
        with self.assertRaises(FileExistsError):
            publish_new(self.output, b"different")
        self.assertEqual(self.output.read_bytes(), self.data)
        self.assertEqual(list(self.parent.glob(".spica-gpx-*")), [])

    def _swap_on_staged_fsync(self, symlink):
        victim = self.parent / "unrelated"
        victim.write_bytes(b"do not touch")
        saved = self.parent / "original-staged"
        changed = []
        original_fsync = os.fsync

        def on_fsync(fd):
            pending = list(self.parent.glob(".spica-gpx-*"))
            if not changed and pending:
                self.assertEqual(len(pending), 1)
                name = pending[0]
                name.rename(saved)
                if symlink:
                    os.symlink(victim, name)
                else:
                    name.write_bytes(b"different pending data")
                changed.append(name)
            return original_fsync(fd)

        with mock.patch("gpx_journal.os.fsync", side_effect=on_fsync):
            with self.assertRaises(JournalError):
                publish_new(self.output, self.data)

        self.assertEqual(len(changed), 1)
        self.assertFalse(self.output.exists())
        self.assertTrue(changed[0].is_symlink() if symlink else changed[0].is_file())
        self.assertEqual(victim.read_bytes(), b"do not touch")
        self.assertEqual(saved.read_bytes(), self.data)

    def test_symlink_swap_refused_without_deleting_foreign_name(self):
        self._swap_on_staged_fsync(symlink=True)

    def test_regular_file_swap_refused_without_deleting_foreign_name(self):
        self._swap_on_staged_fsync(symlink=False)


if __name__ == "__main__":
    unittest.main()
