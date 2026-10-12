#!/usr/bin/env python3
"""Read-only, identity-bound IQ3 lifecycle evidence; no firmware execution/I/O.

The input is a separately obtained original. No camera, SDK, patching or IQ4 ABI
is involved. Capstone decodes selected original ARM instructions directly;
the cached research disassembly is deliberately not trusted by this checker.
"""
from __future__ import annotations

import argparse
import hashlib
import json
from pathlib import Path
import struct

from capstone import Cs, CS_ARCH_ARM, CS_MODE_ARM, CS_MODE_LITTLE_ENDIAN

ROOT = Path(__file__).resolve().parents[3]
BASE = 0x90000000
SHA = "a9cf3f87858e5a3754c4da39d4e2c623114d4163981ae054124ae09336d3a327"
SIZE = 4729164

WINDOWS = {
    "latency_property_construction": (0x90094AB0, 0x90094AE0),
    "latency_ui_binding": (0x90095F10, 0x90095F20),
    "latency_ui_table_factory": (0x903256E0, 0x90325734),
    "hardware_status_dispatch": (0x901CAB60, 0x901CAC1C),
    "state_transition_engine": (0x901D0C40, 0x901D0D28),
    "capture_ready_exit": (0x901D1068, 0x901D108C),
    "capture_ready_enter": (0x901D1090, 0x901D14C8),
    "capture_ready_update": (0x901D14C8, 0x901D1BF8),
    "capture_prepare": (0x901D1BF8, 0x901D1D98),
    "capture_exposure_update": (0x901D2120, 0x901D2440),
    "capture_states_linkage": (0x901D2F78, 0x901D3004),
    "capture_start_if_ready": (0x901D3068, 0x901D3098),
    "zero_prepare": (0x901D86E0, 0x901D88C8),
    "zero_unprepare": (0x901D88C8, 0x901D8948),
    "zero_exposure_prepare": (0x901D8948, 0x901D8B68),
    "exposure_standby_rearm": (0x901DB9F8, 0x901DBAE0),
    "timing_override_gate": (0x901DC1B8, 0x901DC300),
    "abort_exposure": (0x901DE928, 0x901DEBF0),
    "latency_eligibility": (0x901E43C0, 0x901E4420),
    "exposure_standby_update": (0x901E60B0, 0x901E60D0),
    "exposure_standby_enter": (0x901E6118, 0x901E6148),
    "exposure_prepare": (0x901E6148, 0x901E61D0),
    "exposure_exposing_enter": (0x901E6258, 0x901E62D8),
    "exposure_readout_update": (0x901E6490, 0x901E65A0),
    "exposure_states_linkage": (0x901E6840, 0x901E689C),
    "exposure_start_signal": (0x901E6908, 0x901E6A48),
}

# Instruction pins support the claims in IQ3_LIFECYCLE.md. Full-image identity
# and window digests bind the surrounding argument setup and branch conditions.
INSTRUCTIONS = {
    0x90094ADC: ("str", "r0, [r4, #0x8c]"),
    0x90095F10: ("ldr", "r0, [r4, #0x8c]"),
    0x90095F18: ("bl", "#0x903256e0"),
    0x903256EC: ("movw", "r4, #0xf54"),
    0x903256F4: ("movt", "r4, #0x9048"),
    0x9032570C: ("mov", "r1, #2"),
    0x90325720: ("bl", "#0x9031ead8"),
    0x901CAB8C: ("tst", "r0, #1"),
    0x901CAB98: ("bl", "#0x901d3068"),
    0x901CABAC: ("tst", "r0, #4"),
    0x901CABDC: ("bl", "#0x901d3068"),
    0x901D3074: ("ldr", "r0, [r4, #0xbb4]"),
    0x901D308C: ("bl", "#0x901e6908"),
    0x901D1388: ("bl", "#0x901d86e0"),
    0x901D1534: ("bl", "#0x901d88c8"),
    0x901D167C: ("bl", "#0x901d88c8"),
    0x901D17D4: ("bl", "#0x901d86e0"),
    0x901D17F0: ("bl", "#0x901d88c8"),
    0x901D1B28: ("ldr", "r0, [r4, #0x3c]"),
    0x901D1BA0: ("ldr", "r0, [r4, #0x34]"),
    0x901D1CF8: ("ldr", "r0, [r4, #0x20]"),
    0x901D23C8: ("ldr", "r0, [r4, #0x24]"),
    0x901D2428: ("ldr", "r0, [r4, #0x24]"),
    0x901D2F9C: ("str", "r2, [r0, #0x34]"),
    0x901D2FB0: ("str", "ip, [r0, #0x20]"),
    0x901D2FC8: ("str", "r1, [r0, #0x24]"),
    0x901DBA28: ("cmp", "r0, #1"),
    0x901DBA6C: ("movw", "r3, #0x1ae"),
    0x901DBA70: ("mov", "r2, #1"),
    0x901DBA74: ("mov", "r1, #0x1ac"),
    0x901DBAB8: ("movw", "r1, #0x1a7"),
    0x901DBAC4: ("mov", "r2, #0"),
    0x901DC218: ("bl", "#0x901d88c8"),
    0x901DEBC0: ("bl", "#0x901d88c8"),
    0x901E6124: ("bl", "#0x901db9f8"),
    0x901E6164: ("bl", "#0x901d8948"),
    0x901E62C8: ("bl", "#0x90001a50"),
    0x901E64B4: ("bl", "#0x901dd248"),
    0x901E64B8: ("ldr", "r0, [r4, #0x18]"),
    0x901E6898: ("str", "r1, [r0, #0x18]"),
    0x901E6A3C: ("ldr", "r0, [r4, #0xe0]"),
}


