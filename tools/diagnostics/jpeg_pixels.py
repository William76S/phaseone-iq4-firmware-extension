#!/usr/bin/env python3
"""Read-only JPEG diagnosis. Prints <=20 KiB of JSON without paths or EXIF text.

Usage: python3 tools/diagnostics/jpeg_pixels.py /local/image.JPG > report.json
Requires Pillow and NumPy. Decodes the main image strictly; statistics sample
stored pixels (EXIF orientation is reported, never applied). No images are saved.
"""
from __future__ import annotations

import argparse
import hashlib
import io
import json
import mmap
import struct
import warnings
from pathlib import Path

MAX_REPORT = 20 * 1024
MAX_PIXELS = 100_000_000
MAX_PREVIEW_BYTES = 32 * 1024 * 1024
SOF = {0xC0: "baseline", 0xC1: "extended_sequential", 0xC2: "progressive",
       0xC3: "lossless", 0xC5: "differential_sequential", 0xC6: "differential_progressive",
       0xC7: "differential_lossless", 0xC9: "arithmetic_sequential", 0xCA: "arithmetic_progressive",
       0xCB: "arithmetic_lossless", 0xCD: "differential_arithmetic_sequential",
       0xCE: "differential_arithmetic_progressive", 0xCF: "differential_arithmetic_lossless"}


def exif_fields(payload: bytes):
    """Only retain orientation and IFD JPEG offsets, never any identifying tags."""
    if not payload.startswith(b"Exif\0\0"):
        return None, []
    t = payload[6:]
    if len(t) < 8 or t[:2] not in (b"II", b"MM"):
        return None, []
    endian = "<" if t[:2] == b"II" else ">"
    def u16(p): return struct.unpack_from(endian + "H", t, p)[0]
    def u32(p): return struct.unpack_from(endian + "I", t, p)[0]
    try:
        if u16(2) != 42:
            return None, []
        pos, orientation, previews, seen = u32(4), None, [], set()
        for level in range(8):
            if not pos or pos in seen or pos + 2 > len(t):
                break
            seen.add(pos)
            count = u16(pos)
            if count > 256 or pos + 2 + count * 12 + 4 > len(t):
                break
            offset = length = None
            for i in range(count):
                p = pos + 2 + i * 12
                tag, kind, n = u16(p), u16(p + 2), u32(p + 4)
                if tag == 0x112 and kind == 3 and n == 1 and level == 0:
                    orientation = u16(p + 8)
                elif tag == 0x201 and kind == 4 and n == 1:
                    offset = u32(p + 8)
                elif tag == 0x202 and kind == 4 and n == 1:
                    length = u32(p + 8)
            if offset is not None and length is not None:
                previews.append((6 + offset, length))
            pos = u32(pos + 2 + count * 12)
        return orientation, previews
    except (struct.error, OverflowError):
        return None, []


def inspect_jpeg(data, start=0, limit=None):
    """Parse marker structure, including stuffed entropy bytes, without decode."""
    end = len(data) if limit is None else min(len(data), limit)
    info = {"sof": None, "orientation": None, "complete": False}
    previews = []
    if start + 2 > end or data[start:start + 2] != b"\xff\xd8":
        return info, previews, None
    p = start + 2
    for _ in range(10000):
        if p >= end or data[p] != 0xFF:
            break
        marker_start = p
        while p < end and data[p] == 0xFF:
            p += 1
        if p >= end:
            break
        marker = data[p]
        p += 1
        if marker == 0xD9:
            info["complete"] = True
            return info, previews, p
        if marker == 0x01 or 0xD0 <= marker <= 0xD7:
            continue
        if marker in (0, 0xD8) or p + 2 > end:
            break
        length = int.from_bytes(data[p:p + 2], "big")
        if length < 2 or p + length > end:
            break
        body = p + 2
        if marker in SOF and length >= 8:
            info["sof"] = {"width": int.from_bytes(data[body + 3:body + 5], "big"),
                           "height": int.from_bytes(data[body + 1:body + 3], "big"),
                           "precision": data[body], "components": data[body + 5],
                           "encoding": SOF[marker]}
        elif marker == 0xE1:
            orientation, offsets = exif_fields(data[body:p + length])
            if orientation is not None:
                info["orientation"] = orientation
            previews += [(body + off, size) for off, size in offsets]
        p += length
        if marker == 0xDA:
            while p < end:
                p = data.find(b"\xff", p, end)
                if p < 0 or p + 1 >= end:
                    return info, previews, None
                if data[p + 1] == 0 or 0xD0 <= data[p + 1] <= 0xD7:
                    p += 2
                else:
                    break
        if p <= marker_start:
            break
    return info, previews, None


