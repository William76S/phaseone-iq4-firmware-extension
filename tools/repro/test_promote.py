#!/usr/bin/env python3
"""Test release promotion with small synthetic files and receipts only.

No firmware is compiled or executed. All writes remain in temporary fixtures.
"""
from __future__ import annotations

import copy
import json
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch

import promote


class Fixture:
    def __init__(self, root, *, checker_only_pin=False, second_id=1):
        self.root = Path(root).resolve()
        self.build = self.root / 'build/repro7.00.3'
        self.package = self.root / 'deploy/rebuilt7.00.3'
        self.arguments = dict(root=self.root, development_build='build/repro7.00.3',
                              package='deploy/rebuilt7.00.3', project_version='7.0.3',
                              revision='test-feature')
        self.file('src/module.c', b'new project source\n')
        self.file('tools/firmware/module/pins.h', b'pinned instructions\n')
        checker = 'tools/firmware/checker_only/pins.h'
        if checker_only_pin:
            self.file(checker, b'linked image verifier instructions\n')
        self.file('build/dependencies/vendor/header.h', b'fixed vendor header\n')
        for path in promote.BUILD_TOOLS:
            self.file(path, b'# host build tool fixture\n')
        old_source = dict(path='${ROOT}/src/module.c', bytes=1, sha256='0' * 64)
        old_pin = dict(path='${ROOT}/tools/firmware/module/pins.h', bytes=1, sha256='0' * 64)
        vendor = self.identity('build/dependencies/vendor/header.h')
        vendor['path'] = '${OPENH264}/header.h'
        self.vendor = vendor
        self.recipes = dict(schema='fixture', object_count=2,
                            objects=[
                                dict(id=0, kind='project_compile',
                                     original_object=dict(path='history/module.o', bytes=123, sha256='a' * 64),
                                     clean_object=dict(path='old/module.o', bytes=1, sha256='b' * 64),
                                     sources=[old_source], dependencies=[old_source, old_pin]),
                                dict(id=second_id, kind='openh264_compile',
                                     original_object=dict(path='history/vendor.o', bytes=124, sha256='c' * 64),
                                     sources=[vendor], dependencies=[vendor])],
                            project_source_header_closure=[old_source, old_pin],
                            original_pin_header_closure=[old_pin],
                            openh264=dict(commit='fixed-vendor-commit'))
        if checker_only_pin:
            self.recipes['original_pin_header_closure'].append(
                dict(path='${ROOT}/' + checker, bytes=1, sha256='0' * 64))
        self.spec = dict(schema='fixture', stock=dict(path='inputs/stock.bin', bytes=1, sha256='d' * 64),
                         objects=[], aliases=[dict(symbol='native_interface', va=1234)],
                         BL_hooks=[dict(va=5678, old_hex='01020304', target_symbol='module')],
                         auxiliary_hooks=[], required_functions=['module'], expected_hook_count=1,
                         compile=['historical command'], compiler={'path': 'old/tool'},
                         source_manifests=['historical source'], receipts=['historical receipt'])
        self.release = dict(schema='fixture', project_version='7.0.2', app_version='7.00.2',
                            system_version='9.00.2', date='2026-10-11', revision='old-release',
                            hardware_acceptance=True, unchanged_metadata='preserve this')
        for name, value in zip(promote.MANIFESTS, (self.recipes, self.spec, self.release)):
            self.write(name, value)
        objects = []
        for identifier, kind in ((0, 'project_compile'), (second_id, 'openh264_compile')):
            path = f'build/repro7.00.3/objects/{identifier}/module.o'
            self.file(path, b'compiled fixture object ' + str(identifier).encode())
            objects.append(dict(id=identifier, kind=kind, object=self.identity(path),
                                matches_release_reference=False))
        self.compiled = dict(objects=objects, all_compiled_from_source=True, camera_accessed=False)
        self.write('build/repro7.00.3/COMPILE.json', self.compiled)
        self.file('build/repro7.00.3/linked/User_7.00.3.bin', b'sealed User fixture\n')
        self.file('deploy/rebuilt7.00.3/IQ4_7.00.3.fwp', b'package fixture\n')
        self.user = self.identity('build/repro7.00.3/linked/User_7.00.3.bin')
        self.fwp = self.identity('deploy/rebuilt7.00.3/IQ4_7.00.3.fwp')
        self.result = dict(schema='iq4_clean_source_build_v1', app_version='7.00.3',
                           system_version='9.00.3', date='2026-10-11', compiled_objects=2,
                           every_object_recompiled=True, objects_match_release=False,
                           User=self.user, FWP=self.fwp, exact_release_reproduced=False,
                           camera_accessed=False, hardware_acceptance=False)
        self.write('deploy/rebuilt7.00.3/REPRODUCIBILITY.json', self.result)
        self.source_lock = dict(schema='iq4_actual_target_preprocessor_source_closure_v1',
                                project_inputs={'0': ['src/module.c', 'tools/firmware/module/pins.h']},
                                members=[self.identity(path) for path in
                                         ('src/module.c', 'tools/firmware/module/pins.h',
                                          'build/dependencies/vendor/header.h')],
                                actual_new_includes_included=True, target_executed=False,
                                camera_accessed=False)
        self.write('build/repro7.00.3/SOURCE_LOCK.json', self.source_lock)
        linked_inputs = copy.deepcopy(self.spec)
        linked_inputs.update(objects=[item['object'] for item in objects], compile=[],
                             compiler={'path': 'fixture/compiler'}, receipts=[],
                             source_manifests=[self.identity('build/repro7.00.3/SOURCE_LOCK.json')])
        self.write('build/repro7.00.3/INPUTS.json', linked_inputs)
        inputs = self.identity('build/repro7.00.3/INPUTS.json')
        self.write('build/repro7.00.3/linked/BUILD.json',
                   dict(spec=inputs, User=self.user, object_count=2, linked_contract_sealed=True,
                        camera_accessed=False, target_executed=False))
        self.pin_proof = dict(User=self.user, groups=[dict(header=self.identity('tools/firmware/module/pins.h'),
                                                           windows=[dict(va='0x400000', bytes=4, matches=True)])],
                              total_windows=1, all_match=True, all_other_pin_bytes_original=True,
                              static_only=True, target_executed=False)
        if checker_only_pin:
            self.pin_proof['groups'].append(dict(header=self.identity(checker),
                                                 windows=[dict(va='0x400004', bytes=4, matches=True)]))
            self.pin_proof['total_windows'] = 2
        self.write('build/repro7.00.3/linked/ORIGINAL_PIN_CHECK.json', self.pin_proof)
        checks = []
        for script in promote.REQUIRED_STEPS:
            argv = ['python3', script]
            if script == promote.REQUIRED_STEPS[0]:
                argv += ['--spec', inputs['path'], '--spec-sha256', inputs['sha256'],
                         '--output', 'build/repro7.00.3/linked', '--app-version', '7.00.3']
            elif script == promote.REQUIRED_STEPS[-1]:
                argv += ['--user-payload', self.user['path'], '--expected-user-sha256', self.user['sha256'],
                         '--release-version', '7.00.3', '--app-version', '7.00.3',
                         '--system-version', '9.00.3', '--release-date', '2026-10-11',
                         '--emit-candidate-directory', 'deploy/rebuilt7.00.3']
            else:
                argv += ['--build', 'build/repro7.00.3/linked']
            checks.append(dict(argv=argv, exit=0, stdout='', stderr=''))
        self.write('build/repro7.00.3/CHECKS.json', checks)
        self.context = dict(schema='iq4_build_context_v1', mode='development',
                            app_version='7.00.3', system_version='9.00.3', date='2026-10-11',
                            manifests=[self.identity(path) for path in promote.MANIFESTS],
                            tools=[self.identity(path) for path in promote.BUILD_TOOLS])
        self.write('build/repro7.00.3/BUILD_CONTEXT.json', self.context)

    def file(self, name, data):
        path = self.root / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(data)

    def identity(self, name):
        return promote._row(self.root, self.root / name)

    def write(self, name, value):
        self.file(name, (json.dumps(value, indent=2) + '\n').encode())

    def read(self, name):
        return json.loads((self.root / name).read_text())

    def manifests(self):
        return {path: (self.root / path).read_bytes() for path in promote.MANIFESTS}


