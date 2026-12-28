#!/usr/bin/env python3
"""Compile the complete IQ4 extension from source, check, seal and package it."""
from pathlib import Path
import argparse, concurrent.futures, hashlib, importlib.util, json, os
import subprocess, sys, tarfile, datetime, re
from bootstrap import ROOT, download

def row(path):
    p = Path(path).resolve()
    data = p.read_bytes()
    return dict(path=str(p.relative_to(ROOT)), bytes=len(data), sha256=hashlib.sha256(data).hexdigest())

def write(path, value):
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(json.dumps(value, indent=2) + '\n')

def build_context(mode, app_version, system_version, date):
    """Bind host records to the exact recipes, link contract and driver used."""
    return dict(schema='iq4_build_context_v1', mode=mode,
                app_version=app_version, system_version=system_version, date=date,
                manifests=[row(ROOT / ('tools/repro/' + name)) for name in
                           ('recipes.json', 'production_spec.json', 'release.json')],
                tools=[row(ROOT / ('tools/repro/' + name)) for name in
                       ('build.py', 'source_closure.py', 'bootstrap.py')])

def check_context(context):
    for item in context['manifests'] + context['tools']:
        if row(ROOT / item['path']) != item:
            raise ValueError('Build configuration changed during build: ' + item['path'])

def compiler_path(root, configured):
    """Resolve bootstrap's project-local Zig after moving the checkout."""
    path = Path(configured)
    location = Path('build/dependencies/zig-local/zig')
    if path.is_absolute() and path.parts[-len(location.parts):] == location.parts:
        path = location  # Legacy local.json used the absolute bootstrap path.
    compiler = (root / path).resolve()
    if not compiler.is_relative_to(root) or not compiler.is_file():
        raise ValueError('Local Zig installation missing. Run tools/repro/bootstrap.py again')
    return compiler


def package_version(value):
    major, minor, patch = map(int, value.split('.'))
    return f'{major}.{minor:02d}.{patch}'


def output_paths(root, version, app, development):
    # A minor version >= 10 can have the same spelling in both modes.
    # Keep the two independent sets of evidence even in that case.
    label = version + ('-release' if not development and version == app else '')
    return root / ('build/repro' + label), root / ('deploy/rebuilt' + label)


def snapshot_project(root, destination, members):
    """Copy each verified project input once for all concurrent compilers."""
    for item in members:
        name = item['path']
        if not name.startswith(('src/', 'tools/')):
            continue
        if '..' in Path(name).parts:
            raise ValueError('Invalid project dependency: ' + name)
        data = (root / name).read_bytes()
        if (len(data), hashlib.sha256(data).hexdigest()) != (item['bytes'], item['sha256']):
            raise ValueError('Input changed before compilation: ' + name)
        path = destination / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(data)
        path.chmod(0o444)


