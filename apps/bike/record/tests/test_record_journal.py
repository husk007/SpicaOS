#!/usr/bin/env python3
"""C writer to existing Python exporter compatibility and recovery fixtures."""

from pathlib import Path
import subprocess
import sys
import tempfile
import unittest
import xml.etree.ElementTree as ET

ROOT = Path(__file__).resolve().parents[4]
sys.path.insert(0, str(ROOT / "scripts"))
from gpx_journal import JournalError, decode_gpx, read_journal  # noqa: E402

BIN = Path(__file__).resolve().parent / ".spica-record-test"
NS = {"g": "http://www.topografix.com/GPX/1/1"}


class CWriterCompatibility(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory(prefix="spica-record-compat-")
        self.addCleanup(temp.cleanup)
        self.directory = Path(temp.name)
        subprocess.run([str(BIN), "--emit", str(self.directory)], check=True)

    def test_finished_writer_matches_host_exporter(self):
        source = self.directory / "complete.srl"
        before = source.read_bytes()
        records, trailing = read_journal(source)
        xml, meta = decode_gpx(records, trailing, recover=False)
        self.assertEqual(meta["status"], "complete")
        self.assertEqual((meta["points"], meta["segments"]), (2, 2))
        self.assertEqual(len(records), 4)
        root = ET.fromstring(xml)
        self.assertEqual(len(root.findall(".//g:trkpt", NS)), 2)
        self.assertEqual(source.read_bytes(), before)

    def test_unfinished_requires_explicit_recovery(self):
        source = self.directory / "unfinished.srl"
        before = source.read_bytes()
        records, trailing = read_journal(source)
        with self.assertRaises(JournalError):
            decode_gpx(records, trailing, recover=False)
        xml, meta = decode_gpx(records, trailing, recover=True)
        self.assertEqual(meta["status"], "recovered-export")
        self.assertEqual(meta["points"], 1)
        ET.fromstring(xml)
        self.assertEqual(source.read_bytes(), before)

    def test_corrupt_complete_record_rejected_even_in_recovery(self):
        source = self.directory / "complete.srl"
        corrupt = bytearray(source.read_bytes())
        corrupt[-3] ^= 0x20
        source.write_bytes(corrupt)
        with self.assertRaises(JournalError):
            read_journal(source)


if __name__ == "__main__":
    unittest.main()
