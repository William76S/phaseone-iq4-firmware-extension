#!/usr/bin/env python3
"""Read-only, hash-bound evidence for the stock low-scale JPEG render branch.

Requires Capstone 5.x. No camera, executable firmware change or build is made.
Only an explicitly requested --output file is written.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import math
from pathlib import Path
import struct

import capstone

ROOT = Path(__file__).resolve().parents[3]
STOCK = "analysis/firmware/extracted/P1Linux_6.03.21.bin"
STOCK_HASH = "9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb"

WINDOWS = {
    "ordinary_request_flags": (0x7B7B38, 0x7B7B7C),
    "inverse_scale_margin_and_settings": (0x7B7D48, 0x7B7E18),
    "ordinary_settings_auxiliary_disabled": (0x7B7E78, 0x7B7E88),
    "native_input_scale_boundary": (0x963DD0, 0x963E5C),
    "native_scale_dispatch_and_auxiliary": (0x963E68, 0x963EAC),
    "direct_processor_call": (0x96483C, 0x96486C),
    "low_scale_stage_selection": (0x917014, 0x917070),
    "low_scale_stage_output_geometry": (0x917188, 0x917200),
    "processor_output_and_auxiliary_allocation": (0x919DF4, 0x919EF8),
    "processor_multistage_capacity": (0x91AE6C, 0x91AF10),
    "consumer_renderer_return_ignored": (0x7B7ED0, 0x7B7EE8),
    "consumer_output_size_and_stride": (0x7B7F50, 0x7B80BC),
    "consumer_completion_result_and_publish": (0x7B82C4, 0x7B830C),
    "consumer_early_failure_publish": (0x7B78B0, 0x7B78CC),
    "render_arena_partition": (0x9621E4, 0x962204),
}

EXPECTED = {
    0x7B7B40: ("strb", "wzr, [sp, #0x61f]"),
    0x7B7B44: ("strb", "wzr, [sp, #0x61e]"),
    0x7B7B48: ("mov", "w0, #6"),
    0x7B7D50: ("fdiv", "s0, s1, s0"),
    0x7B7D54: ("fcvtzs", "w1, s0"),
    0x7B7D5C: ("mul", "w0, w1, w0"),
    0x7B7D60: ("sub", "w0, w0, #1"),
    0x7B7D90: ("b.eq", "#0x7b7da4"),
    0x7B7DAC: ("b.eq", "#0x7b7dc0"),
    0x7B7DD0: ("add", "w0, w1, w0"),
    0x7B7DE0: ("add", "w0, w1, w0"),
    0x7B7E04: ("stp", "x0, x1, [x2, #-0xb8]"),
    0x7B7E08: ("ldr", "w0, [sp, #0x420]"),
    0x7B7E84: ("str", "wzr, [sp, #0x168]"),
    0x963DE0: ("b.hi", "#0x9642ac"),
    0x963E58: ("bl", "#0x9041f0"),
    0x963E6C: ("ldr", "w1, [x19, #0x30]"),
    0x963E7C: ("cmp", "w1, #0"),
    0x963E80: ("csel", "x0, x23, xzr, gt"),
    0x963E94: ("b.gt", "#0x963eac"),
    0x963EA8: ("b.le", "#0x9647ec"),
    0x964844: ("fmov", "x3, d8"),
    0x96484C: ("ldr", "x4, [sp, #0xf0]"),
    0x964850: ("mov", "x5, x19"),
    0x964860: ("bl", "#0x919d58"),
    0x917018: ("ldr", "s0, [x25]"),
    0x917028: ("fcmpe", "s0, s1"),
    0x91702C: ("b.hi", "#0x917308"),
    0x91704C: ("bl", "#0x90ac10"),
    0x9171E4: ("fmul", "v1.2s, v1.2s, v2.2s"),
    0x9171E8: ("fmul", "v0.2s, v0.2s, v2.2s"),
    0x9171F0: ("fcvtms", "v1.2s, v1.2s"),
    0x9171F4: ("fcvtps", "v0.2s, v0.2s"),
    0x919E08: ("bl", "#0x916fa8"),
    0x919E10: ("bl", "#0x916ef8"),
    0x919E54: ("bl", "#0x903f70"),
    0x919E80: ("cbz", "x26, #0x919ee8"),
    0x919E8C: ("bl", "#0x90e540"),
    0x919EB8: ("sdiv", "w2, w0, w2"),
    0x919ECC: ("mov", "w3, #0"),
    0x91AEF0: ("b.hs", "#0x919f0c"),
    0x9621FC: ("stp", "x1, x0, [x19, #0x180]"),
    0x962200: ("stp", "x23, x21, [x19, #0x198]"),
    0x7B7F74: ("bl", "#0x4600e0"),
    0x7B7FE0: ("str", "w0, [x2, #0xc]"),
    0x7B8008: ("bl", "#0x4600e0"),
    0x7B7ED4: ("str", "wzr, [sp, #0x610]"),
    0x7B807C: ("fdiv", "s0, s1, s0"),
    0x7B8080: ("fcvtzs", "w0, s0"),
    0x7B8084: ("str", "w0, [sp, #0x418]"),
    0x7B8098: ("fdiv", "s0, s1, s0"),
    0x7B809C: ("fcvtzs", "w0, s0"),
    0x7B80A0: ("str", "w0, [sp, #0x41c]"),
    0x7B80A4: ("ldr", "x0, [sp, #0x460]"),
    0x7B80B8: ("b.eq", "#0x7b829c"),
    0x7B82C4: ("ldr", "x0, [sp, #0x460]"),
    0x7B82D0: ("cset", "w0, eq"),
    0x7B82D8: ("strb", "w0, [sp, #0x400]"),
    0x7B82F8: ("bl", "#0x48ed70"),
    0x7B8308: ("bl", "#0x48fff8"),
    0x7B78C4: ("bl", "#0x48fff8"),
}


def sha(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def elf_bytes(data: bytes, va: int, count: int) -> bytes:
    if data[:6] != b"\x7fELF\x02\x01" or struct.unpack_from("<H", data, 18)[0] != 183:
        raise ValueError("expected little-endian AArch64 ELF")
    start = struct.unpack_from("<Q", data, 32)[0]
    stride, entries = struct.unpack_from("<HH", data, 54)
    for index in range(entries):
        kind, _, offset, base, _, size, _, _ = struct.unpack_from(
            "<IIQQQQQQ", data, start + index * stride)
        if kind == 1 and base <= va and va + count <= base + size:
            return data[offset + va - base:offset + va - base + count]
    raise ValueError("unmapped stock address " + hex(va))


def f32(value: float) -> float:
    return struct.unpack("<f", struct.pack("<f", value))[0]


def align32(value: int) -> int:
    return (value + 31) & ~31


def model() -> dict:
    w, h, long_edge = 14204, 10652, 5660
    scale = f32(long_edge / w)
    ow, oh = math.ceil(f32(w * scale)), math.ceil(f32(h * scale))
    margin = int(f32(1.0 / scale)) * 6 - 1
    decoded = align32(2 * w) * h
    borders = []
    for border in (0, 40, 128):
        pw, ph = ow + 2 * border, oh + 2 * border
        planes = {str(bpp): align32(pw * bpp) * ph for bpp in (1, 4, 6)}
        required = decoded + planes["4"] + planes["1"] + 2 * planes["6"]
        borders.append({"hypothetical_border": border,
                        "rgba_bytes": planes["4"], "mono_bytes": planes["1"],
                        "intermediate_each_bytes": planes["6"],
                        "decoded_and_planes_bytes": required,
                        "with_64_MiB_margin_bytes": required + 67108864})
    return {
        "active_raw": [w, h], "requested_long_edge": long_edge,
        "scale_float32": scale, "scale_bits": hex(struct.unpack("<I", struct.pack("<f", scale))[0]),
        "nominal_full_output": [ow, oh], "output_pixels": ow * oh,
        "packed_rgb_bytes": ow * oh * 3,
        "public_settings_yxwh_before_transform": [0, 0, w + margin, h + margin],
        "margin_each_trailing_axis": margin,
        "derived_full_roi_after_active_clamp": [0, 0, w, h],
        "completion_roi_wh_after_native_output_division": [
            int(f32(ow / scale)), int(f32(oh / scale))],
        "completion_zero_view_roi_wh_after_native_output_division": [0, 0],
        "fixture_geometry": {
            "raw_wh": [32, 24], "output_wh": [5, 4],
            "scale_float32": f32(5 / 32),
            "completion_roi_wh": [int(f32(5 / f32(5 / 32))),
                                  int(f32(4 / f32(5 / 32)))],
        },
        "decoded_bytes_16_bit_aligned": decoded,
        "usable_arena_bytes": 912261120,
        "normal_jpeg_settings_0x30": 0,
        "normal_jpeg_auxiliary_format13_enabled": False,
        "conditional_auxiliary_bytes_if_enabled": align32(2 * w) * (h // 2),
        "multistage_plane_examples": borders,
        "qualification": "IEEE float32 geometry and allocation formulas with example uncropped full dimensions equal to active dimensions, not device output or measured peak; real decoded admission uses max(full,crop+active). The example borders are not a proof of actual graph border. Preserve native workspace guards and the OOM/completion fence.",
    }


def inspect(path: Path) -> dict:
    raw = path.read_bytes()
    if sha(raw) != STOCK_HASH:
        raise ValueError("stock firmware SHA-256 mismatch")
    if capstone.__version__.split(".")[0] != "5":
        raise ValueError("use Capstone 5.x for the frozen instruction spelling")
    decoder = capstone.Cs(capstone.CS_ARCH_ARM64, capstone.CS_MODE_LITTLE_ENDIAN)
    checks = []
    for va, expected in EXPECTED.items():
        instruction = next(decoder.disasm(elf_bytes(raw, va, 4), va))
        actual = (instruction.mnemonic, instruction.op_str)
        if actual != expected:
            raise ValueError(f"native semantic instruction mismatch at {va:#x}: {actual}")
        checks.append({"va": hex(va), "bytes": instruction.bytes.hex(),
                       "mnemonic": actual[0], "operands": actual[1]})
    windows = []
    for name, (lo, hi) in WINDOWS.items():
        chunk = elf_bytes(raw, lo, hi - lo)
        windows.append({"name": name, "va": hex(lo), "bytes": len(chunk), "sha256": sha(chunk)})
    return {
        "schema": "iq4_jpeg_24_low_scale_static_v1", "camera_tested": False,
        "firmware": {"path": STOCK, "bytes": len(raw), "sha256": STOCK_HASH},
        "capstone": capstone.__version__, "all_instruction_checks_passed": True,
        "instruction_checks": checks, "instruction_check_count": len(checks),
        "windows": windows, "window_count": len(windows),
        "window_bytes": sum(window["bytes"] for window in windows),
        "direct_process_call": {"callsite": "0x964860", "target": "0x919d58",
                                "abi": "void(uintptr_t x0..x7, uintptr_t at caller sp)",
                                "existing_8k_profile_hook_covers_low_scale": True},
        "completion_contract": {
            "input_roi_fields": ["request+0x18", "request+0x1c"],
            "successful_roi_fields": "int(float32(copied_output_width_or_height / scale))",
            "rewritten_before_abort_skip": True,
            "native_ignores_renderer_boolean": True,
            "zero_output_views_rewrite_roi_to_zero": True,
            "result_success_byte": "request+0x0 = (private_abort == 0)",
            "early_failure_preserves_initial_roi": True,
            "safety_requirement": "Match owned consumer TID, generation and exact result property before geometry validation. Capture every owned result, including failed or malformed geometry, until the complete native consumer returns; never delegate an owned failure early merely because its rewritten ROI differs. Validate a successful result against the exact float32 division result, not a permissive size range.",
        },
        "geometry_and_budget": model(),
    }


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--firmware", type=Path, default=ROOT / STOCK)
    parser.add_argument("--output", type=Path)
    arguments = parser.parse_args()
    result = json.dumps(inspect(arguments.firmware), ensure_ascii=False, indent=2) + "\n"
    if arguments.output:
        arguments.output.parent.mkdir(parents=True, exist_ok=True)
        arguments.output.write_text(result, encoding="utf-8")
    else:
        print(result, end="")


if __name__ == "__main__":
    main()
