#!/usr/bin/env python3
"""Fresh production ARM: native delay route -> real ticket -> native tool paint.

Only OS/TLS/queue delivery, timer service and graphics are service doubles.
cancel.cpp, its atomic ticket/query and pin checks are never stubbed. No device.
"""
from pathlib import Path
import hashlib
import importlib.util
import json
import subprocess
import tempfile

from unicorn.arm64_const import *

ROOT = Path(__file__).resolve().parents[3]


def module(name, path):
    spec = importlib.util.spec_from_file_location(name, path)
    result = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(result)
    return result


old = module('tool107', ROOT / 'analysis/firmware/delay_tools_107/check_production_ui.py')
original = old.original


class Test(old.Test):
    def __init__(self, binary, kind):
        super().__init__(binary, kind)
        # Crucially, execute the newly linked production query, not the107
        # presentation-only backend double inherited from the old fixture.
        del self.service_names[self.symbols['iq4_delay_countdown_107']]
        self.service_names[self.symbols['memcpy']] = 'memcpy'
        self.interface, self.db, self.camera_type, self.stamp = [
            0x30015000 + i * 0x1000 for i in range(4)]
        self.active_thread = self.ui_thread
        self.arms, self.stops, self.abort_notices = [], [], []
        self.panel_writes = []
        self.property_constructors = []
        self.stamp_getter = False
        self.put(self.manager + 8, '<Q', self.ui_thread)
        self.put(self.ui_thread, '<Q', 0xb91f48)
        self.put(self.interface, '<Q', 0xdc2400)
        for offset, value in [(0x608, self.settings), (0x618, self.xf),
                              (0x3a8, self.db), (0x398, self.camera_type),
                              (0x3e0, self.frame + 0xe0),
                              (0x788, self.remote + 8),
                              (0x898, self.interface + 0x4f0)]:
            self.put(self.interface + offset, '<Q', value)
        self.put(self.interface + 0x4f0, '<Q', 0xc24b40)
        self.put(self.db, '<QQQ', 0x9f18e0, 0x9f1920, 0xbc7ce0)
        self.put(self.db + 0xc4, '<I', 1)
        self.put(self.camera_type, '<Q', 0x9f1c50)
        self.put(self.camera_type + 0xc0, '<I', 3)
        for p, name in [(self.settings + 0x2800, 0xbb1618),
                        (self.ttc, 0xbb1638),
                        (self.settings + 0x3890, 0xbb1810)]:
            self.put(p, '<QQQ', 0x9f1c50, 0x9f1cf8, name)
            self.put(p + 0xc4, '<I', 1)
        self.put(self.settings + 0x36d8, '<QQQ', 0xbb1d38, 0xbb1de0, 0xbb17d0)
        self.put(self.settings + 0x36d8 + 0xc0, '<I', int(kind == 1))
        self.put(self.settings + 0x3890 + 0xc0, '<I', 0)
        for p, name in [(self.frame + 0xe0, 0xbf8400),
                        (self.frame + 0x290, 0xbf8438),
                        (self.frame + 0x368, 0xbf8450),
                        (self.frame + 0x440, 0xbf8468),
                        (self.remote, 0xbd4d58)]:
            self.put(p, '<QQQ', 0x9f18e0, 0x9f1920, name)
            self.put(p + 0xc4, '<I', 1)
        self.put(self.frame + 0xe0 + 0xc0, '<B', int(kind == 1))
        for va, name, branch in [
                (0x8f7de4, 'iq4_delay_start_wrapper_105', 0x94000000),
                (0x8f7e10, 'iq4_delay_timer_arm_105', 0x94000000),
                (0x8f8460, 'iq4_delay_tick_wrapper_105', 0x14000000),
                (0x534d3c, 'iq4_delay_fa_control_107', 0x94000000),
                (0x534d6c, 'iq4_delay_fa_control_107', 0x94000000),
                (0x5351f8, 'iq4_delay_fa_control_107', 0x94000000)]:
            delta = self.symbols[name] - va
            assert delta % 4 == 0 and -(1 << 27) <= delta < (1 << 27)
            self.put(va, '<I', branch | ((delta >> 2) & 0x3ffffff))
        # Replace the old presentation fixture's invented Boolean secondary
        # vtable with the actual stock constructor, including all final type
        # assignments and initial payload/notification values.
        for p, name, value in [
                (self.remote, 0xbd4d58, 0),
                (self.frame + 0xe0, 0xbf8400, int(kind == 1)),
                (self.frame + 0x290, 0xbf8438, 0),
                (self.frame + 0x368, 0xbf8450, 0),
                (self.frame + 0x440, 0xbf8468, 0),
                (self.db, 0xbc7ce0, 0)]:
            self.construct_property(0x415354, p, name, value)
        for p, name, value in [
                (self.settings + 0x2800, 0xbb1618, 0),
                (self.ttc, 0xbb1638, 0),
                (self.settings + 0x3890, 0xbb1810, 0)]:
            self.construct_property(0x414a60, p, name, value)

    def construct_property(self, ctor, p, name, value):
        self.run(ctor, [p, name, value, 1])
        boolean = ctor == 0x415354
        expected = (0x9f18e0, 0x9f1988, 0x9f19c8) if boolean else (0x9f1c50, 0x9f1cf8, 0x9f1d38)
        actual = (self.word(p), self.word(p + 8), self.word(p + 0x20))
        assert actual == expected, (hex(ctor), tuple(map(hex, actual)))
        assert self.word(p + 0x10) == name
        assert self.integer(p + 0x18) == 3
        assert self.u.mem_read(p + 0xc0, 1)[0] == value if boolean else self.integer(p + 0xc0) == value
        assert self.integer(p + (0xc4 if boolean else 0xc8)) == 1
        self.property_constructors.append({'constructor': hex(ctor), 'property': hex(p),
                                           'name': hex(name), 'primary_vtable': hex(actual[0]),
                                           'secondary_plus8': hex(actual[1]), 'secondary_plus20': hex(actual[2]),
                                           'initial_value': value})

    def intercept(self, uc, pc, size, context):
        a = [self.u.reg_read(r) for r in original.GPRS]
        if pc == self.symbols.get('memcpy'):
            self.u.mem_write(a[0], bytes(self.u.mem_read(a[1], a[2])))
            self.ret(a[0])
        elif pc in [0x415354, 0x414a60]:
            # Execute stock type construction. The inherited107 fixture
            # substituted415354; this108 check deliberately removes it.
            return
        elif pc == 0x40c424:
            # Base OS mutex construction is an explicit service boundary.
            self.ret(a[0])
        elif pc == 0x70f12c:
            # OS event/name/list construction is doubled, but its name field
            # is installed before the stock derived constructor overwrites
            # both actual secondary tables and initializes native values.
            self.put(a[0] + 8, '<Q', a[1])
            self.ret(a[0])
        elif pc == 0x710b0c:
            self.ret(self.active_thread)
        elif pc == 0x414b28 and a[0] != self.numeric:
            # Execute the original locked UInt getter. Existing lock-service
            # doubles below only replace OS mutexes, not the loaded value.
            return
        elif pc == 0x715948:
            self.arms.append([hex(a[0]), a[1]])
            self.put(a[0] + 0xe8, '<I', 1)
            self.ret()
        elif pc == 0x715974:
            self.stops.append(hex(a[0]))
            self.put(a[0] + 0xe8, '<I', 0)
            self.ret()
        elif pc == 0x70f2f8:
            self.notifications.append(a[0])
            if a[0] == self.frame + 0x448:
                self.abort_notices.append(hex(a[0]))
            self.ret()
        elif pc == self.service and self.stamp_getter:
            self.u.reg_write(UC_ARM64_REG_X1, 0)
            self.ret(0)
        elif pc == 0x4ac144:
            # Original branch decides which panel is visible. This service
            # double records its generic UI visibility operation.
            self.panel_writes.append([hex(a[0]), a[1]])
            self.put(a[0] + 0x6f, '<B', a[1])
            self.ret()
        else:
            super().intercept(uc, pc, size, context)

    def native_frame(self, pc, end, args=()):
        for reg, value in zip(original.GPRS, args):
            self.u.reg_write(reg, value)
        self.u.reg_write(UC_ARM64_REG_SP, self.stack)
        self.u.reg_write(UC_ARM64_REG_LR, self.end)
        self.u.reg_write(UC_ARM64_REG_CPACR_EL1, 3 << 20)
        self.stop_at = [end]
        self.u.emu_start(pc, self.end, count=300000)
        assert self.u.reg_read(UC_ARM64_REG_PC) == end, hex(self.u.reg_read(UC_ARM64_REG_PC))
        assert self.u.reg_read(UC_ARM64_REG_SP) == self.stack
        self.stop_at = None

    def query(self):
        self.active_thread = self.ui_thread
        out = self.root + 0x800
        self.put(out, '<I', 0xdeadbeef)
        self.run(self.symbols['iq4_delay_countdown_107'], [self.remote, out])
        ok = self.u.reg_read(UC_ARM64_REG_X0)
        return self.integer(out) if ok == 1 else None

    def arm(self, ms):
        self.active_thread = self.interface
        self.put(self.remote + 0xc0, '<B', 1)
        self.put(self.settings + 0x2800 + 0xc0, '<I', ms)
        self.put(self.stack + 0x88, '<Q', self.interface)
        self.put(self.stack + 0x250, '<Q', self.remote + 8)
        self.native_frame(0x8f7d68, 0x8f80ec)
        assert self.integer(self.interface + 0x5e0) == ms
        assert self.arms[-1] == [hex(self.interface + 0x4f0), 1000]
        assert self.query() == ms, 'Actual production ticket was not published'

    def tick(self):
        self.active_thread = self.interface
        self.put(self.interface + 0x4f0 + 0xe8, '<I', 0)
        self.put(self.stack + 0x88, '<Q', self.interface)
        self.put(self.stack + 0x250, '<Q', self.interface + 0x4f0)
        self.notifications = []
        self.native_frame(0x8f844c, 0x8f6658)
        notices = list(self.notifications)
        self.active_thread = self.ui_thread
        for event in notices:
            if event == self.ttc + 8:
                self.put(self.child + 0x6d, '<B', 0)
                self.put(self.dialog + 0x6d, '<B', 0)
                self.native_dirty_calls = []
                self.run(0x56e3e4, [self.parent + 0x80, event])
                assert self.u.mem_read(self.child + 0x6d, 1) == b'\1'
                assert self.u.mem_read(self.dialog + 0x6d, 1) == b'\1'
        return [hex(p) for p in notices]

    def paint(self):
        self.active_thread = self.ui_thread
        self.gate = False
        self.numeric_value = 17000
        self.lookup, self.images, self.texts = [], [], []
        self.put(self.box, '<6I', 0, 0, 50, 50, 170, 170)
        self.put(self.clip, '<6I', 0, 0, 0, 0, 800, 480)
        before = bytes(self.u.mem_read(self.parent, 0x2e0)) + bytes(self.u.mem_read(self.child, 0xe8))
        value = self.query()
        self.run(0x549f24, [self.child, self.canvas, self.box, self.clip], self.outbox)
        assert before == bytes(self.u.mem_read(self.parent, 0x2e0)) + bytes(self.u.mem_read(self.child, 0xe8))
        assert self.texts == [str(value // 1000) + 's'] if value else self.texts == ['17s'], self.texts
        assert len(self.images) == 2
        return list(self.texts)

    def fa_waiting_panels(self):
        assert self.kind == 1
        start_panel = self.root + 0x900
        self.put(self.dialog + 0x410, '<Q', self.frame)
        self.put(self.dialog + 0x448, '<Q', self.stamp)
        self.put(self.dialog + 0x3e0, '<Q', start_panel)
        self.put(self.stamp, '<Q', 0x10018000)
        self.put(self.stack + 0x28, '<Q', self.dialog)
        self.stamp_getter = True
        self.native_frame(0x535500, 0x535588)
        self.stamp_getter = False
        assert self.u.mem_read(self.stack + 0x6f, 1) == b'\1'
        assert self.u.mem_read(self.stack + 0x6e, 1) == b'\1'
        self.native_frame(0x5356dc, 0x535740)
        assert self.panel_writes[-2:] == [[hex(start_panel), 1], [hex(self.panel), 0]]
        return {'in_progress': True, 'first_frame_timestamp_zero': True,
                'start_visible': True, 'progress_visible': False,
                'native_predicate_window': ['0x535500', '0x535588'],
                'native_panel_branch': ['0x5356dc', '0x535740']}

    def cancel(self):
        self.active_thread = self.ui_thread
        if self.kind == 1:
            self.native_frame(0x534d6c, 0x534d70, [self.frame + 0x368, 1])
            assert self.u.mem_read(self.frame + 0x500, 1) == b'\1'
            assert self.abort_notices == [hex(self.frame + 0x448)]
        else:
            self.run(self.symbols['iq4_delay_cancel_request_105'], [self.remote])
            assert self.u.reg_read(UC_ARM64_REG_X0) == 1
        assert self.query() is not None
        notices = self.tick()
        assert self.query() is None
        assert self.stops == [hex(self.interface + 0x4f0)]
        assert self.u.mem_read(self.db + 0xc0, 1) == b'\0'
        assert self.u.mem_read(self.remote + 0xc0, 1) == b'\0'
        self.tick()  # An already queued old native observer remains consumed.
        assert self.stops == [hex(self.interface + 0x4f0)]
        assert self.u.mem_read(self.db + 0xc0, 1) == b'\0'
        return {'native_timer_stops': self.stops, 'native_abort_notices': self.abort_notices,
                'actual_ticket_retired': True, 'late_tick_no_capture': True,
                'stop_notifications': notices, 'restored_native_text': self.paint()}


def build(out):
    zig = ROOT / 'build/dependencies/zig-local/zig'
    flags = ['-target', 'aarch64-linux-gnu.2.28', '-std=c++17', '-O2', '-g0',
             '-ffreestanding', '-fno-stack-protector', '-mno-outline-atomics',
             '-fexceptions', '-fno-rtti', '-fPIC', '-ffunction-sections',
             '-fdata-sections', '-fno-omit-frame-pointer', '-fno-optimize-sibling-calls',
             '-Wall', '-Wextra', '-Werror']
    sources = ['tool_ui_107.cpp', 'cancel.cpp', 'tool_ui_wrappers_107.S', 'cancel_wrappers.S']
    objects = []
    rows = []
    for name in sources:
        source = ROOT / 'tools/firmware/delay_capture_98' / name
        obj = out / (name + '.o')
        source_sha = hashlib.sha256(source.read_bytes()).hexdigest()
        command = [str(zig), 'c++', *flags] if name.endswith('.cpp') else [str(zig), 'cc', '-target', 'aarch64-linux-gnu.2.28']
        subprocess.run([*command, '-c', str(source), '-o', str(obj)], check=True)
        assert source_sha == hashlib.sha256(source.read_bytes()).hexdigest()
        objects.append(obj)
        rows.append({'source': str(source.relative_to(ROOT)), 'source_sha256': source_sha,
                     'object_sha256': hashlib.sha256(obj.read_bytes()).hexdigest()})
    contract = json.loads((ROOT / 'analysis/firmware/delay_tools_107/NATIVE_UI_CONTRACT.json').read_text())
    services = ['iq4_native_self_read_01', 'memcmp', 'memcpy', '__gxx_personality_v0',
                '__cxa_begin_catch', '__cxa_end_catch', '__cxa_rethrow', '_Unwind_Resume',
                '_ZSt9terminatev']
    asm = '.text\n' + ''.join('.global ' + n + '\n' + n + ':\n ret\n' for n in services)
    asm += ''.join('.global ' + a['symbol'] + '\n.set ' + a['symbol'] + ',' + a['va'] + '\n' for a in contract['aliases'])
    asm += '.global iq4_delay_native_tick_continue_105\n.set iq4_delay_native_tick_continue_105,0x8f8464\n'
    asm += '.global iq4_delay_native_event_continue_105\n.set iq4_delay_native_event_continue_105,0x8f6658\n'
    (out / 'services.S').write_text(asm)
    elf = out / 'chain.elf'
    subprocess.run([str(zig), 'cc', '-target', 'aarch64-linux-gnu.2.28', '-nostdlib', '-static',
                    *map(str, objects), str(out / 'services.S'),
                    '-Wl,-e,iq4_delay_tool_draw_wrapper_107', '-o', str(elf)], check=True)
    return elf, rows


def main():
    cases = []
    with tempfile.TemporaryDirectory(prefix='iq4-delay-tools108-') as temporary:
        binary, objects = build(Path(temporary))
        for kind in [2, 1]:
            t = Test(binary, kind)
            t.construct_tool()
            t.arm(3000)
            panels = t.fa_waiting_panels() if kind == 1 else None
            observed = [{'counter_ms': t.query(), 'text': t.paint()}]
            t.current = False  # Visible beneath a native modal, no input focus.
            assert t.paint() == ['3s']
            t.tick()
            observed.append({'counter_ms': t.query(), 'text': t.paint()})
            assert observed[-1]['counter_ms'] == 2000
            t.current = True
            cancellation = t.cancel()
            # A genuine new Start replaces the canceled generation.
            t.arm(2000)
            assert t.paint() == ['2s']
            t.tick()
            assert t.query() == 1000 and t.paint() == ['1s']
            t.tick()
            assert t.query() is None and t.u.mem_read(t.db + 0xc0, 1) == b'\1'
            cases.append({'kind': 'native Dual EXP' if kind == 2 else 'native Frame Averaging',
                          'native_initial_remote_route': ['0x8f7d68', '0x8f80ec'],
                          'ticket_query_stubbed': False, 'property_constructors': t.property_constructors,
                          'panels': panels,
                          'observed': observed, 'cancellation': cancellation,
                          'restart_reaches_real_native_commit': True})
    dependencies = [Path(__file__),
                    ROOT / 'analysis/firmware/delay_tools_107/check_production_ui.py',
                    ROOT / 'analysis/firmware/standby_draw_106/check_native_draw.py',
                    ROOT / 'tools/firmware/low_latency_preparation_96/test_timer_ui_abi.py',
                    ROOT / 'tools/firmware/delay_capture_98/cancel_pins.h',
                    ROOT / 'tools/firmware/delay_capture_98/fa_cancel_pins_107.h',
                    ROOT / 'tools/firmware/delay_capture_98/tool_ui_pins_107.h',
                    ROOT / 'tools/firmware/melody_99/shared_pins.h',
                    ROOT / 'build/dependencies/zig-local/zig']
    report = {'level': 'fresh production ARM connected to original native delay/UI instructions',
              'stock_sha256': hashlib.sha256(original.STOCK.data).hexdigest(),
              'dependency_hashes': [{'path': str(p.relative_to(ROOT)),
                                     'sha256': hashlib.sha256(p.read_bytes()).hexdigest()}
                                    for p in dependencies],
              'sources_objects': objects, 'cases': cases,
              'conclusion': 'Real production timer admission, ticket query, cancellation and exact linked FA pins feed both visible native tool buttons; first-frame FA Start remains visible while progress is hidden. Native UInt notification and subscribed observer invalidate the visible child.',
              'limitations': 'OS event/base-mutex construction, TLS/queue delivery, timer service, panel visibility operation and graphics are explicit doubles. Stock derived Bool/UInt constructor assignments/payload initialization, ticket and query execute. No camera, sensor, physical input or actual screen pixels; no FA restore or RAW completion is synthesized.'}
    Path(__file__).with_name('PRODUCTION_CHAIN_EVIDENCE.json').write_text(json.dumps(report, indent=2) + '\n')
    print(json.dumps({'cases': len(cases), 'real_ticket_query': True, 'objects': objects}, indent=2))


if __name__ == '__main__':
    main()
