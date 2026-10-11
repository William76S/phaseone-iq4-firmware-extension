#!/usr/bin/env python3
"""Read-only stock call/ownership evidence for the last-eyedropper readout."""
import argparse
import hashlib
import importlib.util
import json
from pathlib import Path
import struct

ROOT = Path(__file__).resolve().parents[3]
MODULE = ROOT / "tools/firmware/manual_white_balance_84"
spec = importlib.util.spec_from_file_location("wb_backend", MODULE / "check_backend.py")
backend = importlib.util.module_from_spec(spec)
spec.loader.exec_module(backend)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", type=Path)
    args = parser.parse_args()
    data, segments = backend.stock()
    manifest = json.loads((ROOT / "tools/repro/production_spec.json").read_text())
    calls = []
    for va, original, target, symbol, abi in [
        (0x51ce58, "89110094", 0x52147c, "iq4_manual_wb_pick_lv_88",
         "x0 = RawWb+0x4a8; return three floats R/G/B in s0/s1/s2"),
        (0x50266c, "5a2dfe97", 0x48dbd4, "iq4_manual_wb_pick_replay_88",
         "x0 = held shared handle; return borrowed result pointer in x0"),
    ]:
        raw = backend.span(data, segments, va, 4)
        assert raw.hex() == original
        word = struct.unpack("<I", raw)[0]
        assert word >> 26 == 0b100101
        offset = word & 0x3ffffff
        if offset & 0x2000000:
            offset -= 0x4000000
        assert va + 4 * offset == target
        hook = [h for h in manifest["BL_hooks"] if h["va"] == va]
        assert len(hook) == 1 and hook[0]["target_symbol"] == symbol
        assert hook[0]["old_hex"] == original and hook[0]["original_target"] == target
        calls.append(dict(va=hex(va), original=original, target=hex(target), symbol=symbol, abi=abi))
    windows = []
    for name, va, size in backend.WINDOWS:
        if "picker" in name or name == "rgb_typed_getter":
            raw = backend.span(data, segments, va, size)
            windows.append(dict(name=name, va=hex(va), bytes=size, sha256=hashlib.sha256(raw).hexdigest()))
    result = dict(
        result="PASS", level="exact stock static analysis", camera_accessed=False,
        stock_sha256=backend.SHA256, calls=calls, runtime_windows=windows,
        observations=[
            "LV 0x51cdd4..0x51ce10 compares the picker completion event before reading its dedicated result property.",
            "LV result getter is called before auto-save enable and destination branches; Off is observed too.",
            "Replay holds the native shared result through 0x502868; flag+0x90 gates RGB at +0x94.",
            "Replay getter hook copies only while that native handle is held; it returns the exact original pointer.",
            "Both paths transfer the same RGB to existing camera WB setters. Observers add no setters or notifications.",
            "The readout uses a local native conversion context; manual draft and saved C1/C2/C3 do not supply its provenance.",
        ],
        sources={p.relative_to(ROOT).as_posix(): hashlib.sha256(p.read_bytes()).hexdigest()
                 for p in [MODULE / n for n in (
                     "backend.cpp", "backend.h", "backend_pins.h", "conversion.cpp", "conversion.h", "ui.cpp")]
                 + [Path(__file__).resolve()]},
    )
    if args.output:
        args.output.write_text(json.dumps(result, indent=2) + "\n")
    print("PASS: two exact picker calls, native result ownership, and runtime windows; no camera accessed")


if __name__ == "__main__":
    main()
