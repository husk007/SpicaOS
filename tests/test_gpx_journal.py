#!/usr/bin/env python3
"""Deterministic host-only fault fixtures for WP-1-02 journal export."""

import contextlib
import io
import json
import os
from pathlib import Path
import struct
import subprocess
import tempfile
import unittest
import xml.etree.ElementTree as ET
import sys
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
from gpx_journal import (  # noqa: E402
    GPX_FOOTER, GPX_HEADER, JournalError, decode_gpx, fnv1a, main,
    read_journal,
)
import gpx_journal as gpx


P1 = (b'<trkpt lat="52.0000000" lon="21.0000000"><ele>103.7</ele>'
      b'<time>2026-10-23T09:00:00.123Z</time></trkpt>\n')
P2 = (b'</trkseg>\n<trkseg>\n<trkpt lat="52.0000200" lon="21.0000000">'
      b'<time>2026-10-23T09:00:01.123Z</time></trkpt>\n')


def pack(payload):
    return struct.pack("<4sHI", b"SRL1", len(payload), fnv1a(payload)) + payload


class JournalTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory(prefix="spica-journal-test-")
        self.addCleanup(self.temp.cleanup)
        self.folder = Path(self.temp.name)
        self.journal = self.folder / "ride.srl"
        self.output = self.folder / "ride.gpx"

    def write(self, *chunks):
        self.journal.write_bytes(b"".join(chunks))

    def run_cli(self, recover=False):
        stdout, stderr = io.StringIO(), io.StringIO()
        args = [str(self.journal), str(self.output)]
        if recover:
            args.append("--recover-tail")
        with contextlib.redirect_stdout(stdout), contextlib.redirect_stderr(stderr):
            status = main(args)
        return status, stdout.getvalue(), stderr.getvalue()

    def assert_xml(self, count):
        document = ET.fromstring(self.output.read_bytes())
        ns = {"g": "http://www.topografix.com/GPX/1/1"}
        self.assertEqual(len(document.findall(".//g:trkpt", ns)), count)

    def test_finished_two_point_export_and_no_clobber(self):
        self.write(pack(b"G1H:" + GPX_HEADER), pack(b"G1P:" + P1),
                   pack(b"G1P:" + P2), pack(b"G1F:" + GPX_FOOTER))
        before = self.journal.read_bytes()
        status, out, err = self.run_cli()
        self.assertEqual((status, err), (0, ""))
        meta = json.loads(out)
        self.assertEqual(meta["status"], "complete")
        self.assertEqual((meta["points"], meta["segments"]), (2, 2))
        self.assert_xml(2)
        self.assertEqual(self.journal.read_bytes(), before)
        self.assertEqual(self.run_cli()[0], 2)  # Destination cannot be overwritten.
        self.assert_xml(2)

    def test_torn_tail_needs_explicit_recovery(self):
        torn = pack(b"G1P:" + P2)[:-7]
        self.write(pack(b"G1H:" + GPX_HEADER), pack(b"G1P:" + P1), torn)
        before = self.journal.read_bytes()
        self.assertEqual(self.run_cli()[0], 2)
        self.assertFalse(self.output.exists())
        status, out, _ = self.run_cli(recover=True)
        self.assertEqual(status, 0)
        self.assertEqual(json.loads(out)["status"], "recovered-export")
        self.assertGreater(json.loads(out)["torn_tail_bytes"], 0)
        self.assert_xml(1)
        self.assertEqual(self.journal.read_bytes(), before)

    def test_header_tail_and_missing_footer(self):
        self.write(pack(b"G1H:" + GPX_HEADER), pack(b"G1P:" + P1), b"SRL")
        records, tail = read_journal(self.journal)
        self.assertEqual((len(records), tail), (2, 3))
        self.assertEqual(self.run_cli(recover=True)[0], 0)
        self.assert_xml(1)

    def test_corrupt_checksum_not_repaired(self):
        damage = bytearray(pack(b"G1P:" + P1))
        damage[-2] ^= 0x40
        self.write(pack(b"G1H:" + GPX_HEADER), bytes(damage))
        self.assertEqual(self.run_cli(recover=True)[0], 2)
        self.assertFalse(self.output.exists())

    def test_malformed_magic_and_length(self):
        self.write(pack(b"G1H:" + GPX_HEADER), b"WRNG" + pack(b"x")[4:])
        self.assertEqual(self.run_cli(recover=True)[0], 2)
        self.write(pack(b"G1H:" + GPX_HEADER), struct.pack("<4sHI", b"SRL1", 513, 0))
        self.assertEqual(self.run_cli(recover=True)[0], 2)

    def test_reject_unknown_event_xml_and_extra_footer(self):
        self.write(pack(b"G1H:" + GPX_HEADER), pack(b"G2P:" + P1))
        self.assertEqual(self.run_cli(recover=True)[0], 2)
        self.write(pack(b"G1H:" + GPX_HEADER), pack(b"G1P:" + P1[:-1] + b"<"))
        self.assertEqual(self.run_cli(recover=True)[0], 2)
        self.write(pack(b"G1H:" + GPX_HEADER), pack(b"G1F:" + GPX_FOOTER),
                   pack(b"G1P:" + P1))
        self.assertEqual(self.run_cli(recover=True)[0], 2)
        self.write(pack(b"G1H:" + GPX_HEADER), pack(b"G1F:" + GPX_FOOTER), b"SRL")
        self.assertEqual(self.run_cli(recover=True)[0], 2)

    def test_host_export_matches_c_probe_canonical_numeric_grammar(self):
        # All payloads are independently SRL1 checksummed; XML parsing alone
        # cannot detect these noncanonical writer spellings. Even explicit
        # tail recovery must refuse them before creating an output file.
        rejected = (
            (b"52.0000000", b"-0.0000000"),  # negative-zero latitude
            (b"21.0000000", b"-0.0000000"),  # negative-zero longitude
            (b"103.7", b"-0.0"),             # negative-zero elevation
            (b"103.7", b"0103.7"),           # redundant elevation zero
            (b"103.7", b"000.0"),
            (b"103.7", b"100000.1"),         # beyond rounded upper endpoint
            (b"103.7", b"-10000.1"),         # beyond rounded lower endpoint
            (b"103.7", b"999999.9"),
        )
        for previous, replacement in rejected:
            with self.subTest(rejected=replacement):
                point = P1.replace(previous, replacement)
                self.assertNotEqual(point, P1)
                self.write(pack(b"G1H:" + GPX_HEADER), pack(b"G1P:" + point),
                           pack(b"G1F:" + GPX_FOOTER))
                original = self.journal.read_bytes()
                for recover in (False, True):
                    status, _, error = self.run_cli(recover=recover)
                    self.assertEqual(status, 2)
                    self.assertIn("noncanonical", error)
                    self.assertFalse(self.output.exists())
                self.assertEqual(self.journal.read_bytes(), original)
                self.assertEqual(list(self.folder.glob(".spica-gpx-*")), [])

        accepted = (
            (b"52.0000000", b"-0.0000001"),
            (b"21.0000000", b"-0.0000001"),
            (b"103.7", b"0.0"),
            (b"103.7", b"-0.1"),
            (b"103.7", b"100000.0"),
            (b"103.7", b"-10000.0"),
        )
        for previous, replacement in accepted:
            with self.subTest(accepted=replacement):
                point = P1.replace(previous, replacement)
                self.assertNotEqual(point, P1)
                self.write(pack(b"G1H:" + GPX_HEADER), pack(b"G1P:" + point),
                           pack(b"G1F:" + GPX_FOOTER))
                original = self.journal.read_bytes()
                status, _, error = self.run_cli()
                self.assertEqual((status, error), (0, ""))
                self.assert_xml(1)
                self.assertEqual(self.journal.read_bytes(), original)
                self.output.unlink()

    def test_reject_invalid_coordinates_and_same_path(self):
        bad = P1.replace(b"52.0000000", b"99.0000000")
        self.write(pack(b"G1H:" + GPX_HEADER), pack(b"G1P:" + bad),
                   pack(b"G1F:" + GPX_FOOTER))
        self.assertEqual(self.run_cli()[0], 2)
        self.assertFalse(self.output.exists())
        self.write(pack(b"G1H:" + GPX_HEADER), pack(b"G1F:" + GPX_FOOTER))
        with contextlib.redirect_stderr(io.StringIO()):
            self.assertEqual(main([str(self.journal), str(self.journal)]), 2)

    @unittest.skipUnless(hasattr(os, "mkfifo") and hasattr(os, "O_NONBLOCK"),
                         "POSIX FIFO test")
    def test_fifo_rejected_without_waiting_for_a_writer(self):
        os.mkfifo(self.journal)
        script = Path(__file__).resolve().parents[1] / "scripts/gpx_journal.py"
        # Running a child with a timeout prevents a regression from wedging
        # the entire host test suite on a FIFO with no writer.
        result = subprocess.run([sys.executable, str(script), str(self.journal),
                                 str(self.output), "--recover-tail"],
                                timeout=3, capture_output=True, text=True,
                                check=False)
        self.assertEqual(result.returncode, 2)
        self.assertIn("journal must be a regular file", result.stderr)
        self.assertFalse(self.output.exists())
        self.assertTrue(self.journal.is_fifo())

    def test_reject_invalid_calendar_and_non_monotonic_time(self):
        original_time = b"2026-10-23T09:00:00.123Z"
        for bad_time in (b"2026-13-23T09:00:00.123Z",
                         b"2026-10-32T09:00:00.123Z",
                         b"2025-02-29T09:00:00.123Z",
                         b"2026-10-23T24:00:00.123Z",
                         b"1999-12-31T23:59:59.999Z",
                         b"2100-01-01T00:00:00.000Z"):
            with self.subTest(time=bad_time):
                self.write(pack(b"G1H:" + GPX_HEADER),
                           pack(b"G1P:" + P1.replace(original_time, bad_time)),
                           pack(b"G1F:" + GPX_FOOTER))
                self.assertEqual(self.run_cli()[0], 2)
                self.assertFalse(self.output.exists())
        for later in (b"2026-10-23T09:00:00.123Z",
                      b"2026-10-23T08:59:59.999Z"):
            with self.subTest(second_time=later):
                p2 = P2.replace(b"2026-10-23T09:00:01.123Z", later)
                self.write(pack(b"G1H:" + GPX_HEADER), pack(b"G1P:" + P1),
                           pack(b"G1P:" + p2), pack(b"G1F:" + GPX_FOOTER))
                self.assertEqual(self.run_cli()[0], 2)
                self.assertFalse(self.output.exists())

    def test_reject_segment_break_before_first_point(self):
        self.write(pack(b"G1H:" + GPX_HEADER), pack(b"G1P:" + P2),
                   pack(b"G1F:" + GPX_FOOTER))
        self.assertEqual(self.run_cli()[0], 2)
        self.assertFalse(self.output.exists())

    def test_accept_valid_leap_day_and_increasing_utc(self):
        p1 = P1.replace(b"2026-10-23T09:00:00.123Z",
                        b"2024-02-29T23:59:59.999Z")
        p2 = P2.replace(b"2026-10-23T09:00:01.123Z",
                        b"2024-03-01T00:00:00.000Z")
        self.write(pack(b"G1H:" + GPX_HEADER), pack(b"G1P:" + p1),
                   pack(b"G1P:" + p2), pack(b"G1F:" + GPX_FOOTER))
        self.assertEqual(self.run_cli()[0], 0)
        self.assert_xml(2)

    def test_empty_and_unfinished_unsupported(self):
        self.write()
        self.assertEqual(self.run_cli(recover=True)[0], 2)
        self.write(pack(b"G1H:" + GPX_HEADER))
        self.assertEqual(self.run_cli()[0], 2)
        self.assertEqual(self.run_cli(recover=True)[0], 0)
        self.assert_xml(0)


    def test_host_export_rejects_oversized_sparse_journal(self):
        with self.journal.open("wb") as out:
            out.truncate(gpx.MAX_JOURNAL_BYTES + 1)
        before = self.journal.stat().st_size
        status, _, error = self.run_cli(recover=True)
        self.assertEqual(status, 2)
        self.assertIn("size limit", error)
        self.assertEqual(self.journal.stat().st_size, before)
        self.assertFalse(self.output.exists())
        self.assertEqual(list(self.folder.glob(".spica-gpx-*")), [])

    def test_host_export_rejects_excessive_record_count(self):
        self.write(pack(b"G1H:" + GPX_HEADER), pack(b"G1P:" + P1),
                   pack(b"G1F:" + GPX_FOOTER))
        before = self.journal.read_bytes()
        with patch.object(gpx, "MAX_JOURNAL_RECORDS", 2):
            status, _, error = self.run_cli()
        self.assertEqual(status, 2)
        self.assertIn("record limit", error)
        self.assertEqual(self.journal.read_bytes(), before)
        self.assertFalse(self.output.exists())

    def test_host_export_accepts_torn_header_at_exact_size_budget(self):
        self.write(pack(b"G1H:" + GPX_HEADER), pack(b"G1P:" + P1), b"SRL")
        before = self.journal.read_bytes()
        with patch.object(gpx, "MAX_JOURNAL_BYTES", len(before)):
            status, out, error = self.run_cli(recover=True)
        self.assertEqual((status, error), (0, ""))
        self.assertEqual(json.loads(out)["torn_tail_bytes"], 3)
        self.assert_xml(1)
        self.assertEqual(self.journal.read_bytes(), before)

    def test_host_export_rejects_even_one_byte_over_size_budget(self):
        self.write(pack(b"G1H:" + GPX_HEADER), pack(b"G1P:" + P1), b"SRL!")
        before = self.journal.read_bytes()
        with patch.object(gpx, "MAX_JOURNAL_BYTES", len(before) - 1):
            status, _, error = self.run_cli(recover=True)
        self.assertEqual(status, 2)
        self.assertIn("size limit", error)
        self.assertEqual(self.journal.read_bytes(), before)
        self.assertFalse(self.output.exists())

    def test_host_export_accepts_finished_log_below_limits(self):
        self.write(pack(b"G1H:" + GPX_HEADER), pack(b"G1P:" + P1),
                   pack(b"G1F:" + GPX_FOOTER))
        before = self.journal.read_bytes()
        status, out, error = self.run_cli()
        self.assertEqual((status, error), (0, ""))
        self.assertEqual(json.loads(out)["status"], "complete")
        self.assert_xml(1)
        self.assertEqual(self.journal.read_bytes(), before)

if __name__ == "__main__":
    unittest.main()
