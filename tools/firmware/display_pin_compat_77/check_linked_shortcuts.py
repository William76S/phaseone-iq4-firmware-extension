#!/usr/bin/env python3
"""Run current C pin predicates against a linked User, not synthetic clean bytes.

Host-only. Does not emulate the camera UI or invoke a device connection.
"""
from __future__ import annotations
import argparse
import ctypes
import hashlib
import importlib.util
import json
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[3]


def load(name, path):
    spec = importlib.util.spec_from_file_location(name, ROOT / path)
    module = importlib.util.module_from_spec(spec)
    sys.modules[name] = module
    spec.loader.exec_module(module)
    return module


def identity(path):
    data = path.read_bytes()
    return {'path': str(path.resolve().relative_to(ROOT)), 'bytes': len(data),
            'sha256': hashlib.sha256(data).hexdigest()}


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--user', required=True, type=Path)
    ap.add_argument('--link-report', required=True, type=Path)
    ap.add_argument('--out', required=True, type=Path)
    args = ap.parse_args()
    user = identity(args.user)
    report = json.loads(args.link_report.read_text())
    assert user['sha256'] == report['candidate_sha256']
    elfmod = load('shortcut_elf', 'tools/firmware/f1_user_elf_append_03/elf_append.py')
    parser = load('shortcut_pins', 'tools/firmware/f1_f3_f4_user_integration_05/verify_runtime_pins.py')
    elf = elfmod.Elf(args.user.read_bytes(), 2)
    syms = report['own_symbols']
    grid, capture = syms['iq4_ratio_grid_dispatch_wrapper_77'], syms['iq4_capture_mode_show_79']
    close = syms['iq4_melody_dialog_close_99']
    header = ROOT / 'tools/firmware/display_pin_compat_77/pins_compat.h'
    before = identity(header)
    source = '''#include "pins_compat.h"
int current(uintptr_t va,const void*a,const unsigned char*s,size_t n,uintptr_t g,uintptr_t c,uintptr_t close){
 return iq4_display_quick_pin_targets_77(va,a,s,n,g,c,close);
}
int previous(uintptr_t va,const void*a,const unsigned char*s,size_t n,uintptr_t g,uintptr_t c,uintptr_t close){
 (void)c;(void)close;return iq4_display_pin_match_77(va,a,s,n,0x4abf7c,0xd63f0260,g);
}
'''
    rows = []
    with tempfile.TemporaryDirectory(prefix='iq4-shortcut-pins-') as temp:
        src, lib = Path(temp)/'probe.c', Path(temp)/'probe.so'
        src.write_text(source)
        compiler = shutil.which('clang') or shutil.which('cc')
        assert compiler, 'C compiler required'
        subprocess.run([compiler, '-O2', '-shared', '-fPIC', '-I', str(header.parent),
                        str(src), '-o', str(lib)], check=True)
        dll = ctypes.CDLL(str(lib))
        for name in ('current', 'previous'):
            fn = getattr(dll, name)
            fn.argtypes = [ctypes.c_size_t, ctypes.c_void_p, ctypes.c_void_p,
                           ctypes.c_size_t, ctypes.c_size_t, ctypes.c_size_t, ctypes.c_size_t]
            fn.restype = ctypes.c_int
        for va, expected in parser.parse(ROOT/'src/display/ratio_mask_quick_button_pins.h'):
            off = elf.va_offset(va, len(expected))
            actual = bytes(elf.data[off:off+len(expected)])
            args_ = (va, actual, bytes(expected), len(expected), grid, capture, close)
            ok, old = bool(dll.current(*args_)), bool(dll.previous(*args_))
            assert ok, f'current runtime quick pin rejected {va:#x}'
            # Prove strict acceptance with a foreign single-bit mutation.
            changed = bytearray(actual)
            changed[0] ^= 1
            assert not dll.current(va, bytes(changed), bytes(expected), len(expected), grid, capture, close)
            rows.append({'va': hex(va), 'bytes': len(expected), 'current': ok,
                         'previous': old, 'foreign_mutation_rejected': True})
    assert before == identity(header), 'source changed during check'
    assert [x['va'] for x in rows if not x['previous']] == ['0x4e12c8']
    perspective = []
    for va, expected in parser.parse(ROOT/'tools/firmware/perspective_90/pins.h'):
        off = elf.va_offset(va, len(expected))
        ok = bytes(elf.data[off:off+len(expected)]) == bytes(expected)
        assert ok, f'perspective runtime pin rejected {va:#x}'
        perspective.append({'va': hex(va), 'bytes': len(expected), 'matches': ok})
    result = {'schema': 'iq4_linked_shortcut_runtime_pins_v1', 'User': user,
              'source': before, 'predicate_execution': 'actual C source, host compiled',
              'linked_branch_targets': {'grid': hex(grid), 'capture_mode': hex(capture), 'melody_close': hex(close)},
              'quick_windows': rows, 'perspective_windows': perspective,
              'all_current_runtime_pins_pass': True,
              'previous_runtime_rejects_its_own_capture_mode_hook': True,
              'camera_accessed': False, 'hardware_acceptance': False,
              'limitations': 'No native UI, object lifetime, loader relocation or touch emulation'}
    args.out.parent.mkdir(parents=True, exist_ok=True)
    args.out.write_text(json.dumps(result, indent=2)+'\n')
    print(f'PASS {len(rows)} quick + {len(perspective)} perspective linked windows; previous quick predicate rejects 0x4e12c8')


if __name__ == '__main__':
    main()
