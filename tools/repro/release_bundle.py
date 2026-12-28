#!/usr/bin/env python3
"""Validate two source builds and assemble host-only release evidence.

Dry-run is the default. This tool does not compile, connect to a camera, install,
change the release manifest, create Git commits, or upload anything. Existing
publication directories are never overwritten. Local records are evidence, not
cryptographically authenticated attestations; rerun checks when their origin is
not trusted.
"""
from pathlib import Path
import argparse
import datetime
import hashlib
import io
import json
import os
import re
import shutil
import sys
import tempfile
import xml.etree.ElementTree as ET
import zipfile

ROOT = Path(__file__).resolve().parents[2]
BASE_RECORDS = ('COMPILE.json', 'SOURCE_LOCK.json', 'VENDOR_LOCK.json',
                'INPUTS.json', 'CHECKS.json', 'LOADER_ABI_PROOF.json', 'BUILD_CONTEXT.json')
LINK_RECORDS = ('BUILD.json', 'LINK_REPORT.json', 'ROOT_INSPECTION.json',
                'CONTRACT_SEAL.json', 'ORIGINAL_PIN_CHECK.json',
                'LINKED_UNWIND_STATIC.json', 'LINKED_UNWIND_SEMANTIC_IDENTITY.json')
CHECK_SCRIPTS = ('tools/firmware/f4_h264_release_67/build.py',
                 'tools/firmware/f4_h264_link_67/verify.py',
                 'tools/firmware/f4_h264_link_67/seal.py',
                 'tools/firmware/f4_h264_release_67/verify_user.py',
                 'tools/firmware/f4_h264_link_67/verify.py',
                 'tools/firmware/major_release_70/verify_pins.py',
                 'tools/firmware/user_only_package_stock_wrapper_03/package.py')
LICENSES = {
    'OpenH264-LICENSE.txt': 'dd5c1c9668512530fa5a96e4c29ac4033d70a7eeb0eed7a42fddb6dd794ebdbb',
    'libjpeg-turbo-LICENSE.md': '5c08657eda60b7946a913ee22ac73603335a468a6aa95204506a1586a8d677ee',
    'README.ijg': '53a3e3c299e08856964f4c5986e242c3695837b73c64625092f70c774e8af5d2',
    'THIRD_PARTY_NOTICES.md': '634d274fbd56c21ed4c225fd8fa90f23d2332c460b9607f5e05198107a3d2f6c',
}
CAMERA_PATHS = {'/lib/ld-linux-aarch64.so.1', '/dev/mtd0', '/proc/stat'}
ABSOLUTE = re.compile(r'(?<![\w$}])/(?:[A-Za-z0-9_.-]+/)*[A-Za-z0-9_.-]+')


def require(condition, message):
    if not condition:
        raise ValueError(message)


def digest(data):
    return hashlib.sha256(data).hexdigest()


def inside(root, path):
    p = Path(path)
    if not p.is_absolute():
        p = root / p
    resolved = p.resolve()
    require(resolved.is_relative_to(root), 'Input or output escapes repository root')
    # A publication source must not be a symlink to a different local artifact.
    require(not p.is_symlink(), 'Symlink input or output refused')
    return resolved


def file_row(root, path):
    p = inside(root, path)
    require(p.is_file(), 'Required file missing: ' + str(p.relative_to(root)))
    body = p.read_bytes()
    return {'path': str(p.relative_to(root)), 'bytes': len(body), 'sha256': digest(body)}


def recorded_path(root, item):
    require(isinstance(item, dict) and isinstance(item.get('path'), str), 'Invalid file row')
    require(type(item.get('bytes')) is int and item['bytes'] >= 0 and
            re.fullmatch(r'[0-9a-f]{64}', str(item.get('sha256', ''))), 'Invalid file identity')
    name = item['path'].removeprefix('${ROOT}/')
    require('${' not in name, 'Unresolved file identity path')
    return inside(root, name)


def verify_row(root, item, within=None):
    p = recorded_path(root, item)
    if within is not None:
        require(p.is_relative_to(within), 'Recorded artifact is outside its build/package directory')
    actual = file_row(root, p)
    require(all(actual[k] == item[k] for k in ('bytes', 'sha256')),
            'Recorded file changed: ' + actual['path'])
    return p


