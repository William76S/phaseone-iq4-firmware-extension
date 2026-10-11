#!/usr/bin/env python3
"""Test the fixed 7680x5760 corruption model without saving image pixels.

Usage: python3 tools/diagnostics/jpeg_cache_raster_model.py INPUT_JPEG \
           --output-dir PRIVATE_DIRECTORY

Requires Pillow and NumPy. Writes a path-redacted cache_raster_model.json using
exclusive creation. The source is read-only. No EXIF, images or arrays are saved.
This is a hypothesis test for the documented 14204x10652 source geometry, not a
repair tool or a detector for arbitrary JPEG corruption.
"""
from __future__ import annotations

import argparse
import hashlib
import json
from pathlib import Path

SCHEMA = "jpeg_cache_raster_model_v1"
QUADRANTS = ((0, 0, 0, 0, 7108), (3840, 0, 7102, 0, 7102),
             (0, 2880, 0, 5326, 7108), (3840, 2880, 7102, 5326, 7102))


def sample(value):
    """Same integer global-coordinate sampling rule as the 8K renderer."""
    return (value * 14204 + 3840) // 7680


def analyze_pixels(image):
    import numpy as np
    if image.shape != (5760, 7680, 3):
        raise ValueError("unsupported_dimensions")
    cache_pixels = 1600 * 1200
    total = np.zeros((cache_pixels, 3), np.float64)
    counts = np.zeros(cache_pixels, np.int16)
    records = []
    for quadrant, (gx, gy, ox, oy, width) in enumerate(QUADRANTS):
        # Native format 5: four bytes/pixel; 40-pixel border, 32-byte rows.
        stride = ((width + 80) * 4 + 31) // 32 * 32 // 4
        sx = sample(np.arange(gx, gx + 3840, dtype=np.int64)) - ox
        sy = sample(np.arange(gy, gy + 650, dtype=np.int64)) - oy
        address = (sy[:, None] + 40) * stride + 40 + sx[None, :]
        observed = image[gy:gy + 650, gx:gx + 3840]
        mean = observed.astype(np.float32).mean(axis=2)
        cached = address < cache_pixels
        last_y = int(np.flatnonzero(cached.any(axis=1))[-1])
        last_x = int(np.flatnonzero(cached[last_y])[-1])
        # Test the next boundary independently: 4B RGB + 1B mono, both 1600x1200.
        next_plane = address >= 2400000
        first_y = int(np.flatnonzero(next_plane.any(axis=1))[0])
        first_x = int(np.flatnonzero(next_plane[first_y])[0])
        clear = mean[:140] > 20
        ys = np.flatnonzero(clear.any(axis=1))
        clear_end = None if not len(ys) else [int(ys[-1]), int(np.flatnonzero(clear[ys[-1]])[-1])]
        noisy = mean[150:175] > 20
        ys = np.flatnonzero(noisy.any(axis=1))
        noise_start = None if not len(ys) else [int(ys[0] + 150), int(np.flatnonzero(noisy[ys[0]])[0])]
        # The top-left quadrant establishes values. Other quadrants test the
        # same addresses without changing width, alignment, padding or phase.
        indices = address[:123].ravel()
        colors = observed[:123].reshape(-1, 3).astype(np.float32)
        use = indices < cache_pixels
        indices, colors = indices[use], colors[use]
        known = counts[indices] > 0
        delta = np.abs(colors[known] - total[indices[known]] / counts[indices[known], None])
        records.append({
            "quadrant": quadrant, "derived_region_width": width,
            "stride_rgba_pixels": stride, "stride_bytes": stride * 4,
            "predicted_last_cache_pixel_yx": [last_y, last_x],
            "observed_last_clear_pixel_yx": clear_end,
            "predicted_first_next_plane_pixel_yx": [first_y, first_x],
            "observed_first_noisy_pixel_yx": noise_start,
            "held_out_identical_address_comparison": {
                "pixels": int(known.sum()),
                "mean_absolute_rgb_difference": round(float(delta.mean()), 6) if len(delta) else None,
                "median_absolute_channel_difference": float(np.median(delta)) if len(delta) else None}})
        np.add.at(total, indices, colors)
        np.add.at(counts, indices, 1)
    return {"parameters": {
                "assumed_raw_dimensions": [14204, 10652], "output_dimensions": [7680, 5760],
                "sample_formula": "floor((global_output_coordinate*14204+3840)/7680)-raw_tile_origin",
                "cache_dimensions": [1600, 1200], "cache_rgba_bytes": 7680000,
                "following_mono_bytes_hypothesis": 1920000, "format_bytes_per_pixel": 4,
                "padding_xy": [40, 40], "alignment_bytes": 32,
                "native_address_bias_bytes": 0, "observed_mean_rgb_threshold": 20},
            "cache_pixel_coverage_fraction": round(float((counts > 0).mean()), 6),
            "quadrants": records,
            "limitations": [
                "RAW dimensions are the explicit model assumption, not read from this JPEG",
                "a color threshold cannot identify the exact end of allocated memory",
                "JPEG ringing and chroma sampling can move measured color boundaries",
                "low repeated-address error supports this layout but does not identify the faulty native call",
                "observations contain only some small-cache pixels, not recoverable 8K detail"]}


def analyze(path):
    import numpy as np
    from PIL import Image, ImageFile
    digest = hashlib.sha256()
    with path.open("rb") as source:
        while chunk := source.read(1024 * 1024):
            digest.update(chunk)
        size = source.tell()
        source.seek(0)
        ImageFile.LOAD_TRUNCATED_IMAGES = False
        with Image.open(source) as image:
            if image.format != "JPEG" or image.size != (7680, 5760):
                raise ValueError("unsupported_dimensions_or_format")
            image.load()
            report = analyze_pixels(np.asarray(image.convert("RGB")))
    return {"schema": SCHEMA, "sha256": digest.hexdigest(), "bytes": size,
            "source_modified": False, **report}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("jpeg", type=Path)
    parser.add_argument("--output-dir", type=Path, required=True,
                        help="directory for the statistics JSON; no images are written")
    args = parser.parse_args()
    try:
        report = analyze(args.jpeg)
        target = args.output_dir / "cache_raster_model.json"
        if target.resolve() == args.jpeg.resolve():
            raise ValueError("source_output_collision")
        args.output_dir.mkdir(parents=True, exist_ok=True)
        # Never replace a pre-existing file or follow a report symlink.
        with target.open("x", encoding="utf-8") as output:
            json.dump(report, output, indent=2, ensure_ascii=True)
            output.write("\n")
    except ImportError:
        error = "requires_pillow_and_numpy"
    except FileExistsError:
        error = "output_exists"
    except MemoryError:
        error = "memory_limit"
    except (OSError, ValueError):
        error = "input_or_output_unavailable_or_unsupported"
    except Exception:
        error = "analysis_failed"
    else:
        print(json.dumps({"schema": SCHEMA, "status": "written", "images_written": 0}))
        return 0
    # Exception strings can contain private filenames; emit only fixed codes.
    print(json.dumps({"schema": SCHEMA, "error": error}))
    return 2


if __name__ == "__main__":
    raise SystemExit(main())
