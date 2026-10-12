#!/usr/bin/env python3
"""Read-only, hash-bound execution of stock Dual Exposure time functions.

Requires optional Capstone and Unicorn. Runs stock AArch64 code in host memory;
does not connect to a camera, change the stock input, or build firmware.
"""
from __future__ import annotations

import argparse
import hashlib
import json
from pathlib import Path
import re
import struct

import capstone
import unicorn
from unicorn import Uc, UC_ARCH_ARM64, UC_MODE_ARM, UC_HOOK_CODE
from unicorn.arm64_const import (
    UC_ARM64_REG_CPACR_EL1, UC_ARM64_REG_LR, UC_ARM64_REG_PC,
    UC_ARM64_REG_S0, UC_ARM64_REG_SP, UC_ARM64_REG_W0, UC_ARM64_REG_X0,
)

ROOT = Path(__file__).resolve().parents[3]
STOCK_SHA = "9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb"
SECONDS = 0x71B538
QUANTIZE = 0x71B804
TABLE = 0xC264D8
FIRST_TICK, LAST_TICK = -156, 166
WINDOWS = {
    "dialog_short_and_long_binding": (0x536520, 0x536554),
    "long_seconds_ratio_quantization_and_current_clamp": (0x5384EC, 0x5385D4),
    "readout_constrained_short_bounds": (0x538684, 0x538854),
    "current_range_setter_and_getters": (0x535FD0, 0x536188),
    "long_configuration_constructor": (0x5C34A4, 0x5C3504),
    "table_configuration_constructor": (0x71CA38, 0x71CB24),
    "current_range_constructor": (0x71E184, 0x71E250),
    "dialog_sensor_operation_and_shutter_mode": (0x537C58, 0x537CE0),
    "sensor_short_exposure_bound": (0x81C1C0, 0x81C27C),
    "second_sensor_short_exposure_bound": (0x822ADC, 0x822B98),
}


def sha(blob: bytes) -> str:
    return hashlib.sha256(blob).hexdigest()


def f32(value: float) -> float:
    return struct.unpack("<f", struct.pack("<f", value))[0]


class Stock:
    def __init__(self, path: Path):
        self.raw = path.read_bytes()
        if len(self.raw) != 11874544 or sha(self.raw) != STOCK_SHA:
            raise ValueError("Exact unchanged P1Linux 6.03.21 User identity mismatch")
        off = struct.unpack_from("<Q", self.raw, 32)[0]
        size, count = struct.unpack_from("<HH", self.raw, 54)
        self.segments = [struct.unpack_from("<IIQQQQQQ", self.raw, off + i * size)
                         for i in range(count)]
        self.u = Uc(UC_ARCH_ARM64, UC_MODE_ARM)
        for s in self.segments:
            if s[0] != 1:
                continue
            lo, end = s[3] & ~4095, (s[3] + s[6] + 4095) & ~4095
            self.u.mem_map(lo, end - lo)
            self.u.mem_write(s[3], self.raw[s[2]:s[2] + s[5]])
        self.u.mem_map(0x10000000, 4096)
        self.u.mem_map(0x20000000, 0x100000)
        self.u.reg_write(UC_ARM64_REG_CPACR_EL1, 3 << 20)
        # These helpers execute their original instructions, with no substitute
        # implementation. Every PLT, math fallback and diagnostic is rejected.
        self.allowed = [(0x71B538, 0x71BA70), (0x4600E0, 0x460118),
                        (0x47E3F8, 0x47E430), (0x47E450, 0x47E488),
                        (0x4A6EB8, 0x4A6ED0), (0x4AB3B4, 0x4AB3EC),
                        (0x536148, 0x536188), (0x5360D8, 0x536108)]
        self.instruction_count = 0
        self.u.hook_add(UC_HOOK_CODE, self.check_instruction)

    def span(self, va: int, size: int) -> bytes:
        for s in self.segments:
            if s[0] == 1 and s[3] <= va and va + size <= s[3] + s[5]:
                off = s[2] + va - s[3]
                return self.raw[off:off + size]
        raise ValueError(f"Unmapped stock window {va:#x}+{size:#x}")

    def check_instruction(self, _u, pc, _size, _data):
        self.instruction_count += 1
        if not any(lo <= pc < end for lo, end in self.allowed):
            raise ValueError(f"Execution left admitted native functions at {pc:#x}")

    def run(self, pc: int, *, tick: int | None = None,
            seconds: float | None = None, pointer: int | None = None):
        if tick is not None:
            self.u.reg_write(UC_ARM64_REG_X0, tick & 0xFFFFFFFF)
        if pointer is not None:
            self.u.reg_write(UC_ARM64_REG_X0, pointer)
        if seconds is not None:
            self.u.reg_write(UC_ARM64_REG_S0,
                             struct.unpack("<I", struct.pack("<f", seconds))[0])
        self.u.reg_write(UC_ARM64_REG_SP, 0x200FF000)
        self.u.reg_write(UC_ARM64_REG_LR, 0x20000000)
        self.u.emu_start(pc, 0x20000000, count=100000)
        if self.u.reg_read(UC_ARM64_REG_PC) != 0x20000000:
            raise ValueError("Native function did not return within instruction budget")
        if seconds is None and pointer is None:
            return struct.unpack("<f", struct.pack("<I",
                                  self.u.reg_read(UC_ARM64_REG_S0)))[0]
        return struct.unpack("<i", struct.pack("<I",
                              self.u.reg_read(UC_ARM64_REG_W0)))[0]