def load(path):
    def unique(pairs):
        result = {}
        for key, value in pairs:
            require(key not in result, 'Duplicate JSON key')
            result[key] = value
        return result
    require(path.is_file(), 'Required JSON missing: ' + path.name)
    return json.loads(path.read_text(), object_pairs_hook=unique)


def public_json(value, root, key=''):
    """Remove the repository location; reject other host locations/secrets.

    Fixed public camera ABI paths and valid JSON-pointer fields are deliberately
    retained. All other absolute host locations must be normalised upstream.
    """
    if isinstance(value, dict):
        return {public_json(k, root): public_json(v, root, k) for k, v in value.items()}
    if isinstance(value, list):
        return [public_json(v, root, key) for v in value]
    if not isinstance(value, str):
        return value
    text = value.replace(str(root) + '/', '${ROOT}/').replace(str(root), '${ROOT}')
    if key == 'json_pointer':
        require(text.startswith('/') and not re.search(r'[\s\\]', text), 'Invalid JSON pointer')
        return text
    require(not re.search(r'(?:[A-Za-z]:[\\/]|ghp_[A-Za-z0-9]{20,}|github_pat_[A-Za-z0-9_]{20,})', text),
            'Private path or credential pattern in public record')
    # Placeholder-relative paths are already location independent; URLs are
    # identifiers, not host file paths. Strip them only for this detection.
    scan = re.sub(r'\$\{[A-Z0-9_]+\}(?:/[\w.+-]+)*', '', text)
    scan = re.sub(r'https?://[^\s"<>]+', '', scan)
    for match in ABSOLUTE.finditer(scan):
        require(match.group(0) in CAMERA_PATHS, 'External absolute path in public record; normalise upstream')
    return text


def encoded(value, root):
    return (json.dumps(public_json(value, root), indent=2, ensure_ascii=False) + '\n').encode()


def rows_by_path(root, members, actual=False):
    require(isinstance(members, list) and members, 'Empty source/input identity list')
    rows = {}
    for item in members:
        p = verify_row(root, item) if actual else recorded_path(root, item)
        name = str(p.relative_to(root))
        require(name not in rows, 'Duplicate source/input identity')
        rows[name] = (item['bytes'], item['sha256'])
    return rows


def option(argv, flag):
    require(argv.count(flag) == 1 and argv.index(flag) + 1 < len(argv), 'Missing or repeated check option ' + flag)
    return argv[argv.index(flag) + 1]


