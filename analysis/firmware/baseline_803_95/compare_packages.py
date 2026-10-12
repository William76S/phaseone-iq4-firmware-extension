#!/usr/bin/env python3
"""Read-only comparison of factory IQ4 component packages; never opens a camera."""
from pathlib import Path
import argparse, hashlib, io, json, struct, zipfile
import xml.etree.ElementTree as ET

ROOT = Path(__file__).resolve().parents[3]
OLD_SHA = '3dfb12c9417d60a0838a5abbfe3adccba2f242a79bab5f9ffa312be097571252'
NEW_SHA = 'd38eff28d7b10d76ef91e27022d8fdc644e229008909bcc92f58a79113a90638'

def digest(data):
    return hashlib.sha256(data).hexdigest()

def identity(data):
    return {'bytes': len(data), 'sha256': digest(data)}

def read_zip(data):
    z = zipfile.ZipFile(io.BytesIO(data))
    if sum(i.file_size for i in z.infolist()) > 1024 * 1024 * 1024:
        raise ValueError('Unexpected expanded package size')
    if z.testzip() is not None:
        raise ValueError('Package ZIP CRC mismatch')
    return z

def read_fwp(path):
    downloaded = path.read_bytes()
    z = read_zip(downloaded)
    fwp = downloaded
    if 'manifest.xml' not in z.namelist():
        choices = [i for i in z.infolist() if Path(i.filename).suffix.lower() == '.fwp'
                   and not i.filename.startswith('__MACOSX/')]
        if len(choices) != 1:
            raise ValueError('Expected exactly one FWP in download ZIP')
        fwp = z.read(choices[0])
        z.close()
        z = read_zip(fwp)
    outer_raw = z.read('manifest.xml')
    outer = ET.fromstring(outer_raw)
    packages = []
    iq4 = None
    for child in outer:
        if child.tag != 'firmware_package' or not child.text:
            raise ValueError('Unexpected outer manifest child')
        name = child.text.strip()
        raw = z.read(name)
        nested = read_zip(raw)
        manifests = [n for n in nested.namelist() if n.lower() == 'manifest.xml']
        if len(manifests) != 1:
            raise ValueError('Expected exactly one nested release manifest')
        inner_raw = nested.read(manifests[0])
        inner = ET.fromstring(inner_raw)
        components = []
        payloads = {}
        for component in inner:
            for entry in component:
                if entry.tag != 'firmware_file' or not entry.text:
                    raise ValueError('Unexpected firmware entry')
                filename = entry.text.strip()
                payload = nested.read(filename)
                selector = {k: v for k, v in entry.attrib.items() if k != 'version'}
                key = json.dumps([component.attrib['type'], selector], sort_keys=True)
                if key in payloads:
                    raise ValueError('Duplicate component selector')
                payloads[key] = payload
                components.append({'key': key, 'type': component.attrib['type'],
                                   'selector': selector, 'filename': filename,
                                   'version': entry.get('version'), **identity(payload)})
        record = {'filename': name, 'outer_attributes': child.attrib,
                  'release_attributes': inner.attrib, 'manifest_sha256': digest(inner_raw),
                  'components': components, **identity(raw)}
        packages.append(record)
        if inner.get('name') == 'IQ4':
            if iq4 is not None:
                raise ValueError('Multiple IQ4 packages')
            iq4 = (record, payloads)
    if iq4 is None:
        raise ValueError('No IQ4 package')
    return {'download': identity(downloaded), 'FWP': identity(fwp),
            'outer_attributes': outer.attrib, 'outer_manifest_sha256': digest(outer_raw),
            'packages': packages}, iq4

