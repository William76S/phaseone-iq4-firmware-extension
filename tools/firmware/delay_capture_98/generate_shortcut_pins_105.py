#!/usr/bin/env python3
"""Bind the capture-screen Delay Capture shortcut to the exact stock User."""
from pathlib import Path
import hashlib
import json
import struct

ROOT = Path(__file__).resolve().parents[3]
STOCK_SHA = '9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb'
RANGES = [
    ('shortcut_tap_bind', 0x5651a0, 0x2c),
    ('shortcut_hold_bind', 0x565264, 0x2c),
    ('enum_dialog_bind', 0x4fb364, 0x2c),
    ('navigator_root_bind', 0x4e7350, 0x30),
    ('enum_dialog_constructor', 0x4fad38, 0xe8),
]
HOOKS = [0x5651cc, 0x565290]

def main():
    data = (ROOT/'analysis/firmware/extracted/P1Linux_6.03.21.bin').read_bytes()
    assert len(data) == 11874544 and hashlib.sha256(data).hexdigest() == STOCK_SHA
    phoff = struct.unpack_from('<Q', data, 32)[0]
    psz, pnum = struct.unpack_from('<HH', data, 54)
    segments = [struct.unpack_from('<IIQQQQQQ', data, phoff+i*psz) for i in range(pnum)]
    def span(va, n):
        offsets = [p[2]+va-p[3] for p in segments if p[0] == 1 and p[3] <= va and va+n <= p[3]+p[5]]
        assert len(offsets) == 1, hex(va)
        return data[offsets[0]:offsets[0]+n]
    hooks = []
    for va in HOOKS:
        old = span(va, 4)
        instruction = int.from_bytes(old, 'little')
        assert instruction & 0xfc000000 == 0x94000000
        displacement = instruction & 0x3ffffff
        if displacement & 0x2000000: displacement -= 0x4000000
        assert va+4*displacement == 0x4e12c8
        hooks.append(dict(va=hex(va), old_hex=old.hex(), original_target='0x4e12c8',
                          target_symbol='iq4_delay_shortcut_show_105', abi='void (void *dialog); x0'))
    output = ['#ifndef IQ4_DELAY_SHORTCUT_PINS105_H', '#define IQ4_DELAY_SHORTCUT_PINS105_H',
              '#include <stddef.h>', '#include <stdint.h>',
              '/* Stock SHA256 '+STOCK_SHA+'.',
              ' * Show hook instructions are excluded and checked by exact BL targets. */',
              'struct DelayShortcutPin105 {uintptr_t va;size_t size;const unsigned char *bytes;};']
    for i, (name, va, size) in enumerate(RANGES):
        assert not any(va <= h < va+size for h in HOOKS)
        data_range = span(va, size)
        output += [f'/* {name} */', f'static const unsigned char DelayShortcutBytes105_{i}[]={{']
        output += ['    '+','.join(f'0x{x:02x}' for x in data_range[k:k+16])+',' for k in range(0, size, 16)]
        output += ['};']
    output += ['static const DelayShortcutPin105 delay_shortcut_pins105[]={']
    output += [f'    {{0x{va:x},{size},DelayShortcutBytes105_{i}}},' for i, (_, va, size) in enumerate(RANGES)]
    output += ['};', '#endif']
    Path(__file__).with_name('shortcut_pins_105.h').write_text('\n'.join(output)+'\n')
    evidence = dict(input_sha256=STOCK_SHA, hooks=hooks, ranges=[
        dict(name=name, va=hex(va), size=size, sha256=hashlib.sha256(span(va, size)).hexdigest())
        for name, va, size in RANGES])
    path = ROOT/'analysis/firmware/delay_shortcut_105'
    path.mkdir(parents=True, exist_ok=True)
    (path/'NATIVE_CONTRACT.json').write_text(json.dumps(evidence, indent=2)+'\n')
    print(json.dumps(dict(hooks=hooks, windows=len(RANGES))))

if __name__ == '__main__':
    main()
