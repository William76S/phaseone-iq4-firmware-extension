#!/usr/bin/env python3
"""Verify the receipt's own strict pins, 13 hooks and two native aliases.

No global hook exemption is accepted. The two pin tables must remain entirely
original; only the receipt's explicitly declared sites/targets are branches.
This reads a linked User and its source/object closure without executing it.
"""
from pathlib import Path
import argparse
import hashlib
import importlib.util
import json
import re
import struct
import sys

ROOT = Path(__file__).resolve().parents[3]
SOURCE = 'tools/firmware/jpeg_only_retire_75/receipt.cpp'
HEADERS = [
    ('NewRawPins55', 'tools/firmware/stock_new_raw_receipt_55/pins.h', 54),
    ('CardlessCompletionPins110',
     'tools/firmware/jpeg_only_retire_75/cardless_completion_pins_110.h', 6),
]
HOOKS = [
    (0x79d300, 'iq4_new_raw_enqueue_thunk_55', '7aa10494', 0x8c58e8),
    (0x8c5844, 'iq4_new_raw_node_event_55', 'a5f6ff97', 0x8c32d8),
    (0x8c5c54, 'iq4_new_raw_node_event_55', 'a1f5ff97', 0x8c32d8),
    (0x8df038, 'iq4_new_raw_xqd_store_55', '59000094', 0x8df19c),
    (0x8e0618, 'iq4_new_raw_sd_store_55', 'e0003fd6', None),
    (0x825fcc, 'iq4_new_raw_open_55', '4191ef97', 0x40a4d0),
    (0x8dd440, 'iq4_new_raw_sd_close_55', '7eedfb97', 0x7d8a38),
    (0x8df8e8, 'iq4_new_raw_xqd_dtor_55', 'b317fd97', 0x8257b4),
    (0x8df8f0, 'iq4_new_raw_xqd_dtor_55', 'b117fd97', 0x8257b4),
    (0x8dc634, 'iq4_new_raw_refs_55', 'aaa5ff97', 0x8c5cdc),
    (0x49686c, 'iq4_new_raw_backup_enqueue_55', '55080094', 0x4989c0),
    (0x8dc1a4, 'iq4_new_raw_route_done_110', 'fba5ff97', 0x8c5990),
    (0x8dc6a4, 'iq4_new_raw_route_done_110', 'bba4ff97', 0x8c5990),
]
ALIASES = [
    ('iq4_new_raw_original_route_done_110', 0x8c5990,
     'fd7bbea9fd030091e00f00f9e10b00f9'),
    ('iq4_new_raw_original_presence_110', 0x496df4,
     'fd7bbca9fd030091f30b00f9e01700f9'),
]


def require(ok, message):
    if not ok:
        raise ValueError(message)


def identity(path):
    path = Path(path).resolve()
    data = path.read_bytes()
    try:
        name = str(path.relative_to(ROOT))
    except ValueError:
        name = str(path)
    return {'path': name, 'bytes': len(data),
            'sha256': hashlib.sha256(data).hexdigest()}


def module(name, relative):
    spec = importlib.util.spec_from_file_location(name, ROOT / relative)
    value = importlib.util.module_from_spec(spec)
    sys.modules[name] = value
    spec.loader.exec_module(value)
    return value


