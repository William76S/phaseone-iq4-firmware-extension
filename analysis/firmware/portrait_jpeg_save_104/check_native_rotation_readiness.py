#!/usr/bin/env python3
"""Offline, exact-original Capture Node angle-readiness audit.

No device, card, image renderer or production source is modified. Runs native
constructor initialization, metadata-to-node publication, rotation conversion,
and final RGB-to-encoder argument forwarding with explicit finite boundaries.
"""
from pathlib import Path
import argparse
import hashlib
import json
import struct
from capstone import Cs, CS_ARCH_ARM64, CS_MODE_LITTLE_ENDIAN
from unicorn import Uc, UC_ARCH_ARM64, UC_MODE_ARM, UC_HOOK_CODE
from unicorn.arm64_const import *

ROOT = Path(__file__).resolve().parents[3]
STOCK_SHA = '9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb'
WINDOWS = {
    'capture_node_constructor_before_first_allocation': (0x8c21ac, 0x8c22b8),
    'capture_node_parent': (0x8c360c, 0x8c3644),
    'capture_node_self_identity': (0x8c369c, 0x8c36c0),
    'native_parent_list_initialization': (0x70b9f0, 0x70ba2c),
    'capture_metadata_copy': (0x79ce60, 0x79ce7c),
    'raw_queue_push': (0x8c58e8, 0x8c591c),
    'raw_complete_to_catalog_queue': (0x7b95a0, 0x7b95c0),
    'catalog_queue_pop': (0x492598, 0x49260c),
    'catalog_initialization_lock': (0x492654, 0x492664),
    'catalog_early_node_install': (0x4926ac, 0x4926c4),
    'catalog_metadata_geometry_angle_publication': (0x492864, 0x4928c4),
    'catalog_final_notification_unlock_and_storage_queue': (0x4929bc, 0x4929f0),
    'initialized_capture_storage_queue_push': (0x8c5958, 0x8c5990),
    'metadata_package_pointer': (0x4950ac, 0x4950c4),
    'renderer_signed_integer_angle': (0x48c888, 0x48c898),
    'encoder_completed_rgb_arguments': (0x8e1b40, 0x8e1b7c),
}
EXPECTED = {
    0x79ce78: ('bl', '#0x710bb0'),
    0x79d300: ('bl', '#0x8c58e8'),
    0x8c5910: ('bl', '#0x8c709c'),
    0x7b95ac: ('bl', '#0x8c5920'),
    0x4925b0: ('add', 'x0, x0, #0x128'),
    0x4925b4: ('bl', '#0x495324'),
    0x4925cc: ('ldr', 'x0, [x0, #8]'),
    0x492658: ('add', 'x1, x0, #0x1c0'),
    0x492660: ('bl', '#0x411bc0'),
    0x4926c0: ('str', 'x19, [x0, #0x20]'),
    0x492868: ('ldr', 'w1, [x0, #0x68]'),
    0x492870: ('str', 'w1, [x0, #0x38]'),
    0x492878: ('ldr', 'w1, [x0, #0x6c]'),
    0x492880: ('str', 'w1, [x0, #0x3c]'),
    0x4928b8: ('ldr', 'w1, [x0, #0x18]'),
    0x4928c0: ('str', 'w1, [x0, #0x70]'),
    0x4929cc: ('bl', '#0x40c8b4'),
    0x4929d4: ('bl', '#0x411bf4'),
    0x4929ec: ('bl', '#0x8c5958'),
    0x8c596c: ('add', 'x2, x0, #0x1b8'),
    0x8c5980: ('bl', '#0x8c709c'),
    0x4950b8: ('ldr', 'x0, [x0, #0x40]'),
    0x48c88c: ('ldr', 'w0, [x0, #0x70]'),
    0x48c890: ('scvtf', 's0, w0'),
    0x8e1b44: ('ldr', 'x1, [x0, #0x10]'),
    0x8e1b4c: ('ldr', 'w0, [x0, #4]'),
    0x8e1b58: ('ldr', 'w0, [x0, #8]'),
    0x8e1b78: ('bl', '#0x8e1d70'),
}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--output', type=Path)
    args = parser.parse_args()
    data = (ROOT / 'analysis/firmware/extracted/P1Linux_6.03.21.bin').read_bytes()
    assert len(data) == 11874544 and hashlib.sha256(data).hexdigest() == STOCK_SHA
    phoff = struct.unpack_from('<Q', data, 32)[0]
    size, count = struct.unpack_from('<HH', data, 54)
    segments = [struct.unpack_from('<IIQQQQQQ', data, phoff + i * size) for i in range(count)]

    def span(va, count):
        p = next(p for p in segments if p[0] == 1 and p[3] <= va and va + count <= p[3] + p[5])
        off = p[2] + va - p[3]
        return data[off:off + count]

    md = Cs(CS_ARCH_ARM64, CS_MODE_LITTLE_ENDIAN)
    windows = []
    checked = {}
    for name, (start, end) in WINDOWS.items():
        raw = span(start, end - start)
        ins = list(md.disasm(raw, start))
        assert len(ins) * 4 == len(raw)
        checked.update({i.address: (i.mnemonic, i.op_str) for i in ins})
        windows.append({'name': name, 'start': hex(start), 'end_exclusive': hex(end),
                        'sha256': hashlib.sha256(raw).hexdigest(),
                        'instructions': [f'{i.address:x}: {i.mnemonic} {i.op_str}' for i in ins]})
    for pc, pair in EXPECTED.items():
        got = checked.get(pc)
        if got is None:
            i = next(md.disasm(span(pc, 4), pc))
            got = (i.mnemonic, i.op_str)
        assert got == pair, (hex(pc), got, pair)

    u = Uc(UC_ARCH_ARM64, UC_MODE_ARM)
    for p in segments:
        if p[0] == 1:
            start = p[3] & ~4095
            end = (p[3] + p[6] + 4095) & ~4095
            u.mem_map(start, end - start)
            u.mem_write(p[3], data[p[2]:p[2] + p[5]])
    u.mem_map(0x10000000, 0x100000)
    u.reg_write(UC_ARM64_REG_CPACR_EL1, 3 << 20)
    node, payload, meta, rgb, stack = 0x10000000, 0x10010000, 0x10018000, 0x10020000, 0x100f0000
    encode_args = []
    def put(p, fmt, *v): u.mem_write(p, struct.pack(fmt, *v))
    def i32(p): return struct.unpack('<i', u.mem_read(p, 4))[0]
    # Satisfy the constructor's existing singleton-present assertion. The
    # constructor only tests this pointer; it does not dereference our port.
    put(0x41fc268, '<Q', 0x10040000)
    def capture_encoder(uc, pc, _size, _data):
        if pc != 0x8e1d70:
            return
        encode_args.append({'rgb': uc.reg_read(UC_ARM64_REG_X2),
                            'width': uc.reg_read(UC_ARM64_REG_W3),
                            'height': uc.reg_read(UC_ARM64_REG_W4)})
        uc.reg_write(UC_ARM64_REG_W0, 1)
        uc.reg_write(UC_ARM64_REG_PC, uc.reg_read(UC_ARM64_REG_LR))
    u.hook_add(UC_HOOK_CODE, capture_encoder)

    cases = []
    for old, angle in [(0, 90), (90, 0), (270, 90), (90, 270), (180, -90), (12345, 270)]:
        # Execute all ordinary constructor stores before its first allocation;
        # its original parent calls are also executed, not replaced by doubles.
        u.mem_write(node, b'\xa5' * 0x200)
        put(node + 0x70, '<i', old)
        u.reg_write(UC_ARM64_REG_SP, stack)
        u.reg_write(UC_ARM64_REG_X0, node)
        u.emu_start(0x8c21ac, 0x8c22b8, count=1000)
        before = i32(node + 0x70)
        assert before == old
        assert i32(node + 0xd8) == -1
        # Later catalog publication reads metadata payload as signed integer
        # degrees, independent of the reused node's earlier field contents.
        put(payload + 0x18, '<i', angle)
        put(payload + 0x68, '<II', 14204, 10652)
        u.reg_write(UC_ARM64_REG_SP, stack)
        put(stack + 0x58, '<Q', node)
        put(stack + 0x60, '<Q', payload)
        u.emu_start(0x492864, 0x4928c4, count=100)
        after = i32(node + 0x70)
        assert after == angle
        assert (i32(node + 0x38), i32(node + 0x3c)) == (14204, 10652)
        put(stack + 0x360, '<Q', node)
        u.emu_start(0x48c888, 0x48c898, count=20)
        render_float = struct.unpack('<f', struct.pack('<I', u.reg_read(UC_ARM64_REG_S0)))[0]
        assert render_float == angle
        put(meta + 0x40, '<Q', payload)
        u.reg_write(UC_ARM64_REG_X0, meta)
        u.reg_write(UC_ARM64_REG_LR, 0x100e0000)
        u.emu_start(0x4950ac, 0x100e0000, count=20)
        assert u.reg_read(UC_ARM64_REG_X0) == payload
        cases.append({'old_unready_node_angle': old, 'constructor_preserved_node_angle': before,
                      'completed_metadata_angle': angle, 'late_published_node_angle': after,
                      'renderer_angle_float': render_float,
                      'early_freeze_would_match': before == after})

    for width, height in [(3840, 2880), (2880, 3840), (5660, 4245), (4245, 5660)]:
        pixels = 0x10030000
        put(rgb, '<IIIIQ', 0, width, height, width * 3, pixels)
        put(stack + 0x188, '<Q', rgb)
        put(stack + 0x28, '<Q', 0x10040000)
        u.reg_write(UC_ARM64_REG_SP, stack)
        u.emu_start(0x8e1b40, 0x8e1b7c, count=100)
        assert encode_args[-1] == {'rgb': pixels, 'width': width, 'height': height}

    sources = []
    for source in ['tools/firmware/jpeg_only_retire_75/receipt.cpp',
                   'tools/firmware/capture_capacity_70/storage_runtime.cpp',
                   'tools/firmware/jpeg_8k_80/render.cpp']:
        sources.append({'path': source, 'sha256': hashlib.sha256((ROOT / source).read_bytes()).hexdigest()})
    result = {
        'schema': 'iq4_portrait_rotation_readiness_native_v1',
        'level': 'static and finite original AArch64 emulation',
        'camera_accessed': False, 'hardware_acceptance': False,
        'stock_sha256': STOCK_SHA, 'exact_instruction_checks': len(EXPECTED),
        'angle_type': 'signed int32 degrees: metadata+18 -> node+70 -> scvtf',
        'finding': 'Capture Node constructor does not initialize node+70; catalog consumer later publishes the completed metadata angle. Freezing node+70 before RAW queue handoff can freeze a stale angle.',
        'cases': cases, 'native_final_rgb_encoder_arguments': encode_args,
        'catalog_readiness_order': {
            'lock_acquire': '492654..492660 on catalog+1c0',
            'same_node_insertion': '4926c0 writes catalog_slot+20 before metadata publication, still locked',
            'pixel_angle_publication': '4928b8 reads completed_metadata+18; 4928c0 writes same_node+70',
            'notify': '4929cc sends IFM+2a8 index update, still locked',
            'unlock': '4929d4 calls411bf4 after all dimensions and angle publication',
            'storage_ready_handoff': '4929ec ->8c5958 queues same node at capture_pool+1b8 after unlock',
            'extension_matching_reader': 'catalog_photo uses CatalogLock(cat+1c0), then same slot/index/node/base; successful callback cannot observe the earlier half-populated slot',
        },
        'suggested_runtime_pin_windows': [
            {'address': hex(start), 'bytes': end - start,
             'original_hex': span(start, end - start).hex()}
            for start, end in [(0x492654, 0x492664), (0x492864, 0x492884),
                               (0x4928b4, 0x4928c4), (0x4929bc, 0x4929f0),
                               (0x8c5958, 0x8c5990)]],
        'windows': windows, 'sources': sources,
        'boundaries': ['constructor stops before first operator-new allocation',
                       'metadata values supplied explicitly at the actual catalog-copy entry',
                       'native encoder called as an argument-recording boundary; pixels not encoded'],
        'limitations': ['does not prove camera encountered this specific failure',
                        'does not prove metadata+18 is ready before RAW input queue handoff',
                        'does not emulate native RAW processing, whole RGB rendering, worker timing, card publication or shutdown',
                        'a snapshot should freeze optical pose at capture and consume pixel rotation only once its exact admitted native node is populated'],
        'all_passed': True,
    }
    if args.output:
        args.output.parent.mkdir(parents=True, exist_ok=True)
        args.output.write_text(json.dumps(result, indent=2) + '\n')
    print(f'PASS {len(EXPECTED)} exact instructions; {len(cases)} native angle readiness cases; {len(encode_args)} native encoder argument cases')


if __name__ == '__main__': main()
