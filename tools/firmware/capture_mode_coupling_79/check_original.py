#!/usr/bin/env python3
"""Verify the original dialog dispatch ABI and the RAW-mode launch boundary.

This checks the pinned original ELF, not a camera or a mocked image pipeline.
Usage: python3 check_original.py path/to/P1Linux_6.03.21.bin
"""
import hashlib
import json
from pathlib import Path
import struct
import sys


def main():
    if len(sys.argv) != 2:
        raise SystemExit('usage: check_original.py ORIGINAL_P1LINUX_6.03.21')
    stock = Path(sys.argv[1]).read_bytes()
    expected = '9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb'
    assert hashlib.sha256(stock).hexdigest() == expected, 'wrong original application'

    def word(va):
        return struct.unpack_from('<I', stock, va - 0x400000)[0]

    def pointer(va):
        return struct.unpack_from('<Q', stock, va - 0x400000)[0]

    def name(vtable):
        typeinfo = pointer(vtable - 8)
        address = pointer(typeinfo + 8) - 0x400000
        return stock[address:stock.index(b'\0', address)].decode('ascii')

    assert name(0xb8f358) == '15UiDialogManager'
    assert name(0xba1d98) == '25UiIQ4FrameAveragingDialog'
    assert name(0xba2608) == '23UiIQ4DualExposureDialog'
    assert name(0xb9b598) == '18UiIQ4MessageDialog'
    assert pointer(0xb8f358 + 0x28) == 0x4e28f8
    # x0=manager, x1=dialog, x2=original manager.show method. The single BLR
    # becomes BL wrapper; wrapper preserves original delegate for other pages.
    dispatch = [0xf9405803, 0xf9400fe0, 0xf9405800, 0xf9400000,
                0x9100a000, 0xf9400002, 0xf9400fe1, 0xaa0303e0, 0xd63f0040]
    assert [word(0x4e12d8 + i * 4) for i in range(len(dispatch))] == dispatch
    for vtable, opened, closed in ((0xba1d98, 0x534f00, 0x53514c),
                                   (0xba2608, 0x537b48, 0x537e8c)):
        assert pointer(vtable + 0x148) == 0x4e12c8
        assert pointer(vtable + 0x150) == 0x4e1320
        assert pointer(vtable + 0x170) == opened
        assert pointer(vtable + 0x178) == closed
    # Actual event callbacks request the generic show function through +148.
    for site in (0x535bf0, 0x53807c):
        assert word(site - 12) == 0x91052000
        assert word(site) == 0xd63f0020
    # Native manager.show calls dialog.open (+170) only after dispatch returns
    # into the original manager. Refusal happens before RAW mode configuration.
    assert word(0x4e2960) == 0x9105c000
    assert word(0x4e296c) == 0xd63f0020
    # Intrusive dialog lists: manager +40/+68 -> +8 list -> +8 sentinel;
    # getter returns node data +18, next pointer +8, no UI/catalog mutation.
    assert word(0x4e4dfc) == 0x91002000
    assert word(0x70bc2c) == 0x91002000
    assert word(0x4e4e20) == 0xf9400c00
    # MessageDialog deleting destructor supplies the original exact size.
    deleting = pointer(0xb9b598 + 8)
    assert deleting == 0x4f8fc0
    assert word(deleting + 0x14) == 0xd2804301
    # This dialog uses the original 800 x 480 logical canvas, unlike a
    # normalized popup canvas. Keep its native controls and exact sizes.
    assert word(0x4e10e4) == 0x52803c02  # h=480, native UiControl ctor
    assert word(0x4e10e8) == 0x52806401  # w=800
    assert word(0x522a68) == 0x52803702  # text panel h=440
    assert word(0x522a6c) == 0x52804c81  # text panel w=612
    assert word(0x522ab4) == 0x52801502  # stock panel x=168 (icon column)
    assert word(0x522bcc) == 0x52802482  # text label h=292
    assert word(0x522bd0) == 0x52804c81  # text label w=612
    assert word(0x522c10) == 0x52800164  # stock text flags=11: bottom anchor
    assert word(0x522a34) == 0x52802983  # confirmation y=332
    assert word(0x522a38) == 0x52800282  # confirmation x=20 (left column)
    # The native placement method changes only x, y, flags and inset. It
    # neither resizes the controls nor inserts their intrusive nodes again.
    for address, expected_word in ((0x4ab9a4,0xb9003001),(0x4ab9b0,0xb9003401),
                                  (0x4ab9bc,0xb9004401),(0x4ab9c8,0xb9004801)):
        assert word(address) == expected_word
    # Rect projection distinguishes bottom-only bit 8 (flags 11) from top
    # bit 4; flags 3 fill horizontally and preserve the explicit y/height.
    assert word(0x4abc50) == 0x121d0000  # flags & 8
    assert word(0x4abc6c) == 0x0b000021  # parent y + h
    assert word(0x4abc84) == 0xb9000e60  # projected y
    assert word(0x522f08) == 0x3904201f  # error-code setter 0 empties +108
    assert word(0x4ac18c) == 0x3901bc01  # native visible setter stores +6f
    # Native text explicitly splits '\n'. It does not wrap a long single
    # line to the label width; catalogue explanations therefore supply lines.
    assert word(0x4ad544) == 0x7100281f  # compare byte with newline (10)
    assert word(0x4ad548) == 0x540002c1  # non-newline skips line split
    # MessageDialog's secondary key interface has an inert tap handler.
    # CommonDialog maps key 0 to its Back callback; patch only our warning's
    # secondary vtable, preserving native hold callbacks and destructors.
    assert [pointer(0xb9b780+i*8) for i in range(7)] == [
        2**64-128,0xb9b818,0x4c1248,0x4c1264,0x4c1288,0x4f8fb0,0x4f8ff0]
    assert word(0x4fa734) == 0x7100001f  # cmp key, 0
    assert word(0x4fa738) == 0x540000c0  # key 0 -> Back branch
    assert word(0x4fa758) == 0x91070000  # primary vtable +1c0
    def target(va):
        instruction = word(va)
        assert instruction >> 26 == 0x25, 'expected original BL'
        delta = instruction & 0x3ffffff
        if delta & 0x2000000:
            delta -= 0x4000000
        return va + delta * 4

    # Frame's state-zero handler dispatches Start to the original sequence
    # setup. The refusal leaves its state zero and precedes every write there.
    assert name(0xd74a78) == '26FrameAveragingEventHandler'
    assert word(0x79f8a0) == 0xf9400fe0
    assert word(0x79f8a4) == 0x9400017d
    assert target(0x79f8a4) == 0x79fe98
    assert target(0x79fedc) == 0x4149b0  # InProgress true, after the gate
    assert target(0x79ffbc) == 0x7a02a0  # state becomes 1, after the gate
    assert word(0x685af0) == 0x910a4004  # Frame Start property +290
    assert word(0x685af4) == 0x52800003  # trigger kind 0, repeated true not suppressed
    assert target(0x685b08) == 0x415354
    # Native CM thread calls its observer before the sequence locks. This
    # retains the original event pointer and delegate in x1/x2 respectively.
    assert name(0xd73008) == '14CaptureManager'
    assert pointer(0xd73008 + 0x18) == 0x79cb08
    assert [word(0x792d3c + i * 4) for i in range(5)] == [
        0xf9400262, 0xf9400401, 0xaa1303e0, 0xf9400c42, 0xd63f0040]
    # A node-ready event can set Ready and enter Start in this SAME callback.
    # Gating only a Start event or an already-true Ready bit would miss it.
    assert word(0x79cb68) == 0x91230276  # CM +8c0 pending Start
    assert word(0x79cb6c) == 0x394302c0  # its bool +c0
    assert word(0x79cc34) == 0x390302e0  # Ready becomes true
    assert target(0x79cc3c) == 0x70f2f8
    assert word(0x79cc44) == 0x17ffffc9  # back to pending Start check
    assert target(0x79cc70) == 0x712130  # first sequence lock, after the gate
    # Dual native activation and typed SensorOperationMode identify exactly
    # the original Dual tool. Black Ref and ordinary RAW capture are outside.
    assert name(0xbffb50) == '22DualExposureEventGroup'
    assert name(0xbb33f8) == '11OsDataEventI26SensorOperationModeSettingE'
    assert pointer(0xbb33f8 + 0x40) == 0x58fb7c
    assert word(0x537c64) == 0x52800061  # native sensor mode 3
    assert target(0x537c68) == 0x538d0c
    # Bool false is stored before notification can throw. Its preceding
    # stock guard construction is only a vtable store, with no throwing call.
    assert target(0x4149c8) == 0x40c310
    assert target(0x40c320) == 0x40c2a0
    assert all(word(a) >> 26 != 0x25 for a in range(0x40c2a0, 0x40c2c4, 4))
    assert word(0x414a00) == 0x39030001
    assert target(0x414a20) == 0x70f2f8
    # Owned native UI wake has the same OsEvent/Observer ABI already used by
    # the recording source. No LV or recording initialization is required.
    assert name(0xc237a0) == '7OsEvent'
    assert word(0x70f288) == 0xd2801701  # native event deleting size 0xb8
    assert word(0x70fe64) == 0xf9000401  # observer queue +8
    assert word(0x70fe70) == 0xf9000801  # observer name +16
    print(json.dumps({
        'level': 'static', 'camera_accessed': False, 'hardware_acceptance': False,
        'original_sha256': expected,
        'dispatch': {'va': '0x4e12f8', 'old_hex': '40003fd6', 'new_kind': 'BL',
                     'target': 'iq4_capture_mode_show_79',
                     'arguments': ['x0 manager', 'x1 dialog', 'x2 original method']},
        'start_dispatches': [
            {'va': '0x79f8a4', 'old_hex': '7d010094', 'new_kind': 'BL',
             'target': 'iq4_capture_frame_start_79', 'original': '0x79fe98',
             'arguments': ['x0 FrameAveragingEventHandler']},
            {'va': '0x792d4c', 'old_hex': '40003fd6', 'new_kind': 'BL',
             'target': 'iq4_capture_manager_event_79', 'original': '0x79cb08',
             'arguments': ['x0 CaptureManager', 'x1 event', 'x2 original method']},
        ],
        'raw_modes': ['original Frame Averaging', 'original Dual EXP'],
        'boundary': 'reject before original dialog.open changes capture configuration',
        'format_change': 'refuse JPEG Only while either RAW dialog remains in either native dialog stack',
        'warning': 'reuse original 536-byte MessageDialog; touch confirmation and upper-left physical short press close only the frontmost owned warning',
        'warning_key_interface': {'offset':128,'original_vtable':'0xb9b790',
            'original_tap':'0x4c1248','back_key':0,'reference':'0x4fa70c',
            'scope':'resident extension warning only; original hold/destructor slots preserved'},
        'warning_layout': {
            'logical_canvas': [800,480],
            'original_problem': 'left icon column retained after icon was hidden; text bottom-anchored, unwrapped; default #000 visible',
            'text_panel': {'x':94,'y':20,'width':612,'height':440,'flags':0},
            'text_label': {'x':0,'y':64,'width':612,'height':292,'flags':3,
                           'native_alignment': 'original horizontal/vertical centre; explicit bilingual newlines'},
            'confirm_button': {'x':336,'y':332,'width':128,'height':128,'flags':0},
            'error_code': 'original setter clears code; original visibility method hides footer',
            'control_tree': 'resident native children repositioned; no intrusive reattachment',
            'acceptance_limit': 'static original ABI and host bounds; actual device raster acceptance still required',
        },
        'late_ready': 'Frame idle Start refused; pending Dual Start cleared before node-ready processing; every CM event delegated',
        'worker_warning': 'owned 184-byte native event posts to verified original UI queue; worker never constructs or shows UI',
        'unchanged': ['ordinary capture', 'Black Ref', 'calibration', 'unknown factory dialogs',
                      'RAW pixel processing', 'RAW bit depth', 'original exception behavior'],
    }, indent=2))


if __name__ == '__main__':
    main()
