#!/usr/bin/env python3
"""Hash-bound FA cancellation evidence; original ARM, explicit service doubles.

Run with build/native-audit-env/bin/python. --check verifies the frozen JSON
without writing it. No camera, sensor, capture completion or RAW is simulated.
"""
from pathlib import Path
import argparse
import hashlib
import importlib.util
import json
import struct

ROOT = Path(__file__).resolve().parents[3]
spec = importlib.util.spec_from_file_location(
    'native96', ROOT / 'analysis/firmware/low_latency_preparation_96/inspect_native.py')
native = importlib.util.module_from_spec(spec)
spec.loader.exec_module(native)

WINDOWS = [
    ('fa_group_constructor', 0x685a64, 0x685b4c),
    ('main_fa_in_progress_argument', 0x41ecb0, 0x41ecf0),
    ('interface_fa_in_progress_binding', 0x8f56ec, 0x8f56f8),
    ('mode_setting_constructor_call', 0x57f624, 0x57f648),
    ('mode_dto_constructor', 0x581ff8, 0x58204c),
    ('mode_virtual_getter_pointer', 0xbb1d78, 0xbb1d80),
    ('mode_locked_uint32_getter', 0x584d54, 0x584d88),
    ('current_frame_constructor_call', 0x57f66c, 0x57f690),
    ('current_frame_reset_on_fa_start', 0x79ff5c, 0x79ff74),
    ('main_fa_handler_global_remote_argument', 0x41ea10, 0x41ea74),
    ('fa_handler_global_remote_binding', 0x79f360, 0x79f36c),
    ('fa_ready_publish_one_global_remote', 0x79fde4, 0x79fe38),
    ('fa_abort_event_consumer', 0x79fbb0, 0x79fc54),
    ('fa_stop_event_consumer', 0x79fcf8, 0x79fd94),
    ('fa_abort_begin_native_restore', 0x79fe38, 0x79fe98),
    ('fa_native_restore_values', 0x79ffd0, 0x7a0054),
    ('fa_native_phase_timer_transitions', 0x7a0340, 0x7a03bc),
    ('fa_ui_abort_and_stop_action', 0x534cc8, 0x534d74),
    ('fa_ui_close_abort_action', 0x5351e8, 0x5351fc),
    ('ui_root_xf_group_binding', 0x53f6a0, 0x53f6b0),
    ('main_dual_global_remote_argument', 0x41ae78, 0x41aeb0),
    ('dual_group_global_remote_binding', 0x69b194, 0x69b1ac),
    ('techcam_existing_delay_route', 0x8f7dd4, 0x8f7e18),
    ('fa_body_dispatch', 0x79c4d4, 0x79c558),
]


def original_checks(stock):
    pointer = lambda p: struct.unpack('<Q', stock.span(p, 8))[0]
    word = lambda p: struct.unpack('<I', stock.span(p, 4))[0]
    text = lambda p: stock.span(p, 100).split(b'\0')[0].decode()
    typename = lambda v: text(pointer(pointer(v - 8) + 8))
    assert typename(0xbf8660) == '24FrameAveragingEventGroup'
    assert typename(0xbb1d38) == '11OsDataEventI18FrameAveragingModeE'
    assert typename(0xbd5758) == '12XfEventGroup'
    assert pointer(0xbb1d78) == 0x584d54
    assert word(0x584d6c) == 0xb940c000  # ldr w0, [self,+c0]
    assert word(0x8f56f4) == 0xf901f001  # exact I+3e0 pointer store
    assert word(0x41ecb4) == 0x9103814a  # FA base +e0
    assert word(0x41ecec) == 0xf90063ea  # native overflow argument +c0
    hooks = []
    for va, expected in [(0x534d3c, '1d7ffb97'), (0x534d6c, '117ffb97'),
                         (0x5351f8, 'ee7dfb97')]:
        old = stock.span(va, 4).hex()
        assert old == expected
        w = word(va)
        assert w >> 26 == 0x25
        delta = w & 0x3ffffff
        if delta & 0x2000000:
            delta -= 0x4000000
        assert va + 4 * delta == 0x4149b0
        hooks.append({'va': hex(va), 'oldhex': old, 'original': '0x4149b0'})
    return hooks


