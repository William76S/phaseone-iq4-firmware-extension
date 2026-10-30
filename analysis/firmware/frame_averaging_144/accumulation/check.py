#!/usr/bin/env python3
"""Read-only, exact-original evidence for IQ4 native PL frame averaging.

No camera access and no firmware patches. --write writes only this directory's
EVIDENCE.json. This validates software requests, not FPGA internal arithmetic.
"""
from pathlib import Path
import argparse
import hashlib
import json
import struct

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[3]
SOURCE = ROOT / 'analysis/firmware/extracted/P1Linux_6.03.21.bin'
SHA = '9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb'


def evidence():
    data = SOURCE.read_bytes()
    assert hashlib.sha256(data).hexdigest() == SHA
    phoff = struct.unpack_from('<Q', data, 32)[0]
    size, count = struct.unpack_from('<HH', data, 54)
    loads = [p for i in range(count) if (p := struct.unpack_from(
        '<IIQQQQQQ', data, phoff + i * size))[0] == 1]

    def span(va, length):
        for p in loads:
            if p[3] <= va and va + length <= p[3] + p[5]:
                off = p[2] + va - p[3]
                return data[off:off + length]
        raise ValueError(hex(va))

    def text(va):
        return span(va, 200).split(b'\0')[0].decode()

    def word(va):
        return struct.unpack('<I', span(va, 4))[0]

    def branch(va, target):
        w = word(va)
        assert w >> 26 == 0x25
        offset = w & 0x3ffffff
        if offset & 0x2000000:
            offset -= 0x4000000
        assert va + offset * 4 == target

    fields = [
        (0xf5d998, 0x188, 5, 0x1000, 'PL_INT_MASK_FRAME_AVERAGING'),
        (0xf5db58, 0x167, 6, 0x1000, 'PL_INT_FRAME_AVERAGING'),
        (0xf5e858, 0x93, 54, 1, 'DMA_FRAME_AVERAGING_WR_CTRL_EN'),
        (0xf5f818, 0x89, 112, 1, 'DMA_FRAME_AVERAGING_RD_CTRL_EN'),
        (0xf5edb8, 0xce, 77, 0xffff, 'FRAME_AVERAGING_CTRL_NUM_OF_FRAMES'),
        (0xf5edd8, 0xd1, 77, 0x10000, 'FRAME_AVERAGING_CTRL_OFFSET'),
        (0xf5edf8, 0xcf, 77, 0x20000, 'FRAME_AVERAGING_CTRL_REQUEST_STOP'),
        (0xf5ee18, 0xd0, 77, 0xff000000, 'FRAME_AVERAGING_CTRL_SKIP_FRAMES'),
        (0xf5ee38, 0xd2, 78, 0x3ffffff, 'FRAME_AVERAGING_MULT_CONST_VALUE'),
        (0xf5ee58, 0xd4, 79, 0xffff, 'FRAME_AVERAGING_STATUS_ACC_FRAMES'),
        (0xf5ee78, 0xd3, 79, 0x10000, 'FRAME_AVERAGING_STATUS_ACC_FRAMES_OVERFLOW'),
        (0xf5eb58, 0x5a, 67, 0xf, 'DIGITAL_GAIN_MULT'),
        (0xf5eb78, 0x5b, 67, 0xffff0000, 'DIGITAL_GAIN_BLACK_MULT'),
        (0xf5e9b8, 0x139, 60, 7, 'IMG_PROC_CTRL_IMAGE_IN_MUX'),
        (0xf5e9d8, 0x13b, 60, 0x38, 'IMG_PROC_CTRL_BLACK_IN_MUX'),
        (0xf5e9f8, 0x13a, 60, 0xc0, 'IMG_PROC_CTRL_CAL_OUT_MUX'),
        (0xf5ea18, 0x138, 60, 0x700, 'IMG_PROC_CTRL_COMP_MODE'),
    ]
    out = []
    for va, ident, register, mask, name in fields:
        row = struct.unpack('<IIIIIIQ', span(va, 32))
        assert row[0] == ident and row[1] == register and row[4] == mask
        assert text(row[6]) == name
        out.append(dict(descriptor=hex(va), field_id=hex(ident),
                        register_index=register, mask=hex(mask), name=name))
    assert text(0xc44d10) == '../../Src/Fpga/PlFunctions.cpp'
    assert text(0xd74178) == 'Do Frame Averaging Capture: frames=%d, mode=%d, capturemode=%d\n'
    assert text(0xc45298) == 'Frame Averaging Read buffer is not circular\n'
    assert text(0xc452c8) == 'Frame Averaging Write buffer is not circular\n'
    assert text(0xd74368) == 'Divisor: %f\n'
    branch(0x79c52c, 0x79b2d8)
    branch(0x79b458, 0x781898)
    branch(0x79b488, 0x781898)
    branch(0x79b8fc, 0x77cee0)
    branch(0x79b90c, 0x77cee0)
    branch(0x79bba4, 0x77d350)
    assert word(0x79b8f8) == 0x528019c1  # mov w1, #ce
    assert word(0x79b904) == 0x52801a41  # mov w1, #d2
    assert word(0x79bba0) == 0x52801a81  # mov w1, #d4
    # The coefficient uses 67108863.0 (2^26-1), then +1 and truncation.
    assert word(0x79bf5c) == 0xb26553e0
    assert word(0x79bf60) == 0xf2e831e0
    assert struct.unpack('<d', struct.pack('<Q', 0x418ffffff8000000))[0] == 67108863
    assert word(0x79bf68) == 0x1e601840  # fdiv d0,d2,d0
    assert word(0x79bf6c) == 0x1f410800  # fmadd d0,d0,d1,d2
    assert word(0x79bf70) == 0x1e790016  # fcvtzu w22,d0
    assert word(0x79bbac) == 0x52a99001  # float 2^26
    assert word(0x79bbc0) == 0x1e201820  # fdiv s0,s1,s0

    windows = {
        'native_plan_to_frame_average': (0x79c4d4, 0x79c530),
        'circular_read_write_buffer_binding': (0x79b3c8, 0x79b4b0),
        'native_mode_selection': (0x79b6e0, 0x79b708),
        'average_normalization_coefficient': (0x79bf44, 0x79bf8c),
        'integration_slice_mode': (0x79b838, 0x79b88c),
        'PL_frame_count_and_coefficient_write': (0x79b8c0, 0x79b910),
        'actual_frame_count_and_divisor': (0x79bb9c, 0x79bc58),
        'partial_stop_recompute': (0x79c060, 0x79c10c),
        'special_factor_four_path': (0x79c2dc, 0x79c360),
        'DMA_channel_dispatch': (0x781898, 0x781cd8),
        'hardware_image_calibration_mux': (0x7858e8, 0x785bd8),
    }
    return dict(schema=1, status='static-only', original=str(SOURCE.relative_to(ROOT)),
                original_sha256=SHA, fields=out,
                coefficient=dict(scale=67108864, ordinary_average='min(2^26-1, floor((2^26-1)/N + 1))',
                                 special_path='gain factor 4 with coupled DIGITAL_GAIN_MULT and DIGITAL_GAIN_BLACK_MULT',
                                 returned_divisor='float(2^26) / float(coefficient)',
                                 not_proven='internal accumulator width, exact FPGA rounding, raw output bit depth'),
                windows=[dict(name=k, start=hex(a), end=hex(b),
                              sha256=hashlib.sha256(span(a,b-a)).hexdigest())
                         for k,(a,b) in windows.items()])


if __name__ == '__main__':
    p=argparse.ArgumentParser(); p.add_argument('--write', action='store_true'); a=p.parse_args()
    result=evidence()
    formatted=json.dumps(result, ensure_ascii=False, indent=2)+'\n'
    if a.write:
        (HERE/'EVIDENCE.json').write_text(formatted)
    else:
        assert (HERE/'EVIDENCE.json').read_text() == formatted
    print('IQ4 original PL frame averaging evidence: PASS (static only)')