def read_build(root, directory, package, release, mode):
    records = {n: load(directory / n) for n in BASE_RECORDS}
    records.update({n: load(directory / 'linked' / n) for n in LINK_RECORDS})
    repro = load(package / 'REPRODUCIBILITY.json')
    count = release['compiled_objects']
    for key in ('app_version', 'system_version', 'date'):
        require(repro.get(key) == release[key], 'Build version/date differs from release')
    require(repro.get('compiled_objects') == count and repro.get('every_object_recompiled') is True and
            repro.get('exact_release_reproduced') is (mode == 'release') and
            repro.get('camera_accessed') is False and repro.get('hardware_acceptance') is False,
            'Invalid source-build completion claims')
    if mode == 'release':
        require(repro.get('objects_match_release') is True, 'Default objects do not match frozen release')
    context = records['BUILD_CONTEXT.json']
    require(context.get('schema') == 'iq4_build_context_v1' and context.get('mode') == mode,
            'Missing/wrong build context; rebuild with current driver')
    require(all(context.get(k) == release[k] for k in ('app_version', 'system_version', 'date')),
            'Build context version/date mismatch')
    for field, names in [('manifests', ('recipes.json', 'production_spec.json', 'release.json')),
                         ('tools', ('build.py', 'source_closure.py', 'bootstrap.py'))]:
        expected = {'tools/repro/' + n for n in names}
        entries = rows_by_path(root, context.get(field), actual=(mode == 'release'))
        require(set(entries) == expected, 'Build context does not bind all required inputs')
    compile_record = records['COMPILE.json']
    require(compile_record.get('all_compiled_from_source') is True and
            compile_record.get('camera_accessed') is False, 'Objects are not a host source build')
    compiled = compile_record.get('objects', [])
    objects = {}
    recipes = load(root / 'tools/repro/recipes.json')
    require(recipes.get('object_count') == count and len(recipes['objects']) == count, 'Manifest object count mismatch')
    ids = [x.get('id') for x in compiled]
    recipe_ids = [r.get('id') for r in recipes['objects']]
    require(len(ids) == count and all(type(i) is int and i >= 0 for i in ids + recipe_ids) and
            len(set(ids)) == len(set(recipe_ids)) == count and set(ids) == set(recipe_ids),
            'Object ids/count are incomplete or duplicated')
    recipe_roles = {r['id']: r for r in recipes['objects']}
    for item in compiled:
        role = recipe_roles[item['id']]
        require(item.get('kind') == role['kind'], 'Object source role differs from current recipe')
        p = verify_row(root, item['object'], directory / 'objects')
        require(p.suffix == '.o' and p.parent.name == str(item['id']), 'Wrong compiled object location')
        if mode == 'release':
            require(item.get('matches_release_reference') is True, 'Default object not matched')
        objects[item['id']] = (item['object']['bytes'], item['object']['sha256'])
    inputs = records['INPUTS.json']
    require(inputs.get('objects') == [r['object'] for r in sorted(compiled, key=lambda r: r['id'])],
            'Link input objects differ from compile record')
    require(len(inputs.get('source_manifests', [])) == 1, 'Missing source closure binding')
    require(verify_row(root, inputs['source_manifests'][0]) == directory / 'SOURCE_LOCK.json',
            'Link input refers to another source closure')
    source = rows_by_path(root, records['SOURCE_LOCK.json'].get('members'))
    project = {k: v for k, v in source.items() if k.startswith(('src/', 'tools/'))}
    require(project, 'No project source closure')
    for name, identity in project.items():
        actual = file_row(root, root / name)
        require((actual['bytes'], actual['sha256']) == identity, 'Project source changed after build: ' + name)
    # Generated vendor headers live in each build directory. Normalise only
    # that prefix when comparing the two actual dependency closures.
    build_prefix = str(directory.relative_to(root)) + '/'
    canonical_source = {('${BUILD}/' + k[len(build_prefix):] if k.startswith(build_prefix) else k): v
                        for k, v in source.items()}
    checks = records['CHECKS.json']
    require(isinstance(checks, list) and len(checks) == len(CHECK_SCRIPTS), 'Incomplete standard check sequence')
    for check, script in zip(checks, CHECK_SCRIPTS):
        argv = check.get('argv', [])
        require(isinstance(argv, list) and len(argv) >= 2 and check.get('exit') == 0 and argv[1] == script,
                'Failed or missing standard link/seal/pins/package check')
    for check in checks[1:-1]:
        require(inside(root, option(check['argv'], '--build')) == directory / 'linked',
                'Standard check points to a different linked build')
    require(inside(root, option(checks[2]['argv'], '--loader-proof')) == directory / 'LOADER_ABI_PROOF.json',
            'Seal check loader proof mismatch')
    pin_argv = checks[5]['argv']
    checked_headers = [pin_argv[i + 1] for i, value in enumerate(pin_argv[:-1]) if value == '--header']
    expected_headers = [row['path'].removeprefix('${ROOT}/') for row in recipes['original_pin_header_closure']]
    require(checked_headers == expected_headers and checked_headers, 'Pin check did not use the complete current header list')
    first, package_check = checks[0]['argv'], checks[-1]['argv']
    require(inside(root, option(first, '--spec')) == directory / 'INPUTS.json' and
            option(first, '--spec-sha256') == file_row(root, directory / 'INPUTS.json')['sha256'] and
            inside(root, option(first, '--output')) == directory / 'linked' and
            option(first, '--app-version') == release['app_version'], 'Link check input/version mismatch')
    for key, flag in [('app_version', '--release-version'), ('app_version', '--app-version'),
                      ('system_version', '--system-version'), ('date', '--release-date')]:
        require(option(package_check, flag) == release[key], 'Package check version/date mismatch')
    require(inside(root, option(package_check, '--emit-candidate-directory')) == package,
            'Package check output mismatch')
    for kind in ('User', 'FWP'):
        p = verify_row(root, repro[kind], directory / 'linked' if kind == 'User' else package)
        require(repro[kind]['bytes'] == release[kind + '_bytes'] and
                repro[kind]['sha256'] == release[kind + '_sha256'], kind + ' differs from frozen release')
        if kind == 'User':
            user = p
        else:
            fwp = p
    require(inside(root, option(package_check, '--user-payload')) == user and
            option(package_check, '--expected-user-sha256') == release['User_sha256'], 'Package User binding mismatch')
    for name, key in [('BUILD.json', 'User'), ('ROOT_INSPECTION.json', 'User'),
                      ('ORIGINAL_PIN_CHECK.json', 'User'), ('LINKED_UNWIND_STATIC.json', 'User'),
                      ('CONTRACT_SEAL.json', 'sealed_User')]:
        require(records[name].get(key) == repro['User'], 'Linked proof refers to different User: ' + name)
    require(records['BUILD.json'].get('object_count') == count and
            records['BUILD.json'].get('linked_contract_sealed') is True, 'Invalid sealed build')
    linked = directory / 'linked'
    report = records['LINK_REPORT.json']
    require(verify_row(root, records['BUILD.json'].get('link_report'), linked) ==
            linked / 'LINK_REPORT.json', 'Link report path mismatch')
    require(report.get('candidate_bytes') == repro['User']['bytes'] and
            report.get('candidate_sha256') == repro['User']['sha256'],
            'Link report refers to different User')
    require(verify_row(root, records['CONTRACT_SEAL.json'].get('loader_ABI_proof'), directory) ==
            directory / 'LOADER_ABI_PROOF.json', 'Loader proof path mismatch')
    root_proof = records['ROOT_INSPECTION.json']
    require(root_proof.get('actual_objects_verified') == count and root_proof.get('linked_contract_sealed') is True and
            root_proof.get('original_changes_all_finite_allowed') is True and root_proof.get('no_RWX') is True,
            'Independent root inspection incomplete')
    pins = records['ORIGINAL_PIN_CHECK.json']
    require(pins.get('all_match') is True and pins.get('all_other_pin_bytes_original') is True and
            pins.get('total_windows', 0) > 0, 'Original instruction proof failed')
    require(pins.get('groups') and sum(len(g['windows']) for g in pins['groups']) == pins['total_windows'] and
            [g['header']['path'].removeprefix('${ROOT}/') for g in pins['groups']] == expected_headers and
            all(w.get('matches') is True for g in pins['groups'] for w in g['windows']),
            'Original instruction window mismatch')
    for group in pins['groups']:
        verify_row(root, group['header'])
    unwind = records['LINKED_UNWIND_STATIC.json']
    require(all(unwind.get(k) is True for k in ('all_own_FDE_PC_ranges_and_EH_header_pairs_verified',
            'all_own_LSDA_actions_and_landing_pads_verified', 'all_own_immutable_unwind_dependencies_verified')),
            'Linked unwind proof incomplete')
    seal = records['CONTRACT_SEAL.json']
    require(seal.get('original_bytes_unchanged') is True and seal.get('instructions_CFI_LSDA_unchanged') is True,
            'Seal modified executable/unwind bytes')
    require(verify_row(root, seal['semantic_identity_file']) == directory / 'linked' / 'LINKED_UNWIND_SEMANTIC_IDENTITY.json'
            and seal.get('static_review_sha256') == seal['semantic_identity_file']['sha256'], 'Seal identity mismatch')
    for record in (records['BUILD.json'], root_proof, unwind, seal):
        require(record.get('target_executed') is False and record.get('camera_accessed') is False,
                'Host-only bundle cannot carry hardware claims')
    require(pins.get('target_executed') is False and records['LOADER_ABI_PROOF.json'].get('target_executed') is False,
            'Host-only pin/loader proof required')
    check_container(fwp, user, release)
    return records, repro, objects, canonical_source, fwp


