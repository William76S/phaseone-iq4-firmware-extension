#!/usr/bin/env python3
"""Offline AArch64 bridge ABI check; requires the native-audit Unicorn env.

Assemble current source into a temporary object, relocate branch instructions
to service doubles, and execute only the extension bridges. Native hardware,
threads, and signal delivery are not emulated or contacted.
"""
from pathlib import Path
import struct
import subprocess
import tempfile
from unicorn import Uc, UC_ARCH_ARM64, UC_MODE_ARM, UC_HOOK_CODE
from unicorn.arm64_const import (
    UC_ARM64_REG_X0, UC_ARM64_REG_X1, UC_ARM64_REG_X2,
    UC_ARM64_REG_X19, UC_ARM64_REG_X29, UC_ARM64_REG_X30,
    UC_ARM64_REG_SP, UC_ARM64_REG_PC,
)

HERE = Path(__file__).resolve().parent
CODE, SERVICES, STACK = 0x100000, 0x300000, 0x208000


def object_code(path):
    data = path.read_bytes()
    assert data[:6] == b'\x7fELF\x02\x01'
    shoff = struct.unpack_from('<Q', data, 40)[0]
    size, count, names_index = struct.unpack_from('<HHH', data, 58)
    sections = [struct.unpack_from('<IIQQQQIIQQ', data, shoff+i*size) for i in range(count)]
    def payload(s):
        return data[s[4]:s[4]+s[5]]
    def string(table, offset):
        return table[offset:table.index(0, offset)].decode()
    names = payload(sections[names_index])
    text_index = next(i for i, s in enumerate(sections) if string(names, s[0]) == '.text')
    symbols_section = next(s for s in sections if s[1] == 2)
    strings = payload(sections[symbols_section[6]])
    symbols = [struct.unpack_from('<IBBHQQ', payload(symbols_section), i)
               for i in range(0, symbols_section[5], symbols_section[9])]
    addresses = {string(strings, s[0]): CODE+s[4] for s in symbols if s[3] == text_index}
    code = bytearray(payload(sections[text_index]))
    services = {}
    for section in sections:
        if section[1] != 4 or section[7] != text_index:
            continue
        for i in range(0, section[5], section[9]):
            offset, info, addend = struct.unpack_from('<QQq', payload(section), i)
            name = string(strings, symbols[info >> 32][0])
            target = services.setdefault(name, SERVICES+len(services)*16)
            assert info & 0xffffffff in (282, 283) and addend == 0
            op = 0x94000000 if info & 0xffffffff == 283 else 0x14000000
            struct.pack_into('<I', code, offset, op | (((target-CODE-offset)//4) & 0x3ffffff))
    return bytes(code), addresses, {v:k for k,v in services.items()}


def verify(code, entries, services, wrapper, expected_tail, helper, result, delta, request=2):
    uc = Uc(UC_ARCH_ARM64, UC_MODE_ARM)
    for address in (CODE, SERVICES, STACK-0x8000):
        uc.mem_map(address, 0x10000)
    uc.mem_write(CODE, code)
    initial = {UC_ARM64_REG_X0: 0x45678000, UC_ARM64_REG_X1: request,
               UC_ARM64_REG_X2: 1, UC_ARM64_REG_X19: 0xabcdef,
               UC_ARM64_REG_X29: 0x65432000, UC_ARM64_REG_X30: 0x65432100}
    for reg, value in initial.items():
        uc.reg_write(reg, value)
    uc.reg_write(UC_ARM64_REG_SP, STACK)
    seen = []
    def stop(em, address, _size, _user):
        name = services.get(address)
        if name is None:
            return
        seen.append(name)
        assert em.reg_read(UC_ARM64_REG_SP) % 16 == 0
        if name == helper:
            if name == 'iq4_standby_power_request_96':
                assert em.reg_read(UC_ARM64_REG_X0) == request
            for reg in (UC_ARM64_REG_X0, UC_ARM64_REG_X1, UC_ARM64_REG_X2):
                em.reg_write(reg, 0xbad)
            em.reg_write(UC_ARM64_REG_X0, result)
            em.reg_write(UC_ARM64_REG_PC, em.reg_read(UC_ARM64_REG_X30))
            return
        assert name == expected_tail and seen == [helper, expected_tail]
        assert em.reg_read(UC_ARM64_REG_SP) == STACK+delta
        assert em.reg_read(UC_ARM64_REG_X19) == initial[UC_ARM64_REG_X19]
        assert em.reg_read(UC_ARM64_REG_X29) == initial[UC_ARM64_REG_X29]
        assert em.reg_read(UC_ARM64_REG_X30) == initial[UC_ARM64_REG_X30]
        if delta:
            assert struct.unpack('<QQ', bytes(em.mem_read(STACK+delta, 16))) == (
                initial[UC_ARM64_REG_X29], initial[UC_ARM64_REG_X30])
        if expected_tail != 'iq4_standby_native_power_defer_96':
            assert em.reg_read(UC_ARM64_REG_X0) == initial[UC_ARM64_REG_X0]
        if expected_tail == 'iq4_standby_native_power_resume_96':
            assert em.reg_read(UC_ARM64_REG_X1) == result
        if expected_tail == 'iq4_standby_native_pl_write_96':
            assert em.reg_read(UC_ARM64_REG_X1) == request
            assert em.reg_read(UC_ARM64_REG_X2) == 1
        em.emu_stop()
    uc.hook_add(UC_HOOK_CODE, stop)
    uc.emu_start(entries[wrapper], CODE+len(code), count=100)
    assert seen == [helper, expected_tail]


def main():
    with tempfile.TemporaryDirectory(prefix='iq4-shutdown-abi-') as directory:
        obj = Path(directory)/'wrappers.o'
        subprocess.run(['clang', '-target', 'aarch64-linux-gnu', '-c',
                        str(HERE/'wrappers.S'), '-o', str(obj)], check=True)
        code, entries, services = object_code(obj)
    for request, effective in [(0, 0), (2, 2), (2, 3), (99, 99)]:
        verify(code, entries, services, 'iq4_standby_power_entry_96',
               'iq4_standby_native_power_resume_96', 'iq4_standby_power_request_96', effective, -0x40, request)
    for quiet, tail in [(1, 'iq4_standby_native_pl_write_96'), (0, 'iq4_standby_native_power_defer_96')]:
        verify(code, entries, services, 'iq4_standby_power_write_wrapper_96',
               tail, 'iq4_standby_power_gate_96', quiet, 0, 0x479)
    verify(code, entries, services, 'iq4_standby_thermal_entry_96',
           'iq4_standby_native_thermal_resume_96', 'iq4_standby_emergency_96', 0, -0x20)
    print('standby AArch64 power/defer/thermal bridge stack, return, arguments and effective request pass (7 cases)')


if __name__ == '__main__':
    main()
