import hashlib
import json
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

from PIL import Image

import jpeg_cache_raster_model as model


class CacheRasterModelTests(unittest.TestCase):
    def test_blank_image_does_not_invent_observed_edges_and_report_is_private(self):
        with tempfile.TemporaryDirectory(prefix="private-raster-") as temporary:
            root = Path(temporary)
            source = root / "PRIVATE_PHOTO_NAME.JPG"
            Image.new("RGB", (7680, 5760)).save(source, "JPEG")
            before = source.stat()
            original_hash = hashlib.sha256(source.read_bytes()).hexdigest()
            output = root / "private-output"
            command = [sys.executable, model.__file__, str(source), "--output-dir", str(output)]
            run = subprocess.run(command, text=True, capture_output=True)
            self.assertEqual(run.returncode, 0, run.stdout)
            report_text = (output / "cache_raster_model.json").read_text()
            report = json.loads(report_text)
            self.assertLess(len(report_text.encode()), 20 * 1024)
            self.assertNotIn(str(root), report_text + run.stdout + run.stderr)
            self.assertNotIn(source.name, report_text + run.stdout + run.stderr)
            self.assertEqual(report["sha256"], original_hash)
            self.assertEqual((source.stat().st_size, source.stat().st_mtime_ns), (before.st_size, before.st_mtime_ns))
            expected = [[159, 0], [159, 273], [158, 2717], [159, 0]]
            for quadrant, next_plane in zip(report["quadrants"], expected):
                self.assertEqual(quadrant["predicted_first_next_plane_pixel_yx"], next_plane)
                self.assertIsNone(quadrant["observed_first_noisy_pixel_yx"])
                self.assertIsNone(quadrant["observed_last_clear_pixel_yx"])
            self.assertEqual([p.name for p in output.iterdir()], ["cache_raster_model.json"])
            # Exclusive output creation prevents replacing reports or following
            # an existing report symlink into the source or any other file.
            second = subprocess.run(command, text=True, capture_output=True)
            self.assertEqual(second.returncode, 2)
            self.assertEqual(json.loads(second.stdout)["error"], "output_exists")
            self.assertEqual((output / "cache_raster_model.json").read_text(), report_text)

    def test_wrong_dimensions_fail_without_leaking_private_path(self):
        with tempfile.TemporaryDirectory(prefix="private-raster-") as temporary:
            source = Path(temporary) / "PRIVATE_PHOTO_NAME.JPG"
            Image.new("RGB", (32, 24)).save(source, "JPEG")
            output = Path(temporary) / "output"
            run = subprocess.run([sys.executable, model.__file__, str(source), "--output-dir", str(output)],
                                 text=True, capture_output=True)
            self.assertEqual(run.returncode, 2)
            self.assertNotIn(temporary, run.stdout + run.stderr)
            self.assertFalse(output.exists())


if __name__ == "__main__":
    unittest.main()