def execute_abort_restore(stock):
    machine = native.Emulator(stock)
    h, fa, settings, sensor, done, abort, quiet = [
        native.OBJECTS + offset for offset in
        [0x1000, 0x2000, 0x4000, 0x9000, 0xa000, 0xb000, 0xc000]]
    for p in [done, abort, quiet, fa + 0x440, fa + 0x368, fa + 0xe0]:
        machine.put(p, '<Q', 0x9f18e0)
        machine.put(p + 0xc0, '<B', int(p in [fa + 0x440, fa + 0xe0]))
    machine.put(h, '<Q', 0xd74a78)
    for offset, pointer in [(0x20, sensor), (0x28, settings), (0x30, fa),
                            (0x40, done), (0x50, abort), (0x58, quiet)]:
        machine.put(h + offset, '<Q', pointer)
    machine.put(h + 0x158, '<I', 2)
    machine.put(h + 0x168, '<I', 7)
    machine.put(h + 0x170, '<I', 42)
    machine.put(h + 0x16c, '<B', 0)
    operations = []
    labels = {quiet: 'AbortMsgDisabled', abort: 'DbAbortCapture',
              fa + 0xe0: 'FrameAveragingInProgress',
              settings + 0x36d8: 'FrameAveragingMode',
              settings + 0x828: 'saved BlackControl', sensor + 0xe8: 'saved shutter',
              settings + 0x670: 'saved TechCamES', h + 0x68: 'native FA restore timer'}

    def reg(index):
        return machine.u.reg_read(index)

    def event():
        machine.ret(reg(native.UC_ARM64_REG_X0) + 8)

    def getter():
        machine.ret(machine.get(reg(native.UC_ARM64_REG_X0) + 0xc0, '<B'))

    def value_set(kind, boolean=False):
        p = reg(native.UC_ARM64_REG_X0)
        value = reg(native.UC_ARM64_REG_X1)
        if boolean:
            value &= 1
            machine.put(p + 0xc0, '<B', value)
        operations.append({'operation': kind, 'binding': labels[p], 'value': value})
        machine.ret()

    for address in [0x417fe4, 0x4173b0, 0x45ac24]:
        machine.stubs[address] = event
    machine.stubs[0x41497c] = getter
    machine.stubs[0x4149b0] = lambda: value_set('native bool setter', True)
    for address in [0x584d88, 0x453274, 0x40c8b4]:
        machine.stubs[address] = lambda: value_set('native setting setter')
    machine.stubs[0x715948] = lambda: value_set('native timer Start milliseconds')
    for address in [0x74649c, 0x74654c]:
        machine.stubs[address] = lambda: machine.ret()
    machine.allowed = [(0x79f600, 0x7a03bc)]
    machine.run(0x79f600, h, fa + 0x448)
    assert machine.get(h + 0x158, '<I') == 3
    assert machine.get(fa + 0xe0 + 0xc0, '<B') == 0
    assert machine.get(abort + 0xc0, '<B') == machine.get(quiet + 0xc0, '<B') == 1
    abort_operations = operations[:]
    operations.clear()
    machine.run(0x79f600, h, h + 0x70)
    assert machine.get(h + 0x158, '<I') == 0
    assert operations == [
        {'operation': 'native setting setter', 'binding': 'saved BlackControl', 'value': 7},
        {'operation': 'native setting setter', 'binding': 'saved shutter', 'value': 42},
        {'operation': 'native bool setter', 'binding': 'saved TechCamES', 'value': 0}]
    return {'entry': '0x79f600', 'abort_event': 'FrameGroup+0x448',
            'before_phase': 2, 'after_abort_phase': 3, 'abort_operations': abort_operations,
            'after_restore_timer_phase': 0, 'restore_operations': operations,
            'service_doubles': ['property event accessor/getter/setter', 'timer Start', 'logging'],
            'native_executed': ['FA original event dispatch', 'native Abort consumer',
                                'native phase-3 transition', 'native saved-value restoration'],
            'not_simulated': ['camera', 'sensor', 'CM capture', 'RAW', 'Done/completion']}


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--check', action='store_true')
    args = parser.parse_args()
    stock = native.Image(ROOT / 'analysis/firmware/extracted/P1Linux_6.03.21.bin')
    hooks = original_checks(stock)
    report = {
        'level': 'offline original ARM plus immutable static identity',
        'camera_accessed': False, 'hardware_acceptance': False,
        'original': {'path': 'analysis/firmware/extracted/P1Linux_6.03.21.bin',
                     'bytes': len(stock.data), 'sha256': hashlib.sha256(stock.data).hexdigest()},
        'checker_sha256': hashlib.sha256(Path(__file__).read_bytes()).hexdigest(),
        'fields': {
            'interface_fa_progress': {'pointer': 'I+0x3e0', 'target': 'FrameGroup+0xe0',
                                      'group_vtable': '0xbf8660', 'name': '0xbf8400'},
            'fa_start': {'object': 'FrameGroup+0x290', 'name': '0xbf8438'},
            'fa_stop': {'object': 'FrameGroup+0x368', 'name': '0xbf8450',
                        'meaning': 'Native request to finish existing averaging; not pre-capture cancellation.'},
            'fa_abort': {'object': 'FrameGroup+0x440', 'name': '0xbf8468'},
            'mode': {'object': '*(I+0x608)+0x36d8', 'name': '0xbb17d0',
                     'vtable': '0xbb1d38', 'event_vtable': '0xbb1de0',
                     'rtti': '11OsDataEventI18FrameAveragingModeE',
                     'getter_slot': 'vtable+0x40', 'getter': '0x584d54',
                     'current_payload': 'object+0xc0 uint32_t', 'capture_value': 1},
            'current_frame': {'object': '*(I+0x608)+0x3890', 'name': '0xbb1810',
                              'vtable': '0x9f1c50', 'getter': '0x414b28',
                              'native_start_reset': 0, 'first_delay_scope_value': 0},
            'global_remote': {'object': '*(I+0x618)+0xe0', 'group_vtable': '0xbd5758',
                              'ui_binding': 'UiDialogManager root+0x40 -> XfEventGroup'},
        },
        'ui_action_setters': hooks,
        'native_execution': execute_abort_restore(stock),
        'windows': [{'name': name, 'va': hex(lo), 'end_exclusive': hex(hi), 'bytes': hi-lo,
                     'prebytes': stock.span(lo, hi-lo).hex(),
                     'sha256': hashlib.sha256(stock.span(lo, hi-lo)).hexdigest()}
                    for name, lo, hi in WINDOWS],
        'scope': 'Both tools ultimately publish the existing GlobalRemote. Do not add another delay. Only a won Waiting ticket for the frozen first-FA-frame alias may translate cancellation to native FA Abort. Committed/native Stop, RAW and Black Ref retain original processing.',
        'limitations': 'Service doubles are not hardware acceptance. FA internal frames are handled in the same native CM body; no per-internal-frame Remote publication was found in the examined FA handler/body dispatch. CurrentFrame==0 conservatively restricts the new Abort alias.',
    }
    output = Path(__file__).with_name('EVIDENCE.json')
    if args.check:
        assert json.loads(output.read_text()) == report, 'Frozen evidence differs'
    else:
        output.write_text(json.dumps(report, indent=2) + '\n')
    print(json.dumps({'result': 'PASS', 'native_abort_phases': [2, 3, 0],
                      'static_windows': len(WINDOWS), 'evidence': str(output.relative_to(ROOT))}))


if __name__ == '__main__':
    main()
