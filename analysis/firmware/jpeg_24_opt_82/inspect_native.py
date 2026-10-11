#!/usr/bin/env python3
"""Read-only exact stock evidence for privately owned 24 MP packing.

Requires Capstone 5.x. No camera or executable input is changed. An output
record is written only when --output is explicitly supplied.
"""
from __future__ import annotations
import argparse
import hashlib
import json
from pathlib import Path
import struct
import capstone

ROOT = Path(__file__).resolve().parents[3]
STOCK = "analysis/firmware/extracted/P1Linux_6.03.21.bin"
SHA = "9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb"
WINDOWS = {
    "packed_rgb_call_arguments": (0x7B81FC, 0x7B8254),
    "packed_mono_call_arguments": (0x7B8254, 0x7B829C),
    "ordinary_leading_flags_disabled": (0x7B7B38, 0x7B7B7C),
    "native_region_and_row_stride": (0x9043C8, 0x90446C),
    "native_rgb_channel_order_and_packing": (0x7B982C, 0x7B9948),
    "native_mono_row_packing": (0x7B976C, 0x7B982C),
    "producer_descriptor_borrow_and_dispatch": (0x8E1938, 0x8E1970),
    "producer_reads_descriptor_after_render": (0x8E1B40, 0x8E1B7C),
    "consumer_leading_offset_selection": (0x7B80BC, 0x7B8128),
}
EXPECTED = {
    0x7B7B40: ("strb", "wzr, [sp, #0x61f]"),
    0x7B7B44: ("strb", "wzr, [sp, #0x61e]"),
    0x7B80BC: ("str", "wzr, [sp, #0x608]"),
    0x7B80CC: ("ldrb", "w0, [sp, #0x61f]"),
    0x7B80F4: ("ldrb", "w0, [sp, #0x61e]"),
    0x7B8208: ("bl", "#0x9043c8"),
    0x7B8210: ("ldrsw", "x0, [sp, #0x608]"),
    0x7B8214: ("add", "x19, x1, x0"),
    0x7B821C: ("ldr", "x20, [x0, #0x10]"),
    0x7B8224: ("ldr", "w21, [x0, #4]"),
    0x7B822C: ("ldr", "w22, [x0, #8]"),
    0x7B8234: ("bl", "#0x904468"),
    0x7B8238: ("mov", "w5, w0"),
    0x7B823C: ("mov", "w4, w22"),
    0x7B8240: ("mov", "w3, w21"),
    0x7B8244: ("mov", "x2, x20"),
    0x7B8248: ("mov", "x1, x19"),
    0x7B824C: ("ldr", "x0, [sp, #0x58]"),
    0x7B8250: ("bl", "#0x7b982c"),
    0x7B8258: ("bl", "#0x9043c8"),
    0x7B8264: ("ldr", "x19, [x0, #0x10]"),
    0x7B826C: ("ldr", "w20, [x0, #4]"),
    0x7B8274: ("ldr", "w21, [x0, #8]"),
    0x7B827C: ("bl", "#0x904468"),
    0x7B8280: ("mov", "w5, w0"),
    0x7B8284: ("mov", "w4, w21"),
    0x7B8288: ("mov", "w3, w20"),
    0x7B828C: ("mov", "x2, x19"),
    0x7B8290: ("mov", "x1, x22"),
    0x7B8294: ("ldr", "x0, [sp, #0x58]"),
    0x7B8298: ("bl", "#0x7b976c"),
    0x7B983C: ("str", "w3, [sp, #0x14]"),
    0x7B9840: ("str", "w4, [sp, #0x10]"),
    0x7B9850: ("ldr", "x0, [sp, #0x20]"),
    0x7B988C: ("add", "x0, x0, #1"),
    0x7B9890: ("str", "x0, [sp, #0x40]"),
    0x7B9898: ("add", "x1, x0, #1"),
    0x7B98A0: ("ldrb", "w0, [x0]"),
    0x7B98B8: ("strb", "w1, [x0]"),
    0x7B98C4: ("str", "x1, [sp, #0x40]"),
    0x7B98C8: ("ldrb", "w0, [x0]"),
    0x7B98E0: ("strb", "w1, [x0]"),
    0x7B98EC: ("str", "x1, [sp, #0x40]"),
    0x7B98F0: ("ldrb", "w0, [x0]"),
    0x7B9908: ("strb", "w1, [x0]"),
    0x7B991C: ("ldrsw", "x0, [sp, #0xc]"),
    0x7B9924: ("add", "x0, x1, x0"),
    0x7B9944: ("ret", ""),
    0x7B97D4: ("ldrb", "w0, [x0]"),
    0x7B97EC: ("strb", "w1, [x0]"),
    0x7B9800: ("ldrsw", "x0, [sp, #0xc]"),
    0x7B9808: ("add", "x0, x1, x0"),
    0x7B9828: ("ret", ""),
    0x9043CC: ("ldr", "w2, [x0, #0xc]"),
    0x9043E4: ("ldr", "w4, [x0, #0x10]"),
    0x9043EC: ("ldr", "w3, [x0, #0x24]"),
    0x9043F0: ("ldr", "x0, [x0, #0x28]"),
    0x9043F4: ("mul", "w1, w1, w4"),
    0x9043F8: ("madd", "w2, w2, w3, w1"),
    0x9043FC: ("add", "x0, x0, w2, sxtw"),
    0x904468: ("ldr", "w0, [x0, #0x24]"),
    0x8E1940: ("bl", "#0x4979d0"),
    0x8E1944: ("str", "x0, [sp, #0x188]"),
    0x8E196C: ("bl", "#0x40c8b4"),
    0x8E1B40: ("ldr", "x0, [sp, #0x188]"),
    0x8E1B44: ("ldr", "x1, [x0, #0x10]"),
    0x8E1B4C: ("ldr", "w0, [x0, #4]"),
    0x8E1B58: ("ldr", "w0, [x0, #8]"),
    0x8E1B78: ("bl", "#0x8e1d70"),
}