def check_container(fwp, user, release):
    """Verify the actual nested archive, not only the package JSON."""
    def unzip(body, expected):
        with zipfile.ZipFile(io.BytesIO(body)) as archive:
            require(archive.namelist() == expected, 'Unexpected package members or duplicate entry')
            require(all(not x.is_dir() and x.file_size <= 512 * 1024 * 1024 for x in archive.infolist()),
                    'Unexpected package member size')
            return {n: archive.read(n) for n in expected}
    outer = unzip(fwp.read_bytes(), ['manifest.xml', 'IQ4-user-only.fwr'])
    manifest = ET.fromstring(outer['manifest.xml'])
    require(manifest.tag == 'system_package' and manifest.get('version') == release['system_version'] and
            manifest.get('date') == release['date'] and len(manifest) == 1 and
            manifest[0].tag == 'firmware_package' and manifest[0].get('version') == release['app_version'] and
            manifest[0].text == 'IQ4-user-only.fwr', 'Outer package version/date mismatch')
    leaf = 'P1Linux_' + release['app_version'] + '.bin'
    inner = unzip(outer['IQ4-user-only.fwr'], ['manifest.xml', leaf])
    m = ET.fromstring(inner['manifest.xml'])
    require(m.tag == 'release' and m.get('release_version') == release['app_version'] and
            m.get('release_date') == release['date'] and len(m) == 1 and m[0].get('type') == 'LinuxApp' and
            len(m[0]) == 1 and m[0][0].get('version') == release['app_version'] and m[0][0].text == leaf,
            'Inner package version/date mismatch')
    require(inner[leaf] == user.read_bytes(), 'FWP contains a different User payload')


