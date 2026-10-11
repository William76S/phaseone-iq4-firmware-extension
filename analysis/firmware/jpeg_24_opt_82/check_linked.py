#!/usr/bin/env python3
"""Check exact linked packing hooks and emitted NEON; no target execution."""
from pathlib import Path
import argparse
import hashlib
import importlib.util
import json
import struct
import capstone

ROOT = Path(__file__).resolve().parents[3]
NAMES = ('iq4_jpeg24_rgb_pack_82', 'iq4_jpeg24_mono_pack_82')

def row(path):
    data = path.read_bytes()
    return dict(path=path.resolve().relative_to(ROOT).as_posix(),
                bytes=len(data), sha256=hashlib.sha256(data).hexdigest())

def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--build', type=Path, required=True)
    ap.add_argument('--output', type=Path, required=True)
    args = ap.parse_args()
    build = args.build
    records = json.loads((build / 'COMPILE.json').read_text())
    item = next(v['object'] for v in records['objects'] if v['id'] == 169)
    obj = ROOT / item['path']
    assert row(obj) == item
    linked = build / 'linked'
    report = json.loads((linked / 'LINK_REPORT.json').read_text())
    info = json.loads((linked / 'BUILD.json').read_text())
    user = ROOT / info['User']['path']
    assert row(user) == info['User']
    assert row(user)['sha256'] == report['candidate_sha256']
    helper = ROOT / 'analysis/firmware/jpeg_7680_80/native_reviewer/check_profile_abi.py'
    spec = importlib.util.spec_from_file_location('packing_elf', helper)
    elf = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(elf)
    elf.NAMES = dict.fromkeys(NAMES)
    funcs = elf.symbols(obj.read_bytes())
    assert set(funcs) == set(NAMES)
    decoder = capstone.Cs(capstone.CS_ARCH_ARM64, capstone.CS_MODE_LITTLE_ENDIAN)
    original = ROOT / 'analysis/firmware/extracted/P1Linux_6.03.21.bin'
    stock = original.read_bytes()
    assert row(original)['sha256'] == '9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb'
    checks = []
    raw = user.read_bytes()
    for va, target, name in ((0x7b8250, 0x7b982c, NAMES[0]), (0x7b8298, 0x7b976c, NAMES[1])):
        before = elf.va_bytes(stock, va, 4)
        bridge = report['own_symbols'][name]
        delta = bridge - va
        assert delta % 4 == 0 and -(1 << 27) <= delta < (1 << 27)
        branch = struct.pack('<I', 0x94000000 | ((delta // 4) & 0x3ffffff))
        assert elf.va_bytes(raw, va, 4) == branch
        assert before == struct.pack('<I', 0x94000000 | (((target - va) // 4) & 0x3ffffff))
        _, code = funcs[name]
        live = elf.va_bytes(raw, bridge, len(code))
        vectors = [dict(offset=i.address - bridge, mnemonic=i.mnemonic, operands=i.op_str)
                   for i in decoder.disasm(live, bridge) if i.mnemonic in ('ld4', 'st3')]
        if name == NAMES[0]:
            assert any(v['mnemonic'] == 'ld4' and '{v0.16b, v1.16b, v2.16b, v3.16b}' in v['operands'] for v in vectors)
            assert any(v['mnemonic'] == 'st3' and '{v1.16b, v2.16b, v3.16b}' in v['operands'] for v in vectors)
        checks.append(dict(callsite=hex(va), original_target=hex(target), original=before.hex(),
                           bridge_symbol=name, bridge_va=hex(bridge), linked_branch=branch.hex(),
                           function_bytes=len(live), function_sha256=hashlib.sha256(live).hexdigest(),
                           neon_instructions=vectors))
    result = dict(result='PASS', level='static linked AArch64', camera_accessed=False,
                  hardware_acceptance=False, target_executed=False, performance_measured=False,
                  scope='Two exact six-argument packing BLs and RGB NEON channel selection; lifecycle/bounds/pixels use separate host tests.',
                  User=row(user), object=row(obj), compile_record=row(build / 'COMPILE.json'),
                  stock=row(original), checker=row(Path(__file__)), elf_helper=row(helper),
                  packing_source=row(ROOT / 'tools/firmware/jpeg_24_opt_82/pack.h'), checks=checks)
    args.output.write_text(json.dumps(result, indent=2) + '\n')
    print(json.dumps(dict(result='PASS', hooks=len(checks), rgb_neon_emitted=True,
                         User_sha256=result['User']['sha256'])))

if __name__ == '__main__':
    main()