def elf(data):
    if data[:6] != b'\x7fELF\x02\x01':
        raise ValueError('Expected ELF64 little endian User')
    phoff = struct.unpack_from('<Q', data, 32)[0]
    psz, pnum = struct.unpack_from('<HH', data, 54)
    ph = [struct.unpack_from('<IIQQQQQQ', data, phoff + i * psz) for i in range(pnum)]
    interp = [data[p[2]:p[2]+p[5]].rstrip(b'\0').decode() for p in ph if p[0] == 3]
    shoff = struct.unpack_from('<Q', data, 40)[0]
    ssz, snum = struct.unpack_from('<HH', data, 58)
    sections = [struct.unpack_from('<IIQQQQIIQQ', data, shoff + i * ssz) for i in range(snum)]
    needed = []
    imports = []
    dynsym_count = 0
    shstr = sections[struct.unpack_from('<H', data, 62)[0]]
    names = data[shstr[4]:shstr[4]+shstr[5]]
    section_info = []
    for s in sections:
        name = names[s[0]:names.index(b'\0', s[0])].decode()
        section_info.append({'name': name, 'address': hex(s[3]), 'bytes': s[5],
                             'type': s[1],
                             'sha256': None if s[1] == 8 else digest(data[s[4]:s[4]+s[5]])})
        if s[1] == 11:
            strings = sections[s[6]]
            pool = data[strings[4]:strings[4]+strings[5]]
            for off in range(s[4], s[4]+s[5], s[9]):
                n, info, other, index, value, size = struct.unpack_from('<IBBHQQ', data, off)
                dynsym_count += 1
                if n and index == 0:
                    imports.append({'name': pool[n:pool.index(b'\0', n)].decode(),
                                    'info': info, 'other': other, 'size': size})
        if s[1] != 6:
            continue
        strings = sections[s[6]]
        pool = data[strings[4]:strings[4]+strings[5]]
        for off in range(s[4], s[4] + s[5], 16):
            tag, value = struct.unpack_from('<qQ', data, off)
            if tag == 1:
                needed.append(pool[value:pool.index(b'\0', value)].decode())
    return {'machine': struct.unpack_from('<H', data, 18)[0],
            'interpreter': interp, 'needed_libraries': needed,
            'entry': hex(struct.unpack_from('<Q', data, 24)[0]),
            'sections': section_info, 'dynamic_symbols': dynsym_count,
            'undefined_dynamic_imports': sorted(imports, key=lambda i: i['name'])}, ph

def span(data, ph, va, size):
    for p in ph:
        if p[0] == 1 and p[3] <= va and va+size <= p[3]+p[5]:
            return data[p[2]+va-p[3]:p[2]+va-p[3]+size]
    return None

