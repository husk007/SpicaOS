#!/usr/bin/env python3
"""Deterministic archive pathname swap during compressed-size preflight."""
import io
import os
from pathlib import Path
import sys
import tarfile
import tempfile
import unittest
from unittest import mock

sys.path.insert(0, str(Path(__file__).resolve().parent.parent / "scripts"))
import check_wp_1_02_archive as checker


class SingleOpenSnapshotTest(unittest.TestCase):
    def test_path_replacement_during_size_check_cannot_switch_parser_input(self):
        with tempfile.TemporaryDirectory(prefix="spica-archive-swap-") as temp:
            archive_path = Path(temp) / "source.tar.gz"
            replacement = Path(temp) / "replacement.tar.gz"

            def make_archive(path, member_name):
                with tarfile.open(path, "w:gz") as archive:
                    root = tarfile.TarInfo("SpicaOS/")
                    root.type = tarfile.DIRTYPE
                    archive.addfile(root)
                    member = tarfile.TarInfo(member_name)
                    member.size = 2
                    archive.addfile(member, io.BytesIO(b"ok"))

            make_archive(archive_path, "SpicaOS/AGENTS.md")
            make_archive(replacement, "SpicaOS/../../unsafe")
            real_stat = os.stat
            real_fstat = os.fstat
            swapped = []

            def swap_path():
                if not swapped:
                    os.replace(replacement, archive_path)
                    swapped.append(True)

            def stat_hook(path, *args, **kwargs):
                result = real_stat(path, *args, **kwargs)
                if os.fspath(path) == os.fspath(archive_path):
                    swap_path()
                return result

            def fstat_hook(fd, *args, **kwargs):
                result = real_fstat(fd, *args, **kwargs)
                swap_path()
                return result

            with mock.patch.object(checker.os, "stat", side_effect=stat_hook), \
                 mock.patch.object(checker.os, "fstat", side_effect=fstat_hook):
                checker.validate(archive_path)
            self.assertTrue(swapped, "fixture did not replace the pathname")
            with tarfile.open(archive_path, "r:gz") as archive:
                self.assertIn("SpicaOS/../../unsafe", archive.getnames())


if __name__ == "__main__":
    unittest.main(verbosity=2)
