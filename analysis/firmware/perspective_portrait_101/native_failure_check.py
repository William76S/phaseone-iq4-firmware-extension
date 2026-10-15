#!/usr/bin/env python3
"""Check the original post-RGB JPEG refusal path; no camera or card access."""
from pathlib import Path
import hashlib
import json
import struct

ROOT = Path(__file__).resolve().parents[3]
SHA = '9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb'
CHECKS = [
    (0x8e1918, 0x528000e0, 'Initialize producer result to 7'),
    (0x8e191c, 0xb9019fe0, 'Save result at producer stack + 0x19c'),
    (0x8e1b78, 0x9400007e, 'Call original encode and publish operation'),
    (0x8e1b84, 0x54000500, 'False encode result branches to consumer cleanup'),
    (0x8e1c40, 0x97ffa2b2, 'Release the output consumer through 8ca708'),
    (0x8e1c60, 0x97ffa2aa, 'Release the source consumer through 8ca708'),
    (0x8e1c64, 0x1400000a, 'Join common cleanup without replacing result'),
    (0x8e1cf0, 0x97eed76b, 'Release the IFM RGB lease through 497a9c'),
    (0x8e1cf4, 0xb9419ff3, 'Load original result 7 after cleanup'),
    (0x8e1d08, 0x2a1303e0, 'Move that result into return register'),
    (0x8ca754, 0x7100001f, 'Test power-disabled flag before release'),
    (0x8ca758, 0x540001a0, 'Only the enabled path can clear a client bit'),
    (0x8ca784, 0x52800013, 'Disabled release reports failure'),
    (0x8ca828, 0xb9017c01, 'Enabled release synchronously updates client mask'),
    (0x8e0fbc, 0x71001c1f, 'Dispatcher compares result 7'),
    (0x8e0fc0, 0x54000300, 'Result 7 enters original retry path'),
]


def main():
    stock = ROOT / 'analysis/firmware/extracted/P1Linux_6.03.21.bin'
    data = stock.read_bytes()
    assert hashlib.sha256(data).hexdigest() == SHA
    assert data[:6] == b'\x7fELF\x02\x01'
    assert struct.unpack_from('<H', data, 18)[0] == 183
    phoff = struct.unpack_from('<Q', data, 32)[0]
    size, count = struct.unpack_from('<HH', data, 54)
    assert size == 56
    loads = [struct.unpack_from('<IIQQQQQQ', data, phoff + i * size)
             for i in range(count)]
    records = []
    for va, word, reason in CHECKS:
        offsets = [p[2] + va - p[3] for p in loads
                   if p[0] == 1 and p[3] <= va and va + 4 <= p[3] + p[5]]
        assert len(offsets) == 1, hex(va)
        offset = offsets[0]
        assert struct.unpack_from('<I', data, offset)[0] == word, hex(va)
        records.append({'address': hex(va), 'instruction': hex(word),
                        'file_offset': offset, 'purpose': reason})
    out = {'schema': 'iq4_perspective_portrait_failure_static_v1',
           'level': 'static', 'stock_sha256': SHA, 'checks': records,
           'camera_accessed': False, 'target_executed': False,
           'conclusion': 'An encoder-stage refusal returns native 7 after '
                         'consumer cleanup; this is distinct from a pre-RGB '
                         'render-buffer-busy retry. A disabled card consumer '
                         'cannot be force-retired by the extension.'}
    path = Path(__file__).with_name('NATIVE_FAILURE_EVIDENCE.json')
    path.write_text(json.dumps(out, indent=2) + '\n')
    print(f'PASS {len(records)} exact original instructions; no device access')


if __name__ == '__main__':
    main()
