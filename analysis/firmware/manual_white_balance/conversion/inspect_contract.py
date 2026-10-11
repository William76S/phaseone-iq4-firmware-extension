#!/usr/bin/env python3
"""Version-pinned offline review of the native WB conversion contract.

Loads local stock tables only to report geometry/grid summaries. No table
coefficients are emitted, no target code runs, and no device is accessed.
"""
from __future__ import annotations

import argparse
import importlib.util
import json
import math
import struct
from pathlib import Path

ROOT = Path(__file__).resolve().parents[4]
spec = importlib.util.spec_from_file_location(
    "manual_wb_original_audit", Path(__file__).resolve().parents[1] / "inspect_conversion.py"
)
assert spec is not None and spec.loader is not None
base = importlib.util.module_from_spec(spec)
spec.loader.exec_module(base)

WINDOWS = (
    ("calibration_initializer", 0x41E2BC, 0x20, "5d97734d691c78c834858558a6f62409d9a127a4dd7fe75087c8169f526706f2"),
    ("calibration_setter", 0x7E7904, 0x58, "0e14f751957c787295b202eee02cd2dd85d193dd34d554e383e07061c4708f6c"),
    ("sensor_monochrome_reader", 0x44DCE0, 0x18, "ffec2a7a7fdc894fac13b23a199563c59d7b92973d4e491d6f44424d27ed5f91"),
    ("capture_processor_bridge", 0x7B52D0, 0x68, "4ce9ff1b38379f1dc3d823a266b507563760c2bb14abe9a12bd168cb9a948c2e"),
    ("image_processor_holder_bridge", 0x7D92B8, 0x30, "1b2875c068115891d8c77cb7c525d3130b32c1afbd1efe45849f6d112210d540"),
    ("tint_native_to_auto_units", 0x7E30F4, 0x14, "9f50164dbf8de2b69949367eabd7cef956aa2d332a8082d230d4899eaab5419b"),
    ("tint_auto_units_to_native", 0x7E3208, 0x18, "0e0a4df01155e1e92a0a2e5d7932460cd37e09b1b2faf92d32b159b8a7a22b17"),
    ("rgb_min_normalization", 0x7E32C8, 0x5C, "9101efde33d1c2cff3d512d917a919e487812000900843196ca2b8d857b12bf6"),
    ("auto_tint_temperature_bounds", 0x7E5510, 0x120, "7c5f6d8b69b0fdda5bd9ce69359e5f45714e70802e2e95eb84fc8acc47c41fdf"),
    ("constructor_zero_embedded_scratch", 0x7E795C, 0x28, "9f7e11cab7a1ebf3fa0323023ce8a68413fc7af212c31147ce2ccd9b7434c35d"),
    ("forward_normal_displacement", 0x7E2C58, 0x80, "9801e7e7532daa7d27cdb10a7e388bfb14a98229cd8861cda27d96ede9692be1"),
)


def f32(x: float) -> float:
    return struct.unpack("<f", struct.pack("<f", x))[0]


def div32(a: float, b: float) -> float:
    if b == 0.0:
        return math.copysign(math.inf, a * math.copysign(1.0, b)) if a else math.nan
    return f32(a / b)


def normalized_rgb(x: float, y: float) -> tuple[float, float, float] | None:
    """Research guard, matching stock's min normalization without its clipping.

    The extension should reject an impossible request, not silently change its
    hue by clipping. This helper checks the post-conversion numerical boundary.
    """
    rgb = (f32(x), f32(f32(1.0 - x) - y), f32(y))
    if not all(math.isfinite(c) and c > 0 for c in rgb):
        return None
    minimum = min(rgb)
    gains = tuple(div32(c, minimum) for c in rgb)
    return gains if all(math.isfinite(g) and 1.0 <= g <= 8.0 for g in gains) else None


