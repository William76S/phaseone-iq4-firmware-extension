#!/usr/bin/env python3
"""Execute production pin helpers and affected host protocols; optionally read a final User.

Offline only. No camera, SDK or device session is opened. Final ELF inputs
must be supplied explicitly; no historical build is silently selected.
"""
from pathlib import Path
import argparse
import hashlib
import importlib.util
import json
import platform
import subprocess
import struct
import tempfile

ROOT = Path(__file__).resolve().parents[4]
HERE = Path(__file__).resolve().parent
MEMBERS = [
    'src/display/dual_exposure.cpp', 'src/display/dual_exposure_pins.h',
    'tests/display/test_dual_exposure.cpp', 'tests/display/dual_exposure_factory_times.h',
    'tools/firmware/manual_white_balance_84/ui.cpp',
    'tools/firmware/manual_white_balance_84/ui_pins.h',
    'tools/firmware/manual_white_balance_84/test_ui.cpp',
    'tools/firmware/manual_white_balance_84/check_ui.py',
    'tools/firmware/delay_capture_98/ui.cpp', 'tools/firmware/delay_capture_98/ui_pins.h',
    'tools/firmware/delay_capture_98/test_ui.cpp',
    'tools/firmware/delay_capture_98/tool_pin_compat_107.h',
    'tools/firmware/delay_capture_98/tool_ui_107.h',
    'tools/firmware/delay_capture_98/test_tool_pin_compat_107.cpp',
    'tools/firmware/melody_99/shared_pins.h',
    'analysis/firmware/delay_tools_107/pin_compat/check.py',
]


