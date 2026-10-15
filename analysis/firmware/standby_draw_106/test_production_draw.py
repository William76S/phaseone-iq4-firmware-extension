#!/usr/bin/env python3
"""Freshly compile and execute production draw gate with native constructors.

Native construction, attachment and full draw run as original ARM. The actual
production C++ predicate and assembly bridge run as freshly compiled ARM.
Mode/self-read/state/graphics services remain explicit host doubles.
"""
from pathlib import Path
import hashlib
import importlib.util
import json
import struct
import subprocess
import tempfile

from unicorn import UC_HOOK_CODE, UcError
from unicorn.arm64_const import *

ROOT = Path(__file__).resolve().parents[3]
spec = importlib.util.spec_from_file_location('draw106', Path(__file__).with_name('check_native_draw.py'))
draw = importlib.util.module_from_spec(spec)
spec.loader.exec_module(draw)
spec = importlib.util.spec_from_file_location('abi96', ROOT / 'tools/firmware/low_latency_preparation_96/test_timer_ui_abi.py')
abi = importlib.util.module_from_spec(spec)
spec.loader.exec_module(abi)


class Production(draw.Machine):
    def __init__(self, binary, active=1, state=1, delay=0, foreign=False, changed_mode=False):
        super().__init__()
        blob, loads, symbols = abi.elf(binary)
        mapped = {page for lo, hi, _flags in self.u.mem_regions() for page in range(lo, hi+1, 4096)}
        for s in loads:
            for page in range(s[3] & ~4095, (s[3]+s[6]+4095) & ~4095, 4096):
                if page not in mapped:
                    self.u.mem_map(page, 4096)
                    mapped.add(page)
            self.u.mem_write(s[3], blob[s[2]:s[2]+s[5]])
        self.symbols, self.active, self.state = symbols, active, state
        self.delay, self.foreign, self.changed_mode = delay, foreign, changed_mode
        self.active_calls = 0
        self.service_names = {symbols[n]: n for n in
                              ['iq4_standby_active_103', 'iq4_native_self_read_01', 'memcmp']}
        self.guard_calls = []
        self.stopping = None
        self.mutated_pin = False
        self.odd_flags = False
        self.configured_delay = 1000

    def trash_volatile(self, keep=()):
        # Permitted arbitrary caller-register clobber by a conforming service.
        for i in range(1, 19):
            if i not in keep:
                self.u.reg_write(getattr(draw, 'UC_ARM64_REG_X%d' % i), 0xdead000000000000+i)
        for i in range(8):
            self.u.reg_write(getattr(draw, 'UC_ARM64_REG_Q%d' % i), 0xabcdef01020304050607080900000000+i)
        self.u.reg_write(UC_ARM64_REG_NZCV, 0xa0000000)

    def intercept(self, uc, pc, size, context):
        if self.stopping is not None and pc in [0x54a2b4, 0x54a7a0]:
            self.stopping = pc
            self.u.emu_stop()
            return
        if pc in self.service_names:
            name = self.service_names[pc]
            a = [self.u.reg_read(r) for r in draw.GPRS]
            if name == 'iq4_standby_active_103':
                self.active_calls += 1
                result = self.active and not (self.changed_mode and self.active_calls > 1)
            elif name == 'iq4_native_self_read_01':
                try:
                    self.u.mem_write(a[2], bytes(self.u.mem_read(a[1], a[3])))
                    result = 1
                except UcError:
                    result = 0
            elif name == 'memcmp':
                result = int(bytes(self.u.mem_read(a[0], a[2])) != bytes(self.u.mem_read(a[1], a[2])))
            self.trash_volatile()
            self.ret(result)
        elif pc == 0x58661c:
            assert self.u.reg_read(UC_ARM64_REG_X0) == 0x10013000
            self.trash_volatile(keep=(1,))
            self.u.reg_write(UC_ARM64_REG_X1, 0x123456789abcdef0)
            self.ret(self.state)
        elif pc == 0x414b28:
            assert self.u.reg_read(UC_ARM64_REG_X0) == self.numeric
            self.trash_volatile()
            self.ret(self.numeric_value)
        elif pc == self.symbols.get('iq4_standby_button_overlay_106'):
            self.guard_calls.append(self.u.reg_read(UC_ARM64_REG_X0))
        else:
            super().intercept(uc, pc, size, context)

    def install(self, size):
        self.button_size = size
        result = self.construct(size)
        target = self.symbols['iq4_standby_button_draw_wrapper_106']
        delta = target-0x54a2b0
        assert delta % 4 == 0 and -(1<<27) <= delta < 1<<27
        self.put(0x54a2b0, '<I', 0x14000000|((delta>>2)&0x3ffffff))
        self.put(0x10013000, '<Q', 0xbb2078)
        self.put(self.numeric+8, '<QQ', 0x9f1cf8, 0xbb1638)
        self.put(self.parent+0x2cd, '<B', self.delay)
        if self.foreign:
            self.put(self.parent, '<Q', 0xbadbb8)
        if self.odd_flags:
            self.put(self.parent+0xa0, '<B', 1)
            self.put(self.parent+0x2cc, '<B', 0)
        if self.mutated_pin:
            self.put(0x54a2b4, '<I', 0xd503201f)
        return result

    def full_draw(self, elapsed=False):
        hidden = self.active and self.state <= 2 and self.configured_delay<=1000 and not self.delay and not self.foreign and not self.changed_mode and not self.mutated_pin
        # Machine's candidate gate is disabled; actual patched B executes.
        self.gate = False
        self.numeric_value = 0 if elapsed else self.configured_delay
        self.u.mem_write(self.parent+0x2a1, b'17s\0')
        self.put(self.child+0xc0, '<Q', self.parent+0x2a1)
        self.put(self.box, '<6I', 0, 0, 50, 50, 170, 170)
        self.put(self.clip, '<6I', 0, 0, 0, 0, 800, 480)
        self.lookup, self.images, self.texts = [], [], []
        before = bytes(self.u.mem_read(self.parent, 0x2e0)) + bytes(self.u.mem_read(self.child, 0xe8))
        self.run(0x549f24, [self.child, self.canvas, self.box, self.clip], self.outbox)
        after = bytes(self.u.mem_read(self.parent, 0x2e0)) + bytes(self.u.mem_read(self.child, 0xe8))
        assert before == after
        assert self.images == ([{'resource': self.integer(self.child+0xac), 'call': '0x54a2ac'}] if hidden else
                              [{'resource': self.integer(self.child+0xac), 'call': '0x54a2ac'},
                               {'resource': self.integer(self.child+0xa8), 'call': '0x54a610'}])
        expected_text = '17s' if elapsed else str(self.numeric_value//1000)+'s'
        assert self.texts == ([] if hidden else [expected_text]), self.texts
        assert bytes(self.u.mem_read(self.outbox, 24)) == bytes(self.u.mem_read(self.box, 24))
        assert self.guard_calls == [self.child]
        return {'effective_active_service': self.active, 'native_state_service': self.state,
                'button_size': self.button_size,
                'actual_delay': self.delay, 'foreign_parent': self.foreign,
                'configured_delay_ms': self.configured_delay,
                'mode_changed_during_gate': self.changed_mode, 'ui_direction_or_image_differs': self.odd_flags,
                'mutated_pin': self.mutated_pin, 'numeric_branch': not elapsed,
                'hidden': bool(hidden), 'drawn_images': self.images, 'drawn_text': self.texts,
                'controls_and_return_rectangle_unchanged': True,
                'active_queries': self.active_calls}

    def wrapper_abi(self):
        # Stop at exact native continuation, before its first instruction.
        expected_hidden = bool(self.active)
        self.numeric_value = self.configured_delay
        values = {}
        for i in range(31):
            reg = getattr(draw, 'UC_ARM64_REG_X%d' % i)
            values[reg] = 0x0102030405060000+i
            self.u.reg_write(reg, values[reg])
        qvalues = {}
        for i in range(32):
            reg = getattr(draw, 'UC_ARM64_REG_Q%d' % i)
            qvalues[reg] = 0x0123456789abcdef0011223344550000+i
            self.u.reg_write(reg, qvalues[reg])
        self.u.reg_write(UC_ARM64_REG_SP, self.stack)
        self.u.reg_write(UC_ARM64_REG_NZCV, 0x50000000)
        self.u.reg_write(UC_ARM64_REG_CPACR_EL1, 3<<20)
        self.put(self.stack+0x48, '<Q', self.child)
        self.stopping = -1
        self.u.emu_start(self.symbols['iq4_standby_button_draw_wrapper_106'], self.end, count=100000)
        assert self.stopping == (0x54a7a0 if expected_hidden else 0x54a2b4)
        for reg, value in values.items():
            assert self.u.reg_read(reg) == (self.child if reg == UC_ARM64_REG_X2 and not expected_hidden else value), (reg, hex(self.u.reg_read(reg)), hex(value))
        for reg, value in qvalues.items():
            assert self.u.reg_read(reg) == value
        assert self.u.reg_read(UC_ARM64_REG_SP) == self.stack
        assert self.u.reg_read(UC_ARM64_REG_NZCV) == 0x50000000
        assert self.guard_calls == [self.child]
        return {'hidden': expected_hidden, 'continuation': hex(self.stopping),
                'preserved_after_the_specified_clobber': 'X0-X30 except native-required X2 on continue; Q0-Q31; NZCV; SP',
                'predicate_services_clobbered': 'X1-X18, Q0-Q7, NZCV',
                'exact_caller_child_loaded': True}


def build(directory):
    zig = ROOT / 'build/dependencies/zig-local/zig'
    integration = json.loads((ROOT / 'tools/firmware/low_latency_preparation_96/timer_integration.json').read_text())
    (directory/'deps').mkdir()
    timer = directory/'timer.o'
    args = [a.replace('${ROOT}', str(ROOT)).replace('${ZIG}', str(zig)).replace('${OUT}', str(directory)).replace('${OBJECT}', str(timer)) for a in integration['objects'][0]['argv_template']]
    subprocess.run(args, check=True)
    wrapper = directory/'wrapper.o'
    subprocess.run([str(zig), 'cc', '-target', 'aarch64-linux-gnu.2.28', '-c', str(ROOT / 'tools/firmware/low_latency_preparation_96/draw_wrappers.S'), '-o', str(wrapper)], check=True)
    services = directory/'services.S'
    services.write_text('.text\n'+''.join('.global '+n+'\n'+n+':\n ret\n' for n in ['iq4_standby_active_103', 'iq4_native_self_read_01', 'memcmp', '__gxx_personality_v0', '__cxa_begin_catch', '__cxa_end_catch'])+
                        '.global iq4_standby_button_draw_continue_106\n.set iq4_standby_button_draw_continue_106,0x54a2b4\n'+
                        '.global iq4_standby_button_draw_return_106\n.set iq4_standby_button_draw_return_106,0x54a7a0\n')
    binary = directory/'adapter.elf'
    subprocess.run([str(zig), 'cc', '-target', 'aarch64-linux-gnu.2.28', '-nostdlib', '-static', str(timer), str(wrapper), str(services),
                    '-Wl,-e,iq4_standby_button_draw_wrapper_106', '-o', str(binary)], check=True)
    return binary, {p.name: hashlib.sha256(p.read_bytes()).hexdigest() for p in [timer, wrapper, binary]}


def main():
    cases, abi_cases = [], []
    with tempfile.TemporaryDirectory(prefix='iq4-draw106-production-') as name:
        binary, hashes = build(Path(name))
        for size in [100, 170]:
            for state in range(6):
                for elapsed in [False, True]:
                    m = Production(binary, state=state)
                    m.install(size)
                    cases.append(m.full_draw(elapsed))
        for kwargs in [{'active': 0}, {'delay': 1}, {'foreign': True}, {'changed_mode': True}]:
            m = Production(binary, **kwargs)
            m.install(170)
            cases.append(m.full_draw())
        m = Production(binary)
        m.odd_flags = True
        m.install(170)
        cases.append(m.full_draw())
        m = Production(binary)
        m.configured_delay = 17000
        m.install(170)
        cases.append(m.full_draw())
        for active in [0, 1]:
            m = Production(binary, active=active)
            m.install(170)
            abi_cases.append(m.wrapper_abi())
    report = {'level': 'host original native constructor/draw with freshly compiled production ARM predicate and bridge',
              'stock_sha256': hashlib.sha256(draw.STOCK.data).hexdigest(), 'fresh_objects_sha256': hashes,
              'draw_cases': cases, 'abi_cases': abi_cases,
              'conclusion': 'The production bridge skips foreground symbol and both native text branches only for approved effective Always On controls; ordinary/paused, Delay, Black Ref and sequence rendering remains original. Control bytes, return rectangle and caller ABI survive aggressive conforming service clobbers.',
              'limitation': 'Mode, StateTime, self-read, font and canvas services are doubles. C++ exception unwinding is not executed here; personality/catch imports are unused stubs. Only Q0-Q7 are actively clobbered; the remaining SIMD registers are measured unchanged but not forced to change. The native draw contains no SIMD live values at this callsite. Small-button asset 1339 pixels have not been decoded. No device display, capture, electrical timing or firmware acceptance.'}
    out = Path(__file__).with_name('PRODUCTION_DRAW_EVIDENCE.json')
    out.write_text(json.dumps(report, indent=2)+'\n')
    print(json.dumps({'draw_cases': len(cases), 'abi_cases': len(abi_cases), 'fresh_objects_sha256': hashes,
                      'output': str(out.relative_to(ROOT))}, indent=2))


if __name__ == '__main__':
    main()
