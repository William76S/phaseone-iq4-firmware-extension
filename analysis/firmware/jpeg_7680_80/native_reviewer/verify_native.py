#!/usr/bin/env python3
"""Verify finite 8K call/ABI evidence against the locally supplied stock input."""
import argparse
import hashlib
import json
import struct
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[3]


def elf_bytes(data, va, size):
    if data[:6] != b'\x7fELF\x02\x01' or struct.unpack_from('<H', data, 18)[0] != 183:
        raise SystemExit('expected little-endian AArch64 ELF')
    offset = struct.unpack_from('<Q', data, 32)[0]
    entry_size, count = struct.unpack_from('<HH', data, 54)
    for index in range(count):
        kind, _, file_offset, base, _, file_size, _, _ = struct.unpack_from(
            '<IIQQQQQQ', data, offset + index * entry_size)
        if kind == 1 and base <= va and va + size <= base + file_size:
            start = file_offset + va - base
            return data[start:start+size]
    raise SystemExit('unmapped native ABI bytes: ' + hex(va))


def branch(va, target):
    delta = target - va
    if delta % 4 or not -(1 << 27) <= delta < (1 << 27):
        raise SystemExit('bridge outside native BL reach: ' + hex(va))
    return struct.pack('<I', 0x94000000 | ((delta // 4) & 0x3ffffff))


def verify_linked(args, evidence, original):
    linked = args.linked_user.read_bytes()
    report = json.loads(args.link_report.read_text())
    if (hashlib.sha256(linked).hexdigest() != report['candidate_sha256'] or
            hashlib.sha256(original).hexdigest() != report['baseline_sha256']):
        raise SystemExit('linked report/input SHA-256 mismatch')
    normalized = []
    for hook in evidence['hooks']:
        va = int(hook['va'], 16)
        target = report['own_symbols'][hook['symbol']]
        expected = branch(va, target)
        if elf_bytes(linked, va, 4) != expected:
            raise SystemExit('live hook differs from exact bridge BL: ' + hook['va'])
        normalized.append((va, bytes.fromhex(hook['original']), expected))
    for window in evidence['abi_windows']:
        base, size = int(window['va'], 16), window['bytes']
        # This is the production pins() chunk size and normalization rule.
        for offset in range(0, size, 64):
            va, count = base + offset, min(64, size-offset)
            live = bytearray(elf_bytes(linked, va, count))
            for at, old, new in normalized:
                if at >= va + count or at + 4 <= va:
                    continue
                if at < va or at + 4 > va + count:
                    raise SystemExit('partial hook inside ABI chunk: ' + hex(at))
                index = at - va
                if live[index:index+4] not in (old, new):
                    raise SystemExit('unknown instruction at own hook: ' + hex(at))
                live[index:index+4] = old
            expected = elf_bytes(original, va, count)
            if live != expected:
                first = next(index for index in range(count) if live[index] != expected[index])
                raise SystemExit('unrecognized linked ABI change: ' + hex(va+first))
    return {'result': 'PASS', 'hooks': len(normalized),
            'windows': len(evidence['abi_windows']),
            'pins_chunk_bytes': 64, 'candidate_sha256': report['candidate_sha256']}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--original', type=Path,
                        default=ROOT / 'analysis/firmware/extracted/P1Linux_6.03.21.bin')
    parser.add_argument('--linked-user', type=Path,
                        help='optionally simulate runtime pins against this linked ELF')
    parser.add_argument('--link-report', type=Path,
                        help='exact LINK_REPORT.json for --linked-user')
    args = parser.parse_args()
    if bool(args.linked_user) != bool(args.link_report):
        parser.error('--linked-user and --link-report must be supplied together')
    evidence = json.loads((HERE / 'hooks.json').read_text())
    data = args.original.read_bytes()
    if hashlib.sha256(data).hexdigest() != evidence['original_sha256']:
        raise SystemExit('original SHA-256 mismatch')
    for hook in evidence['hooks']:
        va = int(hook['va'], 16)
        original = data[va-0x400000:va-0x400000+4]
        op = int.from_bytes(original, 'little')
        delta = op & 0x3ffffff
        if delta & 0x2000000:
            delta -= 0x4000000
        if (original.hex() != hook['original'] or op >> 26 != 0x25 or
                va + delta*4 != int(hook['original_target'], 16)):
            raise SystemExit('callsite mismatch: ' + hook['va'])
    for window in evidence['abi_windows']:
        va, size = int(window['va'], 16), window['bytes']
        original = data[va-0x400000:va-0x400000+size]
        if hashlib.sha256(original).hexdigest() != window['sha256']:
            raise SystemExit('ABI window mismatch: ' + window['va'])
    # These checks distinguish the RAW package from the temporary decoded
    # pixel view; equal offsets in two unrelated objects are not an ABI.
    source = evidence['raw_source_contract']
    if source['package_is_decoded_view'] is not False:
        raise SystemExit('RAW package must not be described as a decoded view')
    layout_words = {
        0x4950A0: 0xF9402000,  # package getter: ldr x0,[raw,+40]
        0x7B7960: 0x91004002,  # package+10 metadata vector, not image height
        0x7B7978: 0x940013BD,  # copy that vector via 7bc86c
        0x963D28: 0x97FEFAA2,  # construct decoded view via 9227b0
        0x963D58: 0x910D83E0,  # size getter argument is native sp+360
        0x963D60: 0x97FEF95C,  # decoded view size, not package size
        0x922824: 0x52800208,  # ctor fixes decoded samples at 16 bits
        0x9222D0: 0xB9401401,  # view height
        0x9222D4: 0xB9405000,  # view stride
    }
    for va, expected in layout_words.items():
        if int.from_bytes(data[va-0x400000:va-0x400000+4], 'little') != expected:
            raise SystemExit('RAW package/view layout proof mismatch: ' + hex(va))
    for getter in source['reader_getters'].values():
        va, tag = int(getter['va'], 16), int(getter['tag'], 16)
        # Each getter inserts its exact metadata tag using mov w3,#tag.
        expected = 0x52800003 | (tag << 5)
        if int.from_bytes(data[va-0x400000+0x9c:va-0x400000+0xa0], 'little') != expected:
            raise SystemExit('native reader tag mismatch: ' + getter['va'])
    request = evidence['request_contract']
    if (request['photo_id']['is_catalog_index'] is not False or
            request['photo_id']['zero_is_valid'] is not True or
            request['rectangle']['request_order'] != ['x', 'y', 'width', 'height'] or
            request['rectangle']['settings_order'] != ['y', 'x', 'width', 'height'] or
            request['rectangle']['derived_order'] != ['y', 'x', 'width', 'height'] or
            request['rectangle']['zero_degree_full_extent'] != ['width-1', 'height-1']):
        raise SystemExit('native request contract mismatch')
    request_words = {
        0x48DA50: 0xB940DC00,  # photo ID reads node+dc
        0x8C22B4: 0xB900DC20,  # monotonically assigned node ID
        0x48C89C: 0x9400046A,  # native photo ID getter, not catalog index
        0x48C8A0: 0xB900D3E0,  # write request+28
        0x48C88C: 0xB9407000,  # original signed node angle
        0x48C890: 0x1E220000,  # scvtf s0,w0, including -90
        0x48C6B0: 0xAA0103E8,  # original caller passes x8 sret
        0x48C6BC: 0x97FFEDF7,  # transform the stock full rectangle
        0x487EA4: 0xAA0803F3,  # callee saves x8 result address
        0x464678: 0x51000403,  # inclusive first endpoint = start+width-1
        0x464690: 0x51000401,  # inclusive second endpoint = start+height-1
        0x487E60: 0x1E603820,  # transformed width is max-min
        0x487E78: 0x1E603820,  # transformed height is max-min
        0x7B7B58: 0xB94417E0,  # request+14 -> saved Y
        0x7B7B60: 0xB94413E0,  # request+10 -> saved X
        0x7B7DF0: 0x2A0503E1,  # Y is first public Settings coordinate
        0x7B7DF4: 0x97F3569C,  # construct public rectangle
        0x48D884: 0xB9000001,  # first public coordinate
        0x48D890: 0xB9000401,  # second public coordinate
        0x48E654: 0x3901C01F,  # ctor zeroes flag+70
        0x48E65C: 0x3901C41F,  # ctor zeroes flag+71
        0x48EE80: 0x3941C001,  # copy preserves flag+70
        0x48EE90: 0x3941C401,  # copy preserves flag+71
        0x9824C8: 0x1E6C1008,  # half-pixel offset
        0x9825C8: 0x1E680142,  # ceil upper X
        0x9825D0: 0x1E680121,  # ceil upper Y
        0x9825D4: 0x1E700080,  # floor lower X
        0x9825D8: 0x1E7000A3,  # floor lower Y
        0x9825E8: 0x290002A3,  # derived output Y,X
    }
    for va, expected in request_words.items():
        if int.from_bytes(elf_bytes(data, va, 4), 'little') != expected:
            raise SystemExit('native request geometry proof mismatch: ' + hex(va))
    result = {'result': 'PASS', 'hooks': len(evidence['hooks']),
                      'abi_windows': len(evidence['abi_windows']),
                      'bytes': sum(x['bytes'] for x in evidence['abi_windows']),
                      'raw_package_is_decoded_view': False,
                      'reader_tags': len(source['reader_getters']),
                      'request_photo_id_is_catalog_index': False,
                      'request_geometry_checks': len(request_words)}
    if args.linked_user:
        result['linked_pins_simulation'] = verify_linked(args, evidence, data)
    print(json.dumps(result))


if __name__ == '__main__':
    main()
