#!/usr/bin/env python3
"""Validate a development build and freeze its identities for a release build.

Dry-run is the default. --apply backs up the three manifests and updates them;
it never compiles, publishes, opens a camera, or marks hardware acceptance.
"""
from __future__ import annotations

import argparse
import copy
import datetime
import hashlib
import json
import os
from pathlib import Path, PurePosixPath
import re
import tempfile

ROOT = Path(__file__).resolve().parents[2]
MANIFESTS = ('tools/repro/recipes.json', 'tools/repro/production_spec.json',
             'tools/repro/release.json')
BUILD_TOOLS = ('tools/repro/build.py', 'tools/repro/source_closure.py',
               'tools/repro/bootstrap.py')
REQUIRED_STEPS = (
    'tools/firmware/f4_h264_release_67/build.py',
    'tools/firmware/f4_h264_link_67/verify.py',
    'tools/firmware/f4_h264_link_67/seal.py',
    'tools/firmware/f4_h264_release_67/verify_user.py',
    'tools/firmware/f4_h264_link_67/verify.py',
    'tools/firmware/major_release_70/verify_pins.py',
    'tools/firmware/user_only_package_stock_wrapper_03/package.py',
)


class PromotionError(ValueError):
    """A receipt, input, output, or release precondition did not match."""


def _require(condition, message):
    if not condition:
        raise PromotionError(message)


def _path(root, value, *, cli=False):
    _require(isinstance(value, (str, Path)), 'Path must be a string')
    text = str(value)
    _require(text and '\0' not in text and '\n' not in text,
             'Invalid path')
    if text.startswith('${ROOT}/'):
        text = text[len('${ROOT}/'):]
    _require('${' not in text, 'Unsupported path placeholder')
    raw = Path(text)
    _require(cli or not raw.is_absolute(), 'Receipt paths must be ROOT-relative')
    _require('..' not in PurePosixPath(text).parts, 'Parent path traversal refused')
    resolved = (raw if raw.is_absolute() else root / raw).resolve()
    _require(resolved.is_relative_to(root), 'Path escapes repository root')
    return resolved


def _rel(root, path):
    return path.resolve().relative_to(root).as_posix()


def _row(root, path):
    data = path.read_bytes()
    return dict(path=_rel(root, path), bytes=len(data),
                sha256=hashlib.sha256(data).hexdigest())


def _json(path):
    try:
        return json.loads(path.read_text(encoding='utf-8'))
    except (OSError, UnicodeError, json.JSONDecodeError) as exc:
        raise PromotionError('Cannot read JSON receipt: ' + path.name) from exc


def _record(path):
    value = _json(path)
    _require(isinstance(value, dict), 'Expected a JSON object: ' + path.name)
    return value


def _check_row(root, item, *, within=None):
    _require(isinstance(item, dict), 'Invalid identity row')
    size, digest = item.get('bytes'), item.get('sha256')
    _require(type(size) is int and size >= 0 and isinstance(digest, str) and
             re.fullmatch(r'[0-9a-f]{64}', digest), 'Invalid bytes/SHA-256 identity')
    path = _path(root, item.get('path'))
    if within is not None:
        _require(path.is_relative_to(within), 'Artifact is outside its build directory')
    _require(path.is_file(), 'Missing file: ' + _rel(root, path))
    actual = _row(root, path)
    _require((actual['bytes'], actual['sha256']) == (size, digest),
             'File identity changed: ' + actual['path'])
    return actual


def _version(value, label):
    _require(isinstance(value, str) and re.fullmatch(r'[0-9]+\.[0-9]+\.[0-9]+', value),
             label + ' must be decimal major.minor.patch')
    numbers = tuple(map(int, value.split('.')))
    _require(numbers[0] <= 255 and numbers[1] <= 255 and numbers[2] <= 65535,
             label + ' exceeds native version fields')
    return numbers


def _unique(rows, key, label):
    _require(isinstance(rows, list) and rows, label + ' must be a nonempty list')
    result = {}
    for row in rows:
        _require(isinstance(row, dict) and key in row, 'Invalid ' + label + ' row')
        value = row[key]
        _require(isinstance(value, (str, int)) and type(value) is not bool,
                 'Invalid ' + label + ' key')
        _require(value not in result, 'Duplicate ' + label + ': ' + str(value))
        result[value] = row
    return result