def check_host(root, report):
    cases_file = root / 'tests/current_host_cases.json'
    cases = load(cases_file)
    host = load(report)
    require(host.get('level') == 'host' and host.get('camera_accessed') is False and
            host.get('hardware_acceptance') is False and host.get('all_passed') is True,
            'Incomplete or non-host regression report')
    require(verify_row(root, host['cases_manifest']) == cases_file and
            verify_row(root, host['runner']) == root / 'tests/run_current.py', 'Stale host case/runner identity')
    members = rows_by_path(root, host.get('tested_source_members'), actual=True)
    required = {s for c in cases for s in c['sources'] + c.get('c_sources', []) + c.get('included_tests', [])}
    recipes = load(root / 'tools/repro/recipes.json')
    project_closure = rows_by_path(root, recipes.get('project_source_header_closure'), actual=True)
    required.update(project_closure)
    require(required <= set(members), 'Host report does not bind all case sources/current project closure')
    tests = host.get('tests', [])
    require(len(tests) == len(cases) and {t.get('name') for t in tests} == {c['name'] for c in cases},
            'Host report does not contain every current group exactly once')
    by_name = {t['name']: t for t in tests}
    for case in cases:
        t = by_name[case['name']]
        require(t.get('compile_exit') == 0 and t.get('run_exit') == 0, 'Host compilation/run failed')
        wanted = case.get('runs', [[]])
        require(t.get('runs') == [{'args': args, 'exit': 0} for args in wanted], 'Missing or failed host scenario')
        # Bind each C helper to its own command. A matching list of source
        # names alone cannot distinguish two different feature selections.
        helpers = case.get('c_sources', [])
        commands = [t.get('compile_argv', [])] + t.get('c_compile_commands', [])
        require(len(commands) == 1 + len(helpers), 'Host C helper command count changed')
        for index, command in enumerate(commands):
            wanted_sources = [helpers[index-1]] if index else case['sources']
            recorded = [v.removeprefix('${ROOT}/') for v in command]
            require(all(s in recorded for s in wanted_sources), 'Host compile record lacks current sources')
            options = case.get('defines', []) + (case.get('c_defines', []) if index else [])
            def macros(values):
                return [v for v in values if v.startswith(('-D', '-U')) and v != '-UNDEBUG']
            require(macros(recorded) == macros(options) and all(v in recorded for v in options),
                    'Host compile options differ from current case')
    return host, len(cases)


