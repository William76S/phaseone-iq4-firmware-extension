#!/usr/bin/env python3
"""Read-only, exact-version audit of native IQ4 Kelvin/tint conversion.

No firmware execution, camera access, patching, or original table publication.
Run from the repository root with Python 3.12+; only the standard library is used.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import struct
from pathlib import Path

STOCK_SHA = "9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb"
STOCK_BYTES = 11874544
WINDOWS = (
    ("sensor_table_selector", 0x44D1E8, 0x144, "1f77e2353d39dd926577d2ea7f0633347d04d76c713300510732a9affc50d9d7"),
    ("processor_constructor", 0x7E1FE4, 0x78, "abb5edecc8dc306772336111b6285495543cbbe0fd3ad83b383d38edb80cb93f"),
    ("normalized_coordinates_to_kelvin_tint", 0x7E205C, 0x9D4, "b75268ece7fa6d5f7b19ee7a1cb058ce23b7d3d1d63425fa98920286e09180c5"),
    ("kelvin_tint_to_normalized_coordinates", 0x7E2A30, 0x33C, "9e80e85407ddd762697c8d7db3317bc765a764ca095e4cd15c99fa0e8d216f9f"),
    ("load_sensor_table", 0x7E2D6C, 0x258, "36cb8b0a88d42bd55bf16a547e9f21d9195af9fa7aa54a5d5673e295cc83aa87"),
    ("consumer_rgb_normalization", 0x7E2FF4, 0x90, "2c26ae93d6d04a70d23ffd1782bd6d468e58816c33753ae07227f018f29916d7"),
    ("consumer_conversion_to_rgb", 0x7E3260, 0xC4, "10fa2242b4f9ffcb4fa87bca0563a4d8d93c0a60b80e4176a97e0fa8ffcabbe8"),
    ("table_loader_consumer_a", 0x7E4B58, 0x50, "9a89f9f0b402b7569949654b7e18b506590fdda2df9d537a7b10b73e332feeaa"),
    ("table_loader_consumer_b", 0x7E5C08, 0x50, "a704bc475bc9ade3424d4900d542e03c4d240c5f29aecd1737129f6fae0525d2"),
    ("processor_allocation", 0x41E0D0, 0x60, "fa72589be86d5bf8992e0455100256828aaf3f53ead0f159145b8f42184f077b"),
)
CALLS = (
    (0x41E108, 0x7E1FE4),
    (0x7E2DB8, 0x44D1E8),
    (0x7E30AC, 0x7E205C),
    (0x7E3280, 0x7E2A30),
    (0x7E4B8C, 0x7E2D6C),
    (0x7E5C3C, 0x7E2D6C),
    (0x7E714C, 0x7E205C),
    (0x7E71C4, 0x7E2A30),
)
TABLES = (
    ("sensor_enum_0x19", 0xF43D58, 6),
    ("sensor_enum_0x1b_or_fallback", 0xF43DB8, 6),
    ("sensor_enum_0x1c", 0xF43E18, 6),
    ("sensor_enum_0x1e_0x1f", 0xF43E78, 8),
    ("sensor_enum_0x1d_0x20_0x21", 0xF43CB8, 10),
)


def audit(root: Path) -> dict:
    relative = "analysis/firmware/extracted/P1Linux_6.03.21.bin"
    data = (root / relative).read_bytes()
    digest = hashlib.sha256(data).hexdigest()
    assert len(data) == STOCK_BYTES and digest == STOCK_SHA, "original User identity mismatch"
    assert data[:7] == b"\x7fELF\x02\x01\x01", "ELF64 little-endian required"
    phoff = struct.unpack_from("<Q", data, 32)[0]
    phsize, phnum = struct.unpack_from("<HH", data, 54)
    assert phsize == 56
    headers = [struct.unpack_from("<IIQQQQQQ", data, phoff + i * phsize) for i in range(phnum)]

    def span(va: int, size: int) -> bytes:
        offsets = [p[2] + va - p[3] for p in headers if p[0] == 1 and p[3] <= va and va + size <= p[3] + p[5]]
        assert len(offsets) == 1, "unmapped or ambiguous VA"
        return data[offsets[0]:offsets[0] + size]

    windows = []
    for label, va, size, expected in WINDOWS:
        got = hashlib.sha256(span(va, size)).hexdigest()
        assert got == expected, (label, "instruction window mismatch")
        windows.append({"role": label, "va": hex(va), "bytes": size, "sha256": got})
    calls = []
    for va, expected in CALLS:
        word = struct.unpack("<I", span(va, 4))[0]
        assert word >> 26 == 0x25, "expected AArch64 BL"
        immediate = word & 0x3FFFFFF
        if immediate & 0x2000000:
            immediate -= 0x4000000
        assert va + immediate * 4 == expected, "native call target mismatch"
        calls.append({"va": hex(va), "target": hex(expected)})
    tables = []
    for label, va, count in TABLES:
        # Native record layout: three float WB components, uint32 Kelvin.
        kelvin = [struct.unpack("<fffI", span(va + 16 * i, 16))[3] for i in range(count)]
        assert all(a < b for a, b in zip(kelvin, kelvin[1:])), "Kelvin nodes not strictly ascending"
        tables.append({"selector": label, "va": hex(va), "records": count,
                       "record_bytes": 16, "first_kelvin": kelvin[0], "last_kelvin": kelvin[-1]})
    return {
        "schema": "iq4_native_manual_white_balance_conversion_static_v1",
        "result": "PASS", "host_only": True, "target_executed": False, "camera_tested": False,
        "input": {"path": relative, "bytes": len(data), "sha256": digest},
        "method": "Exact stock identity, finite instruction-window SHA pins, decoded native BL targets, native table node order; semantic conclusions are static disassembly review.",
        "windows": windows, "calls": calls, "tables": tables,
        "conclusions": {
            "native_bidirectional_kelvin_tint_conversion_present": True,
            "coordinates": "The reviewed consumer forms R/(R+G+B) and B/(R+G+B), then recovers the third component as 1-X-Y; do not interpret these coordinates as CIE xy.",
            "table_source": "Sensor-enum-selected arrays embedded in original User; 0x44d1e8 receives the existing sensor helper/context. No EEPROM access or calibration writes are performed by this audit.",
            "context": "0x7e1fe4 initializes a 0x160-byte processor, stores the sensor helper at +0x158, initializes +0x13c/+0x140/+0x144 to 1, and sets cached sensor enum +0x150 to -1.",
            "table_loading": "0x7e2d6c uses 0x44d1e8, limits the native count at +0x48 to 20, applies existing factors +0x13c and +0x140 to table components, normalizes and caps component gains at 8, then stores coordinate/Kelvin nodes at +0x4c, stride 12.",
            "forward_conversion_abi_observed": "0x7e2a30: x0=initialized processor with loaded nonempty sensor table; w1=integer Kelvin; s0=float tint displacement; x2/x3=optional float output pointers; w0=boolean success. This is an observed function ABI, not a verified public camera property setter.",
            "inverse_conversion_abi_observed": "0x7e205c: x0=initialized processor with loaded nonempty sensor table; s0/s1=normalized coordinates; x1=int Kelvin output pointer; x2=float tint output pointer; w0=boolean success.",
            "numeric_limits": "Forward conversion rejects Kelvin outside the active table endpoints and output coordinates outside the normalized simplex. Table endpoints are evidence of table support, not an approved user-facing range; tint is an internal float displacement, not a confirmed Nikon/Capture One UI scale.",
            "remaining_work": "Find and validate the native capture WB property/UI setter, mode selection, synchronization, persistence, metadata and JPEG/LV consumers. This audit does not demonstrate a new camera feature or hardware acceptance."
        }
    }


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root", type=Path, default=Path(__file__).resolve().parents[3])
    parser.add_argument("--output", type=Path)
    args = parser.parse_args()
    result = audit(args.root.resolve())
    text = json.dumps(result, ensure_ascii=False, indent=2) + "\n"
    if args.output:
        args.output.write_text(text)
    else:
        print(text, end="")


if __name__ == "__main__":
    main()