def _context(root, build, app, system, date):
    path = build / 'BUILD_CONTEXT.json'
    _require(path.is_file(), 'Development build lacks BUILD_CONTEXT.json; rebuild with the current build.py')
    context = _record(path)
    _require(context.get('schema') == 'iq4_build_context_v1' and
             context.get('mode') == 'development', 'Expected development build context')
    _require((context.get('app_version'), context.get('system_version'), context.get('date')) ==
             (app, system, date), 'Build context/reproducibility identity differs')
    for key, names in (('manifests', MANIFESTS), ('tools', BUILD_TOOLS)):
        rows = _unique(context.get(key), 'path', 'context ' + key)
        _require(set(rows) == set(names), 'Build context is missing or adds ' + key)
        for item in rows.values():
            _check_row(root, item)


def _checks(root, build, package, app, system, date, user, inputs):
    checks = _json(build / 'CHECKS.json')
    _require(isinstance(checks, list) and checks, 'Missing successful backend checks')
    position = 0
    for check in checks:
        _require(isinstance(check, dict) and type(check.get('exit')) is int and
                 check['exit'] == 0, 'A backend check did not succeed')
        argv = check.get('argv')
        _require(isinstance(argv, list) and len(argv) >= 2 and
                 all(isinstance(v, str) for v in argv), 'Invalid backend command')
        if position < len(REQUIRED_STEPS) and argv[1] == REQUIRED_STEPS[position]:
            position += 1
        if argv[1] == REQUIRED_STEPS[0]:
            expected = {'--spec': inputs['path'], '--spec-sha256': inputs['sha256'],
                        '--output': _rel(root, build / 'linked'), '--app-version': app}
        elif argv[1] == REQUIRED_STEPS[-1]:
            expected = {'--user-payload': user['path'],
                        '--expected-user-sha256': user['sha256'], '--release-version': app,
                        '--app-version': app, '--system-version': system,
                        '--release-date': date, '--emit-candidate-directory': _rel(root, package)}
        elif argv[1] in REQUIRED_STEPS:
            expected = {'--build': _rel(root, build / 'linked')}
        else:
            continue
        for flag, value in expected.items():
            _require(argv.count(flag) == 1 and argv.index(flag) + 1 < len(argv) and
                     argv[argv.index(flag) + 1] == value,
                     'Backend command differs for ' + flag)
    _require(position == len(REQUIRED_STEPS), 'Required backend checks are missing or reordered')