def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", type=Path)
    args = parser.parse_args()
    data = (ROOT / STOCK).read_bytes()
    if hashlib.sha256(data).hexdigest() != SHA:
        raise SystemExit("Stock input hash mismatch")
    decoder = capstone.Cs(capstone.CS_ARCH_ARM64, capstone.CS_MODE_LITTLE_ENDIAN)
    decoded = {}
    windows = []
    for name, (start, end) in WINDOWS.items():
        raw = data[start-0x400000:end-0x400000]
        ops = list(decoder.disasm(raw, start))
        if len(raw) != end-start or len(ops)*4 != end-start:
            raise SystemExit("Invalid finite native window: " + name)
        decoded.update({op.address: (op.mnemonic, op.op_str) for op in ops})
        windows.append({"name": name, "va": hex(start), "bytes": len(raw),
                        "sha256": hashlib.sha256(raw).hexdigest()})
    checks = []
    for va, expected in EXPECTED.items():
        actual = decoded.get(va)
        if actual != expected:
            raise SystemExit("Instruction mismatch at " + hex(va) + ": " + str(actual))
        checks.append({"va": hex(va), "mnemonic": expected[0], "operands": expected[1]})
    formats = struct.unpack_from("<19I", data, 0xDC4628-0x400000)
    if formats[4] != 4 or formats[11] != 1:
        raise SystemExit("Native format byte counts mismatch")
    hooks = [{"va": hex(va), "target": hex(target),
              "before": data[va-0x400000:va-0x400000+4].hex(),
              "abi": "void(uintptr_t thread, uintptr_t source, uintptr_t destination, uint32_t width, uint32_t height, uint32_t source_stride)"}
             for va, target in [(0x7B8250, 0x7B982C), (0x7B8298, 0x7B976C)]]
    report = {
        "result": "PASS", "layer": "static stock evidence", "camera_tested": False,
        "stock": STOCK, "stock_sha256": SHA,
        "instruction_checks": len(checks), "window_count": len(windows),
        "window_bytes": sum(w["bytes"] for w in windows),
        "windows": windows, "checks": checks, "hooks": hooks,
        "rgb": {"input_format": 5, "input_bytes_per_pixel": 4,
                "output_byte_offsets": [1, 2, 3], "destination_packed_bytes": 3},
        "mono": {"input_format": 12, "input_bytes_per_pixel": 1,
                 "destination_packed_bytes": 1},
        "region_contract": "base + Y*stride + X*bytes_per_pixel; remaining bytes exclude the region offset",
        "producer_contract": "The borrowed RGB descriptor address is saved before dispatch; pixels and dimensions are first read afterward at 8e1b40..8e1b58.",
        "limits": ["No device performance or image-quality claim.",
                   "Only an independently owned 24 MP consumer may use the optimized packer.",
                   "4K, replay, unknown requests and native RAW processing retain their original packers.",
                   "RGBA padding byte 0 is skipped exactly; no colour transform or quality change is made."]}
    if args.output:
        args.output.parent.mkdir(parents=True, exist_ok=True)
        args.output.write_text(json.dumps(report, indent=2)+"\n")
    print(json.dumps({k: report[k] for k in ("result", "instruction_checks", "window_count", "window_bytes", "camera_tested")}))

if __name__ == "__main__":
    main()