def compare(old, new):
    old_info, (old_iq4, old_payloads) = read_fwp(old)
    new_info, (new_iq4, new_payloads) = read_fwp(new)
    if old_info['FWP']['sha256'] != OLD_SHA:
        raise ValueError('Unknown old baseline')
    if new_info['FWP']['sha256'] != NEW_SHA:
        raise ValueError('Unknown new baseline; this script is bound to the inspected download')
    om = {i['key']: i for i in old_iq4['components']}
    nm = {i['key']: i for i in new_iq4['components']}
    differences = []
    for key in sorted(om.keys() | nm.keys()):
        a, b = om.get(key), nm.get(key)
        status = ('added' if a is None else 'removed' if b is None else
                  'identical' if a['sha256'] == b['sha256'] else 'changed')
        differences.append({'status': status, 'old': a, 'new': b})
    def user(rows, payloads):
        entries = [r for r in rows['components'] if r['type'] == 'LinuxApp']
        if len(entries) != 1:
            raise ValueError('Expected one LinuxApp')
        return entries[0], payloads[entries[0]['key']]
    old_user_info, old_user = user(old_iq4, old_payloads)
    new_user_info, new_user = user(new_iq4, new_payloads)
    old_elf, old_ph = elf(old_user)
    new_elf, new_ph = elf(new_user)
    def package_key(p):
        return p['release_attributes'].get('name') or p['release_attributes']['models']
    op = {package_key(p): p for p in old_info['packages']}
    np = {package_key(p): p for p in new_info['packages']}
    package_differences = []
    for key in sorted(op.keys() | np.keys()):
        a, b = op.get(key), np.get(key)
        am = {c['key']: c for c in a['components']} if a else {}
        bm = {c['key']: c for c in b['components']} if b else {}
        component_diffs = []
        for ck in sorted(am.keys() | bm.keys()):
            ac, bc = am.get(ck), bm.get(ck)
            component_diffs.append({'key': ck,
                'status': 'added' if ac is None else 'removed' if bc is None else
                          'identical' if ac['sha256'] == bc['sha256'] else 'changed'})
        package_differences.append({'package': key,
            'archive_identical': bool(a and b and a['sha256'] == b['sha256']),
            'components': component_diffs})
    pin_path = ROOT / 'docs/verification_7.0.25/ORIGINAL_PIN_CHECK.json'
    pins = json.loads(pin_path.read_text())
    probes = []
    for group in pins['groups']:
        same = 0
        total = len(group['windows'])
        for w in group['windows']:
            va, size = int(w['va'], 16), w['bytes']
            a, b = span(old_user, old_ph, va, size), span(new_user, new_ph, va, size)
            if a is None:
                raise ValueError('Old pin report window not in stock')
            same += b is not None and a == b
        probes.append({'header': group['header']['path'], 'total_windows': total,
                       'identical_at_old_addresses': same})
    result = {'schema': 'iq4_factory_baseline_comparison_v1', 'level': 'static package and ELF inspection',
              'camera_accessed': False, 'hardware_acceptance': False,
              'script_sha256': digest(Path(__file__).read_bytes()),
              'pin_window_source': {'path': pin_path.relative_to(ROOT).as_posix(),
                                    **identity(pin_path.read_bytes())},
              'old': old_info, 'new': new_info, 'IQ4_component_differences': differences,
              'system_package_differences': package_differences,
              'old_User_ELF': old_elf, 'new_User_ELF': new_elf,
              'User_dynamic_dependencies_identical': all(old_elf[k] == new_elf[k] for k in
                  ('interpreter', 'needed_libraries', 'undefined_dynamic_imports')),
              'same_address_pin_probe': {'qualification': 'Old VA byte comparison only; mismatches do not identify relocated equivalents or prove hardware incompatibility.',
                                         'groups': probes, 'total_windows': sum(r['total_windows'] for r in probes),
                                         'identical_windows': sum(r['identical_at_old_addresses'] for r in probes)},
              'qualification': 'No port, installation or device compatibility is established. Download package hash is locally measured; no separately published vendor hash was provided.'}
    return result, new_user_info, new_user

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--old', type=Path, default=ROOT / 'analysis/firmware/vendor_downloads/stock_fwp_01/XFSystem8.02.0.fwp')
    parser.add_argument('--new', type=Path, required=True)
    parser.add_argument('--output', type=Path, required=True)
    parser.add_argument('--extract-new-user', type=Path)
    parser.add_argument('--extension', type=Path, help='Optional current extension FWP inventory')
    args = parser.parse_args()
    result, info, raw = compare(args.old, args.new)
    if args.extension:
        extension, _ = read_fwp(args.extension)
        if extension['FWP']['sha256'] != '4983ca6acdf24ff74171493e3ff0f62c0952c1206c6cf4a493d9a345aa834230':
            raise ValueError('Expected frozen 7.0.25 extension')
        result['extension_7_0_25'] = extension
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_text(json.dumps(result, indent=2)+'\n')
    if args.extract_new_user:
        p = args.extract_new_user
        if p.exists() and p.read_bytes() != raw:
            raise ValueError('Refusing to replace different extracted input')
        p.parent.mkdir(parents=True, exist_ok=True)
        if not p.exists():
            p.write_bytes(raw)
    print(json.dumps({'output': str(args.output), 'new_user': info,
                      'changed_IQ4_components': [r['new']['type'] for r in result['IQ4_component_differences'] if r['status']=='changed'],
                      'old_address_windows': result['same_address_pin_probe']['total_windows'],
                      'identical_windows': result['same_address_pin_probe']['identical_windows']}))

if __name__ == '__main__':
    main()