def prepare_promotion(*, root=ROOT, development_build, package, project_version, revision):
    """Read-only validation. Return the public plan plus private update/preimage data."""
    root = Path(root).resolve()
    build = _path(root, development_build, cli=True)
    package = _path(root, package, cli=True)
    _require(build.is_dir() and package.is_dir(), 'Build and package directories must exist')
    _require(build.is_relative_to(root / 'build') and package.is_relative_to(root / 'deploy'),
             'Expected generated build/ and deploy/ directories')
    _require(isinstance(revision, str) and re.fullmatch(r'[a-z0-9]+(?:-[a-z0-9]+)*', revision),
             'Revision must be a lowercase hyphen-separated slug')
    old_bytes = {name: (root / name).read_bytes() for name in MANIFESTS}
    recipes, spec, release = [_record(root / name) for name in MANIFESTS]
    result = _record(package / 'REPRODUCIBILITY.json')
    _require(result.get('schema') == 'iq4_clean_source_build_v1', 'Unknown build receipt schema')
    _require(result.get('every_object_recompiled') is True and
             result.get('camera_accessed') is False and
             result.get('hardware_acceptance') is False and
             result.get('exact_release_reproduced') is False,
             'Expected a complete host-only development build, not release/device acceptance')
    app, system, date = result.get('app_version'), result.get('system_version'), result.get('date')
    new_version = _version(project_version, 'project version')
    _require(new_version == _version(app, 'app version'), 'Project and app versions must identify the same revision')
    for value, label in ((app, 'app version'), (system, 'system version')):
        major, minor, patch_number = _version(value, label)
        _require(value == f'{major}.{minor:02d}.{patch_number}',
                 label + ' must match the canonical version embedded in the package')
    _require(_version(app, 'app version') > _version(release.get('app_version'), 'current app version') and
             _version(system, 'system version') > _version(release.get('system_version'), 'current system version'),
             'Development app/system versions must be newer than the release')
    _require(isinstance(date, str) and re.fullmatch(r'[0-9]{4}-[0-9]{2}-[0-9]{2}', date), 'Date must be ISO YYYY-MM-DD')
    try:
        datetime.date.fromisoformat(date)
    except ValueError as exc:
        raise PromotionError('Date is not a valid calendar date') from exc
    _context(root, build, app, system, date)

    recipe_rows = _unique(recipes.get('objects'), 'id', 'recipe objects')
    compile_receipt = _record(build / 'COMPILE.json')
    _require(compile_receipt.get('all_compiled_from_source') is True and
             compile_receipt.get('camera_accessed') is False, 'Objects were not all compiled from source')
    compiled = _unique(compile_receipt.get('objects'), 'id', 'compiled objects')
    count = len(recipe_rows)
    _require(set(compiled) == set(recipe_rows) and
             all(type(k) is int and k >= 0 for k in recipe_rows) and
             type(recipes.get('object_count')) is int and type(result.get('compiled_objects')) is int and
             recipes.get('object_count') == result.get('compiled_objects') == count,
             'Compiled object IDs/count do not match recipes')
    objects = []
    objects_by_id = {}
    for key in sorted(recipe_rows):
        item = compiled[key]
        _require(item.get('kind') == recipe_rows[key].get('kind'), 'Compiled object kind differs')
        obj = _check_row(root, item.get('object'), within=build / 'objects' / str(key))
        _require(Path(obj['path']).suffix == '.o', 'Expected a compiled object file')
        objects.append(obj)
        objects_by_id[key] = obj
    _require(len({obj['path'] for obj in objects}) == count, 'Compiled object paths are duplicated')
    user = _check_row(root, result.get('User'), within=build / 'linked')
    fwp = _check_row(root, result.get('FWP'), within=package)
    _require(Path(user['path']).suffix == '.bin' and
             Path(fwp['path']).name == 'IQ4_' + app + '.fwp', 'Unexpected User/FWP artifact name')

    closure = _record(build / 'SOURCE_LOCK.json')
    _require(closure.get('schema') == 'iq4_actual_target_preprocessor_source_closure_v1' and
             closure.get('camera_accessed') is False and closure.get('target_executed') is False and
             closure.get('actual_new_includes_included') is True,
             'Expected actual host-only preprocessor source closure')
    source_rows = _unique(closure.get('members'), 'path', 'source closure')
    members = {}
    for item in source_rows.values():
        actual = _check_row(root, item)
        _require(actual['path'] not in members, 'Source closure aliases a duplicate path')
        members[actual['path']] = actual
    project = [dict(item, path='${ROOT}/' + path) for path, item in sorted(members.items())
               if PurePosixPath(path).parts[0] in ('src', 'tools')]
    _require(project, 'Source closure has no project files')

    inputs = _row(root, build / 'INPUTS.json')
    linked_inputs = _record(build / 'INPUTS.json')
    changing = {'objects', 'compile', 'compiler', 'source_manifests', 'receipts'}
    _require({k: v for k, v in linked_inputs.items() if k not in changing} ==
             {k: v for k, v in spec.items() if k not in changing}, 'Linked ABI/hooks differ from current production spec')
    _require(linked_inputs.get('objects') == objects and
             linked_inputs.get('source_manifests') == [_row(root, build / 'SOURCE_LOCK.json')],
             'Linked objects/source lock differ from compile receipts')
    linked_build = _record(build / 'linked' / 'BUILD.json')
    _require(linked_build.get('spec') == inputs and linked_build.get('User') == user and
             linked_build.get('object_count') == count and
             linked_build.get('linked_contract_sealed') is True and
             linked_build.get('camera_accessed') is False and linked_build.get('target_executed') is False,
             'Linked/sealed User proof differs from the development result')
    _checks(root, build, package, app, system, date, user, inputs)

    pin_proof = _record(build / 'linked' / 'ORIGINAL_PIN_CHECK.json')
    _require(pin_proof.get('all_match') is True and pin_proof.get('all_other_pin_bytes_original') is True and
             pin_proof.get('static_only') is True and pin_proof.get('target_executed') is False and
             pin_proof.get('User') == user, 'Original pin proof is incomplete or mismatched')
    headers = []
    total_windows = 0
    groups = pin_proof.get('groups')
    _require(isinstance(groups, list) and groups, 'Pin proof has no header groups')
    for group in groups:
        _require(isinstance(group, dict), 'Invalid pin header group')
        header = _check_row(root, group.get('header'))
        _require(PurePosixPath(header['path']).parts[0] in ('src', 'tools'), 'Pin header must be a project file')
        windows = group.get('windows')
        _require(isinstance(windows, list) and windows and
                 all(isinstance(w, dict) and w.get('matches') is True for w in windows),
                 'A pin window did not match')
        total_windows += len(windows)
        headers.append(dict(header, path='${ROOT}/' + header['path']))
    header_map = _unique(headers, 'path', 'pin headers')
    old_headers = _unique(recipes.get('original_pin_header_closure'), 'path', 'registered pin headers')
    _require(set(header_map) == set(old_headers) and pin_proof.get('total_windows') == total_windows,
             'Pin headers/window count differ from the registered checks')
    for item in headers:
        path = item['path'].removeprefix('${ROOT}/')
        # Some pin headers belong only to the complete linked-image verifier,
        # not a target translation unit. Their current identity was checked
        # above against the pin proof; never invent a preprocessor dependency.
        if path in members:
            _require((members[path]['bytes'], members[path]['sha256']) ==
                     (item['bytes'], item['sha256']), 'Pin/header source identities differ')

    new_recipes = copy.deepcopy(recipes)
    inputs = closure.get('project_inputs')
    if inputs is not None:
        project_ids = {str(r['id']) for r in new_recipes['objects'] if r['kind'] == 'project_compile'}
        _require(isinstance(inputs, dict) and set(inputs) == project_ids,
                 'Per-object source closure differs from the project object list')
        project_paths = {p for p in members if p.startswith(('src/', 'tools/'))}
        observed = set()
        for paths in inputs.values():
            _require(isinstance(paths, list) and paths and
                     all(isinstance(p, str) and p in project_paths for p in paths) and
                     paths == sorted(set(paths)), 'Invalid per-object project dependencies')
            observed.update(paths)
        _require(observed == project_paths, 'Incomplete per-object project dependencies')
    for recipe in new_recipes['objects']:
        recipe['clean_object'] = objects_by_id[recipe['id']]
        if inputs is not None and recipe['kind'] == 'project_compile':
            paths = inputs[str(recipe['id'])]
            _require(all(s['path'].removeprefix('${ROOT}/') in paths for s in recipe['sources']),
                     'Compilation unit missing from per-object dependencies')
            external = [v for v in recipe.get('dependencies', []) if not v['path'].startswith('${ROOT}/')]
            recipe['dependencies'] = [dict(members[p], path='${ROOT}/' + p) for p in paths] + external
        for key in ('sources', 'dependencies'):
            for item in recipe.get(key, []):
                if not item['path'].startswith('${ROOT}/'):
                    continue  # Downloaded/generated vendor identities stay fixed.
                path = item['path'].removeprefix('${ROOT}/')
                _require(path in members, 'Recipe project file is missing from source closure: ' + path)
                item.update(bytes=members[path]['bytes'], sha256=members[path]['sha256'])
    new_recipes['project_source_header_closure'] = project
    new_recipes['original_pin_header_closure'] = headers
    new_spec = copy.deepcopy(spec)
    new_spec['objects'] = objects
    new_release = copy.deepcopy(release)
    new_release.update(project_version=project_version, revision=revision, app_version=app,
                       system_version=system, date=date, User_bytes=user['bytes'],
                       User_sha256=user['sha256'], FWP_bytes=fwp['bytes'],
                       FWP_sha256=fwp['sha256'], compiled_objects=count, hardware_acceptance=False)
    updates = dict(zip(MANIFESTS, (new_recipes, new_spec, new_release)))
    next_bytes = {name: (json.dumps(value, indent=2) + '\n').encode('utf-8')
                  for name, value in updates.items()}
    plan = dict(schema='iq4_release_promotion_plan_v1', project_version=project_version,
                revision=revision, app_version=app, system_version=system, date=date,
                development_build=_rel(root, build), package=_rel(root, package),
                compiled_objects=count, User=user, FWP=fwp,
                source_member_count=len(members), project_member_count=len(project),
                pin_header_count=len(headers), camera_accessed=False, hardware_acceptance=False,
                next_step='Run the default complete source build and compare all objects, User and FWP',
                changes=[dict(path=name, before=_row(root, root / name),
                              after=dict(bytes=len(next_bytes[name]),
                                         sha256=hashlib.sha256(next_bytes[name]).hexdigest()))
                         for name in MANIFESTS])
    return dict(plan=plan, preimages=old_bytes, next_bytes=next_bytes)