def require(ok, what):
    if not ok:
        raise ValueError(what)


def inspect(data):
    require(len(data) == SIZE and hashlib.sha256(data).hexdigest() == SHA,
            "Exact original IQ3 identity mismatch")
    def span(a, b):
        return data[a - BASE:b - BASE]
    def words(a, n):
        return struct.unpack("<" + "I" * n, span(a, a + n * 4))
    def string(a):
        p = a - BASE
        return data[p:data.index(0, p)].decode("ascii")

    decoder = Cs(CS_ARCH_ARM, CS_MODE_ARM | CS_MODE_LITTLE_ENDIAN)
    pins = []
    for a, expected in INSTRUCTIONS.items():
        decoded = list(decoder.disasm(span(a, a + 4), a))
        actual = (decoded[0].mnemonic, decoded[0].op_str) if len(decoded) == 1 else None
        require(actual == expected, f"Instruction mismatch at {a:#x}: {actual}")
        pins.append({"va": hex(a), "instruction": " ".join(expected)})

    enum = []
    for a, language_id, value, name in [(0x90480F54, 0x28, 0, "Normal"),
                                        (0x90480F64, 0x29, 1, "Zero")]:
        rec = words(a, 4)
        require(rec[0] == language_id and rec[2:] == (value, 0x101)
                and string(rec[1]) == name, "ShutterLatency UI enum mismatch")
        enum.append({"record_va": hex(a), "language_id": hex(language_id),
                     "value": value, "label": name})
    require(string(0x903A9324) == "ShutterLatency", "Property name mismatch")
    require(string(0x9044D97C) == "EnumUiDataObject<ShutterLatencySetting>",
            "Native UI RTTI mismatch")

    descriptors = []
    for a, identifier, address, mask, name in [
        (0x904765B0, 0x1A0, 7, 1, "CMOS_READY"),
        (0x90476658, 0x1A7, 8, 0x40, "OnCCD"),
        (0x90476688, 0x1AC, 0x5C, 4, "CaptureEnable"),
        (0x904766B8, 0x1AE, 0x5C, 0x10, "OneShotTrigger"),
    ]:
        rec = words(a, 6)
        require(rec[:5] == (identifier, address, 0, mask, 0)
                and string(rec[5]) == name, "Register descriptor mismatch")
        descriptors.append({"descriptor_va": hex(a), "id": hex(identifier),
                            "address": hex(address), "mask": hex(mask), "name": name})

    states = []
    for a, name, update, enter, leave in [
        (0x903E9408, "CaptureStateReady", 0x901D14C8, 0x901D1090, 0x901D1068),
        (0x903E94A0, "CaptureStatePrepare", 0x901D1D10, 0x901D1C58, 0x901D06C8),
        (0x903E9500, "CaptureStateExposure", 0x901D2120, 0x901D1F80, 0x901D1E10),
        (0x903EBCA4, "ExposureStateStandBy", 0x901E60B0, 0x901E6118, 0x901E60A8),
        (0x903EBCC0, "ExposureStatePrepare", 0x901E6188, 0x901E6148, 0x901E60D0),
        (0x903EBB14, "ExposureStateExposing", 0x901E62D8, 0x901E6258, 0x901E6230),
        (0x903EBB7C, "ExposureStateReadOut", 0x901E6490, 0x901E6428, 0x901E6400),
    ]:
        rec = words(a, 7)
        require(rec[3:6] == (update, enter, leave), "Native state vtable mismatch")
        require(string(words(rec[1], 2)[1]) == name, "Native state RTTI mismatch")
        states.append({"name": name, "vtable": hex(a), "update": hex(update),
                       "enter": hex(enter), "exit": hex(leave)})

    return {"validation_level": "offline static; original instructions decoded, not executed",
            "input": {"name": "IQB5_MainCode.bin", "bytes": SIZE, "sha256": SHA,
                      "architecture": "ARM32 little-endian", "base_va": hex(BASE)},
            "camera_access": False, "firmware_modified": False,
            "iq4_implementation_or_hardware_acceptance": False,
            "latency_enum": enum, "register_descriptors": descriptors,
            "states": states, "instruction_pins": pins,
            "windows": {k: {"start_va": hex(a), "end_va_exclusive": hex(b),
                              "sha256": hashlib.sha256(span(a, b)).hexdigest()}
                        for k, (a, b) in WINDOWS.items()}}


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--input", type=Path, default=ROOT / "analysis/firmware/vendor_downloads/iq3_latency_96/IQB5_MainCode.bin")
    parser.add_argument("--output", type=Path)
    args = parser.parse_args()
    report = inspect(args.input.read_bytes())
    output = json.dumps(report, indent=2) + "\n"
    if args.output:
        args.output.write_text(output)
        print(f"PASS: {len(report['instruction_pins'])} instruction pins, "
              f"{len(report['states'])} native states, "
              f"{len(report['windows'])} bound windows")
    else:
        print(output, end="")
