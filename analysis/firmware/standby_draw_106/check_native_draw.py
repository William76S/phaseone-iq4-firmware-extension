#!/usr/bin/env python3
"""Execute stock capture-control construction and its drawing under Unicorn.

OS, property subscription, image/font/canvas services are explicit doubles.
The control/child base constructors, native attachment, original draw branches,
and the candidate layer skip are original ARM instructions. No device claim.
"""
from pathlib import Path
import hashlib
import importlib.util
import json
import struct

from unicorn import Uc, UC_ARCH_ARM64, UC_MODE_ARM, UC_HOOK_CODE
from unicorn.arm64_const import *

ROOT = Path(__file__).resolve().parents[3]
spec = importlib.util.spec_from_file_location(
    'native96', ROOT / 'analysis/firmware/low_latency_preparation_96/inspect_native.py')
native = importlib.util.module_from_spec(spec)
spec.loader.exec_module(native)
STOCK = native.Image(ROOT / 'analysis/firmware/extracted/P1Linux_6.03.21.bin')
GPRS = [UC_ARM64_REG_X0, UC_ARM64_REG_X1, UC_ARM64_REG_X2, UC_ARM64_REG_X3,
        UC_ARM64_REG_X4, UC_ARM64_REG_X5, UC_ARM64_REG_X6, UC_ARM64_REG_X7]


