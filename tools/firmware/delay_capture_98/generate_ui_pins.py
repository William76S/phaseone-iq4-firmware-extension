#!/usr/bin/env python3
"""Regenerate Delay Capture UI pins from the immutable stock User; offline only."""
from pathlib import Path
import hashlib
import json
import struct

ROOT = Path(__file__).resolve().parents[3]
STOCK_SHA = '9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb'
RANGES = [
    ('leaf_ctor', 0x4e6560, 0xe0), ('leaf_base_ctor', 0x4e5034, 0x4c),
    ('leaf_destructors', 0x4e6640, 0x64), ('leaf_vtable', 0xb8fd30, 21*8),
    ('delay_adapter_ctor', 0x599738, 0xd0), ('delay_metadata', 0xf526f0, 6*24),
    ('lv_hook_context', 0x4eeb34, 0x1c), ('camera_hook_context', 0x4f3bd0, 0x1c),
    ('navigator_children_and_activation', 0x4e7d7c, 0xb8),
    ('numeric_ctor', 0x545600, 0xd0), ('numeric_repeat', 0x545768, 0x54),
    ('numeric_tap', 0x545830, 0xcc), ('numeric_hold', 0x545904, 0x128),
    ('numeric_destructors', 0x5456d0, 0x98), ('numeric_vtable', 0xba5f50, 61*8),
    ('dialog_show_before_bridge', 0x4e12c8, 0x30), ('dialog_show_after_bridge', 0x4e12fc, 0x24),
    ('dialog_close', 0x4e1320, 0x54), ('manager_style', 0x4f6938, 0x18),
    ('dialog_normal_show', 0x4e28f8, 0x84), ('dialog_stack_top', 0x4e4de8, 0x84),
    ('list_top', 0x70bcc0, 0x50), ('last_node', 0x460394, 0x18),
    ('dialog_selection', 0x4e29f8, 0x1e0),
    ('stepper_ctor', 0x4d277c, 0x514), ('stepper_repeat', 0x4d2c90, 0x54),
    ('stepper_events', 0x4d2ce4, 0x38c), ('stepper_destructors', 0x4d3a04, 0xb8),
    ('stepper_vtable', 0xb8c498, 47*8), ('button_ctor', 0x4aee7c, 0xd8),
    ('button_vtable', 0xb84c28, 53*8), ('button_observer_bind', 0x4ac6a0, 0x60),
    ('text_ctor', 0x4ad164, 0xcc), ('text_set', 0x457b10, 0x48),
    ('text_font', 0x457b58, 0x48), ('text_draw', 0x4ad450, 0xc8),
    ('attach', 0x4ab898, 0x64), ('widget_link', 0x70c6c8, 0xbc),
    ('ui_queue_identity', 0x4ed5bc, 0x48), ('ui_manager_bind', 0x4edbf4, 0x54),
    ('manager_queue_base', 0x4e1b54, 0x18), ('manager_vtable', 0x4e1ba8, 0x10),
]
HOOKS = [(0x4eeb50, 'iq4_delay_menu_ctor_lv_98'),
         (0x4f3bec, 'iq4_delay_menu_ctor_camera_98')]

def main():
    data = (ROOT/'analysis/firmware/extracted/P1Linux_6.03.21.bin').read_bytes()
    assert len(data) == 11874544 and hashlib.sha256(data).hexdigest() == STOCK_SHA
    phoff = struct.unpack_from('<Q', data, 32)[0]
    psz, pnum = struct.unpack_from('<HH', data, 54)
    segments = [struct.unpack_from('<IIQQQQQQ', data, phoff+i*psz) for i in range(pnum)]
    def span(va, n):
        matches = [p[2]+va-p[3] for p in segments if p[0] == 1 and p[3] <= va and va+n <= p[3]+p[5]]
        assert len(matches) == 1, hex(va)
        return data[matches[0]:matches[0]+n]
    output = ['#ifndef IQ4_DELAY_UI_PINS98_H', '#define IQ4_DELAY_UI_PINS98_H',
              '#include <stddef.h>', '#include <stdint.h>',
              '/* Stock SHA256 '+STOCK_SHA+'.',
              ' * Own hooks and the existing capture-mode show bridge are excluded',
              ' * from stock windows; ui.cpp checks all three exact BL targets. */',
              'struct DelayUiPin98 {uintptr_t va;size_t size;const unsigned char *bytes;};']
    for i, (name, va, size) in enumerate(RANGES):
        b = span(va, size)
        assert not any(va <= h < va+size for h, _ in HOOKS)
        assert not va <= 0x4e12f8 < va+size
        output += [f'/* {name} */', f'static const unsigned char DelayUiBytes98_{i}[]={{']
        output += ['    '+','.join(f'0x{x:02x}' for x in b[k:k+16])+',' for k in range(0, size, 16)]
        output += ['};']
    output += ['static const DelayUiPin98 delay_ui_pins98[]={']
    output += [f'    {{0x{va:x},{size},DelayUiBytes98_{i}}},' for i, (_, va, size) in enumerate(RANGES)]
    output += ['};', '#endif']
    Path(__file__).with_name('ui_pins.h').write_text('\n'.join(output)+'\n')
    hooks = []
    for va, symbol in HOOKS:
        old = span(va, 4); instruction = int.from_bytes(old, 'little')
        assert instruction & 0xfc000000 == 0x94000000
        displacement = instruction & 0x3ffffff
        if displacement & 0x2000000: displacement -= 0x4000000
        assert va+4*displacement == 0x4e6560
        hooks.append(dict(va=hex(va), original_bytes=old.hex(), original_target='0x4e6560',
                          target=symbol, abi='void (void *leaf, void *dto); x0/x1'))
    contract = dict(input_sha256=STOCK_SHA, hooks=hooks, existing_show_bridge=dict(
        va='0x4e12f8', stock_bytes=span(0x4e12f8, 4).hex(), target='iq4_capture_mode_show_79'),
        ranges=[dict(name=name, va=hex(va), size=size,
                     sha256=hashlib.sha256(span(va,size)).hexdigest()) for name,va,size in RANGES])
    Path(__file__).with_name('ui_ranges.json').write_text(json.dumps(contract, indent=2)+'\n')
    print(json.dumps(dict(hooks=hooks, windows=len(RANGES))))

if __name__ == '__main__':
    main()