class PromotionTests(unittest.TestCase):
    def setUp(self):
        self.temporary = tempfile.TemporaryDirectory(prefix='iq4-promote-test-')
        self.addCleanup(self.temporary.cleanup)
        self.fixture = Fixture(self.temporary.name)

    def rejected(self, **overrides):
        arguments = dict(self.fixture.arguments, **overrides)
        before = self.fixture.manifests()
        with self.assertRaises(promote.PromotionError):
            promote.promote(**arguments)
        self.assertEqual(before, self.fixture.manifests())

    def test_default_is_read_only_and_public_plan_has_no_absolute_path(self):
        before = self.fixture.manifests()
        plan = promote.promote(**self.fixture.arguments)
        self.assertFalse(plan['applied'])
        self.assertFalse(plan['hardware_acceptance'])
        self.assertEqual(plan['compiled_objects'], 2)
        self.assertNotIn(str(self.fixture.root), json.dumps(plan))
        self.assertEqual(before, self.fixture.manifests())
        self.assertFalse((self.fixture.root / 'build/release-promotions').exists())

    def test_apply_freezes_actual_identities_and_preserves_abi_vendor_and_roles(self):
        before = self.fixture.manifests()
        plan = promote.promote(**self.fixture.arguments, apply=True)
        self.assertTrue(plan['applied'])
        backup = self.fixture.root / plan['backup']
        for path, data in before.items():
            self.assertEqual(data, (backup / Path(path).name).read_bytes())
        recipes = self.fixture.read(promote.MANIFESTS[0])
        for old, new, compiled in zip(self.fixture.recipes['objects'], recipes['objects'],
                                      self.fixture.compiled['objects']):
            self.assertEqual(old['original_object'], new['original_object'])
            self.assertEqual(compiled['object'], new['clean_object'])
        self.assertEqual(self.fixture.vendor, recipes['objects'][1]['sources'][0])
        self.assertEqual(self.fixture.vendor, recipes['objects'][1]['dependencies'][0])
        self.assertEqual(self.fixture.recipes['openh264'], recipes['openh264'])
        self.assertEqual(len(recipes['project_source_header_closure']), 2)
        self.assertEqual([v['path'].removeprefix('${ROOT}/') for v in recipes['objects'][0]['dependencies']],
                         ['src/module.c', 'tools/firmware/module/pins.h'])
        self.assertEqual(recipes['objects'][0]['sources'][0]['sha256'],
                         self.fixture.identity('src/module.c')['sha256'])
        spec = self.fixture.read(promote.MANIFESTS[1])
        for key, value in self.fixture.spec.items():
            if key != 'objects':
                self.assertEqual(value, spec[key])
        release = self.fixture.read(promote.MANIFESTS[2])
        self.assertEqual(release['project_version'], '7.0.3')
        self.assertEqual(release['User_sha256'], self.fixture.user['sha256'])
        self.assertEqual(release['FWP_bytes'], self.fixture.fwp['bytes'])
        self.assertEqual(release['unchanged_metadata'], 'preserve this')
        self.assertFalse(release['hardware_acceptance'])

    def test_retired_id_gap_preserves_role_and_output_mapping(self):
        f = Fixture(self.temporary.name, second_id=7)
        promote.promote(**f.arguments, apply=True)
        rows = f.read(promote.MANIFESTS[0])['objects']
        self.assertEqual([r['id'] for r in rows], [0, 7])
        self.assertEqual(rows[1]['clean_object'], f.compiled['objects'][1]['object'])
        self.assertEqual(rows[1]['original_object'], f.recipes['objects'][1]['original_object'])

    def test_compiled_id_not_registered_is_rejected(self):
        f = self.fixture
        f.compiled['objects'][1]['id'] = 7
        f.write('build/repro7.00.3/COMPILE.json', f.compiled)
        self.rejected()

    def test_stale_manifest_rejected(self):
        release = self.fixture.read(promote.MANIFESTS[2])
        release['revision'] = 'edited-after-build'
        self.fixture.write(promote.MANIFESTS[2], release)
        self.rejected()

    def test_stale_build_driver_rejected(self):
        self.fixture.file('tools/repro/build.py', b'changed after build\n')
        self.rejected()

    def test_missing_context_requires_rebuild(self):
        (self.fixture.build / 'BUILD_CONTEXT.json').unlink()
        self.rejected()

    def test_wrong_mode_rejected(self):
        self.fixture.context['mode'] = 'release'
        self.fixture.write('build/repro7.00.3/BUILD_CONTEXT.json', self.fixture.context)
        self.rejected()

    def test_missing_context_member_rejected(self):
        self.fixture.context['tools'].pop()
        self.fixture.write('build/repro7.00.3/BUILD_CONTEXT.json', self.fixture.context)
        self.rejected()

    def test_tampered_object_user_and_fwp_rejected(self):
        paths = [self.fixture.compiled['objects'][0]['object']['path'],
                 self.fixture.user['path'], self.fixture.fwp['path']]
        for path in paths:
            with self.subTest(path=path):
                original = (self.fixture.root / path).read_bytes()
                self.fixture.file(path, original + b'tamper')
                self.rejected()
                self.fixture.file(path, original)

    def test_stale_source_and_header_rejected(self):
        for path in ('src/module.c', 'tools/firmware/module/pins.h'):
            with self.subTest(path=path):
                original = (self.fixture.root / path).read_bytes()
                self.fixture.file(path, original + b'changed')
                self.rejected()
                self.fixture.file(path, original)

    def test_checker_only_pin_is_verified_without_inventing_source_dependency(self):
        self.fixture = Fixture(self.fixture.root, checker_only_pin=True)
        plan = promote.promote(**self.fixture.arguments)
        self.assertEqual(plan['pin_header_count'], 2)
        self.assertEqual(plan['project_member_count'], 2)
        prepared = promote.prepare_promotion(**self.fixture.arguments)
        recipes = json.loads(prepared['next_bytes'][promote.MANIFESTS[0]])
        checker = '${ROOT}/tools/firmware/checker_only/pins.h'
        self.assertIn(checker, [row['path'] for row in recipes['original_pin_header_closure']])
        self.assertNotIn(checker, [row['path'] for row in recipes['project_source_header_closure']])
        self.fixture.file('tools/firmware/checker_only/pins.h', b'changed checker-only pin\n')
        self.rejected()

    def test_duplicate_or_missing_compile_ids_rejected(self):
        receipt = copy.deepcopy(self.fixture.compiled)
        receipt['objects'][1]['id'] = 0
        self.fixture.write('build/repro7.00.3/COMPILE.json', receipt)
        self.rejected()
        receipt['objects'].pop()
        self.fixture.write('build/repro7.00.3/COMPILE.json', receipt)
        self.rejected()

    def test_source_lock_escape_and_absolute_path_rejected(self):
        for path in ('../outside.c', '/tmp/absolute.c', '${ROOT}/../outside.c'):
            with self.subTest(path=path):
                receipt = copy.deepcopy(self.fixture.source_lock)
                receipt['members'][0]['path'] = path
                self.fixture.write('build/repro7.00.3/SOURCE_LOCK.json', receipt)
                self.rejected()

    def test_symlink_escape_rejected(self):
        with tempfile.TemporaryDirectory(prefix='iq4-promote-outside-') as outside:
            target = Path(outside) / 'source.c'
            target.write_bytes(b'new project source\n')
            source = self.fixture.root / 'src/module.c'
            source.unlink()
            source.symlink_to(target)
            self.rejected()

    def test_cli_path_escape_rejected(self):
        self.rejected(development_build='../outside')

    def test_bad_project_version_and_revision_rejected(self):
        for version in ('7.0.2', '7.0.4', '7.0', '256.0.3', '../7.0.3'):
            with self.subTest(version=version):
                self.rejected(project_version=version)
        self.rejected(revision='unsafe/revision')

    def test_old_app_or_system_and_bad_date_rejected(self):
        for field, value in (('app_version', '7.00.2'), ('system_version', '9.00.2'),
                             ('date', '2026-02-30'), ('date', '2026-1-1')):
            with self.subTest(field=field, value=value):
                receipt = dict(self.fixture.result, **{field: value})
                self.fixture.write('deploy/rebuilt7.00.3/REPRODUCIBILITY.json', receipt)
                self.rejected()

    def test_release_or_device_receipt_rejected(self):
        for field, value in (('exact_release_reproduced', True), ('camera_accessed', True),
                             ('hardware_acceptance', True), ('every_object_recompiled', False)):
            with self.subTest(field=field):
                self.fixture.write('deploy/rebuilt7.00.3/REPRODUCIBILITY.json',
                                   dict(self.fixture.result, **{field: value}))
                self.rejected()

    def test_failed_missing_reordered_checks_and_wrong_package_date_rejected(self):
        original = self.fixture.read('build/repro7.00.3/CHECKS.json')
        variants = []
        failed = copy.deepcopy(original)
        failed[1]['exit'] = 1
        variants.append(failed)
        variants.append(original[:-1])
        variants.append([original[0], original[2], original[1]] + original[3:])
        date = copy.deepcopy(original)
        argv = date[-1]['argv']
        argv[argv.index('--release-date') + 1] = '2026-10-10'
        variants.append(date)
        for index, receipt in enumerate(variants):
            with self.subTest(variant=index):
                self.fixture.write('build/repro7.00.3/CHECKS.json', receipt)
                self.rejected()

    def test_mismatched_linked_hooks_rejected(self):
        inputs = self.fixture.read('build/repro7.00.3/INPUTS.json')
        inputs['BL_hooks'][0]['va'] += 4
        self.fixture.write('build/repro7.00.3/INPUTS.json', inputs)
        self.rejected()

    def test_incomplete_seal_or_pin_proof_rejected(self):
        linked = self.fixture.read('build/repro7.00.3/linked/BUILD.json')
        linked['linked_contract_sealed'] = False
        self.fixture.write('build/repro7.00.3/linked/BUILD.json', linked)
        self.rejected()
        linked['linked_contract_sealed'] = True
        self.fixture.write('build/repro7.00.3/linked/BUILD.json', linked)
        receipt = copy.deepcopy(self.fixture.pin_proof)
        receipt['groups'][0]['windows'][0]['matches'] = False
        self.fixture.write('build/repro7.00.3/linked/ORIGINAL_PIN_CHECK.json', receipt)
        self.rejected()

    def test_existing_backup_refused_without_manifest_writes(self):
        backup = self.fixture.root / 'build/release-promotions/7.0.3'
        backup.mkdir(parents=True)
        self.rejected(apply=True)

    def test_failed_second_write_restores_all_attempted_manifests(self):
        before = self.fixture.manifests()
        original = promote._atomic_write
        calls = 0

        def fail_second(path, data):
            nonlocal calls
            calls += 1
            if calls == 2:
                raise OSError('synthetic write failure')
            original(path, data)

        with patch.object(promote, '_atomic_write', side_effect=fail_second):
            self.rejected(apply=True)
        self.assertEqual(before, self.fixture.manifests())
        failure = self.fixture.read('build/release-promotions/7.0.3/FAILURE.json')
        self.assertTrue(failure['rolled_back'])
        self.assertEqual(failure['restore_from_backup'], [])

    def test_failure_after_replace_also_restores_that_manifest(self):
        before = self.fixture.manifests()
        original = promote._atomic_write
        calls = 0

        def fail_after_second(path, data):
            nonlocal calls
            calls += 1
            original(path, data)
            if calls == 2:
                raise OSError('synthetic failure after replacement')

        with patch.object(promote, '_atomic_write', side_effect=fail_after_second):
            self.rejected(apply=True)
        self.assertEqual(before, self.fixture.manifests())

    def test_failed_completion_record_rolls_back_three_manifests(self):
        before = self.fixture.manifests()
        original = promote._atomic_write

        def fail_completion(path, data):
            if path.name == 'APPLIED.json':
                raise OSError('synthetic completion record failure')
            original(path, data)

        with patch.object(promote, '_atomic_write', side_effect=fail_completion):
            self.rejected(apply=True)
        self.assertEqual(before, self.fixture.manifests())
        self.assertTrue(self.fixture.read('build/release-promotions/7.0.3/FAILURE.json')['rolled_back'])

    def test_revalidation_catches_preimage_change_before_apply(self):
        original = promote.prepare_promotion
        calls = 0

        def mutate_before_second(**arguments):
            nonlocal calls
            calls += 1
            if calls == 2:
                self.fixture.file('tools/repro/release.json', b'{"external edit": true}\n')
            return original(**arguments)

        with patch.object(promote, 'prepare_promotion', side_effect=mutate_before_second):
            with self.assertRaises(promote.PromotionError):
                promote.promote(**self.fixture.arguments, apply=True)
        self.assertEqual(self.fixture.read('tools/repro/release.json'), {'external edit': True})
        self.assertFalse((self.fixture.root / 'build/release-promotions').exists())


if __name__ == '__main__':
    unittest.main()