class Machine:
    def __init__(self):
        self.u = Uc(UC_ARCH_ARM64, UC_MODE_ARM)
        pages = sorted({p for s in STOCK.loads
                        for p in range(s[3] & ~4095, (s[3] + s[6] + 4095) & ~4095, 4096)})
        start = last = pages[0]
        for p in pages[1:] + [pages[-1] + 8192]:
            if p != last + 4096:
                self.u.mem_map(start, last + 4096 - start)
                start = p
            last = p
        for s in STOCK.loads:
            self.u.mem_write(s[3], STOCK.data[s[2]:s[2]+s[5]])
        self.parent, self.child, self.dto, self.numeric = [0x10000000 + i*0x1000 for i in range(4)]
        self.canvas, self.box, self.clip, self.outbox = [0x10004000 + i*0x1000 for i in range(4)]
        self.stack, self.end = 0x20008000, 0x20010000
        self.u.mem_map(self.parent, 0x20000)
        self.u.mem_map(self.stack - 0x8000, 0x20000)
        self.lookup, self.images, self.texts, self.native = [], [], [], []
        self.gate = False
        self.numeric_value = 17000
        self.texture = 0x10009000
        self.fonts = 0x1000a000
        self.service = 0x1001f000
        self.put(self.service, '<I', 0xd65f03c0)
        for at in range(0x10010000, 0x10015000, 0x1000):
            self.put(at, '<Q', 0x10018000)
        self.put(0x10018000+0x10, '<Q', self.service)
        self.put(0x10018000+0x40, '<Q', self.service)
        self.put(self.numeric, '<Q', 0x9f1c50)
        self.u.hook_add(UC_HOOK_CODE, self.intercept)

    def put(self, p, fmt, *values):
        self.u.mem_write(p, struct.pack(fmt, *values))

    def word(self, p):
        return struct.unpack('<Q', self.u.mem_read(p, 8))[0]

    def integer(self, p):
        return struct.unpack('<I', self.u.mem_read(p, 4))[0]

    def ret(self, value=0):
        self.u.reg_write(UC_ARM64_REG_X0, value & 0xffffffffffffffff)
        self.u.reg_write(UC_ARM64_REG_PC, self.u.reg_read(UC_ARM64_REG_LR))

    def intercept(self, _uc, pc, _size, _context):
        a = [self.u.reg_read(r) for r in GPRS]
        if pc in [0x56d590, 0x549d78, 0x4ab740, 0x70c3f4, 0x4ab898,
                  0x70c6c8, 0x70c9bc, 0x549f24, 0x54a2b0, 0x54a7a0]:
            self.native.append(hex(pc))
        if pc == 0x54a2b0 and self.gate:
            # Candidate UI-only gate: layer boundary after base circle.
            # This is a control-flow model, not a compiled production adapter.
            self.u.reg_write(UC_ARM64_REG_PC, 0x54a7a0)
        elif pc == 0x409e60:
            assert a[0] == 0xe8
            self.ret(self.child)
        elif pc == 0x415354:
            self.put(a[0], '<Q', 0x10018000)
            self.ret(a[0])
        elif pc in [0x70fe3c, 0x715800, 0x70fed8, 0x4acf88]:
            self.ret(a[0])
        elif pc in [0x45ac24, 0x417fe4, self.service]:
            self.ret(0x1001e000)
        elif pc == 0x457940:
            self.u.mem_write(a[0], bytes(self.u.mem_read(a[1], 8)))
            self.ret(a[0])
        elif pc == 0x457d54:
            self.u.mem_write(a[0], bytes(self.u.mem_read(a[1], 24)))
            self.ret(a[0])
        elif pc == 0x457ca4:
            self.ret()
        elif pc == 0x4600e0:
            self.ret(a[0] if self.integer(a[0]) < self.integer(a[1]) else a[1])
        elif pc in [0x470d60, 0x4702b8, 0x471a68]:
            raise AssertionError('Unexpected procedural replacement of native shutter images')
        elif pc == 0x480ab0:
            self.lookup.append(a[1])
            self.put(a[2], '<6I', 0, 0, 0, 0, 170, 170)
            self.ret(1)
        elif pc == 0x4782e8:
            self.images.append({'resource': self.lookup[-1], 'call': hex(self.u.reg_read(UC_ARM64_REG_LR)-4)})
            self.ret()
        elif pc == 0x6b99b4:
            self.ret(0x1000b000)
        elif pc == 0x414b28:
            assert a[0] == self.numeric
            self.ret(self.numeric_value)
        elif pc == 0x409f30:
            assert a[1] == 10 and bytes(self.u.mem_read(a[2], 4)) == b'%ds\0'
            text = str(a[3]).encode()+b's'
            self.u.mem_write(a[0], text+b'\0')
            self.ret(len(text))
        elif pc == 0x47b1cc:
            self.texts.append(bytes(self.u.mem_read(a[7], 32)).split(b'\0')[0].decode())
            self.ret()

    def run(self, start, args, x8=None):
        for r, v in zip(GPRS, args):
            self.u.reg_write(r, v)
        self.u.reg_write(UC_ARM64_REG_SP, self.stack)
        self.u.reg_write(UC_ARM64_REG_LR, self.end)
        self.u.reg_write(UC_ARM64_REG_CPACR_EL1, 3<<20)
        if x8 is not None:
            self.u.reg_write(UC_ARM64_REG_X8, x8)
        self.u.emu_start(start, self.end, count=100000)
        assert self.u.reg_read(UC_ARM64_REG_PC) == self.end
        assert self.u.reg_read(UC_ARM64_REG_SP) == self.stack

    def construct(self, size):
        # Four overflow arguments: running sequence, delay/property, state,
        # border flag. Constructor reads the native overflow ABI positions.
        self.put(self.stack, '<QQQQB', 0x10010000, 0x10011000,
                 0x10012000, 0x10013000, 0)
        self.run(0x56d590, [self.parent, size, size, 0x10014000,
                            self.texture, self.fonts, 0x10010000, self.numeric])
        assert self.word(self.parent) == 0xbadbb0
        assert self.word(self.parent+0x80) == 0xbadd10
        assert self.word(self.parent+0x98) == self.child
        assert self.word(self.child) == 0xba6ef8
        assert self.word(self.child+8) == self.parent
        assert self.word(self.parent+0x10) == self.child
        assert self.word(self.child+0x98) == self.numeric
        assert self.word(self.parent+0x280) == self.numeric
        assert self.u.mem_read(self.parent+0xa0, 1) == b'\0'
        assert self.u.mem_read(self.parent+0x2cc, 2) == b'\1\0'
        assert self.u.mem_read(self.child+0xe0, 1) == b'\0'
        return {'size': size, 'primary_vtable': hex(self.word(self.parent)),
                'secondary_vtable': hex(self.word(self.parent+0x80)),
                'child_vtable': hex(self.word(self.child)),
                'child_is_native_attached': self.word(self.child+8) == self.parent,
                'base_image': self.integer(self.child+0xac),
                'foreground_image': self.integer(self.child+0xa8),
                'foreground_enabled_selection': self.u.mem_read(self.child+0xe0, 1).hex(),
                'image_status': self.u.mem_read(self.parent+0xa0, 1).hex(),
                'direction_delay': self.u.mem_read(self.parent+0x2cc, 2).hex()}

    def draw(self, gate, elapsed=False):
        self.gate = gate
        self.numeric_value = 0 if elapsed else 17000
        self.u.mem_write(self.parent+0x2a1, b'17s\0')
        self.put(self.child+0xc0, '<Q', self.parent+0x2a1)
        self.put(self.box, '<6I', 0, 0, 50, 50, 170, 170)
        self.put(self.clip, '<6I', 0, 0, 0, 0, 800, 480)
        self.lookup, self.images, self.texts = [], [], []
        before = bytes(self.u.mem_read(self.parent, 0x2e0)) + bytes(self.u.mem_read(self.child, 0xe8))
        self.run(0x549f24, [self.child, self.canvas, self.box, self.clip], self.outbox)
        after = bytes(self.u.mem_read(self.parent, 0x2e0)) + bytes(self.u.mem_read(self.child, 0xe8))
        assert before == after
        assert self.images == ([{'resource': self.integer(self.child+0xac), 'call': '0x54a2ac'}] if gate else
                              [{'resource': self.integer(self.child+0xac), 'call': '0x54a2ac'},
                               {'resource': self.integer(self.child+0xa8), 'call': '0x54a610'}])
        assert self.texts == ([] if gate else ['17s'])
        assert bytes(self.u.mem_read(self.outbox, 24)) == bytes(self.u.mem_read(self.box, 24))
        return {'gate_model': gate, 'numeric_branch': not elapsed, 'images': self.images,
                'text': self.texts, 'control_and_child_memory_unchanged': True,
                'output_rect_unchanged': True}


