"""Run the original interface constructor on nonzero-filled storage in Unicorn.

This executes original AArch64 constructor, base-thread/member constructor and
readiness-helper instructions. OS threads, event registration, timers, locks and
property services are controlled host boundaries. No camera is accessed.
"""
import argparse
import hashlib
import json
import struct
from pathlib import Path

from unicorn import Uc, UC_ARCH_ARM64, UC_MODE_ARM, UC_HOOK_CODE, UC_HOOK_MEM_WRITE
from unicorn.arm64_const import (
    UC_ARM64_REG_X0, UC_ARM64_REG_X1, UC_ARM64_REG_X2, UC_ARM64_REG_X3,
    UC_ARM64_REG_X4, UC_ARM64_REG_X5, UC_ARM64_REG_X6, UC_ARM64_REG_X7,
    UC_ARM64_REG_X8, UC_ARM64_REG_PC, UC_ARM64_REG_LR, UC_ARM64_REG_SP,
)

ROOT = Path(__file__).resolve().parents[3]
SOURCE = ROOT / "analysis/firmware/extracted/P1Linux_6.03.21.bin"
EXPECTED = "9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb"
REGS = [UC_ARM64_REG_X0, UC_ARM64_REG_X1, UC_ARM64_REG_X2,
        UC_ARM64_REG_X3, UC_ARM64_REG_X4, UC_ARM64_REG_X5,
        UC_ARM64_REG_X6, UC_ARM64_REG_X7]
ap = argparse.ArgumentParser(description=__doc__)
ap.add_argument("--out", type=Path)
args = ap.parse_args()
data = SOURCE.read_bytes()
assert len(data) == 11874544 and hashlib.sha256(data).hexdigest() == EXPECTED
phoff = struct.unpack_from("<Q", data, 32)[0]
phsize, phcount = struct.unpack_from("<HH", data, 54)
segments = [struct.unpack_from("<IIQQQQQQ", data, phoff + n * phsize)
            for n in range(phcount)]


