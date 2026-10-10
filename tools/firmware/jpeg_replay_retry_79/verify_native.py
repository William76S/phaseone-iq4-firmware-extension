#!/usr/bin/env python3
"""Verify the stock JPEG retry path used when Replay owns the render buffer."""
from pathlib import Path
import argparse
import hashlib
import json
import struct

ROOT = Path(__file__).resolve().parents[3]
STOCK_SHA = '9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb'

# Identity checks for a manually followed AArch64 control-flow path. These
# checks do not execute the vendor application or establish device timing.
CHECKS = [
    (0x4979E0, 0x913EE000, 'JPEG render-buffer lease is IFM + 0xfb8'),
    (0x4979E4, 0x9409E9AA, 'Attempt the original render-buffer mutex'),
    (0x4979F0, 0x54000220, 'Busy mutex branches to the null-buffer return'),
    (0x497A34, 0xD2800000, 'Busy render-buffer lease returns null'),
    (0x8E1940, 0x97EED824, '4K job requests that original buffer'),
    (0x8E1950, 0x54000061, 'Non-null buffer continues into rendering'),
    (0x8E1954, 0x528000F3, 'Null buffer produces result 7, before RGB encoding'),
    (0x8E0FBC, 0x71001C1F, 'Dispatcher explicitly compares result 7'),
    (0x8E0FC0, 0x54000300, 'Result 7 enters the retry counter path'),
    (0x8E103C, 0x71003C1F, 'A retry pass has an original counter limit of 15'),
    (0x8E1064, 0x11000401, 'After that pass the cursor moves to index + 1'),
    (0x8E0EB0, 0xB9005FE0, 'Store the next pending-photo lookup result'),
    (0x8E0EBC, 0x540000CA, 'A nonnegative lookup continues into the JPEG job'),
    (0x8E0EC8, 0x52800001, 'If the cursor finds none, search again from index 0'),
    (0x8E0ECC, 0x940005CD, 'Repeat the same pending-256 lookup from zero'),
    (0x8E2614, 0x52802001, 'The lookup selects pending flag 256'),
    (0x8E10EC, 0x52804B01, 'Arm the existing JPEG timer for 600 ms'),
    (0x8E10F0, 0x97F8D216, 'Use the original timer scheduler, not a new thread'),
    (0x8E0BB4, 0x97F8BE5C, 'Register this same timer as an original task event'),
    (0x8E0BB8, 0xF90023F3, 'Timer event reference is stored at stack + 0x40'),
    (0x8E0E68, 0xF94023E0, 'Dispatcher compares the received timer reference'),
    (0x8E0E70, 0x54FFEDC1, 'Only that timer event reaches JPEG dispatch'),
    (0x715964, 0x940001A6, 'Timer wrapper delegates to the original scheduler'),
    (0x7160A0, 0xF9007001, 'Scheduler stores the future deadline'),
    (0x7160AC, 0xB900E801, 'Scheduler marks the timer active'),
    (0x8E0DC4, 0x94000606, 'A genuine JPEG Off notification clears pending work'),
    (0x8E25E8, 0x52802001, 'Off clears pending-256, not JPEG presence flags'),
]


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--stock', type=Path,
                    default=ROOT / 'analysis/firmware/extracted/P1Linux_6.03.21.bin')
    ap.add_argument('--output', type=Path,
                    default=ROOT / 'build/jpeg-replay-retry-static/RESULT.json')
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
    results = []
    for va, expected, purpose in CHECKS:
        matches = [p[2] + va - p[3] for p in loads
                   if p[0] == 1 and p[3] <= va and va + 4 <= p[3] + p[5]]
        assert len(matches) == 1, hex(va)
        at = matches[0]
        assert struct.unpack_from('<I', data, at)[0] == expected, hex(va)
        results.append(dict(va=hex(va), file_offset=at,
                            instruction_LE=data[at:at + 4].hex(), purpose=purpose))
    result = dict(schema='iq4_native_jpeg_replay_retry_static_v1', level='static',
                  stock_sha256=STOCK_SHA, instructions=results,
                  conclusion='A busy stock JPEG render buffer returns 7 before encoding. '
                  'Preserving pending-256 allows the original 600 ms timer and '
                  'zero-index fallback to revisit the photograph, even after a retry pass.',
                  limitation='Does not prove every reported Replay failure has this cause; '
                  'hardware reproduction and acceptance remain necessary.',
                  camera_accessed=False, target_executed=False)
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_text(json.dumps(result, indent=2) + '\n')
    print(f'PASS {len(CHECKS)} stock JPEG retry and timer instruction checks; no camera')


if __name__ == '__main__':
    main()
