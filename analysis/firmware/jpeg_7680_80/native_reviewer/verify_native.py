#!/usr/bin/env python3
"""Verify finite 8K call/ABI evidence against the locally supplied stock input."""
import argparse
import hashlib
import json
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[3]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--original', type=Path,
                        default=ROOT / 'analysis/firmware/extracted/P1Linux_6.03.21.bin')
    args = parser.parse_args()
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
    print(json.dumps({'result': 'PASS', 'hooks': len(evidence['hooks']),
                      'abi_windows': len(evidence['abi_windows']),
                      'bytes': sum(x['bytes'] for x in evidence['abi_windows'])}))


if __name__ == '__main__':
    main()
