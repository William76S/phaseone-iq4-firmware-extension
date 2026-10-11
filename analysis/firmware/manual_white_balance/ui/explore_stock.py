#!/usr/bin/env python3
"""Local read-only helper for exact-stock AArch64 UI investigation.

Use the research Python with Capstone. This emits selected instruction windows
and xrefs, not an original-firmware copy or full disassembly.
"""
from pathlib import Path
import argparse
import hashlib
import struct

from capstone import Cs, CS_ARCH_ARM64, CS_MODE_LITTLE_ENDIAN
from capstone.arm64 import ARM64_OP_IMM, ARM64_OP_REG

ROOT = Path(__file__).resolve().parents[4]
STOCK = ROOT / "analysis/firmware/extracted/P1Linux_6.03.21.bin"
SHA = "9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb"


def load():
    data = STOCK.read_bytes()
    assert len(data) == 11874544 and hashlib.sha256(data).hexdigest() == SHA
    phoff = struct.unpack_from("<Q", data, 32)[0]
    headers = [struct.unpack_from("<IIQQQQQQ", data, phoff + i * 56)
               for i in range(struct.unpack_from("<H", data, 56)[0])]
    return data, [h for h in headers if h[0] == 1]


def span(data, segments, address, size):
    offset = [s[2] + address - s[3] for s in segments
              if s[3] <= address and address + size <= s[3] + s[5]]
    assert len(offset) == 1
    return data[offset[0]:offset[0] + size]


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("mode", choices=["disasm", "refs", "pointers"])
    p.add_argument("address", type=lambda s: int(s, 0))
    p.add_argument("size", type=lambda s: int(s, 0), nargs="?", default=0x100)
    a = p.parse_args()
    data, segments = load()
    md = Cs(CS_ARCH_ARM64, CS_MODE_LITTLE_ENDIAN)
    md.detail = True
    md.skipdata = True
    if a.mode == "disasm":
        for i in md.disasm(span(data, segments, a.address, a.size), a.address):
            print(f"{i.address:#x}: {i.bytes.hex()}  {i.mnemonic} {i.op_str}")
    elif a.mode == "pointers":
        target = struct.pack("<Q", a.address)
        for s in segments:
            for n in range(0, s[5] - 7, 8):
                if data[s[2] + n:s[2] + n + 8] == target:
                    print(hex(s[3] + n))
    else:
        # Candidate ADRP/ADD pairs are restricted to a 12-instruction window;
        # inspect their finite disassembly before treating them as semantic xrefs.
        code = span(data, segments, 0x40b230, 0x5e3f28)
        words = struct.unpack(f"<{len(code)//4}I", code)
        for n, word in enumerate(words):
            va = 0x40b230 + n * 4
            matched = False
            if word & 0x7c000000 == 0x14000000:
                delta = word & 0x3ffffff
                if delta & 0x2000000:
                    delta -= 0x4000000
                matched = va + delta * 4 == a.address
            if word & 0x9f000000 == 0x90000000:
                imm = ((word >> 5) & 0x7ffff) << 2 | ((word >> 29) & 3)
                if imm & 0x100000:
                    imm -= 0x200000
                page = (va & ~0xfff) + imm * 4096
                reg = word & 31
                for k in range(n + 1, min(n + 13, len(words))):
                    other = words[k]
                    if other & 0xffc00000 == 0x91000000 and ((other >> 5) & 31) == reg:
                        target = page + ((other >> 10) & 4095)
                        if target == a.address:
                            for i in md.disasm(code[k*4:k*4+4], 0x40b230+k*4):
                                print(f"{i.address:#x}: {i.mnemonic} {i.op_str} (candidate ADRP {va:#x})")
            if matched:
                for i in md.disasm(code[n*4:n*4+4], va):
                    print(f"{i.address:#x}: {i.mnemonic} {i.op_str}")


if __name__ == "__main__":
    main()