def plan_bundle(root, development_build, development_package, build, package, host_results):
    root = Path(root).resolve()
    directories = [inside(root, p) for p in (development_build, development_package, build, package)]
    require(len(set(directories)) == 4, 'Development and release output directories must be distinct')
    release_file = root / 'tools/repro/release.json'
    release = load(release_file)
    require(re.fullmatch(r'[0-9]+\.[0-9]+\.[0-9]+', release.get('project_version', '')) and
            type(release.get('compiled_objects')) is int and release['compiled_objects'] > 0,
            'Invalid release manifest')
    require(datetime.date.fromisoformat(release['date']).isoformat() == release['date'], 'Invalid release date')
    require(all(re.fullmatch(r'[0-9]+\.[0-9]+\.[0-9]+', release.get(k, '')) for k in ('app_version', 'system_version')),
            'Invalid application/system version')
    require(release.get('hardware_acceptance') is False, 'This tool bundles host evidence only')
    dev, dev_repro, dev_objects, dev_source, _ = read_build(root, directories[0], directories[1], release, 'development')
    default, repro, objects, source, fwp = read_build(root, directories[2], directories[3], release, 'release')
    require(dev_objects == objects, 'Development/default object bytes or hashes differ')
    require(dev_source == source, 'Development/default source members differ')
    vendor = default['VENDOR_LOCK.json']
    require(vendor == dev['VENDOR_LOCK.json'] and type(vendor.get('verified_dependency_count')) is int and
            vendor['verified_dependency_count'] > 0 and
            len(vendor.get('members', [])) == vendor['verified_dependency_count'], 'Vendor dependency records differ or are incomplete')
    host_path = inside(root, host_results)
    host, host_groups = check_host(root, host_path)
    version = release['project_version']
    docs = root / ('docs/verification_' + version)
    deploy = root / ('deploy/iq4_' + version)
    require(not any(p.exists() or p.is_symlink() for p in (docs, deploy)),
            'Publication target already exists; never overwrite a release')
    evidence, installation = {}, {}
    for name in BASE_RECORDS + LINK_RECORDS:
        evidence[name] = encoded(default[name], root)
        evidence['DEVELOPMENT_' + name] = encoded(dev[name], root)
    evidence['CURRENT_HOST_TESTS.json'] = encoded(host, root)
    evidence['DEVELOPMENT_REPRODUCIBILITY.json'] = encoded(dev_repro, root)
    evidence['REPRODUCIBILITY.json'] = encoded(repro, root)
    binding = {
        'release_manifest': file_row(root, release_file),
        'host_results': file_row(root, host_path),
        'cases_manifest': host['cases_manifest'], 'runner': host['runner'],
        'tested_source_members': host['tested_source_members'],
        'development_build_context': file_row(root, directories[0] / 'BUILD_CONTEXT.json'),
        'release_build_context': file_row(root, directories[2] / 'BUILD_CONTEXT.json'),
        'development_source_lock': file_row(root, directories[0] / 'SOURCE_LOCK.json'),
        'release_source_lock': file_row(root, directories[2] / 'SOURCE_LOCK.json'),
    }
    source_build = dict(schema='iq4_host_source_build_bundle_v1', compiled_objects=release['compiled_objects'],
                        source_directories=1, independent_generated_output_directories=2,
                        development_build_verified=True, default_build_verified=True,
                        all_object_hashes_match=True, source_members_match=True,
                        User_byte_identical_across_output_directories=True,
                        FWP_byte_identical_across_output_directories=True,
                        camera_accessed=False, hardware_acceptance=False,
                        independent_git_clone_verified=False, boot_failure_recovery_verified=False)
    evidence['SOURCE_BUILD.json'] = encoded(source_build, root)
    firmware_name = 'IQ4_' + version + '.fwp'
    installation[firmware_name] = fwp.read_bytes()
    installation['SHA256SUMS'] = (release['FWP_sha256'] + '  ' + firmware_name + '\n').encode()
    installation['REPRODUCIBILITY.json'] = encoded(repro, root)
    for name, sha in LICENSES.items():
        p = root / 'deploy/iq4_7.0.2' / name
        require(p.is_file() and digest(p.read_bytes()) == sha, 'Missing/modified retained license: ' + name)
        installation[name] = p.read_bytes()
    final = dict(schema='iq4_host_release_bundle_v1', evidence_level='static_and_host_only',
                 release=release, source_build=source_build, host=dict(groups=host_groups, all_current_groups_passed=True),
                 bindings=binding, camera_accessed=False, hardware_acceptance=False,
                 device_installation_tested=False, boot_failure_recovery_verified=False,
                 published_records={name: {'bytes': len(body), 'sha256': digest(body)} for name, body in evidence.items()})
    installation['FINAL_VERIFICATION.json'] = encoded(final, root)
    evidence['FINAL_VERIFICATION.json'] = installation['FINAL_VERIFICATION.json']
    evidence['README.md'] = (
        '# Host verification for IQ4 ' + version + '\n\n'
        'These records validate two newly generated output directories from one source root.\n'
        'They do not prove an independent clone, camera installation, runtime functionality or recovery.\n'
        'CURRENT_HOST_TESTS.json includes all current groups and binds the recorded test inputs.\n'
        'FINAL_VERIFICATION.json identifies the release, source and host records.\n'
        'Feature descriptions, installation instructions and changelog must be reviewed separately.\n').encode()
    return docs, deploy, evidence, installation


