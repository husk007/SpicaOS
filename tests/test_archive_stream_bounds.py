#!/usr/bin/env python3
"""Real tarfile/gzip regression: compressed PAX metadata bypassed payload caps."""
import gzip
import io
import pathlib
import sys
import tarfile
import tempfile
import unittest
from unittest import mock

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent.parent / "scripts"))
import check_wp_1_02_archive as checker


class StreamBounds(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        self.path = pathlib.Path(self.tmp.name) / "bundle.tar.gz"

    def make_archive(self, pax_size=0, data=b"ok"):
        with tarfile.open(self.path, "w:gz", format=tarfile.PAX_FORMAT) as archive:
            root = tarfile.TarInfo("SpicaOS/")
            root.type = tarfile.DIRTYPE
            if pax_size:
                root.pax_headers = {"comment": "A" * pax_size}
            archive.addfile(root)
            member = tarfile.TarInfo("SpicaOS/README.txt")
            member.size = len(data)
            archive.addfile(member, io.BytesIO(data))

    def test_hidden_pax_bytes_rejected_before_member_counting(self):
        self.make_archive(pax_size=8192)
        self.assertLess(self.path.stat().st_size, 2048)
        with mock.patch.object(checker, "MAX_STREAM_BYTES", 2048):
            with self.assertRaisesRegex(ValueError, "decompressed"):
                checker.validate(self.path)

    def test_bounded_valid_pax_metadata_accepted(self):
        self.make_archive(pax_size=256)
        with mock.patch.object(checker, "MAX_STREAM_BYTES", 16384):
            checker.validate(self.path)

    def test_large_file_contents_count_toward_stream(self):
        self.make_archive(data=b"Z" * 8192)
        self.assertLess(self.path.stat().st_size, 2048)
        with mock.patch.object(checker, "MAX_STREAM_BYTES", 2048):
            with self.assertRaisesRegex(ValueError, "decompressed"):
                checker.validate(self.path)

    def append_post_tar_padding(self, size):
        data = gzip.decompress(self.path.read_bytes())
        self.path.write_bytes(gzip.compress(data + b"\0" * size, mtime=0))

    def test_corrupt_crc_after_tar_end_is_rejected(self):
        self.make_archive()
        self.append_post_tar_padding(128 * 1024)
        contents = bytearray(self.path.read_bytes())
        contents[-8] ^= 1  # gzip CRC32, after unread post-TAR padding
        self.path.write_bytes(contents)
        with self.assertRaisesRegex(OSError, "CRC check failed"):
            checker.validate(self.path)

    def test_post_tar_padding_counts_toward_stream_budget(self):
        self.make_archive()
        self.append_post_tar_padding(128 * 1024)
        with mock.patch.object(checker, "MAX_STREAM_BYTES", 64 * 1024):
            with self.assertRaisesRegex(ValueError, "decompressed"):
                checker.validate(self.path)

    def test_valid_small_post_tar_padding_accepted(self):
        self.make_archive()
        self.append_post_tar_padding(4096)
        with mock.patch.object(checker, "MAX_STREAM_BYTES", 16 * 1024):
            checker.validate(self.path)

    def test_truncated_gzip_footer_after_tar_end_is_rejected(self):
        self.make_archive()
        self.append_post_tar_padding(128 * 1024)
        self.path.write_bytes(self.path.read_bytes()[:-4])
        with self.assertRaises(EOFError):
            checker.validate(self.path)

    def test_corrupt_gzip_fails_closed(self):
        self.path.write_bytes(b"not a gzip or tar archive")
        with self.assertRaises((OSError, tarfile.TarError)):
            checker.validate(self.path)


if __name__ == "__main__":
    unittest.main(verbosity=2)
