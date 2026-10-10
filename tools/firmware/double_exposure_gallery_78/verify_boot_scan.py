#!/usr/bin/env python3
"""Check the stock JPEG scan contract used by cold-start replay recovery."""
from pathlib import Path
import argparse
import hashlib
import json
import struct

ROOT = Path(__file__).resolve().parents[3]
STOCK_SHA = '9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb'

# These are instructions in the unmodified, hash-bound User application.
# The conclusions also require following the surrounding branches; this is
# a repeatable identity check, not an emulator or device execution test.
CHECKS = [
    (0x492D9C, 0x97FFD347, 'Card refresh ends by calling notification 0x487ab8'),
    (0x487AC4, 0x52800002, 'Notification payload w2 = 0'),
    (0x487AC8, 0x52800081, 'Notification type w1 = 4'),
    (0x487AD0, 0x94000004, 'Notification calls 0x487ae0; this is not a prune'),
    (0x4935E8, 0x7100401F, 'Native directory scan dispatch includes JPEG flag 16'),
    (0x4937BC, 0x52800922, 'Construct candidate RAW suffix: first I'),
    (0x4937D8, 0x52800922, 'Construct candidate RAW suffix: second I'),
    (0x4937F4, 0x52800A22, 'Construct candidate RAW suffix: Q'),
    (0x493860, 0x97FDDCB8, 'Compare the constructed IIQ name with an existing record'),
    (0x4938A8, 0x39403801, 'Read the matched native record presence flags'),
    (0x4938C4, 0x39003801, 'Publish OR-ed flags on that existing record'),
    (0x4939CC, 0x39403801, 'Route rescan reads each catalog record presence byte'),
    (0x4939E4, 0x0A010041, 'Route rescan ANDs presence with the inverted mask'),
    (0x4939F0, 0x39003801, 'Route rescan clears flags in place; name/node remain'),
    (0x82606C, 0x52800020, 'FindFirst success returns the canonical integer 1'),
    (0x826074, 0x52800000, 'FindFirst failure returns the canonical integer 0'),
]


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--stock', type=Path,
                    default=ROOT / 'analysis/firmware/extracted/P1Linux_6.03.21.bin')
    ap.add_argument('--output', type=Path,
                    default=ROOT / 'build/jpeg-gallery-boot-static/RESULT.json')
    args = ap.parse_args()
    data = args.stock.read_bytes()
    assert hashlib.sha256(data).hexdigest() == STOCK_SHA, 'Wrong stock User'
    assert data[:6] == b'\x7fELF\x02\x01'
    assert struct.unpack_from('<H', data, 18)[0] == 183, 'Expected AArch64'
    phoff = struct.unpack_from('<Q', data, 32)[0]
    phsize, phnum = struct.unpack_from('<HH', data, 54)
    assert phsize == 56
    loads = [struct.unpack_from('<IIQQQQQQ', data, phoff + i * phsize)
             for i in range(phnum)]

    def offset(va):
        matches = [p[2] + va - p[3] for p in loads
                   if p[0] == 1 and p[3] <= va and va + 4 <= p[3] + p[5]]
        assert len(matches) == 1, hex(va)
        return matches[0]

    results = []
    for va, expected, purpose in CHECKS:
        at = offset(va)
        actual = struct.unpack_from('<I', data, at)[0]
        assert actual == expected, hex(va)
        results.append(dict(va=hex(va), file_offset=at,
                            instruction_LE=data[at:at + 4].hex(), purpose=purpose))
    result = dict(schema='iq4_native_jpeg_cold_scan_static_v1', level='static',
                  stock_sha256=STOCK_SHA, instructions=results,
                  conclusion='Stock JPEG scanning augments existing IIQ records; '
                             'standalone JPEG replay requires extension registration.',
                  camera_accessed=False, target_executed=False)
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_text(json.dumps(result, indent=2) + '\n')
    print(f'PASS {len(CHECKS)} original JPEG scan and notification instruction checks; no camera')


if __name__ == '__main__':
    main()