def _atomic_write(path, data):
    mode = path.stat().st_mode & 0o777 if path.exists() else 0o644
    fd, temporary = tempfile.mkstemp(prefix='.' + path.name + '.', dir=path.parent)
    try:
        with os.fdopen(fd, 'wb') as stream:
            stream.write(data)
            stream.flush()
            os.fsync(stream.fileno())
        os.chmod(temporary, mode)
        os.replace(temporary, path)
    finally:
        if os.path.exists(temporary):
            os.unlink(temporary)


def promote(*, root=ROOT, development_build, package, project_version, revision, apply=False):
    """Validate and optionally apply a frozen baseline. Does not publish a release."""
    root = Path(root).resolve()
    arguments = dict(root=root, development_build=development_build, package=package,
                     project_version=project_version, revision=revision)
    prepared = prepare_promotion(**arguments)
    plan = prepared['plan']
    plan['applied'] = False
    if not apply:
        return plan
    backup = _path(root, 'build/release-promotions/' + project_version)
    _require(not backup.exists(), 'Promotion backup directory already exists; inspect it before retrying')
    # Recheck artifacts, tools and manifests before the first mutation.
    second = prepare_promotion(**arguments)
    _require(prepared['preimages'] == second['preimages'] and
             prepared['next_bytes'] == second['next_bytes'], 'Inputs changed while preparing promotion')
    for name, before in prepared['preimages'].items():
        _require((root / name).read_bytes() == before, 'Manifest changed before write: ' + name)
    backup.mkdir(parents=True)
    for name, before in prepared['preimages'].items():
        (backup / Path(name).name).write_bytes(before)
    (backup / 'PLAN.json').write_text(json.dumps(plan, indent=2) + '\n', encoding='utf-8')
    replaced = []
    try:
        for name in MANIFESTS:
            _require((root / name).read_bytes() == prepared['preimages'][name],
                     'Manifest changed during promotion: ' + name)
            replaced.append(name)
            _atomic_write(root / name, prepared['next_bytes'][name])
        plan.update(applied=True, backup=_rel(root, backup))
        _atomic_write(backup / 'APPLIED.json',
                      (json.dumps(plan, indent=2) + '\n').encode('utf-8'))
    except Exception as exc:
        rollback_errors = []
        for name in reversed(replaced):
            try:
                _atomic_write(root / name, prepared['preimages'][name])
            except Exception:
                rollback_errors.append(name)
        failure = dict(schema='iq4_release_promotion_failure_v1', rolled_back=not rollback_errors,
                       restore_from_backup=rollback_errors, camera_accessed=False)
        (backup / 'FAILURE.json').write_text(json.dumps(failure, indent=2) + '\n', encoding='utf-8')
        if rollback_errors:
            raise PromotionError('Promotion failed and rollback needs the saved manifests: ' +
                                 ', '.join(rollback_errors)) from exc
        raise PromotionError('Promotion failed; replaced manifests were restored from their preimages') from exc
    return plan


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--development-build', required=True)
    parser.add_argument('--package', required=True)
    parser.add_argument('--project-version', required=True)
    parser.add_argument('--revision', required=True)
    parser.add_argument('--apply', action='store_true', help='Back up and update the three release manifests')
    args = parser.parse_args()
    try:
        plan = promote(**vars(args))
    except (PromotionError, OSError) as exc:
        parser.exit(1, 'Promotion refused: ' + str(exc).replace(str(ROOT), '${ROOT}') + '\n')
    print(json.dumps(plan, indent=2))


if __name__ == '__main__':
    main()