def host_forward(nodes: list[tuple[float, float, int]], kelvin: int,
                 ui_tint: int) -> tuple[float, float] | None:
    """Float32 model for grid screening, not target execution or production code."""
    if not nodes[0][2] <= kelvin <= nodes[-1][2]:
        return None
    i = 1
    while i < len(nodes) - 1 and nodes[i][2] <= kelvin:
        i += 1
    xa, ya, ka = nodes[i - 1]
    xb, yb, kb = nodes[i]
    fraction = div32(float(kelvin - ka), float(kb - ka))
    dx, dy = f32(xb - xa), f32(yb - ya)
    x = f32(xa + f32(dx * fraction))
    y = f32(ya + f32(dy * fraction))
    slope = div32(dy, dx)
    if math.isnan(slope):
        return None
    theta = f32(f32(math.atan(slope)) + 1.570796326795)
    native_tint = f32(float(ui_tint) * f32(-0.001))
    x = f32(x - f32(f32(math.cos(theta)) * native_tint))
    y = f32(y - f32(f32(math.sin(theta)) * native_tint))
    if not all(math.isfinite(c) for c in (x, y)):
        return None
    return x, y


def audit(root: Path) -> dict:
    import hashlib

    original = base.audit(root)  # Complete input identity and existing finite pins.
    data = (root / original["input"]["path"]).read_bytes()
    phoff = struct.unpack_from("<Q", data, 32)[0]
    phsize, phnum = struct.unpack_from("<HH", data, 54)
    headers = [struct.unpack_from("<IIQQQQQQ", data, phoff + i * phsize) for i in range(phnum)]

    def span(va: int, size: int) -> bytes:
        p = next(p for p in headers if p[0] == 1 and p[3] <= va and va + size <= p[3] + p[5])
        offset = p[2] + va - p[3]
        return data[offset:offset + size]

    pins = []
    for role, va, size, expected in WINDOWS:
        got = hashlib.sha256(span(va, size)).hexdigest()
        assert got == expected, (role, "instruction-window mismatch")
        pins.append({"role": role, "va": hex(va), "bytes": size, "sha256": got})

    setter_calls = []
    for p in headers:
        if p[0] != 1 or not p[1] & 1:
            continue
        for offset in range(p[2], p[2] + p[5] - 3, 4):
            word = struct.unpack_from("<I", data, offset)[0]
            if word >> 26 != 0x25:
                continue
            va = p[3] + offset - p[2]
            imm = word & 0x3FFFFFF
            if imm & 0x2000000:
                imm -= 0x4000000
            if va + imm * 4 == 0x7E7904:
                setter_calls.append(hex(va))
    assert setter_calls == ["0x41e2d8"]
    source_name = b"../../Src/ImageFile/autoWB.cpp\x00"
    assert span(0xD86C18, len(source_name)) == source_name
    assert struct.unpack("<d", span(0xD86DB0, 8))[0] == 1.570796326795

    tables = []
    for label, va, count in base.TABLES:
        records = [struct.unpack("<fffI", span(va + 16 * i, 16)) for i in range(count)]
        nodes = []
        for r, g, b, kelvin in records:
            minimum = min(r, g, b)
            gains = [min(div32(c, minimum), 8.0) for c in (r, g, b)]
            total = f32(f32(gains[0] + gains[1]) + gains[2])
            nodes.append((div32(gains[0], total), div32(gains[2], total), kelvin))
        degenerate = all(x == nodes[0][0] and y == nodes[0][1] for x, y, _ in nodes)
        item = {"selector": label, "va": hex(va), "coefficient_bytes": count * 16,
                "sha256": hashlib.sha256(span(va, count * 16)).hexdigest(),
                "all_components_equal": all(r == g == b for r, g, b, _ in records),
                "zero_length_coordinate_curve": degenerate}
        if not degenerate:
            grids = []
            for tint_max in (30, 50):
                failures = 0
                greatest_gain = 0.0
                for kelvin in range(2500, 10001, 100):
                    for tint in range(-tint_max, tint_max + 1):
                        xy = host_forward(nodes, kelvin, tint)
                        rgb = normalized_rgb(*xy) if xy else None
                        if rgb is None:
                            failures += 1
                        else:
                            greatest_gain = max(greatest_gain, *rgb)
                grids.append({"kelvin_min": 2500, "kelvin_max": 10000,
                              "kelvin_step": 100, "ui_tint_min": -tint_max,
                              "ui_tint_max": tint_max, "ui_tint_step": 1,
                              "cases": 76 * (tint_max * 2 + 1),
                              "rejected_cases": failures, "greatest_accepted_gain": greatest_gain})
            item["unity_calibration_host_grid"] = grids
            assert grids[0]["rejected_cases"] == 0
        tables.append(item)

    return {
        "schema": "iq4_manual_wb_conversion_contract_v1", "result": "PASS",
        "evidence_level": "stock static review and host mathematical screening",
        "target_executed": False, "camera_accessed": False, "input": original["input"],
        "prerequisite_audit": "../NATIVE_CONVERSION.json", "windows": pins,
        "calibration_setter_direct_call_sites": setter_calls, "tables": tables,
        "contract": {
            "processor_instance": "IFM+0x1b0 holds the initialized stock processor; startup 0x422e70 passes its pointer as x4 to 0x7b52c4, which stores x4 at +0x1b0. Image processor holder constructor 0x7d92b8 also stores it at holder+8.",
            "local_context": "Use a separate aligned 0x160-byte context: 0x7e1fe4(local, stock_processor+0x158 helper), 0x7e7904(local, stock_processor+0x13c Rfactor, +0x140 Bfactor), 0x7e2d6c(local, snapshotted current sensor enum), then 0x7e2a30(local, integer Kelvin, float native tint, float* X, float* Y). Stock consumers pass enum=0 to choose helper+0x34; the extension supplies that same snapshotted enum explicitly. Constructor and loader contain no heap allocation; local owns embedded nodes. No destructor is needed for these finite paths.",
            "threading": "No lock is taken in constructor, loader, forward, inverse or factor setter. Do not mutate the shared processor cache from UI. The single direct call of the R/B factor setter is startup 0x41e2d8, before construction of IFM and image processor holders; copy these initialized factors and borrowed helper only while their owning IFM remains live.",
            "tint_scale": "Stock autoWB.cpp multiplies inverse tint by -1000.0f and, after float clamping, multiplies by -0.001f before forward conversion. No tint rounding is observed. This confirms an internal autoWB scale, not an existing menu or Capture One scale. New UI may define its integer units explicitly by native_tint=-0.001f*UiTint.",
            "tint_sign": "For negatively sloped color-curve segments in the proposed K range, positive UI tint increases normalized R and B and reduces G. After min normalization it biases magenta; negative UI tint biases green. Sign is a local gain-geometry inference, not a calibrated Capture One equivalence.",
            "kelvin": "Forward uses integer Kelvin and linear interpolation in Kelvin, not mired. Loaded table endpoints are 800..20000, but cap-to-8 construction can create constant/degenerate segments. Inspect live loaded geometry and reject failures rather than promise all endpoints.",
            "ui_policy": "Recommended initial range K=2500..10000 step100, Tint=-30..30 step1. All four color tables pass the 4636-point grid at unity R/B factors. Runtime result must independently pass finite, strict-positive and max/min<=8 checks with active factors. The range is an extension policy, not stock UI evidence.",
            "rgb": "Recover (R,G,B)=(X,1-X-Y,Y); divide by min(R,G,B). Reject nonfinite, zero/negative or any resulting gain>8; do not silently clamp. For Custom3, stock 0x7e4b44 branches enums5/6/7 directly to normalization, skipping the R/B factor multiply used for presets. Do not undo the factors already applied while loading conversion nodes.",
            "monochrome": "Helper+0x14 is read by 0x44dce0 and controls factor updates. Selector enums1d/20/21 map to a table whose ten records have R=G=B and zero-length coordinate curve; its forward normal is 0/0. Hide/refuse Manual WB on these devices and also reject degenerate nodes regardless of enum.",
            "inverse": "0x7e205c accepts finite normalized R/sum and B/sum and mandatory int*/float* output pointers. It finds nearby curve segments and blends candidate projections; integer Kelvin conversion truncates toward zero. It is useful for existing RGB interpretation but is not guaranteed to exactly round-trip every forward value or node boundary.",
        },
        "limits": ["Host float32 model uses host libm rounding for trig; this is not execution of the AArch64 code.",
                   "Grid uses table coefficients from pinned local stock and unity factors; actual calibration changes are checked at runtime.",
                   "No target persistence, Custom3 setter, JPEG/LV or IIQ metadata behavior is tested by this script."],
    }


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root", type=Path, default=ROOT)
    parser.add_argument("--output", type=Path)
    args = parser.parse_args()
    result = json.dumps(audit(args.root.resolve()), ensure_ascii=False, indent=2) + "\n"
    if args.output:
        args.output.write_text(result)
    else:
        print(result, end="")


if __name__ == "__main__":
    main()
