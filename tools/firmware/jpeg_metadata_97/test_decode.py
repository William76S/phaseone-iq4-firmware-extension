#!/usr/bin/env python3
"""Independent Pillow decoder/Exif check using generated pixels, never a card."""
import ctypes
from datetime import datetime, timezone
from io import BytesIO
from pathlib import Path
import subprocess
import tempfile
from PIL import Image

def main():
    with tempfile.TemporaryDirectory(prefix="iq4-metadata97-") as temporary:
        library = Path(temporary) / "metadata.so"
        subprocess.run(["cc", "-std=c11", "-shared", "-fPIC", "-Wall", "-Wextra",
                        "-Werror", str(Path(__file__).with_name("metadata.c")),
                        "-o", str(library)], check=True)
        call = ctypes.CDLL(str(library)).iq4_jpeg_metadata_add_97
        call.argtypes = [ctypes.POINTER(ctypes.c_uint8)] + [ctypes.c_uint32] * 5
        call.restype = ctypes.c_uint32
        count = 0
        for mode, width, height in [("RGB", 3840, 2880), ("RGB", 5660, 4245),
                                    ("L", 4245, 5660), ("RGB", 17, 9)]:
            original = BytesIO()
            Image.new(mode, (width, height), 107 if mode == "L" else (17, 81, 193)).save(
                original, format="JPEG", quality=95)
            source = original.getvalue()
            pixels = Image.open(BytesIO(source)).tobytes()
            for seconds in [1, 951827696, 4107542400, 0xffffffff]:
                buffer = (ctypes.c_uint8 * (len(source) + 384))()
                buffer[:len(source)] = source
                size = call(buffer, len(source), len(buffer), seconds, width, height)
                assert size > len(source)
                output = bytes(buffer[:size])
                image = Image.open(BytesIO(output))
                assert image.size == (width, height) and image.tobytes() == pixels
                exif = image.getexif()
                expected = datetime.fromtimestamp(seconds, timezone.utc).strftime("%Y:%m:%d %H:%M:%S")
                assert exif[0x010f] == "Phase One" and exif[0x0112] == 1
                assert exif[0x0132] == expected
                detail = exif.get_ifd(0x8769)
                assert detail[0x9003] == detail[0x9004] == expected
                assert (detail[0xa002], detail[0xa003]) == (width, height)
                assert call(buffer, size, len(buffer), seconds, width, height) == size
                assert bytes(buffer[:size]) == output
                count += 1
        print(f"PASS {count} generated JPEGs: independent Exif date/dimensions parsing, "
              "identical decoded pixels and idempotent existing-Exif preservation; no private files")


if __name__ == "__main__":
    main()
