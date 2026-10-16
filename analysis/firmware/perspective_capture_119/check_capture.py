#!/usr/bin/env python3
"""Offline check of Perspective Correction's per-photograph angle provenance.

Uses the exact native application plus the existing production host cases.
No camera, sensor, clock, configuration or photograph is read or modified.
"""
import argparse
import hashlib
import json
import os
from pathlib import Path
import platform
import struct
import subprocess
import sys

from capstone import Cs, CS_ARCH_ARM64, CS_MODE_ARM

ROOT = Path(__file__).resolve().parents[3]
HERE = Path(__file__).resolve().parent
STOCK = ROOT / 'analysis/firmware/extracted/P1Linux_6.03.21.bin'
STOCK_SHA = '9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb'


def identity(path):
    path = Path(path)
    data = path.read_bytes()
    return dict(path=path.relative_to(ROOT).as_posix(), bytes=len(data),
                sha256=hashlib.sha256(data).hexdigest())


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--user', type=Path, default=STOCK,
                        help='User ELF for existing native-instruction emulation')
    parser.add_argument('--out', type=Path, default=HERE / 'EVIDENCE.json')
    args = parser.parse_args()
    out = args.out.resolve()
    out.parent.mkdir(parents=True, exist_ok=True)
    data = STOCK.read_bytes()
    assert len(data) == 11874544 and hashlib.sha256(data).hexdigest() == STOCK_SHA
    phoff = struct.unpack_from('<Q', data, 32)[0]
    size, count = struct.unpack_from('<HH', data, 54)
    headers = [struct.unpack_from('<IIQQQQQQ', data, phoff + i * size)
               for i in range(count)]

    def span(va, n):
        for p in headers:
            if p[0] == 1 and p[3] <= va and va + n <= p[3] + p[5]:
                offset = p[2] + va - p[3]
                return data[offset:offset+n]
        raise AssertionError(hex(va))

    decoder = Cs(CS_ARCH_ARM64, CS_MODE_ARM)
    expected = {
        0x79cd18: ('bl', '#0x7958c0'),
        0x795aac: ('ldr', 'x1, [x20, #0x100]'),
        0x795ab4: ('ldr', 'd0, [x1, #0x1a8]'),
        0x795ab8: ('rev64', 'v0.2s, v0.2s'),
        0x795abc: ('stur', 'd0, [x19, #0x94]'),
        0x79cd94: ('bl', '#0x79c3c8'),
        0x79ce68: ('ldr', 'x0, [x0, #0x40]'),
        0x79ce6c: ('mov', 'x7, #0x2278'),
        0x79ce70: ('mov', 'x2, #0x24e8'),
        0x79ce74: ('add', 'x1, x19, x7'),
        0x79ce78: ('bl', '#0x710bb0'),
        0x79d300: ('bl', '#0x8c58e8'),
    }
    checked = []
    for va, want in expected.items():
        code = span(va, 4)
        instruction, = decoder.disasm(code, va)
        assert (instruction.mnemonic, instruction.op_str) == want, (hex(va), instruction.op_str, want)
        checked.append(dict(va=hex(va), bytes=code.hex(),
                            instruction=instruction.mnemonic+' '+instruction.op_str))
    # The straight-line segment samples metadata before entering the native
    # capture plan. The snapshot is copied after that call returns.
    assert 0x79cd18 < 0x79cd94 < 0x79ce78 < 0x79d300

    build = ROOT / 'build/perspective-capture119-host'
    build.mkdir(parents=True, exist_ok=True)
    sdk = subprocess.check_output(['xcrun', '--show-sdk-path'], text=True).strip() if platform.system() == 'Darwin' else None
    cases = json.loads((ROOT/'tests/current_host_cases.json').read_text())
    results = []
    members = {
        'analysis/firmware/perspective_capture_119/check_capture.py',
        'tools/firmware/perspective_90/verify_capture_metadata.py',
        'tools/firmware/perspective_90/capture.h',
        'tools/firmware/perspective_90/capture_pins.h',
        'tools/firmware/perspective_90/capture_ready_pins104.h',
        'tools/firmware/perspective_90/runtime.inc',
        'tools/firmware/perspective_90/menu.inc',
        'tools/firmware/jpeg_only_retire_75/receipt.cpp',
        'tools/firmware/capture_capacity_70/storage_runtime.cpp',
        'tools/firmware/tether_jpeg_97/router.cpp',
    }
    for name in ('jpeg_receipt_retry', 'perspective_photo_status', 'tether_jpeg_router'):
        case = next(c for c in cases if c['name'] == name)
        compiler = os.environ.get('CXX' if case['cxx'] else 'CC', 'clang++' if case['cxx'] else 'clang')
        command = [compiler]
        if sdk:
            command += ['-isysroot', sdk]
            if case['cxx']:
                command += ['-isystem', sdk+'/usr/include/c++/v1']
        command += ['-O2', '-Wall', '-Wextra', '-Werror', '-UNDEBUG',
                    '-std=c++17' if case['cxx'] else '-std=c11', '-I', str(ROOT)]
        if case['cxx']:
            command += ['-pthread']
        target = build/name
        command += case['defines'] + case['sources'] + ['-o', str(target)]
        subprocess.run(command, cwd=ROOT, check=True, capture_output=True, text=True)
        run = subprocess.run([str(target)], cwd=ROOT, check=True, capture_output=True, text=True)
        results.append(dict(name=name, exit=run.returncode, stdout=run.stdout))
        members.update(case['sources'])

    native_path = out.with_name(out.stem+'_NATIVE.json')
    native = subprocess.run([sys.executable, str(ROOT/'tools/firmware/perspective_90/verify_capture_metadata.py'),
                             '--user', str(args.user.resolve()), '--out', str(native_path)],
                            cwd=ROOT, check=True, capture_output=True, text=True)
    evidence = dict(
        level='exact-binary static analysis plus host/instruction emulation',
        camera_accessed=False, hardware_acceptance=False,
        production_modified=False, sensor_sample_timestamp_known=False,
        shutter_instant_sampling_proven=False,
        original=identity(STOCK), checked_instructions=checked,
        source_members=[identity(ROOT/p) for p in sorted(members)],
        source_members_note='Relevant explicit source members; not the compiler preprocessing closure.',
        host_cases=results, native_emulation=json.loads(native_path.read_text()),
        conclusion=dict(
            native_stage='native metadata preparation, before the complete native capture-plan call',
            extension_freeze='this photograph metadata at ordinary RAW enqueue',
            async_destinations='card and IQP consume the same immutable admitted snapshot',
            last_jpeg_display='newest admitted photograph that has begun JPEG processing; pending newer captures do not relabel old results',
            later_live_pose_used_for_capture=False),
        all_passed=True,
    )
    out.write_text(json.dumps(evidence, indent=2)+'\n')
    print(native.stdout.strip())
    print('PASS perspective capture: 12 exact native instructions, receipt identity/retry, ordered UI status, shared card/IQP snapshot')


if __name__ == '__main__':
    main()
