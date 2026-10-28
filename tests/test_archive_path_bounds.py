#!/usr/bin/env python3
"""PAX path-length and depth budget for offline WP-1-02 source bundles."""
import io
from pathlib import Path
import sys
import tarfile
import tempfile
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parent.parent / "scripts"))
import check_wp_1_02_archive as checker


class ArchivePathBounds(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory(prefix="spica-archive-path-")
        self.addCleanup(temp.cleanup)
        self.path = Path(temp.name) / "source.tar.gz"

    def write_archive(self, member_name):
        with tarfile.open(self.path, "w:gz", format=tarfile.PAX_FORMAT) as archive:
            root = tarfile.TarInfo("SpicaOS/")
            root.type = tarfile.DIRTYPE
            archive.addfile(root)
            payload = b"source"
            member = tarfile.TarInfo(member_name)
            member.size = len(payload)
            archive.addfile(member, io.BytesIO(payload))

    def test_valid_nested_source_path(self):
        self.write_archive("SpicaOS/apps/bike/record/src/record.c")
        checker.validate(self.path)

    def test_reject_overlong_pax_path(self):
        self.write_archive("SpicaOS/" + "a" * 5000)
        with self.assertRaisesRegex(ValueError, "path exceeds .*limit"):
            checker.validate(self.path)

    def test_reject_path_with_excessive_depth(self):
        self.write_archive("SpicaOS/" + ("d/" * 130) + "source.c")
        with self.assertRaisesRegex(ValueError, "path exceeds .*limit"):
            checker.validate(self.path)

    def test_reject_utf8_path_exceeding_byte_limit(self):
        # Fewer than 4096 Unicode characters but more than 4096 UTF-8 bytes.
        self.write_archive("SpicaOS/" + "ż" * 2100)
        with self.assertRaisesRegex(ValueError, "path exceeds .*limit"):
            checker.validate(self.path)

    def test_accept_reasonable_pax_path_with_depth(self):
        self.write_archive("SpicaOS/" + "/".join(["sub"] * 30) + "/file.c")
        checker.validate(self.path)


if __name__ == "__main__":
    unittest.main(verbosity=2)
