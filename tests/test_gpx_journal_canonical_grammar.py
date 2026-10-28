#!/usr/bin/env python3
"""Keep host GPX export's G1P grammar aligned with the C semantic probe."""

import contextlib
import io
from pathlib import Path
import struct
import sys
import tempfile
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
from gpx_journal import GPX_FOOTER, GPX_HEADER, fnv1a, main  # noqa: E402

TIME = b"2026-10-25T11:00:00.000Z"


def packed(payload):
    return struct.pack("<4sHI", b"SRL1", len(payload), fnv1a(payload)) + payload


def point(lat=b"52.0000000", lon=b"21.0000000", ele=None):
    altitude = b"" if ele is None else b"<ele>" + ele + b"</ele>"
    return (b'<trkpt lat="' + lat + b'" lon="' + lon + b'">' + altitude +
            b"<time>" + TIME + b"</time></trkpt>\n")


class HostCanonicalGrammarTests(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory(prefix="spica-canonical-g1p-")
        self.addCleanup(tmp.cleanup)
        self.folder = Path(tmp.name)
        self.source = self.folder / "ride.srl"
        self.output = self.folder / "ride.gpx"

    def export(self, payload):
        if self.output.exists():
            self.output.unlink()  # Independent subcases, not a no-clobber test.
        original = (packed(b"G1H:" + GPX_HEADER) +
                    packed(b"G1P:" + payload) +
                    packed(b"G1F:" + GPX_FOOTER))
        self.source.write_bytes(original)
        with contextlib.redirect_stdout(io.StringIO()), contextlib.redirect_stderr(io.StringIO()):
            result = main([str(self.source), str(self.output)])
        self.assertEqual(self.source.read_bytes(), original, "journal must never be edited")
        self.assertEqual(list(self.folder.glob(".spica-gpx-*")), [], "no abandoned staging file")
        return result

    def test_reject_coordinate_leading_zeros_and_overlong_integer(self):
        # C probe's coordinate() accepts one to three digits, no leading
        # zeros (except the literal zero), and exactly seven fraction digits.
        for lat, lon in (
            (b"052.0000000", b"21.0000000"),
            (b"000.0000000", b"21.0000000"),
            (b"00052.0000000", b"21.0000000"),
            (b"52.0000000", b"021.0000000"),
            (b"52.0000000", b"00021.0000000"),
            (b"52.0000000", b"000.0000000"),
            (b"-00.0000000", b"21.0000000"),
        ):
            with self.subTest(lat=lat, lon=lon):
                self.assertEqual(self.export(point(lat, lon)), 2)
                self.assertFalse(self.output.exists())

    def test_reject_elevation_more_than_six_integer_digits(self):
        # The C probe's elevation() allows at most six decimal integer digits.
        for ele in (b"1234567.8", b"0000000.0", b"-1234567.8"):
            with self.subTest(ele=ele):
                self.assertEqual(self.export(point(ele=ele)), 2)
                self.assertFalse(self.output.exists())

    def test_reject_noncanonical_writer_values(self):
        # These three examples were once asserted as valid, but cannot be
        # emitted by the C writer and must now be refused by the host export.
        # Continue to reject new out-of-range/padded forms as well.
        for lat, lon, ele in (
            (b"0.0000000", b"-0.0000000", None),
            (b"-90.0000000", b"180.0000000", b"999999.9"),
            (b"90.0000000", b"-180.0000000", b"-000000.0"),
            (b"-0.0000000", b"0.0000000", None),
            (b"52.0000000", b"21.0000000", b"0103.7"),
            (b"52.0000000", b"21.0000000", b"100000.1"),
            (b"52.0000000", b"21.0000000", b"-10000.1"),
            (b"90.0000001", b"0.0000000", None),
            (b"0.0000000", b"-180.0000001", None),
        ):
            with self.subTest(lat=lat, lon=lon, ele=ele):
                self.assertEqual(self.export(point(lat, lon, ele)), 2)
                self.assertFalse(self.output.exists())

    def test_preserve_writer_canonical_boundaries(self):
        # Test the real writer's rounded endpoints, not just the older
        # permissive lexical grammar of the probe.
        for lat, lon, ele in (
            (b"0.0000000", b"0.0000000", None),
            (b"-0.0000001", b"0.0000000", None),
            (b"-90.0000000", b"180.0000000", b"100000.0"),
            (b"90.0000000", b"-180.0000000", b"-10000.0"),
            (b"52.0000000", b"21.0000000", b"-0.1"),
        ):
            with self.subTest(lat=lat, lon=lon, ele=ele):
                self.assertEqual(self.export(point(lat, lon, ele)), 0)
                self.assertIn(b"<trkpt", self.output.read_bytes())
                self.output.unlink()


if __name__ == "__main__":
    unittest.main()
