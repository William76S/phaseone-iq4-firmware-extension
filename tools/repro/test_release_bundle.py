#!/usr/bin/env python3
"""Real temporary-file fixtures; no camera, target compiler or Git operations."""
from pathlib import Path
import io
import json
import os
import tempfile
import unittest
from unittest.mock import patch
import zipfile

import release_bundle as bundle


def write_json(path, value):
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(json.dumps(value) + '\n')


def zip_bytes(entries):
    result = io.BytesIO()
    with zipfile.ZipFile(result, 'w', compression=zipfile.ZIP_STORED) as archive:
        for name, body in entries:
            archive.writestr(name, body)
    return result.getvalue()


class Fixture:
    def __init__(self, root, ids=(0, 1)):
        self.ids = ids
        self.root = root
        for name in ('tools/repro/build.py', 'tools/repro/source_closure.py', 'tools/repro/bootstrap.py',
                     'tests/run_current.py', 'src/example.c', 'tests/example.c', 'src/example.h'):
            p = root / name
            p.parent.mkdir(parents=True, exist_ok=True)
            p.write_text('/* isolated host fixture */\n')
        self.cases = [{'name': 'example', 'sources': ['src/example.c', 'tests/example.c'],
                       'c_sources': [], 'runs': [[], ['failure-fixture']]}]
        write_json(root / 'tests/current_host_cases.json', self.cases)
        write_json(root / 'tools/repro/recipes.json', {'object_count': 2, 'objects': [
            {'id': i, 'kind': 'project_compile'} for i in self.ids],
            'project_source_header_closure': [self.row('src/example.c'), self.row('src/example.h')],
            'original_pin_header_closure': [self.row('src/example.h')]})
        write_json(root / 'tools/repro/production_spec.json', {'fixture': True})
        self.user = b'host-only-test-user'
        app, system, date = '7.00.3', '9.00.3', '2026-10-11'
        inner = zip_bytes([
            ('manifest.xml', (f'<release release_version="{app}" release_date="{date}">'
                              f'<component type="LinuxApp"><firmware_file version="{app}">'
                              f'P1Linux_{app}.bin</firmware_file></component></release>').encode()),
            (f'P1Linux_{app}.bin', self.user)])
        self.fwp = zip_bytes([
            ('manifest.xml', (f'<system_package version="{system}" date="{date}">'
                              f'<firmware_package version="{app}">IQ4-user-only.fwr</firmware_package>'
                              '</system_package>').encode()), ('IQ4-user-only.fwr', inner)])
        self.release = dict(project_version='7.0.3', app_version=app, system_version=system, date=date,
                            compiled_objects=2, User_bytes=len(self.user), User_sha256=bundle.digest(self.user),
                            FWP_bytes=len(self.fwp), FWP_sha256=bundle.digest(self.fwp), hardware_acceptance=False)
        write_json(root / 'tools/repro/release.json', self.release)
        for name in bundle.LICENSES:
            p = root / 'deploy/iq4_7.0.2' / name
            p.parent.mkdir(parents=True, exist_ok=True)
            p.write_bytes((bundle.ROOT / 'deploy/iq4_7.0.2' / name).read_bytes())
        self.dev = root / 'build/dev'
        self.default = root / 'build/default'
        self.dev_package = root / 'deploy/dev'
        self.package = root / 'deploy/default'
        self.make_build(self.dev, self.dev_package, 'development')
        self.make_build(self.default, self.package, 'release')
        self.host_path = root / 'build/host/RESULTS.json'
        self.host = dict(level='host', camera_accessed=False, hardware_acceptance=False, all_passed=True,
                         cases_manifest=self.row('tests/current_host_cases.json'), runner=self.row('tests/run_current.py'),
                         tested_source_members=[self.row(n) for n in ('src/example.c', 'tests/example.c', 'src/example.h')],
                         tests=[dict(name='example', compile_exit=0, run_exit=0,
                                     compile_argv=['clang', '${ROOT}/src/example.c', 'tests/example.c'],
                                     c_compile_commands=[], stdout='fixture PASS', stderr='',
                                     runs=[dict(args=x, exit=0) for x in self.cases[0]['runs']])])
        write_json(self.host_path, self.host)

    def row(self, name):
        return bundle.file_row(self.root, self.root / name)

    def make_build(self, directory, package, mode):
        linked = directory / 'linked'
        linked.mkdir(parents=True)
        package.mkdir(parents=True)
        objects = []
        for i in self.ids:
            p = directory / 'objects' / str(i) / 'unit.o'
            p.parent.mkdir(parents=True)
            p.write_bytes(b'object-fixture-' + bytes([i]))
            objects.append(dict(id=i, kind='project_compile', object=self.row(p),
                                matches_release_reference=True))
        write_json(directory / 'COMPILE.json', dict(objects=objects, all_compiled_from_source=True, camera_accessed=False))
        generated = directory / 'generated/config.h'
        generated.parent.mkdir()
        generated.write_text('/* same generated header */\n')
        write_json(directory / 'SOURCE_LOCK.json', dict(members=[self.row('src/example.c'),
                    self.row('src/example.h'), self.row(generated)]))
        write_json(directory / 'VENDOR_LOCK.json', {'verified_dependency_count': 1,
                    'members': [{'path': '${OPENH264}/example.h', 'bytes': 1, 'sha256': '0' * 64}]})
        write_json(directory / 'INPUTS.json', dict(objects=[x['object'] for x in objects],
                    source_manifests=[self.row(directory / 'SOURCE_LOCK.json')]))
        write_json(directory / 'BUILD_CONTEXT.json', dict(schema='iq4_build_context_v1', mode=mode,
                    **{k: self.release[k] for k in ('app_version', 'system_version', 'date')},
                    manifests=[self.row('tools/repro/' + n) for n in ('recipes.json', 'production_spec.json', 'release.json')],
                    tools=[self.row('tools/repro/' + n) for n in ('build.py', 'source_closure.py', 'bootstrap.py')]))
        user = linked / 'User.bin'
        user.write_bytes(self.user)
        user_row = self.row(user)
        firmware = package / 'IQ4.fwp'
        firmware.write_bytes(self.fwp)
        flags = dict(target_executed=False, camera_accessed=False)
        write_json(linked / 'LINK_REPORT.json', dict(mode=mode, candidate_bytes=user_row['bytes'],
                                                      candidate_sha256=user_row['sha256']))
        write_json(directory / 'LOADER_ABI_PROOF.json', dict(mode=mode, target_executed=False))
        write_json(linked / 'BUILD.json', dict(User=user_row, object_count=2, linked_contract_sealed=True,
                                               link_report=self.row(linked / 'LINK_REPORT.json'), **flags))
        write_json(linked / 'ROOT_INSPECTION.json', dict(User=user_row, actual_objects_verified=2,
                    linked_contract_sealed=True, original_changes_all_finite_allowed=True, no_RWX=True, **flags))
        write_json(linked / 'ORIGINAL_PIN_CHECK.json', dict(User=user_row, all_match=True,
                    all_other_pin_bytes_original=True, total_windows=1, target_executed=False,
                    groups=[dict(header=self.row('src/example.h'), windows=[dict(matches=True)])]))
        write_json(linked / 'LINKED_UNWIND_STATIC.json', dict(User=user_row,
                    all_own_FDE_PC_ranges_and_EH_header_pairs_verified=True,
                    all_own_LSDA_actions_and_landing_pads_verified=True,
                    all_own_immutable_unwind_dependencies_verified=True, **flags))
        write_json(linked / 'LINKED_UNWIND_SEMANTIC_IDENTITY.json', dict(fixture=True))
        semantic = self.row(linked / 'LINKED_UNWIND_SEMANTIC_IDENTITY.json')
        write_json(linked / 'CONTRACT_SEAL.json', dict(sealed_User=user_row, semantic_identity_file=semantic,
                    loader_ABI_proof=self.row(directory / 'LOADER_ABI_PROOF.json'),
                    static_review_sha256=semantic['sha256'], original_bytes_unchanged=True,
                    instructions_CFI_LSDA_unchanged=True, **flags))
        checks = [dict(argv=['python3', script], exit=0, stdout='PASS fixture', stderr='')
                  for script in bundle.CHECK_SCRIPTS]
        checks[0]['argv'] += ['--spec', str((directory / 'INPUTS.json').relative_to(self.root)),
                             '--spec-sha256', self.row(directory / 'INPUTS.json')['sha256'],
                             '--output', str(linked.relative_to(self.root)), '--app-version', self.release['app_version']]
        for check in checks[1:-1]:
            check['argv'] += ['--build', str(linked.relative_to(self.root))]
        checks[2]['argv'] += ['--loader-proof', str((directory / 'LOADER_ABI_PROOF.json').relative_to(self.root))]
        checks[5]['argv'] += ['--header', 'src/example.h']
        checks[-1]['argv'] += ['--release-version', self.release['app_version'], '--app-version', self.release['app_version'],
                              '--system-version', self.release['system_version'], '--release-date', self.release['date'],
                              '--emit-candidate-directory', str(package.relative_to(self.root)),
                              '--user-payload', user_row['path'], '--expected-user-sha256', user_row['sha256']]
        write_json(directory / 'CHECKS.json', checks)
        write_json(package / 'REPRODUCIBILITY.json', dict(
                    **{k: self.release[k] for k in ('app_version', 'system_version', 'date', 'compiled_objects')},
                    every_object_recompiled=True, objects_match_release=True, exact_release_reproduced=mode == 'release',
                    camera_accessed=False, hardware_acceptance=False, User=user_row, FWP=self.row(firmware)))

    def plan(self):
        return bundle.plan_bundle(self.root, self.dev, self.dev_package, self.default, self.package, self.host_path)

    def edit(self, path, callback):
        o = bundle.load(path)
        callback(o)
        write_json(path, o)


class BundleTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory(prefix='iq4-host-bundle-test-')
        self.root = Path(self.temp.name).resolve()
        self.f = Fixture(self.root)

    def tearDown(self):
        self.temp.cleanup()

    def test_retired_object_id_gap_is_valid(self):
        with tempfile.TemporaryDirectory(prefix='iq4-host-gap-') as d:
            f = Fixture(Path(d).resolve(), ids=(0, 7))
            self.assertIsNotNone(f.plan())

    def test_unregistered_compiled_id_rejected(self):
        self.f.edit(self.f.dev / 'COMPILE.json',
                    lambda o: o['objects'][1].update(id=7))
        with self.assertRaises(ValueError):
            self.f.plan()

    def test_dry_run_leaves_no_publication_or_staging(self):
        before = sorted(str(p.relative_to(self.root)) for p in self.root.rglob('*'))
        plan = self.f.plan()
        self.assertFalse(plan[0].exists())
        self.assertFalse(plan[1].exists())
        self.assertEqual(before, sorted(str(p.relative_to(self.root)) for p in self.root.rglob('*')))

    def test_apply_copies_only_allowlisted_payloads(self):
        (self.f.default / 'secret.txt').write_text('must not publish')
        (self.f.package / 'stock.fwr').write_text('must not publish')
        plan = self.f.plan()
        bundle.apply_bundle(self.root, plan)
        self.assertEqual(set(plan[2]), {p.name for p in plan[0].iterdir()})
        self.assertEqual(set(plan[3]), {p.name for p in plan[1].iterdir()})
        self.assertEqual((plan[1] / 'IQ4_7.0.3.fwp').read_bytes(), self.f.fwp)
        final = bundle.load(plan[1] / 'FINAL_VERIFICATION.json')
        self.assertIs(final['hardware_acceptance'], False)
        self.assertEqual(final['host']['groups'], 1)
        self.assertFalse(any(self.root.glob('.release-bundle-*')))

    def test_reports_must_belong_to_the_same_build(self):
        for name in ('linked/LINK_REPORT.json', 'LOADER_ABI_PROOF.json'):
            with self.subTest(name=name):
                dest = self.f.default / name
                old = dest.read_bytes()
                dest.write_bytes((self.f.dev / name).read_bytes())
                with self.assertRaisesRegex(ValueError, 'Recorded file changed'):
                    self.f.plan()
                dest.write_bytes(old)

    def test_modified_object_refused(self):
        (self.f.default / 'objects/0/unit.o').write_bytes(b'tampered')
        with self.assertRaisesRegex(ValueError, 'Recorded file changed'):
            self.f.plan()

    def test_matching_records_with_different_objects_refused(self):
        p = self.f.dev / 'objects/0/unit.o'
        p.write_bytes(b'different-valid-object')
        row = self.f.row(p)
        self.f.edit(self.f.dev / 'COMPILE.json', lambda r: r['objects'][0].update(object=row))
        self.f.edit(self.f.dev / 'INPUTS.json', lambda r: r['objects'].__setitem__(0, row))
        sha = self.f.row(self.f.dev / 'INPUTS.json')['sha256']
        self.f.edit(self.f.dev / 'CHECKS.json', lambda r: r[0]['argv'].__setitem__(r[0]['argv'].index('--spec-sha256') + 1, sha))
        with self.assertRaisesRegex(ValueError, 'object bytes or hashes differ'):
            self.f.plan()

    def test_changed_project_source_refused(self):
        (self.root / 'src/example.h').write_text('changed header')
        with self.assertRaisesRegex(ValueError, 'Project source changed'):
            self.f.plan()

    def test_missing_host_group_refused(self):
        self.f.host['tests'] = []
        write_json(self.f.host_path, self.f.host)
        with self.assertRaisesRegex(ValueError, 'every current group'):
            self.f.plan()

    def test_pass_string_cannot_replace_real_exit(self):
        self.f.host['tests'][0]['run_exit'] = 2
        self.f.host['tests'][0]['stdout'] = 'PASS'
        write_json(self.f.host_path, self.f.host)
        with self.assertRaisesRegex(ValueError, 'run failed'):
            self.f.plan()

    def test_missing_scenario_refused(self):
        self.f.host['tests'][0]['runs'].pop()
        write_json(self.f.host_path, self.f.host)
        with self.assertRaisesRegex(ValueError, 'host scenario'):
            self.f.plan()

    def test_host_options_match_each_translation_unit(self):
        f = self.f
        case = f.cases[0]
        case.update(sources=['tests/example.c'], c_sources=['src/example.c'],
                    defines=['-DOUTPUT=1'], c_defines=['-DHELPER'])
        write_json(self.root / 'tests/current_host_cases.json', f.cases)
        f.host['cases_manifest'] = f.row('tests/current_host_cases.json')
        test = f.host['tests'][0]
        test['compile_argv'] = ['clang++', '-UNDEBUG', '-DOUTPUT=1', 'tests/example.c']
        helper = ['clang', '-DOUTPUT=1', '-DHELPER', '-c', 'src/example.c']
        test['c_compile_commands'] = [helper]
        write_json(f.host_path, f.host)
        bundle.check_host(self.root, f.host_path)
        for changed in (['clang', '-DOUTPUT=0', '-DHELPER', '-c', 'src/example.c'],
                        ['clang', '-DOUTPUT=1', '-c', 'src/example.c'],
                        helper + ['-DOUTPUT=0']):
            test['c_compile_commands'] = [changed]
            write_json(f.host_path, f.host)
            with self.assertRaisesRegex(ValueError, 'compile options'):
                bundle.check_host(self.root, f.host_path)
        test['c_compile_commands'] = []
        write_json(f.host_path, f.host)
        with self.assertRaisesRegex(ValueError, 'helper command count'):
            bundle.check_host(self.root, f.host_path)

    def test_missing_host_source_binding_refused(self):
        self.f.host['tested_source_members'] = [self.f.row('src/example.h')]
        write_json(self.f.host_path, self.f.host)
        with self.assertRaisesRegex(ValueError, 'all case sources'):
            self.f.plan()

    def test_stale_host_source_refused(self):
        (self.root / 'tests/example.c').write_text('changed test')
        with self.assertRaisesRegex(ValueError, 'Recorded file changed'):
            self.f.plan()

    def test_new_project_header_missing_from_old_host_report_refused(self):
        p = self.root / 'src/new_header.h'
        p.write_text('/* new production header */\n')
        self.f.edit(self.root / 'tools/repro/recipes.json',
                    lambda r: r['project_source_header_closure'].append(self.f.row(p)))
        # Exercise host report validation directly: the old report still binds
        # all explicit case units, but misses a newly registered project header.
        with self.assertRaisesRegex(ValueError, 'current project closure'):
            bundle.check_host(self.root, self.f.host_path)

    def test_changed_default_manifest_context_refused(self):
        self.f.edit(self.root / 'tools/repro/production_spec.json', lambda r: r.update(changed=True))
        with self.assertRaisesRegex(ValueError, 'Recorded file changed'):
            self.f.plan()

    def test_development_freeze_context_can_differ(self):
        self.f.edit(self.f.dev / 'BUILD_CONTEXT.json', lambda r: r['manifests'][2].update(sha256='0' * 64))
        self.f.plan()

    def test_missing_build_context_is_not_fabricated(self):
        (self.f.dev / 'BUILD_CONTEXT.json').unlink()
        with self.assertRaisesRegex(ValueError, 'Required JSON missing'):
            self.f.plan()

    def test_wrong_check_build_refused(self):
        def edit(record):
            argv = record[1]['argv']
            argv[argv.index('--build') + 1] = 'build/dev/linked'
        self.f.edit(self.f.default / 'CHECKS.json', edit)
        with self.assertRaisesRegex(ValueError, 'different linked build'):
            self.f.plan()

    def test_missing_current_pin_header_refused(self):
        self.f.edit(self.f.default / 'CHECKS.json', lambda r: r[5]['argv'].__delitem__(slice(-2, None)))
        with self.assertRaisesRegex(ValueError, 'complete current header'):
            self.f.plan()

    def test_vendor_record_difference_refused(self):
        self.f.edit(self.f.dev / 'VENDOR_LOCK.json', lambda r: r['members'][0].update(sha256='1' * 64))
        with self.assertRaisesRegex(ValueError, 'Vendor dependency records differ'):
            self.f.plan()

    def test_failed_or_missing_standard_check_refused(self):
        self.f.edit(self.f.default / 'CHECKS.json', lambda r: r.pop())
        with self.assertRaisesRegex(ValueError, 'standard check sequence'):
            self.f.plan()

    def test_pin_failure_refused(self):
        self.f.edit(self.f.default / 'linked/ORIGINAL_PIN_CHECK.json', lambda r: r.update(all_match=False))
        with self.assertRaisesRegex(ValueError, 'instruction proof failed'):
            self.f.plan()

    def test_private_absolute_path_refused_and_root_normalised(self):
        self.f.host['tests'][0]['stderr'] = '/home/private-person/project/credentials.txt'
        write_json(self.f.host_path, self.f.host)
        with self.assertRaisesRegex(ValueError, 'External absolute path'):
            self.f.plan()
        self.assertEqual(bundle.public_json(str(self.root / 'src/example.c'), self.root), '${ROOT}/src/example.c')
        for v in ('/dev/mtd0', '/lib/ld-linux-aarch64.so.1', '/proc/stat'):
            self.assertEqual(bundle.public_json(v, self.root), v)
        for v in ('/proc/stat/private', '/proc/self/cwd', '/proc/statistics'):
            with self.assertRaisesRegex(ValueError, 'External absolute path'):
                bundle.public_json(v, self.root)

    def test_existing_publication_refused(self):
        p = self.root / 'docs/verification_7.0.3'
        p.mkdir(parents=True)
        (p / 'keep').write_text('preserve')
        with self.assertRaisesRegex(ValueError, 'target already exists'):
            self.f.plan()
        self.assertEqual((p / 'keep').read_text(), 'preserve')

    def test_broken_symlink_publication_refused(self):
        p = self.root / 'docs/verification_7.0.3'
        p.parent.mkdir(parents=True)
        p.symlink_to(self.root / 'missing')
        with self.assertRaisesRegex(ValueError, 'target already exists'):
            self.f.plan()
        self.assertTrue(p.is_symlink())

    def test_payload_tamper_refused(self):
        (self.f.package / 'IQ4.fwp').write_bytes(b'not firmware')
        with self.assertRaisesRegex(ValueError, 'Recorded file changed'):
            self.f.plan()

    def test_second_rename_failure_rolls_back_first(self):
        plan = self.f.plan()
        rename = os.rename
        def fail_second(source, destination):
            if Path(destination) == plan[1]:
                raise OSError('synthetic second rename failure')
            return rename(source, destination)
        with patch.object(bundle.os, 'rename', side_effect=fail_second):
            with self.assertRaisesRegex(OSError, 'second rename failure'):
                bundle.apply_bundle(self.root, plan)
        self.assertFalse(plan[0].exists())
        self.assertFalse(plan[1].exists())
        self.assertFalse(any(self.root.glob('.release-bundle-*')))


if __name__ == '__main__':
    unittest.main()
