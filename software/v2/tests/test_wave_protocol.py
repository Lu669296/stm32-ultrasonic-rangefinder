import csv
from io import BytesIO
from pathlib import Path
import struct
import sys
import tempfile
import unittest
from xml.etree import ElementTree
import zlib

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "Host"))

from v2_wave import decode_frame, read_frame, write_csv, write_svg


def fixture(samples=(2048, 4095, 0), *, version=1, payload_bytes=None):
    payload = struct.pack(f"<{len(samples)}H", *samples)
    header = struct.pack(
        "<4sBBBBIIihHHHBBH",
        b"U2WF", version, 32, 2, 3, 27, 200_000, -7500, -1234,
        6051, 6038, len(samples), 1, 0,
        len(payload) if payload_bytes is None else payload_bytes,
    )
    data = header + payload
    return data + struct.pack("<I", zlib.crc32(data))


class FragmentedStream(BytesIO):
    def read(self, size=-1):
        return super().read(min(size, 3))


class WaveProtocolTest(unittest.TestCase):
    def test_little_endian_and_signed_metadata(self):
        frame = decode_frame(fixture())
        self.assertEqual(frame.mode, 2)
        self.assertEqual(frame.range_status, 3)
        self.assertEqual(frame.sequence, 27)
        self.assertEqual(frame.temperature_centi, -1234)
        self.assertTrue(frame.temperature_valid)
        self.assertEqual(frame.raw_capture_us, 6051)
        self.assertEqual(frame.tof_us, 6038)
        self.assertEqual(frame.samples, (2048, 4095, 0))
        self.assertEqual([frame.time_us(i) for i in range(3)], [-7.5, -2.5, 2.5])

    def test_stream_resynchronizes_and_handles_short_reads(self):
        stream = FragmentedStream(b"boot\nU2WU" + fixture())
        self.assertEqual(read_frame(stream, timeout_s=0.25).samples, (2048, 4095, 0))

    def test_stream_timeout_is_bounded(self):
        with self.assertRaises(TimeoutError):
            read_frame(BytesIO(fixture()[:-3]), timeout_s=0.02)

    def test_zero_and_maximum_samples(self):
        self.assertEqual(decode_frame(fixture(())).samples, ())
        full = decode_frame(fixture(tuple(range(4096))))
        self.assertEqual(len(full.samples), 4096)
        self.assertEqual(full.samples[-1], 4095)

    def test_reject_sample_corruption_and_truncation(self):
        packet = bytearray(fixture())
        packet[-6] ^= 1
        with self.assertRaisesRegex(ValueError, "CRC"):
            decode_frame(bytes(packet))
        with self.assertRaisesRegex(ValueError, "length"):
            decode_frame(fixture()[:-1])

    def test_reject_malformed_header_and_sample(self):
        with self.assertRaisesRegex(ValueError, "version"):
            decode_frame(fixture(version=2))
        with self.assertRaisesRegex(ValueError, "payload"):
            decode_frame(fixture(payload_bytes=9))
        with self.assertRaisesRegex(ValueError, "12-bit"):
            decode_frame(fixture((4096,)))
        with self.assertRaisesRegex(ValueError, "sample count"):
            decode_frame(fixture((0,) * 4097))

    def test_csv_and_svg_use_trigger_relative_time(self):
        frame = decode_frame(fixture())
        with tempfile.TemporaryDirectory(dir=Path(__file__).resolve().parent) as folder:
            csv_path = Path(folder) / "frame.csv"
            svg_path = Path(folder) / "frame.svg"
            write_csv(frame, csv_path)
            write_svg(frame, svg_path)
            with csv_path.open(newline="", encoding="utf-8") as file:
                rows = list(csv.DictReader(file))
            self.assertEqual(float(rows[0]["time_us"]), -7.5)
            self.assertEqual(int(rows[1]["adc_code"]), 4095)
            svg = ElementTree.parse(svg_path)
            self.assertTrue(svg.findall(".//{http://www.w3.org/2000/svg}polyline"))
            self.assertIn("PA8", svg_path.read_text(encoding="utf-8"))


if __name__ == "__main__":
    unittest.main()