def fixture_values(path: Path, name: str, count: int) -> list[float]:
    text = path.read_text()
    match = re.search(r"static const float " + re.escape(name) +
                      r"\[" + str(count) + r"\]\s*=\s*\{([^}]+)\}", text)
    if not match:
        raise ValueError(f"Missing {name}[{count}] fixture")
    values = [f32(float(v.strip().removesuffix("f")))
              for v in match.group(1).split(",") if v.strip()]
    if len(values) != count:
        raise ValueError(f"Wrong fixture size: {name}")
    return values


def inspect(path: Path, fixture: Path) -> dict:
    stock = Stock(path)
    actual = [stock.run(SECONDS, tick=t) for t in range(FIRST_TICK, LAST_TICK + 1)]
    if not all(v > 0 for v in actual):
        raise ValueError("Invalid ordinary shutter result")
    expected = (fixture_values(fixture, "factory_long_seconds", 156) +
                fixture_values(fixture, "factory_seconds", 167))
    mismatches = [{"tick": i + FIRST_TICK, "actual": a, "fixture": b}
                  for i, (a, b) in enumerate(zip(actual, expected))
                  if struct.pack("<f", a) != struct.pack("<f", b)]
    if mismatches:
        raise ValueError(f"Fixture mismatch: {mismatches}")
    examples = []
    for base_tick, ratio, expected_tick in [(4, 8.0, -32), (4, 32.0, -58),
                                             (0, 32.0, -60)]:
        base_seconds = stock.run(SECONDS, tick=base_tick)
        physical = f32(base_seconds * ratio)
        long_tick = stock.run(QUANTIZE, seconds=physical)
        if long_tick != expected_tick:
            raise ValueError(f"Unexpected native quantizer output {long_tick}")
        examples.append({"base_tick": base_tick, "base_seconds": base_seconds,
                         "ratio": ratio, "product_seconds_float32": physical,
                         "native_long_tick": long_tick,
                         "native_formatted_long_seconds": stock.run(SECONDS, tick=long_tick)})
    # Prove these virtual getters expose mutable current range at config+28/+2c.
    current = 0x10000000
    stock.u.mem_write(current + 0x28, struct.pack("<ii", -108, 169))
    getters = [stock.run(0x536148, pointer=current),
               stock.run(0x536168, pointer=current)]
    if getters != [-108, 169]:
        raise ValueError("Unexpected stock current-range getter ABI")
    count = struct.unpack("<I", stock.span(0xC27194, 4))[0]
    if count != 163:
        raise ValueError("Unexpected native shutter-table count")
    rows = [dict(zip(("seconds", "ev", "tick", "actual_ev", "flags"),
                     struct.unpack("<ffifI", stock.span(TABLE + i * 20, 20))))
            for i in range(count)]
    cs = capstone.Cs(capstone.CS_ARCH_ARM64, capstone.CS_MODE_ARM)
    windows = {}
    for name, (lo, end) in WINDOWS.items():
        raw = stock.span(lo, end - lo)
        windows[name] = {"start_va": hex(lo), "end_va_exclusive": hex(end),
                         "sha256": sha(raw),
                         "instructions": [f"{i.address:08x} {i.mnemonic} {i.op_str}"
                                          for i in cs.disasm(raw, lo)]}
    return {
        "level": "host Unicorn execution of original AArch64 instructions and static disassembly",
        "camera_accessed": False, "hardware_acceptance": False,
        "stock_sha256": sha(stock.raw), "stock_bytes": len(stock.raw),
        "script_sha256": sha(Path(__file__).read_bytes()),
        "unicorn_version": unicorn.__version__, "capstone_version": capstone.__version__,
        "fixture_path": str(fixture.relative_to(ROOT)), "fixture_sha256": sha(fixture.read_bytes()),
        "native_functions": {"tick_to_seconds": hex(SECONDS), "seconds_to_tick": hex(QUANTIZE)},
        "ordinary_queries": {"first_tick": FIRST_TICK, "last_tick": LAST_TICK,
                             "count": len(actual), "seconds": actual,
                             "float32_fixture_mismatches": mismatches},
        "quantization_examples": examples,
        "current_range_getter_fixture": {"input_minimum": -108, "input_maximum": 169,
                                         "outputs": getters,
                                         "qualification": "Controlled getter inputs, not measured device limits"},
        "table": {"va": hex(TABLE), "count_va": "0xc27194", "count": count,
                  "sha256": sha(stock.span(TABLE, count * 20)),
                  "first_row": rows[0], "last_ordinary_row": rows[157],
                  "duplicate_numeric_tail_and_special_rows": rows[158:]},
        "external_functions_replaced": [], "external_math_fallback_executed": False,
        "diagnostics_executed": False, "native_instruction_count": stock.instruction_count,
        "static_windows": windows,
        "qualification": "Safe ordinary domain is an offline query range. It does not authorize arbitrary device long exposures, extend native current limits, or prove sensor execution and fusion.",
    }


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--stock", type=Path,
                        default=ROOT / "analysis/firmware/extracted/P1Linux_6.03.21.bin")
    parser.add_argument("--fixture", type=Path,
                        default=ROOT / "tests/display/dual_exposure_factory_times.h")
    parser.add_argument("--output", type=Path)
    args = parser.parse_args()
    result = inspect(args.stock, args.fixture)
    encoded = json.dumps(result, indent=2) + "\n"
    if args.output:
        args.output.parent.mkdir(parents=True, exist_ok=True)
        args.output.write_text(encoded)
        print(json.dumps({"passed": True, "output": str(args.output),
                          "ordinary_queries": result["ordinary_queries"]["count"],
                          "quantization_examples": result["quantization_examples"],
                          "hardware_acceptance": False}))
    else:
        print(encoded, end="")


if __name__ == "__main__":
    main()