def main():
    published_bytes = (ROOT / 'tools/repro/release.json').read_bytes()
    published = json.loads(published_bytes)
    current_app = published['app_version']
    current_system = published['system_version']
    current_date = published['date']
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--jobs', type=int, default=4)
    ap.add_argument('--development', action='store_true', help='Build edited sources under an explicit new version')
    ap.add_argument('--app-version', default=current_app)
    ap.add_argument('--system-version', default=current_system)
    ap.add_argument('--date', default=current_date)
    a = ap.parse_args()
    if not 1 <= a.jobs <= 32:
        ap.error('--jobs must be 1..32')
    for name, value in [('app-version', a.app_version), ('system-version', a.system_version)]:
        if not re.fullmatch(r'[0-9]+\.[0-9]+\.[0-9]+', value):
            ap.error('--' + name + ' must be decimal major.minor.patch')
        major, minor, patch = map(int, value.split('.'))
        if major > 255 or minor > 255 or patch > 65535:
            ap.error('--' + name + ' exceeds the original U8/U8/U16 fields')
    if a.development:
        # Match the actual version strings embedded by the package writer.
        a.app_version = package_version(a.app_version)
        a.system_version = package_version(a.system_version)
        if tuple(map(int, a.app_version.split('.'))) <= tuple(map(int, current_app.split('.'))):
            ap.error('Development builds need an app version newer than ' + current_app)
        if tuple(map(int, a.system_version.split('.'))) <= tuple(map(int, current_system.split('.'))):
            ap.error('Development builds need a system version newer than ' + current_system)
    elif (a.app_version, a.system_version, a.date) != (current_app, current_system, current_date):
        ap.error('Use --development for a new release identity')
    datetime.date.fromisoformat(a.date)
    context = build_context('development' if a.development else 'release',
                            a.app_version, a.system_version, a.date)
    release_identity = next(v for v in context['manifests'] if v['path'].endswith('/release.json'))
    if (release_identity['bytes'], release_identity['sha256']) != (len(published_bytes), hashlib.sha256(published_bytes).hexdigest()):
        raise ValueError('Release identity changed while reading build arguments')
    # Read the contract before compiling; never combine objects with a later edit.
    spec = json.loads((ROOT / 'tools/repro/production_spec.json').read_text())
    version = published.get('project_version', '7.0') if not a.development else a.app_version
    out, package = output_paths(ROOT, version, a.app_version, a.development)
    linked = out / 'linked'
    if out.exists() or package.exists():
        ap.error('Build/output directory exists; remove that generated directory before rebuilding')
    config = json.loads((ROOT / 'build/dependencies/local.json').read_text())
    zig = compiler_path(ROOT, config['zig'])
    h264 = ROOT / config['openh264']
    recipes = json.loads((ROOT / 'tools/repro/recipes.json').read_text())
    if subprocess.check_output([zig, 'version'], text=True).strip() != recipes['toolchain']['version']:
        raise ValueError('Exact Zig version required')
    out.mkdir(parents=True)
    write(out / 'BUILD_CONTEXT.json', context)
    (out / 'deps').mkdir()
    env = dict(os.environ, ZIG_GLOBAL_CACHE_DIR=str(ROOT / 'build/zig-cache'))
    def expand(text, obj=None, project_root=ROOT):
        # Toolchain headers follow the provided complete Zig installation.
        text = text.replace('${ROOT}/build/toolchains/zig-aarch64-macos-0.15.2', str(zig.parent))
        for name, value in [('ROOT', project_root), ('ZIG', zig), ('OPENH264', h264), ('OBJECT', obj or ''), ('OUT', out)]:
            text = text.replace('${' + name + '}', str(value))
        if '${' in text:
            raise ValueError('Unexpanded recipe variable')
        return text
    def check(item):
        p = Path(expand(item['path']))
        data = p.read_bytes()
        if (len(data), hashlib.sha256(data).hexdigest()) != (item['bytes'], item['sha256']):
            raise ValueError('Source/input mismatch: ' + item['path'])
    if not a.development:
        for item in recipes['project_source_header_closure'] + recipes['original_pin_header_closure']:
            check(item)
    vh = recipes['openh264']['generated_version_header']
    p = Path(expand(vh['path'])); p.parent.mkdir(parents=True, exist_ok=True); p.write_text(vh['text'])
    vendor = Path(expand(recipes['jpeg']['vendor_output']))
    vendor.mkdir(parents=True)
    archive = ROOT / 'build/dependencies/libjpeg-turbo.tar.gz'
    info = recipes['jpeg']
    download(info['url'], archive, info['archive_sha256'])
    with tarfile.open(archive) as tf:
        for member in tf.getmembers():
            parts = Path(member.name).parts
            if len(parts) == 2 and member.isfile() and (parts[-1].endswith(('.c', '.h')) or parts[-1] in ('LICENSE.md', 'README.ijg')):
                (vendor / parts[-1]).write_bytes(tf.extractfile(member).read())
    jpeg = next(r for r in recipes['objects'] if r['kind'] == 'jpeg_partial_link')
    for header in jpeg['generated_headers']:
        (vendor / header['name']).write_text(header['text'])
    def run(argv):
        argv = list(argv)
        argv[0] = str(zig)
        q = subprocess.run(list(map(str, argv)), cwd=ROOT, env=env, capture_output=True, text=True)
        if q.returncode:
            raise RuntimeError(q.stderr.replace(str(ROOT), '${ROOT}').replace(str(zig.parent), '${ZIGROOT}'))
    def compile_one(r):
        target = out / 'objects' / str(r['id']) / Path(r['original_object']['path']).name
        target.parent.mkdir(parents=True, exist_ok=True)
        if r['kind'] == 'jpeg_partial_link':
            units = []
            for unit in r['units']:
                check(unit['source'])
                obj = out / 'jpegobjects' / (unit['name'] + '.o'); obj.parent.mkdir(exist_ok=True)
                run([expand(v, obj) for v in unit['argv']]); units.append(obj)
            run([expand(v, target) for v in r['argv']])
        else:
            # Downloaded/generated dependencies remain hash-bound in development.
            for item in r.get('sources', []):
                if not a.development or not item['path'].startswith('${ROOT}/'):
                    check(item)
            source_root = snapshot if r['kind'] == 'project_compile' else ROOT
            run([expand(v, target, source_root) for v in r['argv']])
        actual = row(target)
        reference = r.get('clean_object', r['original_object'])
        same = all(actual[k] == reference[k] for k in ('bytes','sha256'))
        if not a.development and not same:
            raise ValueError('Recompiled object differs: ' + actual['path'])
        return dict(id=r['id'], kind=r['kind'], object=actual, matches_release_reference=same)
    from source_closure import collect_project_closure, check_downloaded_dependencies
    # Never compile a transient edit that disappears before the final read.
    before = collect_project_closure(recipes, root=ROOT, zig=zig, expand=expand,
                                     output=out/'source_before', jobs=a.jobs, env=env)
    if not a.development:
        expected = {r['path'].removeprefix('${ROOT}/') for r in recipes['project_source_header_closure']}
        observed = {r['path'] for r in before['members'] if r['path'].startswith(('src/', 'tools/'))}
        if expected != observed:
            raise ValueError('Target project input set differs from the frozen release')
    snapshot = out / 'project-inputs'
    snapshot_project(ROOT, snapshot, before['members'])
    results = []
    with concurrent.futures.ThreadPoolExecutor(max_workers=a.jobs) as pool:
        futures = [pool.submit(compile_one, r) for r in recipes['objects']]
        for f in concurrent.futures.as_completed(futures):
            results.append(f.result())
            if len(results) % 20 == 0:
                print('Compiled', len(results), '/', len(futures), flush=True)
    results.sort(key=lambda r:r['id'])
    write(out / 'COMPILE.json', dict(objects=results, all_compiled_from_source=True, camera_accessed=False))
    check_context(context)
    spec['objects'] = [r['object'] for r in results]
    spec['compile'] = []
    spec['compiler'] = row(zig)
    # Old trials and receipts are deliberately not dependencies of this build.
    from source_closure import collect_project_closure, check_downloaded_dependencies
    vendor_check = check_downloaded_dependencies(recipes, expand=expand)
    closure = collect_project_closure(recipes, root=ROOT, zig=zig, expand=expand, output=out/'source_closure', jobs=a.jobs, env=env)
    if before['members'] != closure['members'] or before['project_inputs'] != closure['project_inputs']:
        raise ValueError('Source/header closure changed during compilation; discard generated outputs and rebuild without concurrent edits')
    if not a.development:
        for item in recipes['project_source_header_closure'] + recipes['original_pin_header_closure']:
            check(item)
    check_context(context)
    write(out / 'SOURCE_LOCK.json', closure)
    write(out / 'VENDOR_LOCK.json', vendor_check)
    spec['source_manifests'] = [row(out / 'SOURCE_LOCK.json')]
    spec['receipts'] = []
    specpath = out / 'INPUTS.json'; write(specpath, spec)
    commands = []
    def step(script, *args):
        argv = ['python3', script, *map(str,args)]
        q = subprocess.run(argv, cwd=ROOT, env=env, capture_output=True, text=True)
        commands.append(dict(argv=argv, exit=q.returncode, stdout=q.stdout.replace(str(ROOT),'${ROOT}'), stderr=q.stderr.replace(str(ROOT),'${ROOT}')))
        write(out / 'CHECKS.json', commands)
        if q.returncode:
            raise RuntimeError(script + '\n' + commands[-1]['stdout'] + commands[-1]['stderr'])
        print('PASS', Path(script).name, flush=True)
    step('tools/firmware/f4_h264_release_67/build.py', '--spec', specpath.relative_to(ROOT), '--spec-sha256', row(specpath)['sha256'], '--output', linked.relative_to(ROOT), '--app-version', a.app_version)
    step('tools/firmware/f4_h264_link_67/verify.py', '--build', linked.relative_to(ROOT))
    proof = json.loads((ROOT / 'analysis/firmware/f4_h264_rtti_67/ABI_PROOF.json').read_text())
    reference = proof['runtime_verifier_object']
    role = next(r for r in recipes['objects'] if r['original_object'] == reference)
    proof['runtime_verifier_object'] = results[role['id']]['object']
    write(out / 'LOADER_ABI_PROOF.json', proof)
    step('tools/firmware/f4_h264_link_67/seal.py', '--build', linked.relative_to(ROOT), '--loader-proof', (out / 'LOADER_ABI_PROOF.json').relative_to(ROOT))
    step('tools/firmware/f4_h264_release_67/verify_user.py', '--build', linked.relative_to(ROOT))
    step('tools/firmware/f4_h264_link_67/verify.py', '--build', linked.relative_to(ROOT))
    headers = [v['path'].removeprefix('${ROOT}/') for v in recipes['original_pin_header_closure']]
    args = ['--build', str(linked.relative_to(ROOT))]
    for h in headers:
        args += ['--header', h]
    step('tools/firmware/major_release_70/verify_pins.py', *args)
    b = json.loads((linked / 'BUILD.json').read_text())
    if not a.development and b['User']['sha256'] != published['User_sha256']:
        raise ValueError('Sealed User differs from the published release')
    package.parent.mkdir(parents=True, exist_ok=True)
    step('tools/firmware/user_only_package_stock_wrapper_03/package.py', '--original-fwr', config['fwr'], '--user-payload', b['User']['path'], '--expected-user-sha256', b['User']['sha256'], '--release-version', a.app_version, '--app-version', a.app_version, '--system-version', a.system_version, '--release-date', a.date, '--emit-candidate-directory', package.relative_to(ROOT))
    fwp = package / ('IQ4_' + version + '.fwp'); (package / 'IQ4-user-only-candidate.fwp').rename(fwp)
    if not a.development and row(fwp)['sha256'] != published['FWP_sha256']:
        raise ValueError('FWP differs from the published release')
    (package / 'SHA256SUMS').write_text(row(fwp)['sha256'] + '  ' + fwp.name + '\n')
    # The intermediate FWR is contained verbatim in the FWP.
    (package / 'IQ4-user-only.fwr').unlink()
    check_context(context)
    for item in closure['members']:
        if row(ROOT / item['path']) != item:
            raise ValueError('Source changed before build completion: ' + item['path'])
    result = dict(schema='iq4_clean_source_build_v1', app_version=a.app_version, system_version=a.system_version, date=a.date, compiled_objects=len(results), every_object_recompiled=True, objects_match_release=all(r['matches_release_reference'] for r in results), User=b['User'], FWP=row(fwp), exact_release_reproduced=not a.development, camera_accessed=False, hardware_acceptance=False)
    write(package / 'REPRODUCIBILITY.json', result)
    print(json.dumps(result, indent=2))

if __name__ == '__main__':
    main()
