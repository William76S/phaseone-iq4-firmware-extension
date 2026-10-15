#!/usr/bin/env python3
"""Execute the two untouched native Delay Capture shortcut branches offline."""
from pathlib import Path
import hashlib
import json
import struct

from unicorn import Uc, UC_ARCH_ARM64, UC_MODE_ARM, UC_HOOK_CODE
from unicorn.arm64_const import UC_ARM64_REG_PC, UC_ARM64_REG_SP, UC_ARM64_REG_X0, UC_ARM64_REG_X1, UC_ARM64_REG_X2, UC_ARM64_REG_X3, UC_ARM64_REG_X30

ROOT = Path(__file__).resolve().parents[3]
SOURCE = 'analysis/firmware/extracted/P1Linux_6.03.21.bin'
SHA = '9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb'

def run(data, segments, kind):
    u = Uc(UC_ARCH_ARM64, UC_MODE_ARM)
    for p in segments:
        if p[0] != 1: continue
        begin = p[3] & ~0xfff
        end = (p[3]+p[6]+0xfff) & ~0xfff
        u.mem_map(begin, end-begin)
        u.mem_write(p[3], data[p[2]:p[2]+p[5]])
    u.mem_map(0x10000000, 0x100000)
    u.mem_map(0x20000000, 0x1000)
    u.mem_map(0x30000000, 0x10000)
    control, tree, leaf, manager, dtos = 0x10000000, 0x10010000, 0x10020000, 0x10030000, 0x10040000
    sentinel, activation, children = 0x20000000, 0x20000010, 0x20000020
    put = lambda address, value: u.mem_write(address, struct.pack('<Q', value))
    put(control+0x1e8, manager)
    put(tree+0x108, leaf)
    put(dtos+0x28, 0x10050000)
    put(leaf, 0x10021000)
    put(0x10021000+0x50, activation)
    put(0x10021000+0x40, children)
    counts = dict(activation=0, children=0, refresh=0)
    shown = []
    def ret(value=None):
        if value is not None: u.reg_write(UC_ARM64_REG_X0, value)
        u.reg_write(UC_ARM64_REG_PC, u.reg_read(UC_ARM64_REG_X30))
    def hook(_u, address, _size, _context):
        if address == 0x4acc5c: ret(kind)  # Original input event kind accessor.
        elif address == 0x4e1a2c: ret(dtos)
        elif address == 0x565be0: ret(0)  # Native shortcut enabled.
        elif address == 0x565ad4: ret(0)  # Off: a short tap opens settings.
        elif address == 0x501120: ret(tree)
        elif address == 0x4e756c:
            counts['refresh'] += 1
            ret()  # Isolate unrelated widget construction/repaint services.
        elif address == 0x4e12c8:
            shown.append(u.reg_read(UC_ARM64_REG_X0))
            ret()
        elif address == activation:
            counts['activation'] += 1
            ret(0)
        elif address == children:
            counts['children'] += 1
            ret(0)
    u.hook_add(UC_HOOK_CODE, hook)
    u.reg_write(UC_ARM64_REG_X0, control)
    u.reg_write(UC_ARM64_REG_X1, 0)
    u.reg_write(UC_ARM64_REG_X2, 0x10060000)
    u.reg_write(UC_ARM64_REG_X3, 8)
    u.reg_write(UC_ARM64_REG_X30, sentinel)
    u.reg_write(UC_ARM64_REG_SP, 0x3000ff00)
    u.emu_start(0x564e48, sentinel, count=2000)
    bound = struct.unpack('<Q', u.mem_read(control+0x390+0x140, 8))[0]
    assert shown == [control+0x390]
    assert bound == leaf and counts['activation'] == 0 and counts['refresh'] == 1
    return dict(event_kind=kind, native_show_count=len(shown), shown_embedded_offset='0x390',
                native_bound_root_offset='0x140', bound_expected_leaf=True,
                leaf_activation_calls=counts['activation'], native_navigator_refresh_calls=counts['refresh'])

def main():
    data = (ROOT/SOURCE).read_bytes()
    assert len(data) == 11874544 and hashlib.sha256(data).hexdigest() == SHA
    po = struct.unpack_from('<Q', data, 32)[0]
    psz, pnum = struct.unpack_from('<HH', data, 54)
    segments = [struct.unpack_from('<IIQQQQQQ', data, po+i*psz) for i in range(pnum)]
    result = dict(level='native instructions executed in a host emulator', camera_accessed=False,
                  hardware_acceptance=False, stock=dict(path=SOURCE, sha256=SHA),
                  cases=[run(data, segments, 1), run(data, segments, 32)],
                  limitation='Peripheral event accessors, tree access, navigator repaint and actual display are mocked; native event branching, root binding and direct Show are executed.')
    out = Path(__file__).with_name('NATIVE_EXECUTION.json')
    out.write_text(json.dumps(result, indent=2)+'\n')
    print(json.dumps(result))

if __name__ == '__main__':
    main()
