#!/usr/bin/env python3
"""Regenerate standby runtime pins from exact stock and reviewed native spans."""
from pathlib import Path
import hashlib
import importlib.util
import json
import sys

ROOT = Path(__file__).resolve().parents[3]
HERE = Path(__file__).resolve().parent

def main():
    review = json.loads((HERE / 'native_ranges.json').read_text())
    spec = json.loads((ROOT / 'tools/repro/production_spec.json').read_text())
    data = (ROOT / spec['stock']['path']).read_bytes()
    assert hashlib.sha256(data).hexdigest() == review['stock_sha256'] == spec['stock']['sha256']
    path = ROOT / 'tools/firmware/f1_user_elf_append_03/elf_append.py'
    modspec = importlib.util.spec_from_file_location('standby_pin_elf', path)
    module = importlib.util.module_from_spec(modspec)
    sys.modules[modspec.name] = module
    modspec.loader.exec_module(module)
    elf = module.Elf(data, 2)
    covered = set()
    for span in review['ranges']:
        va, size = span['va'], span['bytes']
        off = elf.va_offset(va, size)
        assert hashlib.sha256(data[off:off+size]).hexdigest() == span['sha256'], span['name']
        covered.update(range(va, va+size))
    # Changed instructions are checked by the build's exact hook verifier.
    # All remaining bytes, including their neighbours, remain runtime pins.
    for hook in spec['BL_hooks'] + spec['auxiliary_hooks']:
        covered.difference_update(range(hook['va'], hook['va']+4))
    spans = []
    for va in sorted(covered):
        if spans and spans[-1][1] == va:
            spans[-1][1] += 1
        else:
            spans.append([va, va+1])
    out = ['#ifndef IQ4_STANDBY96_PINS_H', '#define IQ4_STANDBY96_PINS_H',
           'struct StandbyPin96 { uintptr_t va; size_t size; const unsigned char *bytes; };']
    for i, (a, z) in enumerate(spans):
        off = elf.va_offset(a, z-a)
        out.append('static const unsigned char standby_bytes96_%d[]={%s};' %
                   (i, ','.join('0x%02x' % x for x in data[off:off+z-a])))
    out.append('static const StandbyPin96 standby_pins96[]={')
    out.extend('{0x%x,%d,standby_bytes96_%d},' % (a,z-a,i) for i,(a,z) in enumerate(spans))
    out.extend(['};', '#endif', ''])
    (HERE / 'pins.h').write_text('\n'.join(out))
    print(len(spans), 'standby original-byte windows')

if __name__ == '__main__':
    main()
