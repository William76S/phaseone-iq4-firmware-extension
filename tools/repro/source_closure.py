"""Freeze actual project source/include inputs after real target preprocessing.

This helper executes only the supplied host compiler's preprocessing/version
commands. It never loads target code, opens a camera, or deploys firmware.
"""
from __future__ import annotations

from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import hashlib
import os
import shlex
import subprocess
import tempfile


def _digest(path):
    data = Path(path).read_bytes()
    return len(data), hashlib.sha256(data).hexdigest()


def _check_row(item, expand):
    path = Path(expand(item['path'])).resolve()
    actual = _digest(path)
    expected = item['bytes'], item['sha256']
    if actual != expected:
        raise ValueError('Downloaded/generated input mismatch: ' + item['path'])
    return item['path'], actual[0], actual[1]


def check_downloaded_dependencies(recipes, *, expand):
    """Recheck every recorded external vendor source/header and generated header.

    Project edits may be permitted by a development build. Vendor caches and
    the explicitly generated codec configuration retain their exact identities.
    This deliberately verifies dependencies as well as translation-unit files.
    """
    rows = {}
    for recipe in recipes['objects']:
        for item in recipe.get('sources', []) + recipe.get('dependencies', []):
            if item['path'].startswith('${ROOT}/'):
                continue
            checked = _check_row(item, expand)
            old = rows.get(checked[0])
            if old is not None and old != checked:
                raise ValueError('Conflicting vendor input identities: ' + checked[0])
            rows[checked[0]] = checked
        if recipe['kind'] == 'jpeg_partial_link':
            for unit in recipe['units']:
                checked = _check_row(unit['source'], expand)
                rows[checked[0]] = checked
            vendor = recipes['jpeg']['vendor_output']
            for header in recipe['generated_headers']:
                name = header['name']
                if Path(name).name != name:
                    raise ValueError('Generated header must have a flat name')
                path = Path(expand(vendor + '/' + name)).resolve()
                data = path.read_bytes()
                if hashlib.sha256(data).hexdigest() != header['sha256']:
                    raise ValueError('Generated JPEG header differs: ' + name)
                if data != header['text'].encode('utf-8'):
                    raise ValueError('Generated JPEG header text differs: ' + name)
                rows[vendor + '/' + name] = (
                    vendor + '/' + name, len(data), header['sha256'])
    version = recipes['openh264']['generated_version_header']
    path = Path(expand(version['path'])).resolve()
    data = path.read_bytes()
    if data != version['text'].encode('utf-8'):
        raise ValueError('Generated OpenH264 version header differs')
    rows[version['path']] = (
        version['path'], len(data), hashlib.sha256(data).hexdigest())
    return {
        'verified_dependency_count': len(rows),
        'members': [dict(path=p, bytes=n, sha256=h)
                    for p, n, h in sorted(rows.values())],
        'camera_accessed': False,
    }


def _preprocess_args(recipe, expand, object_path, dep_path):
    original = [expand(arg, object_path) for arg in recipe['argv']]
    result = []
    pos = 0
    while pos < len(original):
        value = original[pos]
        if value in ('-o', '-MF', '-MT', '-MQ'):
            if pos + 1 >= len(original):
                raise ValueError('Compiler recipe is missing an option value')
            pos += 2
            continue
        if value in ('-c', '-MD', '-MMD', '-MP', '-M', '-MM', '-MG'):
            pos += 1
            continue
        result.append(value)
        pos += 1
    # -M replaces compilation solely for dependency collection. The actual
    # object build retains its complete original -MMD/-MF/-MP arguments.
    return result + ['-M', '-MT', 'iq4-source-closure', '-MF', str(dep_path)]


def _dep_paths(text):
    flattened = text.replace('\\\r\n', '').replace('\\\n', '')
    target, separator, inputs = flattened.partition(':')
    if not separator or target.strip() != 'iq4-source-closure':
        raise ValueError('Unexpected compiler dependency target')
    # Make dependency files use backslash escapes and doubled dollar signs.
    # Quotes inside path components are literal, including apostrophes.
    lexer = shlex.shlex(inputs, posix=True)
    lexer.whitespace_split = True
    lexer.commenters = ''
    lexer.quotes = ''
    return [Path(token.replace('$$', '$')) for token in lexer]