def pixel_stats(image):
    import numpy as np
    from PIL import Image
    width, height = image.size
    sw, sh = min(width, 512), min(height, 2048)
    rgb = image.convert("RGB")
    sample = np.asarray(rgb.resize((sw, sh), Image.Resampling.NEAREST))
    black = sample.max(axis=2) <= 8
    mean = sample.mean(axis=2)
    bands = []
    for i in range(min(32, sh)):
        a, b = i * sh // min(32, sh), (i + 1) * sh // min(32, sh)
        bands.append({"y0": a * height // sh, "y1": b * height // sh,
                      "black_fraction": round(float(black[a:b].mean()), 6),
                      "mean_rgb_level": round(float(mean[a:b].mean()), 3)})
    def halves(axis):
        n = sample.shape[axis] // 2
        if not n:
            return None
        first = np.take(sample, range(n), axis=axis).astype(np.int16)
        last = np.take(sample, range(sample.shape[axis] - n, sample.shape[axis]), axis=axis).astype(np.int16)
        delta = np.abs(first - last).mean(axis=2)
        # Black backgrounds alone must not look like evidence of repeated content.
        active = (first.max(axis=2) > 8) | (last.max(axis=2) > 8)
        return {"mean_absolute_rgb_difference": round(float(delta.mean()), 3),
                "active_fraction": round(float(active.mean()), 6),
                "active_mean_absolute_rgb_difference": round(float(delta[active].mean()), 3) if active.any() else None,
                "active_near_equal_fraction": round(float((delta[active] <= 3).mean()), 6) if active.any() else None}
    return {"sample_width": sw, "sample_height": sh, "orientation_applied": False,
            "black_threshold_max_rgb": 8, "black_fraction": round(float(black.mean()), 6),
            "row_bands": bands, "top_bottom_halves": halves(0), "left_right_halves": halves(1)}


def decode(source, statistics=False):
    from PIL import Image, ImageFile
    ImageFile.LOAD_TRUNCATED_IMAGES = False
    with warnings.catch_warnings():
        warnings.simplefilter("ignore", Image.DecompressionBombWarning)
        try:
            with Image.open(source) as image:
                if image.format != "JPEG":
                    return {"status": "not_jpeg"}
                if image.width * image.height > MAX_PIXELS:
                    return {"status": "not_attempted_pixel_limit"}
                image.load()
                result = {"status": "ok", "width": image.width, "height": image.height}
                if statistics:
                    result["pixels"] = pixel_stats(image)
                return result
        except Image.DecompressionBombError:
            return {"status": "not_attempted_pixel_limit"}
        except MemoryError:
            return {"status": "not_attempted_memory_limit"}
        except Exception:
            # Decoder exception text can include a path or embedded metadata.
            return {"status": "failed"}


def diagnose(path):
    import PIL
    import numpy
    report = {"schema": "jpeg_pixels_v1", "source_modified": False,
              "decoder": {"pillow": PIL.__version__, "numpy": numpy.__version__},
              "limitations": ["pixel statistics are nearest-neighbor samples of stored orientation",
                              "similar black backgrounds do not prove duplicate content",
                              "successful decode does not prove correct photographed content"]}
    with path.open("rb") as source:
        digest = hashlib.sha256()
        while chunk := source.read(1024 * 1024):
            digest.update(chunk)
        size = source.tell()
        report.update(sha256=digest.hexdigest(), bytes=size)
        if not size:
            report.update(main={"status": "not_jpeg"}, embedded_previews=[])
            return report
        with mmap.mmap(source.fileno(), 0, access=mmap.ACCESS_READ) as data:
            info, declared, _ = inspect_jpeg(data)
            report.update(sof=info["sof"], exif_orientation=info["orientation"], eoi_found=info["complete"])
            source.seek(0)
            report["main"] = decode(source, statistics=True)
            candidates = {off: (length, "exif_ifd") for off, length in declared if 0 < off < size}
            pos, attempts = 2, 0
            while attempts < 64:
                pos = data.find(b"\xff\xd8\xff", pos)
                if pos < 0:
                    break
                candidates.setdefault(pos, (None, "embedded_marker"))
                pos += 3
                attempts += 1
            previews = []
            for off, (length, kind) in sorted(candidates.items()):
                end = size if length is None else min(size, off + length)
                pinfo, _, jpeg_end = inspect_jpeg(data, off, end)
                if pinfo["sof"] is None and kind != "exif_ifd":
                    continue
                item = {"source": kind, "sof": pinfo["sof"], "eoi_found": pinfo["complete"]}
                last = jpeg_end or end
                item["bytes"] = last - off
                if last - off > MAX_PREVIEW_BYTES:
                    item["decode"] = {"status": "not_attempted_byte_limit"}
                else:
                    item["decode"] = decode(io.BytesIO(data[off:last]))
                previews.append(item)
                if len(previews) == 8:
                    break
            report["embedded_previews"] = previews
            report["preview_scan_limited"] = attempts == 64 or len(candidates) > 8
    return report


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("jpeg", type=Path, help="local JPEG to open read-only; path is omitted from the report")
    args = parser.parse_args()
    try:
        report = diagnose(args.jpeg)
    except ImportError:
        report = {"schema": "jpeg_pixels_v1", "error": "requires_pillow_and_numpy"}
    except (OSError, ValueError):
        report = {"schema": "jpeg_pixels_v1", "error": "input_unreadable"}
    rendered = json.dumps(report, indent=2, ensure_ascii=True) + "\n"
    if len(rendered.encode()) > MAX_REPORT:
        report.get("main", {}).get("pixels", {}).pop("row_bands", None)
        report["report_trimmed"] = True
        rendered = json.dumps(report, indent=2, ensure_ascii=True) + "\n"
    print(rendered, end="")
    return 2 if "error" in report else 0


if __name__ == "__main__":
    raise SystemExit(main())
