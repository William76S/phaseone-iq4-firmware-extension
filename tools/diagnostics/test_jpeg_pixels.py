import hashlib
import io
import json
import struct
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

from PIL import Image, ImageDraw

import jpeg_pixels


def jpeg(size=(256, 192), color=(30, 80, 140)):
    image = Image.new("RGB", size, color)
    out = io.BytesIO()
    image.save(out, format="JPEG", quality=95, subsampling=0)
    return out.getvalue()


def with_preview(main, preview, private=b"PRIVATE_SERIAL_GPS_DESCRIPTION\0"):
    # TIFF IFD0: orientation + text; IFD1: JPEG offset + length. Only the
    # orientation and preview are allowed to survive into the report.
    pack = lambda fmt, *values: struct.pack("<" + fmt, *values)
    thumb_start = 68
    tiff = b"II" + pack("HI", 42, 8)
    tiff += pack("H", 2)
    tiff += pack("HHI", 0x112, 3, 1) + pack("H", 6) + b"\0\0"
    tiff += pack("HHII", 0x10E, 2, len(private), thumb_start + len(preview))
    tiff += pack("I", 38)
    tiff += pack("H", 2) + pack("HHII", 0x201, 4, 1, thumb_start)
    tiff += pack("HHII", 0x202, 4, 1, len(preview)) + pack("I", 0)
    payload = b"Exif\0\0" + tiff + preview + private
    return main[:2] + b"\xff\xe1" + struct.pack(">H", len(payload) + 2) + payload + main[2:]


class JpegPixelsTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory(prefix="private-local-jpeg-")
        self.path = Path(self.temp.name) / "private-name.JPG"

    def tearDown(self):
        self.temp.cleanup()

    def report(self, data):
        self.path.write_bytes(data)
        before = self.path.stat()
        report = jpeg_pixels.diagnose(self.path)
        after = self.path.stat()
        self.assertEqual((before.st_size, before.st_mtime_ns), (after.st_size, after.st_mtime_ns))
        self.assertEqual(hashlib.sha256(data).hexdigest(), report["sha256"])
        text = json.dumps(report)
        self.assertLess(len(text.encode()), jpeg_pixels.MAX_REPORT)
        for private in (str(self.path), self.path.name, "PRIVATE_SERIAL_GPS_DESCRIPTION"):
            self.assertNotIn(private, text)
        return report

    def test_main_preview_orientation_and_privacy(self):
        report = self.report(with_preview(jpeg(), jpeg((32, 24))))
        self.assertEqual((report["sof"]["width"], report["sof"]["height"]), (256, 192))
        self.assertEqual(report["exif_orientation"], 6)
        self.assertFalse(report["main"]["pixels"]["orientation_applied"])
        self.assertEqual(report["main"]["status"], "ok")
        self.assertEqual(len(report["embedded_previews"]), 1)
        preview = report["embedded_previews"][0]
        self.assertEqual((preview["decode"]["width"], preview["decode"]["height"]), (32, 24))
        self.assertTrue(preview["eoi_found"])

    def test_bad_main_does_not_hide_good_preview(self):
        data = with_preview(jpeg(), jpeg((32, 24)))
        report = self.report(data[:-90])
        self.assertEqual(report["main"]["status"], "failed")
        self.assertEqual(report["embedded_previews"][0]["decode"]["status"], "ok")
        self.assertFalse(report["eoi_found"])

    def test_bad_preview_does_not_mark_main_broken(self):
        report = self.report(with_preview(jpeg(), jpeg((32, 24))[:-30]))
        self.assertEqual(report["main"]["status"], "ok")
        self.assertEqual(report["embedded_previews"][0]["decode"]["status"], "failed")
        self.assertFalse(report["embedded_previews"][0]["eoi_found"])

    def test_repeated_strips_and_black_background(self):
        image = Image.new("RGB", (256, 192))
        draw = ImageDraw.Draw(image)
        for y in (0, 96):
            draw.rectangle((0, y, 127, y + 15), fill=(240, 30, 20))
            draw.rectangle((128, y, 255, y + 15), fill=(20, 180, 40))
        out = io.BytesIO()
        image.save(out, format="JPEG", quality=95, subsampling=0)
        pixels = self.report(out.getvalue())["main"]["pixels"]
        self.assertGreater(pixels["black_fraction"], .8)
        self.assertEqual(len(pixels["row_bands"]), 32)
        self.assertLess(pixels["top_bottom_halves"]["active_mean_absolute_rgb_difference"], 1)
        self.assertGreater(pixels["top_bottom_halves"]["active_near_equal_fraction"], .99)
        self.assertGreater(pixels["left_right_halves"]["active_mean_absolute_rgb_difference"], 50)
        black = self.report(jpeg(color=(0, 0, 0)))["main"]["pixels"]
        self.assertIsNone(black["top_bottom_halves"]["active_near_equal_fraction"])

    def test_cli_sanitizes_missing_file_and_empty_input(self):
        script = Path(jpeg_pixels.__file__)
        result = subprocess.run([sys.executable, str(script), str(self.path)], text=True, capture_output=True)
        self.assertEqual(result.returncode, 2)
        self.assertNotIn(str(self.path), result.stdout + result.stderr)
        self.assertEqual(json.loads(result.stdout)["error"], "input_unreadable")
        report = self.report(b"")
        self.assertEqual(report["main"]["status"], "not_jpeg")


if __name__ == "__main__":
    unittest.main()
