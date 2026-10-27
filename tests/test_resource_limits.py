#!/usr/bin/env python3
"""Focused actual-parser regressions for bounded offline bundle validation."""
import io
import pathlib
import sys
import tarfile
import tempfile
import unittest
from unittest import mock

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent.parent / "scripts"))
import check_wp_1_02_archive as checker


class Limits(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        self.file = pathlib.Path(self.tmp.name) / "bundle.tar.gz"

    def archive(self, items):
        with tarfile.open(self.file, "w:gz") as archive:
            root = tarfile.TarInfo("SpicaOS/")
            root.type = tarfile.DIRTYPE
            archive.addfile(root)
            for name, content in items:
                info = tarfile.TarInfo("SpicaOS/" + name)
                info.size = len(content)
                archive.addfile(info, io.BytesIO(content))

    def test_normal_under_limits(self):
        self.archive([("a", b"a"), ("b", b"b")])
        with mock.patch.object(checker, "MAX_MEMBER_BYTES", 2), mock.patch.object(
            checker, "MAX_UNPACKED_BYTES", 2
        ), mock.patch.object(checker, "MAX_MEMBERS", 3):
            checker.validate(self.file)

    def test_single_oversize(self):
        self.archive([("too-big", b"abcd")])
        with mock.patch.object(checker, "MAX_MEMBER_BYTES", 3):
            with self.assertRaisesRegex(ValueError, "oversized"):
                checker.validate(self.file)

    def test_aggregate_oversize(self):
        self.archive([("one", b"ab"), ("two", b"cd")])
        with mock.patch.object(checker, "MAX_UNPACKED_BYTES", 3):
            with self.assertRaisesRegex(ValueError, "unpacked"):
                checker.validate(self.file)

    def test_too_many_entries(self):
        self.archive([("one", b"a"), ("two", b"b")])
        with mock.patch.object(checker, "MAX_MEMBERS", 2):
            with self.assertRaisesRegex(ValueError, "too many"):
                checker.validate(self.file)

    def test_compressed_size_limit(self):
        self.archive([("x", b"a")])
        size = self.file.stat().st_size
        with mock.patch.object(checker, "MAX_ARCHIVE_BYTES", size - 1):
            with self.assertRaisesRegex(ValueError, "compressed"):
                checker.validate(self.file)

    def test_directory_with_payload(self):
        with tarfile.open(self.file, "w:gz") as archive:
            item = tarfile.TarInfo("SpicaOS/")
            item.type = tarfile.DIRTYPE
            item.size = 1
            archive.addfile(item, io.BytesIO(b"x"))
        with self.assertRaisesRegex(ValueError, "directory with unexpected payload"):
            checker.validate(self.file)


if __name__ == "__main__":
    unittest.main(verbosity=2)
