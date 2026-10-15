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
import unicorn.arm64_const as registers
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


def verify(code, entries, services, wrapper, expected_tail, helper, result, delta, request=2, counts=(0, 0)):
    uc = Uc(UC_ARCH_ARM64, UC_MODE_ARM)
    for address in (CODE, SERVICES, STACK-0x8000):
        uc.mem_map(address, 0x10000)
    uc.mem_write(CODE, code)
    uc.mem_write(STACK+0x38, struct.pack('<II', *counts))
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
        if expected_tail not in ('iq4_standby_native_power_defer_96', 'iq4_standby_native_power_return_109'):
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


def verify_reject(code, entries, services):
    """A rejected request observer cannot damage the native variadic logger."""
    uc = Uc(UC_ARCH_ARM64, UC_MODE_ARM)
    for address in (CODE, SERVICES, STACK-0x8000):
        uc.mem_map(address, 0x10000)
    uc.mem_write(CODE, code)
    integer = {getattr(registers, 'UC_ARM64_REG_X%d' % i): 0x12340000+i for i in range(31)}
    vector = {getattr(registers, 'UC_ARM64_REG_Q%d' % i): (0x123456789abcdef0 << 64)+i for i in range(8)}
    for reg, value in {**integer, **vector}.items(): uc.reg_write(reg, value)
    uc.reg_write(UC_ARM64_REG_SP, STACK)
    owner = 0x76543000
    caller = bytearray(range(128))
    struct.pack_into('<Q', caller, 0x28, owner)
    uc.mem_write(STACK, bytes(caller))
    seen = []
    def service(em, address, _size, _user):
        name = services.get(address)
        if name is None: return
        seen.append(name)
        assert em.reg_read(UC_ARM64_REG_SP) % 16 == 0
        if name == 'iq4_standby_request_rejected_96':
            assert em.reg_read(UC_ARM64_REG_X0) == owner
            # The C helper is entitled to clobber every caller-saved register.
            for i in range(19): em.reg_write(getattr(registers, 'UC_ARM64_REG_X%d' % i), 0xbad000+i)
            for reg in vector: em.reg_write(reg, 0xbad)
            em.reg_write(UC_ARM64_REG_PC, em.reg_read(UC_ARM64_REG_X30))
            return
        assert name == 'iq4_standby_native_reject_log_96'
        for i in list(range(9))+list(range(19,31)):
            reg = getattr(registers, 'UC_ARM64_REG_X%d' % i)
            assert em.reg_read(reg) == integer[reg], i
        for reg, value in vector.items(): assert em.reg_read(reg) == value
        assert em.reg_read(UC_ARM64_REG_SP) == STACK
        assert bytes(em.mem_read(STACK, len(caller))) == caller
        em.emu_stop()
    uc.hook_add(UC_HOOK_CODE, service)
    uc.emu_start(entries['iq4_standby_reject_wrapper_96'], CODE+len(code), count=100)
    assert seen == ['iq4_standby_request_rejected_96', 'iq4_standby_native_reject_log_96']


def main():
    with tempfile.TemporaryDirectory(prefix='iq4-shutdown-abi-') as directory:
        obj = Path(directory)/'wrappers.o'
        subprocess.run(['clang', '-target', 'aarch64-linux-gnu', '-c',
                        str(HERE/'wrappers.S'), '-o', str(obj)], check=True)
        code, entries, services = object_code(obj)
    for request, effective in [(0, 0), (2, 2), (2, 3), (99, 99)]:
        verify(code, entries, services, 'iq4_standby_power_entry_96',
               'iq4_standby_native_power_resume_96', 'iq4_standby_power_request_96', effective, -0x40, request)
    for quiet, counts, tail in [
            (1, (0, 0), 'iq4_standby_native_pl_write_96'),
            (0, (0, 0), 'iq4_standby_native_power_return_109'),
            (0, (0, 1), 'iq4_standby_native_power_defer_96'),
            (0, (1, 0), 'iq4_standby_native_power_defer_96'),
            (0, (0xffffffff, 1), 'iq4_standby_native_power_defer_96')]:
        verify(code, entries, services, 'iq4_standby_power_write_wrapper_96',
               tail, 'iq4_standby_power_gate_96', quiet, 0, 0x479, counts)
    verify(code, entries, services, 'iq4_standby_thermal_entry_96',
           'iq4_standby_native_thermal_resume_96', 'iq4_standby_emergency_96', 0, -0x20)
    verify_reject(code, entries, services)
    print('standby AArch64 power/zero-count defer/saving/thermal/reject bridges preserve stack, return and native arguments (11 cases)')


if __name__ == '__main__':
    main()