def main():
    cases = []
    for size in [100, 170]:
        machine = Machine()
        constructed = machine.construct(size)
        cases.append({'constructed': constructed,
                      'draws': [machine.draw(gate, elapsed) for gate in [False, True]
                                for elapsed in [False, True]]})
    report = {
        'level': 'offline original ARM construction, attachment and draw with explicit service doubles',
        'stock_sha256': hashlib.sha256(STOCK.data).hexdigest(),
        'candidate_gate': {'site': '0x54a2b0', 'before': STOCK.span(0x54a2b0, 4).hex(),
                           'native_continue': '0x54a2b4', 'hidden_continue': '0x54a7a0',
                           'meaning': 'Base native circle has been drawn; skip foreground shutter symbol and both numeric/elapsed text paths only.'},
        'cases': cases,
        'conclusion': 'The existing parent/child identity guards match actual original construction. The native foreground image is independent of the formatted text, and the proposed layer skip preserves the base circle and native output rectangle without modifying controls, properties or timers.',
        'limitations': 'The gate is a control-flow model, not production adapter or real ownership. No hardware predicate/timing/capture/RAW observation.'}
    out = Path(__file__).with_name('NATIVE_DRAW_EVIDENCE.json')
    out.write_text(json.dumps(report, indent=2)+'\n')
    print(json.dumps({'constructors': len(cases), 'draw_cases': 8, 'output': str(out.relative_to(ROOT))}, indent=2))


if __name__ == '__main__':
    main()
