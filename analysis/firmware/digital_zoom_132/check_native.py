#!/usr/bin/env python3
"""Execute stock LV coordinate mapping/ROI selection with explicit host ports."""
from pathlib import Path
import hashlib
import json
import struct
from unicorn import Uc, UC_ARCH_ARM64, UC_MODE_ARM, UC_HOOK_CODE
from unicorn.arm64_const import (UC_ARM64_REG_PC, UC_ARM64_REG_SP,
    UC_ARM64_REG_X0, UC_ARM64_REG_X1, UC_ARM64_REG_X2, UC_ARM64_REG_X3,
    UC_ARM64_REG_X8, UC_ARM64_REG_X30)

ROOT = Path(__file__).resolve().parents[3]
SOURCE = ROOT / 'analysis/firmware/extracted/P1Linux_6.03.21.bin'
EXPECTED = '9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb'


def f32(x):
    return struct.unpack('<f', struct.pack('<f', x))[0]


def packed(x, y):
    return (x & 0xffffffff) | ((y & 0xffffffff) << 32)


def unpacked(x):
    return list(struct.unpack('<ii', struct.pack('<Q', x)))


def run(data, crop):
    u = Uc(UC_ARCH_ARM64, UC_MODE_ARM)
    phoff = struct.unpack_from('<Q', data, 32)[0]
    size, count = struct.unpack_from('<HH', data, 54)
    for i in range(count):
        p = struct.unpack_from('<IIQQQQQQ', data, phoff+i*size)
        if p[0] == 1:
            start = p[3] & ~4095
            end = (p[3]+p[6]+4095) & ~4095
            u.mem_map(start, end-start)
            u.mem_write(p[3], data[p[2]:p[2]+p[5]])
    u.mem_map(0x10000000, 0x100000)
    u.mem_map(0x20000000, 0x1000)
    u.mem_map(0x30000000, 0x10000)
    lv, access, config, table = 0x10000000, 0x10010000, 0x10020000, 0x10030000
    sentinel = 0x20000000
    def put(at, fmt, *values):
        u.mem_write(at, struct.pack(fmt, *values))
    put(lv, '<Q', table)
    put(table+0xb8, '<Q', 0x4ab9d8)
    put(lv+0x108, '<Q', access)
    put(lv+0x100, '<I', 0)
    put(lv+0x104, '<B', 1)
    put(lv+0xd69, '<B', 1)
    put(config+4, '<II', 14204, 10652)
    put(config+0x10, '<Qiiii', 0xb73b98, 0, 0, 14204, 10652)
    put(config+0x58, '<II', 640, 480)
    x, y, w, h = crop
    scale = max(f32(w/800), f32(h/480))
    full = [int(f32(14204/scale)), int(f32(10652/scale))]
    # The stock forward mapper adds this integer center only for a small image.
    native_center = [(800-full[0])//2 if full[0]<800 else 0,
                     (480-full[1])//2 if full[1]<480 else 0]
    def rounded(v):
        return int(v+(-0.5 if v<0 else 0.5))
    offset = [rounded(f32(f32((800-f32(w/scale))*0.5)-f32(x/scale))-native_center[0]),
              rounded(f32(f32((480-f32(h/scale))*0.5)-f32(y/scale))-native_center[1])]
    put(lv+0x190, '<ff', scale, 22.)
    requests = []
    def ret(value=None):
        if value is not None:
            u.reg_write(UC_ARM64_REG_X0, value)
        u.reg_write(UC_ARM64_REG_PC, u.reg_read(UC_ARM64_REG_X30))
    def hook(_u, pc, _size, _context):
        if pc == 0x4ab9d8:
            put(u.reg_read(UC_ARM64_REG_X8), '<Qiiii', 0xb73b98, 0, 0, 800, 480)
            ret()
        elif pc == 0x6b614c:
            ret(config)
        elif pc in (0x4c4a54, 0x4c4ab4):
            ret(packed(*offset))
        elif pc in (0x457ca4, 0x74649c):
            ret()
        elif pc == 0x6b639c:
            rectangle = list(struct.unpack('<Qiiii', u.mem_read(u.reg_read(UC_ARM64_REG_X2), 24)))[1:]
            requests.append({'roi': rectangle, 'requested_width': u.reg_read(UC_ARM64_REG_X3)})
            ret(1)
        elif pc == 0x6b6698:
            ret(1)
    u.hook_add(UC_HOOK_CODE, hook)
    def call(pc, point, extra=0):
        u.reg_write(UC_ARM64_REG_X0, lv)
        u.reg_write(UC_ARM64_REG_X1, packed(*point))
        u.reg_write(UC_ARM64_REG_X2, extra)
        u.reg_write(UC_ARM64_REG_X3, 1)
        u.reg_write(UC_ARM64_REG_X30, sentinel)
        u.reg_write(UC_ARM64_REG_SP, 0x3000ff00)
        u.emu_start(pc, sentinel, count=10000)
        assert u.reg_read(UC_ARM64_REG_PC) == sentinel
        return unpacked(u.reg_read(UC_ARM64_REG_X0))
    top = call(0x51f50c, (x,y))
    bottom = call(0x51f50c, (x+w,y+h))
    center = call(0x51f338, (400,240), packed(*offset))
    assert abs(top[0]+bottom[0]-800)<=3 and abs(top[1]+bottom[1]-480)<=3
    assert abs((bottom[0]-top[0])-w/scale)<=2 and abs((bottom[1]-top[1])-h/scale)<=2
    assert abs(center[0]-7102)<=2*scale and abs(center[1]-5326)<=2*scale
    call(0x51e3d4, offset)
    for request in requests:
        rx,ry,rw,rh = request['roi']
        assert rx>=0 and ry>=0 and rw>0 and rh>0 and rx+rw<=14204 and ry+rh<=10652
    return {'crop': crop, 'native_scale': scale, 'pan': offset,
            'screen_top_left': top, 'screen_bottom_right': bottom,
            'screen_center_back_to_sensor': center, 'native_requests': requests}


def main():
    data = SOURCE.read_bytes()
    assert hashlib.sha256(data).hexdigest() == EXPECTED
    result = {'level': 'selected stock ARM64 instructions executed on host',
        'camera_accessed': False, 'hardware_acceptance': False,
        'stock_sha256': EXPECTED,
        'cases': [run(data,c) for c in ([1278,946,11648,8760],
                                     [2316,2132,9572,6388], [3978,3250,6248,4152])],
        'mocked_ports': 'native view bounds, config lookup, current pan, rectangle destruction, logging, actual SetConfig/Resume hardware calls'}
    Path(__file__).with_name('NATIVE_MAPPING.json').write_text(json.dumps(result,indent=2)+'\n')
    print(json.dumps(result,indent=2))


if __name__ == '__main__':
    main()
