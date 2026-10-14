#!/usr/bin/env python3
"""Execute the real AArch64 bridges against service doubles, no hardware."""
from pathlib import Path
import runpy
import struct
import subprocess
import tempfile
from unicorn import Uc, UC_ARCH_ARM64, UC_MODE_ARM, UC_HOOK_CODE
from unicorn.arm64_const import (
    UC_ARM64_REG_X0, UC_ARM64_REG_X1, UC_ARM64_REG_X2, UC_ARM64_REG_X3,
    UC_ARM64_REG_X19, UC_ARM64_REG_X29, UC_ARM64_REG_X30, UC_ARM64_REG_SP,
)

HERE = Path(__file__).resolve().parent
shared = runpy.run_path(str(HERE.parent / "low_latency_preparation_96/test_shutdown_wrappers.py"))
CODE, SERVICES, STACK = shared["CODE"], shared["SERVICES"], shared["STACK"]
with tempfile.TemporaryDirectory(prefix="iq4-trace99-abi-") as directory:
    obj = Path(directory) / "wrappers.o"
    subprocess.run(["clang", "-target", "aarch64-linux-gnu", "-c", str(HERE / "wrappers.S"), "-o", str(obj)], check=True)
    code, entries, services = shared["object_code"](obj)
for is_pl, index, level in [(True, 4, 0), (True, 8, 0), (True, 9, 0),
                            (True, 2, 0), (False, 0x17, 0), (False, 0x17, 1)]:
    uc = Uc(UC_ARCH_ARM64, UC_MODE_ARM)
    for address in (CODE, SERVICES, STACK-0x8000): uc.mem_map(address, 0x10000)
    uc.mem_write(CODE, code)
    original = {UC_ARM64_REG_X0: 0x45678000, UC_ARM64_REG_X1: level,
                UC_ARM64_REG_X19: 0x12345678, UC_ARM64_REG_X29: 0xabcdef00,
                UC_ARM64_REG_X30: 0xabcdef80, UC_ARM64_REG_SP: STACK}
    for register, value in original.items(): uc.reg_write(register, value)
    owner = 0x87654321
    uc.mem_write(STACK+(0x28 if is_pl else 0x18), struct.pack("<Q", owner))
    uc.mem_write(STACK+(0x4c if is_pl else 0x14), struct.pack("<I", index))
    suffix = "pl" if is_pl else "igloo"
    seen = []
    def stop(em, address, _size, _user):
        name = services.get(address)
        if name is None: return
        seen.append(name)
        assert name == "iq4_standby_trace_%s_99" % suffix
        for register, value in original.items():
            if register != UC_ARM64_REG_X1 or not is_pl: assert em.reg_read(register) == value
        if is_pl:
            assert em.reg_read(UC_ARM64_REG_X1) == owner and em.reg_read(UC_ARM64_REG_X2) == index
        else:
            assert em.reg_read(UC_ARM64_REG_X2) == owner and em.reg_read(UC_ARM64_REG_X3) == index
        em.emu_stop()
    uc.hook_add(UC_HOOK_CODE, stop)
    uc.emu_start(entries["iq4_standby_trace_%s_wrapper_99" % suffix], CODE+len(code), count=16)
    assert len(seen) == 1
print("standby trace AArch64: original arguments, frame, callee-saved registers and LR preserved (6 cases)")
# Exercise actual stock startup writes too; file-only pin checks missed this.
runpy.run_path(str(HERE / "test_pins.py"), run_name="__main__")