def identity(path):
    data = path.read_bytes()
    return {'bytes': len(data), 'sha256': hashlib.sha256(data).hexdigest()}


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--user', type=Path)
    ap.add_argument('--link-report', type=Path)
    args = ap.parse_args()
    if args.link_report and not args.user:
        ap.error('--link-report requires --user')
    out = ROOT / 'build/delay107-pin-compat'
    out.mkdir(parents=True, exist_ok=True)
    flags = ['clang++']
    if platform.system() == 'Darwin':
        sdk = subprocess.check_output(['xcrun', '--show-sdk-path'], text=True).strip()
        flags += ['-isysroot', sdk, '-isystem', sdk + '/usr/include/c++/v1']
    flags += ['-O2', '-std=c++17', '-Wall', '-Wextra', '-Werror', '-UNDEBUG']
    sources = {p: identity(ROOT / p) for p in MEMBERS}
    modes = [[], ['pins'], ['bridge-stock'], ['bridge-wrong'], ['bridge-kind'],
             ['show-neighbor'], ['allocation'], ['numeric-allocation'], ['foreign'],
             ['legacy-list-layout'], ['dto-old-id-offset'], ['manager-uninitialized'],
             ['manager-wrong-back'], ['thread'], ['stage']]
    modes += [[s] for s in ['delay-label-stock', 'delay-label-linked', 'delay-label-target',
                           'delay-label-kind', 'delay-label-neighbor']]
    units = [
        ('dual', 'tests/display/test_dual_exposure.cpp', [[], ['--glyph-only']]),
        ('manual_wb', 'tools/firmware/manual_white_balance_84/test_ui.cpp', modes),
        ('delay', 'tools/firmware/delay_capture_98/test_ui.cpp', [[]]),
        ('pin_mutations', 'tools/firmware/delay_capture_98/test_tool_pin_compat_107.cpp', [[]]),
    ]
    checks = []
    for name, source, runs in units:
        exe = out / name
        compile_result = subprocess.run(flags + [source, '-o', str(exe)], cwd=ROOT,
                                        capture_output=True, text=True)
        if compile_result.returncode:
            raise SystemExit(compile_result.stdout + compile_result.stderr)
        results = []
        for mode in runs:
            result = subprocess.run([str(exe)] + mode, cwd=ROOT, capture_output=True, text=True)
            results.append({'args': mode, 'exit': result.returncode,
                            'stdout': result.stdout, 'stderr': result.stderr})
            if result.returncode:
                raise SystemExit(result.stdout + result.stderr)
        checks.append({'name': name, 'source': source, 'compile_exit': 0, 'runs': results})
    result = {'level': 'host production helpers and UI protocols', 'source_identities': sources,
              'checks': checks, 'camera_accessed': False, 'hardware_acceptance': False,
              'all_passed': True}
    (HERE / 'HOST_PIN_COMPAT.json').write_text(json.dumps(result, indent=2) + '\n')
    if args.user:
        user = args.user.resolve()
        report_path = (args.link_report or user.with_name('LINK_REPORT.json')).resolve()
        report = json.loads(report_path.read_text())
        user_id = identity(user)
        assert user_id['sha256'] == report['candidate_sha256']
        assert user_id['bytes'] == report['candidate_bytes']
        expected = [(0x536fac, 'iq4_delay_tool_dual_ctor_wrapper_107', 'BL', '79d90094'),
                    (0x4ad4ec, 'iq4_delay_tool_label_wrapper_107', 'B', 'e00f41f9')]
        targets = []
        hooks = report['hooks'] + report.get('auxiliary_hooks', [])
        for va, symbol, kind, old in expected:
            rows = [h for h in hooks if h['va'] == va]
            assert len(rows) == 1
            row = rows[0]
            target = report['own_symbols'][symbol]
            assert row['symbol'] == symbol and row['new_target'] == target
            assert row.get('branch_kind', 'BL') == kind and row['old_bytes'] == old
            targets.append(hex(target))
        executed = subprocess.run([str(out / 'pin_mutations'), str(user)] + targets,
                                  cwd=ROOT, capture_output=True, text=True)
        if executed.returncode:
            raise SystemExit(executed.stdout + executed.stderr)
        linked = {'level': 'host helper reads actual final ELF bytes and mutates three full windows',
                  'User': {'path': str(user.relative_to(ROOT)), **user_id},
                  'link_report': {'path': str(report_path.relative_to(ROOT)), **identity(report_path)},
                  'source_identities': sources, 'ctor_target': targets[0], 'label_target': targets[1],
                  'exit': executed.returncode, 'stdout': executed.stdout, 'stderr': executed.stderr,
                  'all_passed': True, 'camera_accessed': False, 'hardware_acceptance': False}
        (HERE / 'LINKED_PIN_COMPAT.json').write_text(json.dumps(linked, indent=2) + '\n')
        checker_path = ROOT / 'tools/firmware/manual_white_balance_84/check_ui.py'
        spec = importlib.util.spec_from_file_location('manual_wb_actual_shared_pin_audit107', checker_path)
        checker = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(checker)
        accepted, _, _ = checker.linked_audit(user, report_path, True)
        assert len(accepted['runtime_pin_hook_intersections']) == 1
        original_user = user.read_bytes()
        segments = checker.segments(original_user)
        offset = next(p[2] + 0x4ad4ec - p[3] for p in segments
                      if p[3] <= 0x4ad4ec and 0x4ad4f0 <= p[3] + p[5])
        mutations = []
        with tempfile.TemporaryDirectory(prefix='negative-user-', dir=out) as temporary:
            folder = Path(temporary)
            for mode in ['wrong-target', 'wrong-kind', 'changed-neighbour']:
                altered = bytearray(original_user)
                if mode == 'wrong-target':
                    word = struct.unpack_from('<I', altered, offset)[0]
                    struct.pack_into('<I', altered, offset,
                                     0x14000000 | ((word + 1) & 0x03ffffff))
                elif mode == 'wrong-kind':
                    altered[offset + 3] ^= 0x80
                else:
                    altered[offset + 4] ^= 1
                changed_report = json.loads(report_path.read_text())
                changed_report['candidate_sha256'] = hashlib.sha256(altered).hexdigest()
                for row in changed_report['hooks'] + changed_report.get('auxiliary_hooks', []):
                    if row['va'] == 0x4ad4ec:
                        row['new_bytes'] = bytes(altered[offset:offset+4]).hex()
                bad_user, bad_report = folder / 'negative-User.bin', folder / 'LINK_REPORT.json'
                bad_user.write_bytes(altered)
                bad_report.write_text(json.dumps(changed_report))
                error = None
                try:
                    checker.linked_audit(bad_user, bad_report, True)
                except (AssertionError, ValueError) as failure:
                    error = str(failure)
                assert error is not None, mode + ' unexpectedly admitted'
                mutations.append({'case': mode, 'User_sha256': changed_report['candidate_sha256'],
                                  'rejected': True, 'reason': error})
        assert not folder.exists(), 'Negative User files were not removed'
        audit = {'level': 'actual final User through independent Manual WB linked audit',
                 'User': linked['User'], 'link_report': linked['link_report'],
                 'checker': {'path': str(checker_path.relative_to(ROOT)), **identity(checker_path)},
                 'accepted': accepted, 'negative_controls': mutations,
                 'temporary_mutation_files_removed': True,
                 'production_User_modified': False, 'camera_accessed': False,
                 'hardware_acceptance': False}
        (HERE / 'MANUAL_WB_LINKED_AUDIT.json').write_text(json.dumps(audit, indent=2) + '\n')
    assert sources == {p: identity(ROOT / p) for p in MEMBERS}, 'Input changed during verification'
    print(json.dumps({'host_runs': sum(len(row['runs']) for row in checks),
                      'linked_checked': bool(args.user), 'all_passed': True}))


if __name__ == '__main__':
    main()