def case(poison, ready):
    u = Uc(UC_ARCH_ARM64, UC_MODE_ARM)
    for s in segments:
        if s[0] != 1:
            continue
        lo, hi = s[3] & ~4095, (s[3] + s[6] + 4095) & ~4095
        u.mem_map(lo, hi - lo)
        u.mem_write(s[3], data[s[2]:s[2] + s[5]])
    u.mem_map(0x10000000, 0x200000)
    u.mem_map(0x20000000, 0x100000)
    interface, cm, settings, lv = 0x10000000, 0x10010000, 0x10020000, 0x10030000
    sp, stop, heap = 0x200ff000, 0x20000000, 0x10100000
    u.mem_write(interface, bytes([poison]) * 0x8e0)

    def wq(address, value):
        u.mem_write(address, struct.pack("<Q", value))

    def rq(address):
        return struct.unpack("<Q", u.mem_read(address, 8))[0]

    def ret(value=0):
        u.reg_write(UC_ARM64_REG_X0, value)
        u.reg_write(UC_ARM64_REG_PC, u.reg_read(UC_ARM64_REG_LR))

    def set_bool():
        address, value = (u.reg_read(r) for r in REGS[:2])
        assert value in (0, 1)
        u.mem_write(address + 0xc0, bytes([value]))
        ret()

    wq(cm + 0x7e8, 0x9f18e0)
    wq(cm + 0xb48, 0x9f18e0)
    # Only the camera getter slot is needed by the actual readiness helper.
    camera_vtable = 0x10101000
    wq(camera_vtable + 0x40, 0x495448)
    wq(settings + 0x748, camera_vtable)
    services = {
        0x711594: "thread base name/registry", 0x7103bc: "queue constructor",
        0x40ab60: "condition constructor", 0x70f6b0: "mutex constructor",
        0x711a34: "thread registration", 0x7147b8: "std thread creation",
        0x409fb0: "pthread get scheduler", 0x40a200: "pthread set scheduler",
        0x40a9c0: "thread-name copy", 0x40a2d0: "pthread set name",
        0x4152cc: "bool base constructor", 0x70f12c: "event registration",
        0x715a14: "timer intrusive node constructor",
        0x715aa4: "timer intrusive node owner", 0x6bea20: "timer manager",
        0x715fc4: "timer registration", 0x40c310: "DTO lock",
        0x40c340: "DTO unlock",
    }
    hooks = {address: ret for address in services}
    hooks[0x409e60] = lambda: ret(heap)
    hooks[0x7145a4] = lambda: ret(1)
    hooks[0x41497c] = lambda: ret(ready)
    hooks[0x495448] = lambda: ret(3)
    hooks[0x4149b0] = set_bool
    allowed = [(0x8f5574, 0x8f59c4), (0x7131d8, 0x713500),
               (0x415354, 0x41541c), (0x715800, 0x7158c4),
               (0x8fa1ac, 0x8fa2f0), (0x8fb584, 0x8fb59c),
               (0x42fb50, 0x42fb68), (0x5d081c, 0x5d088c)]
    calls, stores, executed = set(), [], set()

    def code(uc, pc, size, unused):
        if pc in hooks:
            calls.add(pc)
            hooks[pc]()
        elif not any(lo <= pc < hi for lo, hi in allowed):
            raise AssertionError(f"Unexpected execution boundary {pc:#x}")
        else:
            executed.add(pc)

    def write(uc, access, address, size, value, unused):
        if address < interface + 0x70c and address + size > interface + 0x6ac:
            stores.append(hex(u.reg_read(UC_ARM64_REG_PC)))

    u.hook_add(UC_HOOK_CODE, code)
    u.hook_add(UC_HOOK_MEM_WRITE, write)
    # These are the constructor's actual x0..x7 and stack arguments. Unused
    # groups receive distinct valid storage; no fixture writes into its cache.
    for r, value in zip(REGS, (interface, cm, 0x10040000, 0x10041000,
                              0x10042000, settings, 0x10043000, lv)):
        u.reg_write(r, value)
    for offset in range(0, 0xf8, 8):
        wq(sp + offset, 0x10050000 + offset * 32)
    u.reg_write(UC_ARM64_REG_SP, sp)
    u.reg_write(UC_ARM64_REG_LR, stop)
    u.emu_start(0x8f5574, stop, count=10000)
    assert u.reg_read(UC_ARM64_REG_PC) == stop
    assert rq(interface) == 0xdc2400
    assert u.mem_read(interface + 0x698, 1) == b"\0"
    assert bytes(u.mem_read(interface + 0x6ac, 0x60)) == bytes([poison]) * 0x60
    assert not stores
    constructor_instructions = len(executed)
    # Contrast with the real native DTO getter: its AArch64 aggregate-result
    # destination is x8, and it actually overwrites all 0x60 bytes of the cache.
    capture_dto = 0x10060000
    u.mem_write(capture_dto + 0xc0, b"\0" * 0x60)
    u.reg_write(UC_ARM64_REG_X0, capture_dto)
    u.reg_write(UC_ARM64_REG_X8, interface + 0x6ac)
    u.reg_write(UC_ARM64_REG_SP, sp)
    u.reg_write(UC_ARM64_REG_LR, stop)
    u.emu_start(0x5d081c, stop, count=1000)
    assert u.reg_read(UC_ARM64_REG_PC) == stop
    assert bytes(u.mem_read(interface + 0x6ac, 0x60)) == b"\0" * 0x60
    assert len(stores) == 12  # Six actual STP instructions, two writes each.
    return {"initial_storage_byte": poison, "cm_ready_fixture": ready,
            "native_active_byte_after_ctor": 0,
            "cached_capture_settings_after_ctor": "all 96 initial bytes preserved",
            "cache_writes_during_ctor": 0,
            "cache_native_getter_store_instructions": sorted(set(stores)),
            "distinct_original_ctor_instructions_executed": constructor_instructions,
            "service_boundaries_reached": [hex(address) for address in sorted(calls)]}


result = {
    "schema": "iq4_cold_interface_constructor_emulation_v1", "status": "PASS",
    "level": "host emulation of hash-pinned original AArch64 instructions",
    "stock_sha256": EXPECTED,
    "script_sha256": hashlib.sha256(Path(__file__).read_bytes()).hexdigest(),
    "camera_accessed": False, "hardware_acceptance": False,
    "cases": [case(poison, ready) for poison in (0, 1, 0xa5, 0xff) for ready in (0, 1)],
    "finding": "I+0x698 is initialized, but I+0x6ac..I+0x70b is an uninitialized 96-byte capture-settings cache; native getter 0x5d081c fills it later through x8",
    "limitations": "Controlled OS/event/timer/lock/property boundaries; this does not measure the camera allocator's actual cold contents or prove the reported device failure",
}
if args.out:
    args.out.write_text(json.dumps(result, indent=2) + "\n")
print(json.dumps(result, indent=2))
