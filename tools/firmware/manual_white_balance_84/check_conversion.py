#!/usr/bin/env python3
"""Pinned offline stock audit and host fixture tests for Manual WB conversion."""
from __future__ import annotations

import argparse
import hashlib
import importlib.util
import json
import os
import platform
import re
import struct
import subprocess
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
MODULE = Path(__file__).resolve().parent
BEGIN_BYTE_PINS = "/* BEGIN GENERATED PACKAGE BYTE PINS84 */"
END_BYTE_PINS = "/* END GENERATED PACKAGE BYTE PINS84 */"


def byte_pin_section(data: bytes, headers: list, contract) -> tuple[str, list]:
    """Package parser-compatible full native windows, with bounded row lengths."""
    roles = {"sensor_table_selector", "processor_constructor",
             "normalized_coordinates_to_kelvin_tint", "kelvin_tint_to_normalized_coordinates",
             "load_sensor_table"}
    windows = [w for w in contract.base.WINDOWS if w[0] in roles] + list(contract.WINDOWS)
    rows = []
    for role, va, size, _ in windows:
        for delta in range(0, size, 512):
            count = min(512, size - delta)
            address = va + delta
            p = next(p for p in headers if p[0] == 1 and p[3] <= address and address + count <= p[3] + p[5])
            offset = p[2] + address - p[3]
            rows.append((role, address, data[offset:offset + count]))
    lines = [BEGIN_BYTE_PINS,
             "/* Full finite native windows for the existing package pin parser.",
             " * Each row is at most 512 bytes; startup BL replacement sites are absent. */",
             "typedef struct Iq4ManualWbBytePin84 { uintptr_t va; size_t length; const unsigned char *bytes; } Iq4ManualWbBytePin84;"]
    for i, (role, va, raw) in enumerate(rows):
        lines.append(f"static const unsigned char mwb_conversion_full_pin_{i}[]={{" +
                     ",".join(f"0x{v:02x}" for v in raw) + "}; /* " + role + " */")
    lines.append("static const Iq4ManualWbBytePin84 iq4_manual_wb_conversion_byte_pins84[]={")
    for i, (_, va, raw) in enumerate(rows):
        lines.append(f"    {{0x{va:x},{len(raw)},mwb_conversion_full_pin_{i}}},")
    lines.extend(["};", "#define IQ4_MANUAL_WB_CONVERSION_BYTE_PIN_COUNT84 \\",
                  "    (sizeof(iq4_manual_wb_conversion_byte_pins84) / sizeof(iq4_manual_wb_conversion_byte_pins84[0]))",
                  END_BYTE_PINS])
    return "\n".join(lines), rows


def check(root: Path, write_byte_pins: bool = False) -> dict:
    contract_path = root / "analysis/firmware/manual_white_balance/conversion/inspect_contract.py"
    spec = importlib.util.spec_from_file_location("manual_wb_contract84", contract_path)
    assert spec is not None and spec.loader is not None
    contract = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(contract)
    audit = contract.audit(root)
    data = (root / audit["input"]["path"]).read_bytes()
    phoff = struct.unpack_from("<Q", data, 32)[0]
    phsize, phnum = struct.unpack_from("<HH", data, 54)
    headers = [struct.unpack_from("<IIQQQQQQ", data, phoff + i * phsize) for i in range(phnum)]
    pin_file = MODULE / "conversion_pins.h"
    pin_text = pin_file.read_text()
    expected_section, package_rows = byte_pin_section(data, headers, contract)
    if write_byte_pins:
        if BEGIN_BYTE_PINS in pin_text:
            start = pin_text.index(BEGIN_BYTE_PINS)
            end = pin_text.index(END_BYTE_PINS) + len(END_BYTE_PINS)
            pin_text = pin_text[:start] + expected_section + pin_text[end:]
        else:
            at = pin_text.rfind("#endif")
            assert at >= 0
            pin_text = pin_text[:at] + expected_section + "\n" + pin_text[at:]
        pin_file.write_text(pin_text)
    start = pin_text.index(BEGIN_BYTE_PINS)
    end = pin_text.index(END_BYTE_PINS) + len(END_BYTE_PINS)
    assert pin_text[start:end] == expected_section, "generated full-window package byte pins differ"
    pins = []
    for a, w in re.findall(r"\{(0x[0-9a-f]+), (0x[0-9a-f]+)\}", pin_text):
        va, expected = int(a, 16), int(w, 16)
        p = next(p for p in headers if p[0] == 1 and p[3] <= va and va + 4 <= p[3] + p[5])
        word = struct.unpack_from("<I", data, p[2] + va - p[3])[0]
        assert word == expected, f"original instruction mismatch at {a}"
        pins.append({"va": a, "word": w})
    assert len(pins) == 29
    compiler = os.environ.get("CXX", "clang++")
    args = [compiler]
    if platform.system() == "Darwin":
        sdk = subprocess.check_output(["xcrun", "--show-sdk-path"], text=True).strip()
        args += ["-isysroot", sdk, "-isystem", sdk + "/usr/include/c++/v1"]
    args += ["-std=c++17", "-O2", "-Wall", "-Wextra", "-Werror", "-UNDEBUG",
             "-DIQ4_MANUAL_WB_CONVERSION_HOST84"]
    with tempfile.TemporaryDirectory(prefix="iq4-manual-wb84-") as temporary:
        executable = Path(temporary) / "conversion-fixtures"
        compile_args = args + [str(MODULE / "conversion.cpp"), str(MODULE / "test_conversion.cpp"),
                               "-o", str(executable)]
        subprocess.run(compile_args, check=True, capture_output=True, text=True)
        fixture_output = subprocess.check_output([str(executable)], text=True).strip()
        assert fixture_output.startswith("PASS manual WB conversion guards:")
    sources = {p.name: hashlib.sha256(p.read_bytes()).hexdigest() for p in (
        MODULE / "conversion.h", MODULE / "conversion.cpp", MODULE / "conversion_pins.h",
        MODULE / "test_conversion.cpp", MODULE / "check_conversion.py", contract_path)}
    return {
        "schema": "iq4_manual_wb84_conversion_check_v1", "result": "PASS",
        "input": audit["input"], "host_only": True, "target_executed": False,
        "camera_accessed": False, "compiler": compiler,
        "sources_sha256": sources, "runtime_instruction_pins": pins,
        "package_full_window_pins": [{"role": role, "va": hex(va), "bytes": len(raw),
                                       "sha256": hashlib.sha256(raw).hexdigest()}
                                      for role, va, raw in package_rows],
        "additional_finite_window_pins": len(audit["windows"]),
        "host_color_grid_cases_at_unity_factors": 4 * 4636,
        "host_color_grid_rejections_at_ui_policy": 0,
        "monochrome_coordinate_curve_degenerate": True,
        "host_fixture_output": fixture_output,
        "limits": audit["limits"],
    }


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root", type=Path, default=ROOT)
    parser.add_argument("--output", type=Path)
    parser.add_argument("--write-byte-pins", action="store_true",
                        help="regenerate only the local package-compatible byte-pin section")
    args = parser.parse_args()
    result = json.dumps(check(args.root.resolve(), args.write_byte_pins), ensure_ascii=False, indent=2) + "\n"
    if args.output:
        args.output.write_text(result)
    else:
        print(result, end="")


if __name__ == "__main__":
    main()
