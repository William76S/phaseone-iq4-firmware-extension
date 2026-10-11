#!/usr/bin/env python3
"""Check Manual WB runtime byte gates against the actual sealed User, offline.

This is linked-instruction inspection, not execution of the camera program.
The old literal-byte rejection is recorded separately for immutable 7.0.12.
"""
from pathlib import Path
import argparse
import hashlib
import importlib.util
import json
import struct
import sys

ROOT = Path(__file__).resolve().parents[3]
MODULE = "tools/firmware/manual_white_balance_84/"


def load_module(name, relative):
    spec = importlib.util.spec_from_file_location(name, ROOT / relative)
    module = importlib.util.module_from_spec(spec)
    sys.modules[name] = module
    spec.loader.exec_module(module)
    return module


def row(path):
    data = path.read_bytes()
    return dict(path=str(path.relative_to(ROOT)), bytes=len(data),
                sha256=hashlib.sha256(data).hexdigest())


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--build", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    directory = (ROOT / args.build).resolve()
    if not directory.is_relative_to(ROOT):
        raise ValueError("Build outside project")
    build = json.loads((directory / "BUILD.json").read_text())
    link = json.loads((directory / "LINK_REPORT.json").read_text())
    user = ROOT / build["User"]["path"]
    assert row(user) == build["User"]
    assert link["candidate_sha256"] == build["User"]["sha256"]
    elf = load_module("wb85_check_elf", "tools/firmware/f1_user_elf_append_03/elf_append.py")
    pins = load_module("wb85_check_pins", "tools/firmware/f1_f3_f4_user_integration_05/verify_runtime_pins.py")
    image = elf.Elf(user.read_bytes(), 2)
    groups = []
    for name in ("ui_pins.h", "backend_pins.h", "conversion_pins.h"):
        header = ROOT / (MODULE + name)
        windows = []
        for va, expected in pins.parse(header):
            offset = image.va_offset(va, len(expected))
            actual = image.data[offset:offset + len(expected)]
            windows.append(dict(va=hex(va), bytes=len(expected), matches=actual == expected))
        assert all(w["matches"] for w in windows), (name, [w for w in windows if not w["matches"]])
        groups.append(dict(header=row(header), windows=windows))
    # The one existing extension branch is checked by target rather than by
    # accepting arbitrary changes inside a stock instruction window.
    offset = image.va_offset(0x4e12f8, 4)
    word = struct.unpack_from("<I", image.data, offset)[0]
    assert word >> 26 == 0b100101
    immediate = word & 0x3ffffff
    if immediate & (1 << 25):
        immediate -= 1 << 26
    target = 0x4e12f8 + immediate * 4
    assert target == link["own_symbols"]["iq4_capture_mode_show_79"]
    grid = [h for h in link["hooks"] if h["va"] == 0x508640]
    assert len(grid) == 1 and grid[0]["symbol"] == "iq4_manual_wb_grid_ctor_84"
    assert grid[0]["old_bytes"] == "8afdff97"
    assert grid[0]["new_target"] == link["own_symbols"]["iq4_manual_wb_grid_ctor_84"]
    output = (ROOT / args.output).resolve()
    assert output.is_relative_to(ROOT)
    output.parent.mkdir(parents=True, exist_ok=True)
    report = dict(schema="iq4_manual_wb85_linked_gate_v1", result="PASS",
                  User=build["User"], checker=row(Path(__file__)),
                  windows=sum(len(g["windows"]) for g in groups), groups=groups,
                  registered_show_branch=dict(va="0x4e12f8", target=hex(target),
                                              symbol="iq4_capture_mode_show_79", exact_match=True),
                  grid_hook=grid[0], source_headers_current=True,
                  evidence_level="sealed User instruction inspection only",
                  camera_accessed=False, target_executed=False, hardware_acceptance=False)
    output.write_text(json.dumps(report, indent=2) + "\n")
    print("Manual WB linked runtime windows and exact show/grid branches: PASS")


if __name__ == "__main__":
    main()