def apply_bundle(root, plan):
    docs, deploy, evidence, installation = plan
    require(not any(p.exists() or p.is_symlink() for p in (docs, deploy)), 'Publication target already exists')
    # Nothing is written during plan validation/dry-run. Apply stages only the
    # allowlisted payloads, then publishes each new directory without merging.
    staging = Path(tempfile.mkdtemp(prefix='.release-bundle-', dir=root))
    installed_docs = False
    try:
        for label, payload in [('evidence', evidence), ('installation', installation)]:
            stage = staging / label
            stage.mkdir()
            for name, body in payload.items():
                require(Path(name).name == name and not Path(name).is_absolute(), 'Unsafe publication filename')
                (stage / name).write_bytes(body)
        docs.parent.mkdir(parents=True, exist_ok=True)
        deploy.parent.mkdir(parents=True, exist_ok=True)
        require(not any(p.exists() or p.is_symlink() for p in (docs, deploy)), 'Publication target appeared during staging')
        docs_identity = (staging / 'evidence').stat().st_ino
        os.rename(staging / 'evidence', docs)
        installed_docs = True
        require(not deploy.exists() and not deploy.is_symlink(), 'Deployment target appeared during publication')
        os.rename(staging / 'installation', deploy)
    except Exception:
        if installed_docs and docs.exists() and docs.stat().st_ino == docs_identity:
            shutil.rmtree(docs)
        raise
    finally:
        shutil.rmtree(staging)


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    for option_name in ('development-build', 'development-package', 'build', 'package', 'host-results'):
        parser.add_argument('--' + option_name, type=Path, required=True)
    parser.add_argument('--apply', action='store_true', help='Create new evidence/install directories after all checks')
    args = parser.parse_args(argv)
    try:
        plan = plan_bundle(ROOT, args.development_build, args.development_package,
                           args.build, args.package, args.host_results)
        if args.apply:
            apply_bundle(ROOT, plan)
        print(json.dumps(dict(mode='apply' if args.apply else 'dry-run', validated=True,
                              verification_directory=str(plan[0].relative_to(ROOT)),
                              installation_directory=str(plan[1].relative_to(ROOT)),
                              verification_files=sorted(plan[2]), installation_files=sorted(plan[3]),
                              camera_accessed=False, hardware_acceptance=False), indent=2))
        return 0
    except (ValueError, OSError, KeyError, TypeError, zipfile.BadZipFile, ET.ParseError) as error:
        print('Release bundle refused: ' + str(error).replace(str(ROOT), '${ROOT}'), file=sys.stderr)
        return 1


if __name__ == '__main__':
    sys.exit(main())