def branch_target(va, data):
    word = int.from_bytes(data, 'little')
    require(len(data) == 4 and word & 0xfc000000 == 0x94000000,
            f'{va:#x}: expected BL')
    delta = word & 0x3ffffff
    if delta & (1 << 25):
        delta -= 1 << 26
    return va + delta * 4


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--build', default='build/repro7.01.17/linked',
                    help='Linked directory, or its parent containing linked/')
    ap.add_argument('--output',
                    default='analysis/firmware/cardless_output_110/LINKED_RECEIPT.json')
    args = ap.parse_args()
    directory = (ROOT / args.build).resolve()
    if not (directory / 'BUILD.json').exists():
        directory /= 'linked'
    output = (ROOT / args.output).resolve()
    build = json.loads((directory / 'BUILD.json').read_text())
    report = json.loads((directory / 'LINK_REPORT.json').read_text())
    source_lock = json.loads((directory.parent / 'SOURCE_LOCK.json').read_text())
    user_row = identity(ROOT / build['User']['path'])
    stock_row = identity(ROOT / build['stock']['path'])
    require(user_row == build['User'] and stock_row == build['stock'],
            'BUILD input or User identity changed')
    require(stock_row['sha256'] ==
            '9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb',
            'Unreviewed stock User')
    require(user_row['sha256'] == report['candidate_sha256'] and
            stock_row['sha256'] == report['baseline_sha256'],
            'LINK_REPORT identities differ')
    require(identity(directory / 'LINK_REPORT.json') == build['link_report'],
            'Link report identity differs from BUILD')
    spec_path = ROOT / build['spec']['path']
    require(identity(spec_path) == build['spec'], 'Linked input spec changed')
    linked_spec = json.loads(spec_path.read_text())
    inputs = [identity(ROOT / path) for path in
              [SOURCE] + [path for _, path, _ in HEADERS]]
    lock_members = {item['path']: item for item in source_lock['members']}
    for item in inputs:
        require(lock_members.get(item['path']) == item,
                'Source differs from compiled closure: ' + item['path'])

    parser = module('cardless110_pin_parser',
                    'tools/firmware/f1_f3_f4_user_integration_05/verify_runtime_pins.py')
    elf_module = module('cardless110_elf',
                        'tools/firmware/f1_user_elf_append_03/elf_append.py')
    user = elf_module.Elf((ROOT / user_row['path']).read_bytes(), 2)
    stock = elf_module.Elf((ROOT / stock_row['path']).read_bytes(), 2)

    def span(image, va, size):
        at = image.va_offset(va, size)
        return bytes(image.data[at:at + size])

    source = (ROOT / SOURCE).read_text()
    body = source.split('static bool pins(){', 1)[1].split('static bool regular', 1)[0]
    compact = re.sub(r'\s+', '', body)
    for name, _, _ in HEADERS:
        require('for(constauto&p:' + name +
                ')if(p.bytes>sizeofb||!read(p.va,b,p.bytes)||'
                'std::memcmp(b,p.data,p.bytes))returnfalse;' in compact,
                name + ' strict matcher changed')
    sites_text = re.search(r'const uintptr_t sites\[\]\s*=\s*\{([^{}]*)\}', body).group(1)
    targets_text = re.search(r'const uintptr_t targets\[\]\s*=\s*\{([^{}]*)\}', body).group(1)
    sites = [int(v.strip(), 0) for v in sites_text.split(',') if v.strip()]
    targets = [v.strip().removeprefix('(uintptr_t)')
               for v in targets_text.split(',') if v.strip()]
    require(list(zip(sites, targets)) == [(va, name) for va, name, _, _ in HOOKS]
            and len(sites) == len(targets) == 13,
            'Receipt own sites/targets no longer equal reviewed 13-site contract')
    require('for(unsignedi=0;i<sizeofsites/sizeof*sites;++i)' in compact and
            '!read(sites[i],&word,4)||word!=(0x94000000u|'
            '((uint32_t)(delta>>2)&0x3ffffff))' in compact,
            'Receipt branch matcher changed')

    groups = []
    for name, header, count in HEADERS:
        windows = parser.parse(ROOT / header)
        require(len(windows) == count, name + ': pin count changed')
        checked = []
        for va, expected in windows:
            actual = span(user, va, len(expected))
            require(span(stock, va, len(expected)) == expected,
                    f'{name} {va:#x}: header does not match original')
            require(actual == expected,
                    f'{name} {va:#x}: strict runtime window modified')
            require(not any(va < hook + 4 and hook < va + len(expected)
                            for hook in sites),
                    f'{name} {va:#x}: hook overlaps strict window')
            checked.append({'va': hex(va), 'bytes': len(expected),
                            'original_sha256': hashlib.sha256(expected).hexdigest(),
                            'actual_sha256': hashlib.sha256(actual).hexdigest(),
                            'unchanged': True})
        groups.append({'name': name, 'header': identity(ROOT / header),
                       'window_count': count, 'allowed_mutations': [],
                       'windows': checked, 'all_match': True})

    all_report_hooks = report['hooks'] + report['auxiliary_hooks']
    hooks = []
    for va, symbol, before, original_target in HOOKS:
        rows = [h for h in all_report_hooks if h['va'] == va]
        require(len(rows) == 1, f'{va:#x}: missing or ambiguous linked hook')
        row = rows[0]
        old = span(stock, va, 4)
        actual = span(user, va, 4)
        target = report['own_symbols'][symbol]
        require(old.hex() == before and row['old_bytes'] == before,
                f'{va:#x}: original instruction changed')
        if original_target is not None:
            require(branch_target(va, old) == original_target and
                    row['old_target'] == original_target,
                    f'{va:#x}: original call target changed')
        else:
            require(old == struct.pack('<I', 0xd63f00e0),
                    'SD store original must be BLR x7')
        require(row['symbol'] == symbol and row['new_target'] == target and
                row['new_bytes'] == actual.hex() and
                branch_target(va, actual) == target,
                f'{va:#x}: final BL does not target declared receipt wrapper')
        delta = target - va
        require(delta % 4 == 0 and -(1 << 27) <= delta < (1 << 27) and
                actual == struct.pack('<I', 0x94000000 | ((delta // 4) & 0x3ffffff)),
                f'{va:#x}: BL encoding differs from runtime predicate')
        hooks.append({'va': hex(va), 'symbol': symbol, 'target': hex(target),
                      'original_hex': before, 'actual_hex': actual.hex(),
                      'original_target': hex(original_target) if original_target else None,
                      'original_kind': 'BL' if original_target else 'BLR x7',
                      'final_kind': 'BL', 'exact_match': True})

    # Verify alias uses in actual machine code, not only linker metadata. Locate
    # CALL26 relocations in receipt.o and map each through its enclosing exported
    # function to the linked User. Both imports currently occur in route_done.
    objects = [o for o in report['objects'] if Path(o['label']).name == 'receipt.o']
    require(len(objects) == 1, 'Expected one receipt object')
    object_row = identity(ROOT / objects[0]['label'])
    require(object_row['bytes'] == objects[0]['bytes'] and
            object_row['sha256'] == objects[0]['sha256'], 'Receipt object changed')
    obj = elf_module.Elf((ROOT / object_row['path']).read_bytes(), 1)
    calls = {name: [] for name, _, _ in ALIASES}
    for index, section in enumerate(obj.sh):
        if section[1] != 4:  # SHT_RELA
            continue
        symbols = obj.symbols(section[6])
        relocs = obj.section_bytes(index)
        for at in range(0, len(relocs), 24):
            offset, info, addend = struct.unpack_from('<QQq', relocs, at)
            imported = symbols[info >> 32][-1]
            if imported not in calls:
                continue
            require((info & 0xffffffff) == 283 and addend == 0,
                    imported + ': expected direct R_AARCH64_CALL26')
            functions = [s for s in symbols if s[3] == section[7] and
                         s[1] & 15 == 2 and s[4] <= offset < s[4] + s[5]]
            require(len(functions) == 1, imported + ': ambiguous enclosing function')
            function = functions[0]
            require(function[-1] == 'iq4_new_raw_route_done_110',
                    imported + ': alias call left the reviewed completion wrapper')
            va = report['own_symbols'][function[-1]] + offset - function[4]
            actual = span(user, va, 4)
            calls[imported].append({'caller': function[-1],
                                    'object_offset': hex(offset), 'va': hex(va),
                                    'actual_hex': actual.hex(),
                                    'actual_target': branch_target(va, actual)})
    aliases = []
    for name, va, before in ALIASES:
        binding = report['original_import_bindings'][name]
        declared = [x for x in linked_spec['aliases'] if x['symbol'] == name]
        require(len(declared) == 1 and declared[0]['va'] == va and
                declared[0]['original_first16_LE'] == before,
                name + ': linked alias input differs')
        require(binding['va'] == va and binding['proof_va'] == va and
                binding['proof_bytes'] == before and
                span(stock, va, 16).hex() == before and
                span(user, va, 16).hex() == before,
                name + ': native alias does not match original entry')
        require(len(calls[name]) == 1 and calls[name][0]['actual_target'] == va,
                name + ': expected one exact linked BL to original alias')
        calls[name][0]['actual_target'] = hex(va)
        aliases.append({'symbol': name, 'va': hex(va), 'original_first16_LE': before,
                        'entry_unchanged': True, 'linked_calls': calls[name],
                        'exact_match': True})

    for item in inputs + [user_row, stock_row, object_row]:
        require(identity(ROOT / item['path']) == item,
                'Input changed while validating: ' + item['path'])
    result = {
        'schema': 'iq4_cardless110_receipt_final_linked_check_v1',
        'level': 'static final-linked User validation',
        'User': user_row, 'stock': stock_row,
        'build': identity(directory / 'BUILD.json'),
        'link_report': identity(directory / 'LINK_REPORT.json'),
        'source_lock': identity(directory.parent / 'SOURCE_LOCK.json'),
        'linked_spec': identity(spec_path), 'implementation_sources': inputs,
        'receipt_object': object_row, 'checker': identity(Path(__file__)),
        'policy': 'Both receipt pin tables are strictly original. No global hook '
                  'exemptions. Only its own exact 13 sites/targets are allowed, '
                  'all outside the strict windows. Both native aliases are '
                  'verified at their entries and actual relocated BL uses.',
        'pin_groups': groups, 'total_pin_windows': sum(g['window_count'] for g in groups),
        'hooks': hooks, 'hook_count': len(hooks), 'aliases': aliases,
        'all_checks_pass': True, 'target_executed': False,
        'camera_accessed': False, 'hardware_acceptance': False,
        'limitation': 'Does not verify in-memory loading, runtime identities, '
                      'Capture One delivery or actual camera behavior.',
    }
    if output.exists():
        require(json.loads(output.read_text())['User'] == user_row,
                'Do not overwrite evidence for a different User; use --output')
    output.parent.mkdir(parents=True, exist_ok=True)
    output.write_text(json.dumps(result, indent=2) + '\n')
    print(json.dumps({'User_sha256': user_row['sha256'],
                      'windows': result['total_pin_windows'], 'hooks': len(hooks),
                      'aliases': len(aliases), 'all_checks_pass': True,
                      'output': identity(output)}))


if __name__ == '__main__':
    main()
