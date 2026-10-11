"""Execute native pitch/roll snapshot instructions and metadata-copy arguments.

Optional Unicorn check. Input is a built User ELF. OS, sensor, metadata-wrapper
return value and libc memcpy are explicit host boundaries; this is not a camera
test or proof of the physical tilt sensor's sign/calibration.
"""
import argparse
import hashlib
import json
import struct
from pathlib import Path
from unicorn import Uc, UC_ARCH_ARM64, UC_MODE_ARM, UC_HOOK_CODE
from unicorn.arm64_const import (UC_ARM64_REG_X0, UC_ARM64_REG_X1,
    UC_ARM64_REG_X2, UC_ARM64_REG_X19, UC_ARM64_REG_X20,
    UC_ARM64_REG_SP, UC_ARM64_REG_LR, UC_ARM64_REG_PC, UC_ARM64_REG_CPACR_EL1)

ROOT = Path(__file__).resolve().parents[3]
ap = argparse.ArgumentParser(description=__doc__)
ap.add_argument('--user', type=Path, required=True)
ap.add_argument('--out', type=Path, required=True)
a = ap.parse_args()
data = a.user.read_bytes()
u = Uc(UC_ARCH_ARM64, UC_MODE_ARM)
off = struct.unpack_from('<Q', data, 32)[0]
size, count = struct.unpack_from('<HH', data, 54)
for i in range(count):
    p = struct.unpack_from('<IIQQQQQQ', data, off + i * size)
    if p[0] == 1:
        start, end = p[3] & ~4095, (p[3] + p[6] + 4095) & ~4095
        u.mem_map(start, end-start)
        u.mem_write(p[3], data[p[2]:p[2]+p[5]])
u.mem_map(0x10000000, 0x20000)
cm, group, meta, payload = 0x10000000, 0x10010000, 0x10011000, 0x10012000
u.mem_write(cm+0x8100, struct.pack('<Q', group))
u.mem_write(meta+0x40, struct.pack('<Q', payload))
u.reg_write(UC_ARM64_REG_CPACR_EL1, 3 << 20)
u.reg_write(UC_ARM64_REG_SP, 0x1001f000)
copies = []

def copy_boundary(uc, pc, size, ctx):
    if pc != 0x40a530:
        return
    dest, source, length = (uc.reg_read(r) for r in
        (UC_ARM64_REG_X0, UC_ARM64_REG_X1, UC_ARM64_REG_X2))
    assert (dest, source, length) == (payload, cm+0x2278, 0x24e8)
    uc.mem_write(dest, bytes(uc.mem_read(source, length)))
    copies.append(length)
    uc.reg_write(UC_ARM64_REG_PC, uc.reg_read(UC_ARM64_REG_LR))

u.hook_add(UC_HOOK_CODE, copy_boundary)
tests = []
for roll, pitch in ((-25., 12.5), (31., -7.25), (16., 0.)):
    u.mem_write(group+0x1a8, struct.pack('<ff', roll, pitch))
    u.reg_write(UC_ARM64_REG_X19, cm)
    u.reg_write(UC_ARM64_REG_X20, cm+0x8000)
    u.reg_write(UC_ARM64_REG_X2, cm)
    u.emu_start(0x795a9c, 0x795ac0, count=100)
    assert struct.unpack('<ff', u.mem_read(cm+0x2294, 8)) == (pitch, roll)
    # Live pose changes before later JPEG processing. The native snapshot stays.
    u.mem_write(group+0x1a8, struct.pack('<ff', 90., -80.))
    u.reg_write(UC_ARM64_REG_X19, cm)
    u.reg_write(UC_ARM64_REG_X0, meta)  # 8c2750 wrapper return boundary
    u.emu_start(0x79ce68, 0x79ce7c, count=100)
    assert struct.unpack('<ff', u.mem_read(payload+0x1c, 8)) == (pitch, roll)
    tests.append(dict(roll=roll, pitch=pitch, metadata_pitch=pitch,
        later_live_pose_ignored=True))
result = dict(level='AArch64 instruction emulation', camera_accessed=False,
    hardware_acceptance=False, user_sha256=hashlib.sha256(data).hexdigest(),
    executed_native_windows=['0x795a9c..0x795abc', '0x79ce68..0x79ce78', '0x710bb0 memcpy wrapper'],
    mocked_boundaries=['orientation sensor values', '8c2750 return', 'libc memcpy'],
    tests=tests, copy_lengths=copies, all_passed=True)
a.out.parent.mkdir(parents=True, exist_ok=True)
a.out.write_text(json.dumps(result, indent=2)+'\n')
print('PASS native pitch/roll lane swap, per-photo metadata copy and independence from later live pose')
