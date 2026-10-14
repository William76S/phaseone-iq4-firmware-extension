#!/usr/bin/env python3
"""Execute stock descriptor initialization and check trace pins, without hardware.

The old full-data pin accepted an ELF on disk but failed after RegisterTable
initialized its pointer and shift. Immutable code/descriptor corruption must
still fail. Native services, physical registers and camera files are not used.
"""
from pathlib import Path
import hashlib
import importlib.util
import json
import re
import struct
import sys
from unicorn import Uc, UC_ARCH_ARM64, UC_MODE_ARM
from unicorn.arm64_const import UC_ARM64_REG_SP

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
review = json.loads((HERE / "native_ranges.json").read_text())
spec = json.loads((ROOT / "tools/repro/production_spec.json").read_text())
stock = (ROOT / spec["stock"]["path"]).read_bytes()
assert hashlib.sha256(stock).hexdigest() == review["stock_sha256"]
module_spec = importlib.util.spec_from_file_location(
    "trace99_pin_elf", ROOT / "tools/firmware/f1_user_elf_append_03/elf_append.py")
module = importlib.util.module_from_spec(module_spec)
sys.modules[module_spec.name] = module
module_spec.loader.exec_module(module)
elf = module.Elf(stock, 2)
def span(va, size):
    off = elf.va_offset(va, size)
    return stock[off:off+size]

header = (HERE / "pins.h").read_text()
arrays = {int(i): bytes(int(v, 16) for v in re.findall(r"0x[0-9a-f]+", text))
          for i, text in re.findall(r"trace_bytes99_(\d+)\[\]=\{(.*?)\};", header)}
pins = [(int(a, 16), int(n), arrays[int(i)]) for a, n, i in
        re.findall(r"\{(0x[0-9a-f]+),(\d+),trace_bytes99_(\d+)\}", header)]
assert pins and all(len(expected) == size for _, size, expected in pins)
def accepts(memory):
    return all(memory(va, size) == expected for va, size, expected in pins)
assert accepts(span), "generated pins must match stock before initialization"

DESCRIPTOR = 0xf5a638
TABLE = 0xf589d8
START, END = 0x413ec4, 0x413fb8
CTX, STACK = 0x60000000, 0x60010000
# Verify the exact native writes relied upon by the generator exclusion.
for field in review["runtime_initialized_fields"]:
    assert span(field["writer_va"], 4).hex() == field["writer_instruction_hex"]

for registers in (0x3fc1d78, 0x52002000):
    uc = Uc(UC_ARCH_ARM64, UC_MODE_ARM)
    uc.mem_map(0x413000, 0x1000)
    uc.mem_write(0x413000, span(0x413000, 0x1000))
    uc.mem_map(0xf58000, 0x3000)
    uc.mem_write(0xf58000, span(0xf58000, 0x3000))
    uc.mem_map(CTX, 0x20000)
    uc.mem_write(STACK + 0x18, struct.pack("<Q", CTX))
    uc.mem_write(STACK + 0x2c, struct.pack("<I", (DESCRIPTOR - TABLE) // 32))
    uc.mem_write(CTX + 8, struct.pack("<Q", registers))
    uc.mem_write(CTX + 0x20, struct.pack("<Q", TABLE))
    uc.reg_write(UC_ARM64_REG_SP, STACK)
    uc.emu_start(START, END, count=200)
    live = bytes(uc.mem_read(DESCRIPTOR, 32))
    assert struct.unpack_from("<Q", live, 8)[0] == registers + 0x63 * 24
    assert struct.unpack_from("<I", live, 0x14)[0] == 5
    assert live != span(DESCRIPTOR, 32), "old full-data pin must reject live initialization"
    def memory(va, size):
        if DESCRIPTOR <= va and va+size <= DESCRIPTOR+32:
            return live[va-DESCRIPTOR:va-DESCRIPTOR+size]
        return span(va, size)
    assert accepts(memory), "initialized descriptor must allow observation"
    # Every byte of ID, register index, mask and name stays checked.
    for offset in (*range(8), *range(16, 20), *range(24, 32)):
        corrupt = bytearray(live)
        corrupt[offset] ^= 1
        def altered(va, size):
            if DESCRIPTOR <= va and va+size <= DESCRIPTOR+32:
                return bytes(corrupt[va-DESCRIPTOR:va-DESCRIPTOR+size])
            return span(va, size)
        assert not accepts(altered), ("unreviewed descriptor change accepted", offset)

code_va = pins[0][0]
def bad_code(va, size):
    result = bytearray(span(va, size))
    if va <= code_va < va+size:
        result[code_va-va] ^= 1
    return bytes(result)
assert not accepts(bad_code)
print("standby trace pins: stock initializer pointer/shift accepted; immutable data and code mutations rejected")
