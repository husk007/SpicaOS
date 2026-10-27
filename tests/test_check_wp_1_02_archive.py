#!/usr/bin/env python3
"""Hermetic structural safety fixtures for offline WP-1-02 source hand-off."""
import io
import pathlib
import subprocess
import sys
import tarfile
import tempfile
import unittest

ROOT = pathlib.Path(__file__).resolve().parent
sys.path.insert(0, str(ROOT.parent / "scripts"))
from check_wp_1_02_archive import validate


class BundleLayoutTests(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory(prefix="spica-archive-test-")
        self.addCleanup(self.tmp.cleanup)
        self.path = pathlib.Path(self.tmp.name) / "source.tar.gz"

    def make_tar(self, entries):
        with tarfile.open(self.path, "w:gz", format=tarfile.PAX_FORMAT) as archive:
            for name, kind in entries:
                item = tarfile.TarInfo(name)
                if kind == "directory":
                    item.type = tarfile.DIRTYPE
                    item.mode = 0o755
                    archive.addfile(item)
                elif kind == "file":
                    contents = b"fixture\n"
                    item.size = len(contents)
                    archive.addfile(item, io.BytesIO(contents))
                elif kind in ("symlink", "hardlink"):
                    item.type = (
                        tarfile.SYMTYPE if kind == "symlink" else tarfile.LNKTYPE
                    )
                    item.linkname = "../../out/unsafe"
                    archive.addfile(item)
                elif kind == "fifo":
                    item.type = tarfile.FIFOTYPE
                    archive.addfile(item)
                elif kind in ("sparse", "contiguous"):
                    item.type = (tarfile.GNUTYPE_SPARSE if kind == "sparse"
                                 else tarfile.CONTTYPE)
                    archive.addfile(item)

    def test_normal_source_tree(self):
        self.make_tar([
            ("SpicaOS/", "directory"),
            ("SpicaOS/AGENTS.md", "file"),
            ("SpicaOS/docs/", "directory"),
            ("SpicaOS/docs/STATUS.md", "file"),
        ])
        validate(self.path)

    def test_prefix_escape(self):
        self.make_tar([("outside/file", "file")])
        with self.assertRaises(ValueError):
            validate(self.path)

    def test_dotdot_escape(self):
        self.make_tar([("SpicaOS/../../out/unsafe", "file")])
        with self.assertRaises(ValueError):
            validate(self.path)

    def test_absolute_member(self):
        self.make_tar([("/SpicaOS/AGENTS.md", "file")])
        with self.assertRaises(ValueError):
            validate(self.path)

    def test_symlink_escape(self):
        self.make_tar([("SpicaOS/docs", "symlink")])
        with self.assertRaises(ValueError):
            validate(self.path)

    def test_hardlink_escape(self):
        self.make_tar([("SpicaOS/docs", "hardlink")])
        with self.assertRaises(ValueError):
            validate(self.path)

    def test_fifo_entry(self):
        self.make_tar([("SpicaOS/fifo", "fifo")])
        with self.assertRaises(ValueError):
            validate(self.path)

    def test_gnu_sparse_file_rejected(self):
        # tarfile.isfile() returns True for GNU sparse member type S.
        self.make_tar([("SpicaOS/ride", "sparse")])
        with self.assertRaisesRegex(ValueError, "nonregular archive entry"):
            validate(self.path)

    def test_contiguous_file_rejected(self):
        # Legacy contiguous type 7 is not part of a normal Git archive.
        self.make_tar([("SpicaOS/data", "contiguous")])
        with self.assertRaisesRegex(ValueError, "nonregular archive entry"):
            validate(self.path)

    def test_gnu_pax_sparse_regular_type_rejected(self):
        # GNU tar writes PAX sparse v1.0 as an ordinary tar type 0, unlike
        # older sparse type S. Reject the extended sparse payload contract.
        root = pathlib.Path(self.tmp.name) / "sparse-src"
        folder = root / "SpicaOS"
        folder.mkdir(parents=True)
        with (folder / "sparse").open("wb") as output:
            output.truncate(1024 * 1024)
        subprocess.run([
            "tar", "--sparse", "--format=pax", "-C", str(root),
            "-czf", str(self.path), "SpicaOS"
        ], check=True)
        with tarfile.open(self.path, "r:gz") as archive:
            item = archive.getmember("SpicaOS/sparse")
            self.assertEqual(item.type, tarfile.REGTYPE)
            self.assertTrue(item.sparse)
            self.assertIn("GNU.sparse.major", item.pax_headers)
        with self.assertRaisesRegex(ValueError, "nonregular archive entry"):
            validate(self.path)

    def test_ordinary_pax_long_path_still_allowed(self):
        long_name = "SpicaOS/" + "long-name-" * 15 + "file.txt"
        self.make_tar([("SpicaOS/", "directory"), (long_name, "file")])
        with tarfile.open(self.path, "r:gz") as archive:
            self.assertEqual(archive.getmember(long_name).type, tarfile.REGTYPE)
        validate(self.path)

    def test_regular_file_with_directory_suffix_rejected(self):
        # Python sees type-0 file while GNU tar treats the trailing slash
        # as directory syntax and fails extraction after creating a directory.
        for name in ("SpicaOS/not-a-directory/", "SpicaOS/not-a-directory///"):
            with self.subTest(name=name):
                self.make_tar([
                    ("SpicaOS/", "directory"), (name, "file")
                ])
                with self.assertRaisesRegex(ValueError, "regular file with directory suffix"):
                    validate(self.path)

    def test_duplicate_archive_member(self):
        self.make_tar([("SpicaOS/same", "file"), ("SpicaOS/same", "file")])
        with self.assertRaises(ValueError):
            validate(self.path)

    def test_file_as_parent(self):
        self.make_tar([
            ("SpicaOS/docs", "file"), ("SpicaOS/docs/STATUS.md", "file")
        ])
        with self.assertRaises(ValueError):
            validate(self.path)

    def test_git_metadata(self):
        self.make_tar([("SpicaOS/sub/.git/config", "file")])
        with self.assertRaises(ValueError):
            validate(self.path)

    def test_root_must_be_directory(self):
        self.make_tar([("SpicaOS", "file")])
        with self.assertRaises(ValueError):
            validate(self.path)

    def test_git_archive_source_and_git_symlink(self):
        repo = pathlib.Path(self.tmp.name) / "repo"
        repo.mkdir()
        subprocess.run(["git", "-C", str(repo), "init", "-q"], check=True)
        (repo / "AGENTS.md").write_text("fixture\n", encoding="utf-8")
        subprocess.run(["git", "-C", str(repo), "add", "-A"], check=True)
        subprocess.run([
            "git", "-C", str(repo), "-c", "user.name=Fixture",
            "-c", "user.email=fixture@example.invalid", "commit", "-qm", "one"
        ], check=True)
        command = ["git", "-C", str(repo), "archive", "--format=tar",
                   "--prefix=SpicaOS/", "HEAD"]
        import gzip
        with self.path.open("wb") as output:
            with gzip.GzipFile(fileobj=output, mode="wb", mtime=0, filename="") as compressed:
                compressed.write(subprocess.check_output(command))
        validate(self.path)
        # A Git-tracked symlink is a real link in git archive, not a regular file.
        (repo / "unsafe").symlink_to("../../outside")
        subprocess.run(["git", "-C", str(repo), "add", "unsafe"], check=True)
        subprocess.run([
            "git", "-C", str(repo), "-c", "user.name=Fixture",
            "-c", "user.email=fixture@example.invalid", "commit", "-qm", "two"
        ], check=True)
        with self.path.open("wb") as output:
            with gzip.GzipFile(fileobj=output, mode="wb", mtime=0, filename="") as compressed:
                compressed.write(subprocess.check_output(command))
        with self.assertRaises(ValueError):
            validate(self.path)


if __name__ == "__main__":
    unittest.main(verbosity=2)