def collect_project_closure(recipes, *, root, zig, expand, output,
                            jobs=4, env=None):
    """Return current ROOT-relative source/header rows, including new includes.

    Host Zig installation and cache files are excluded and the compiler itself
    is recorded by hash/version. Any other dependency outside the repository is
    rejected: a private external header cannot silently escape the source lock.
    Generated/downloaded headers inside ROOT are included in the actual lock.
    """
    if os.name != 'posix':
        raise ValueError('The reproducible source build requires macOS or Linux')
    if not 1 <= jobs <= 32:
        raise ValueError('Preprocessor jobs must be 1..32')
    root = Path(root).resolve()
    zig = Path(zig).resolve()
    output = Path(output).resolve()
    if not output.is_relative_to(root):
        raise ValueError('Dependency evidence output must remain inside ROOT')
    output.mkdir(parents=True, exist_ok=True)
    process_env = dict(os.environ if env is None else env)
    toolchain = zig.parent
    caches = [Path(value).resolve() for name, value in process_env.items()
              if name in ('ZIG_GLOBAL_CACHE_DIR', 'ZIG_LOCAL_CACHE_DIR') and value]
    ignored_roots = [toolchain, *caches]
    compiler_n, compiler_sha = _digest(zig)
    version = subprocess.check_output([str(zig), 'version'], cwd=root,
                                      env=process_env, text=True).strip()
    if version != recipes['toolchain']['version']:
        raise ValueError('Source closure requires the recipe Zig version')
    compiler = {
        'executable': 'zig',
        'relative_path': str(zig.relative_to(root))
                         if zig.is_relative_to(root) else None,
        'bytes': compiler_n,
        'sha256': compiler_sha,
        'version': version,
    }
    project = [recipe for recipe in recipes['objects']
               if recipe['kind'] == 'project_compile']
    with tempfile.TemporaryDirectory(prefix='preprocess-', dir=output) as temp:
        temp = Path(temp)

        def inspect(recipe):
            dep = temp / (str(recipe['id']) + '.d')
            dummy_object = temp / (str(recipe['id']) + '.o')
            argv = _preprocess_args(recipe, expand, dummy_object, dep)
            process = subprocess.run(argv, cwd=root, env=process_env,
                                     capture_output=True, text=True)
            if process.returncode:
                reason = process.stderr.replace(str(root), '${ROOT}')
                reason = reason.replace(str(toolchain), '${ZIGROOT}')
                raise ValueError('Source closure preprocessing failed for object '
                                 + str(recipe['id']) + ': ' + reason)
            members = {}
            for path in _dep_paths(dep.read_text()):
                path = (path if path.is_absolute() else root / path).resolve()
                if any(path.is_relative_to(parent) for parent in ignored_roots):
                    continue
                if not path.is_relative_to(root):
                    raise ValueError('Non-toolchain include outside ROOT in object '
                                     + str(recipe['id']))
                if not path.is_file():
                    raise ValueError('Missing actual source/include input')
                relative = str(path.relative_to(root))
                n, sha = _digest(path)
                members[relative] = dict(path=relative, bytes=n, sha256=sha)
            # Translation units are inputs even if an unusual compiler omits
            # them from its dependency output.
            for item in recipe.get('sources', []):
                path = Path(expand(item['path'])).resolve()
                if not path.is_relative_to(root):
                    raise ValueError('Project translation unit outside ROOT')
                relative = str(path.relative_to(root))
                n, sha = _digest(path)
                members[relative] = dict(path=relative, bytes=n, sha256=sha)
            return recipe['id'], members

        collected = {}
        project_inputs = {}
        with ThreadPoolExecutor(max_workers=jobs) as pool:
            for identifier, members in pool.map(inspect, project):
                project_inputs[str(identifier)] = sorted(
                    name for name in members if name.startswith(('src/', 'tools/')))
                for path, item in members.items():
                    previous = collected.get(path)
                    if previous is not None and previous != item:
                        raise ValueError('Source changed during closure collection: '
                                         + path)
                    collected[path] = item
    return {
        'schema': 'iq4_actual_target_preprocessor_source_closure_v1',
        'members': [collected[path] for path in sorted(collected)],
        'project_inputs': project_inputs,
        'compiler': compiler,
        'project_compile_count': len(project),
        'actual_new_includes_included': True,
        'target_executed': False,
        'camera_accessed': False,
    }
