#!/usr/bin/env python3
"""Check the Delay Capture backend against the exact original ELF, offline.

Usage: python3 check_original.py path/to/P1Linux_6.03.21.bin
No Capstone, private paths, camera session, or firmware mutation is involved.
"""
import hashlib
import json
from pathlib import Path
import re
import struct
import sys


def main():
    if len(sys.argv) != 2:
        raise SystemExit("usage: check_original.py ORIGINAL_P1LINUX_6.03.21")
    root = Path(__file__).resolve().parents[3]
    evidence = json.loads((root / "analysis/firmware/delay_capture_98/backend_native.json").read_text())
    stock = Path(sys.argv[1]).read_bytes()
    assert len(stock) == evidence["bytes"]
    assert hashlib.sha256(stock).hexdigest() == evidence["sha256"], "wrong original application"
    assert stock[:6] == b"\x7fELF\x02\x01" and struct.unpack_from("<H", stock, 18)[0] == 183
    phoff = struct.unpack_from("<Q", stock, 32)[0]
    entsize, count = struct.unpack_from("<HH", stock, 54)
    segments = []
    for i in range(count):
        kind, _, offset, va, _, size, _, _ = struct.unpack_from("<IIQQQQQQ", stock, phoff + i * entsize)
        if kind == 1:
            segments.append((va, offset, size))

    def read(va, size):
        for base, offset, length in segments:
            if base <= va and va + size <= base + length:
                return stock[offset + va - base:offset + va - base + size]
        raise AssertionError("unmapped address " + hex(va))

    def word(va):
        return struct.unpack("<I", read(va, 4))[0]

    def pointer(va):
        return struct.unpack("<Q", read(va, 8))[0]

    def call(va):
        instruction = word(va)
        assert instruction >> 26 == 0x25
        delta = instruction & 0x3ffffff
        if delta & 0x2000000:
            delta -= 0x4000000
        return va + 4 * delta

    windows = {}
    for window in evidence["windows"]:
        original = read(int(window["va"], 16), window["bytes"])
        assert original == bytes.fromhex(window["prebytes"]), window["name"]
        assert hashlib.sha256(original).hexdigest() == window["sha256"], window["name"]
        assert window["name"] not in windows
        windows[window["name"]] = window

    # Runtime guards must contain exactly the same pins as this stock receipt.
    header = Path(__file__).with_name("backend_pins.h").read_text()
    arrays = re.findall(r"delay98_backend_bytes_(\d+)\[\] = \{([^}]+)\}", header)
    entries = re.findall(r"\{(0x[0-9a-f]+),(\d+),delay98_backend_bytes_(\d+)\}", header)
    assert len(arrays) == len(entries) == len(evidence["runtime_pin_names"])
    for index, (name, array, entry) in enumerate(zip(evidence["runtime_pin_names"], arrays, entries)):
        window = windows[name]
        assert int(array[0]) == int(entry[2]) == index
        assert bytes(int(value, 16) for value in array[1].split(",")) == bytes.fromhex(window["prebytes"])
        assert int(entry[0], 16) == int(window["va"], 16) and int(entry[1]) == window["bytes"]

    # The UI adapter's raw setter is exactly this named UInt's notifying setter.
    assert read(0xbb1618, 29) == b"TechCamDelayedCaptureDelayMs\0"
    assert pointer(0x9f1c50 + 0x40) == 0x414b28
    assert pointer(0x9f1c50 + 0x48) == 0x4175a8
    assert word(0x565c18) == 0xf9400403  # adapter+8 is raw
    assert word(0x565c28) == 0x91012000  # raw vtable +48
    assert call(0x57f3c4) == 0x414a60
    assert call(0x417618) == 0x70f2f8  # native event publication, after value/lock operations
    assert word(0x4175f8) == 0xb900c001  # full uint32 value, no enum-index conversion
    assert [struct.unpack("<I", read(0xf526f0 + 24*i + 16, 4))[0] for i in range(6)] == [0, 1000, 2000, 3000, 4000, 8000]

    # The first tick is admitted only for ms>1000. Then decrement and rearm;
    # a later event at remaining<=1000 requests capture. Keep the stock <=1000
    # special path; this checker does not assert real exposure timing.
    assert call(0x8f7de4) == 0x414b28
    assert word(0x8f7df0) == 0xb905e001
    assert word(0x8f7dfc) == 0x710fa01f
    assert word(0x8f7e00) == 0x540000c9  # B.LS direct capture request
    assert call(0x8f7e10) == 0x715948
    assert word(0x8f7e3c) == 0xd63f0040
    assert word(0x8f8478) == 0x510fa001  # remaining -= 1000
    assert call(0x8f84b4) == 0x715948
    assert word(0x8f8524) == 0xd63f0040  # request capture at countdown completion
    assert word(0x8f852c) == 0x52800141  # distinct 10ms display-restore sentinel
    assert call(0x8f8558) == 0x715948

    # Existing countdown display follows the UInt value, not the six labels.
    assert word(0x563480) == 0xd2851c00  # Settings+28e0 TimeToCapture
    assert word(0x56348c) == 0xf900e801  # display holder+1d0
    assert call(0x5642ac) == 0x5659d0
    assert word(0x5659e4) == 0xf9004c01  # control+98 raw countdown source
    assert word(0x54a66c) == 0x91010000  # raw UInt getter
    assert [word(a) for a in (0x54a690, 0x54a694, 0x54a698, 0x54a69c, 0x54a6a0)] == [
        0x5289ba60, 0x72a20c40, 0x9ba07c20, 0xd360fc00, 0x53067c01]
    assert read(0xba6ee0, 4) == b"%ds\0"
    assert word(0x54a6b4) == 0xd2800141  # 10-byte output, enough for 30s
    assert call(0x54a6bc) == 0x409f30
    for ms in range(0, 30001, 1000):
        assert ((ms * 0x10624dd3) >> 38) == ms // 1000

    # Generic enum users return missing index/label rather than index -1 into
    # the six-row table. Replacement menu drawing supplies new numeric text.
    assert pointer(0xbb9f40 + 0x90) == 0x5a0f90
    assert pointer(0xbb9f40 + 0x120) == 0x5a17c0
    assert pointer(0xbb9f40 + 0xa8) == 0x5a1100
    assert pointer(0xbb9f40 + 0xb0) == 0x5a11f0
    assert word(0x5a17cc) == 0x12800000  # initial index -1
    assert word(0x5a1128) == 0x54000283  # text checks unsigned index<count
    assert word(0x5a1210) == 0x540002a3  # label checks unsigned index<count
    assert word(0x5a125c) == 0x12800000  # out-of-range label -1

    print(json.dumps({"level": "static", "camera_accessed": False, "hardware_acceptance": False,
        "original_sha256": evidence["sha256"], "verified_windows": len(windows),
        "runtime_pins": len(entries), "raw_property": "TechCamDelayedCaptureDelayMs",
        "native_unit": "uint32 milliseconds", "extension_seconds": [0, 30],
        "setter": "0x4175a8; native lock, full uint32 write, original observer notification",
        "timer_algorithm_changed": False, "real_exposure_delay_tested": False,
        "persistence": "original setting notification route; no disk/reboot ACK asserted"}, indent=2))


if __name__ == "__main__":
    main()
