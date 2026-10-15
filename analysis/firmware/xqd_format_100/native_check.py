#!/usr/bin/env python3
"""Audit exact stock format chain. Native CPU emulation stubs every I/O boundary."""
import hashlib,json,struct
from pathlib import Path
import capstone,unicorn
from unicorn import arm64_const as R
ROOT=Path(__file__).resolve().parents[3]
STOCK=ROOT/'analysis/firmware/extracted/P1Linux_6.03.21.bin'
SHA='9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb'
b=STOCK.read_bytes()
assert hashlib.sha256(b).hexdigest()==SHA
read=lambda a,n:b[a-0x400000:a-0x400000+n]
md=capstone.Cs(capstone.CS_ARCH_ARM64,capstone.CS_MODE_ARM)
checks={0x46bb1c:('bl','#0x900e18'),0x901f68:('bl','#0x900e18'),
0x524a70:('ldr','x0, [x0, #0x238]'),0x524a74:('add','x0, x0, #0x7d8'),
0x524a7c:('bl','#0x4149b0'),0x524acc:('add','x0, x0, #0x8b0'),
0x900e2c:('bl','#0x901938'),0x900e4c:('bl','#0x9015ec'),
0x900e8c:('mov','w0, #2'),0x901fa8:('mov','w0, #0xd6'),
0x901fc0:('mov','w0, #0xd3'),0x901118:('bl','#0x778434')}
for pc,want in checks.items():
 a=next(md.disasm(read(pc,4),pc));assert (a.mnemonic,a.op_str)==want,(hex(pc),a.mnemonic,a.op_str)
windows={'format':(0x900e18,0x90129c),'xqd_dispatch':(0x901ecc,0x902060),
'base_dispatch':(0x46ba84,0x46bc14),'ui_trigger':(0x524a30,0x524aa4),
'ui_completion':(0x524aa4,0x524b70),'unmount':(0x9015ec,0x9016c4),
'xqd_menu_ctor':(0x4f052c,0x4f05c4),'power_disable':(0x8ca9f8,0x8caa50),
'power_readiness_set':(0x8cb66c,0x8cb6f0),'xqd_initial_unavailable':(0x901db0,0x901dd0)}

def emulate(mounted=1,unmount=1,path=1,size=2000000,mkfs=0,partition=0,mount=1,kind=1):
 u=unicorn.Uc(unicorn.UC_ARCH_ARM64,unicorn.UC_MODE_ARM)
 for va,n in [(0x900000,0x3000),(0xdc3000,0x2000),(0x400000,0x10000),(0x746000,0x1000),(0x778000,0x1000),(0x710000,0x1000),(0x412000,0x1000),(0x1000000,0x1000),(0x2000000,0x1000),(0x3000000,0x10000)]:u.mem_map(va,n)
 u.mem_write(0x900e18,read(0x900e18,0x90129c-0x900e18));u.mem_write(0xdc3000,read(0xdc3000,0x2000))
 obj=0x2000000;vt=obj+0x600;block=obj+0x800
 u.mem_write(obj,struct.pack('<Q',vt));u.mem_write(vt+0x40,struct.pack('<Q',0x1000800))
 u.mem_write(obj+0x309,bytes([1]));u.mem_write(obj+0x30a,b'/mnt/xqd\0');u.mem_write(obj+0x1b8,struct.pack('<Q',obj+0x900));u.mem_write(block,b'/dev/sda\0')
 u.reg_write(R.UC_ARM64_REG_SP,0x300f000);u.reg_write(R.UC_ARM64_REG_X0,obj);u.reg_write(R.UC_ARM64_REG_LR,0x1000000)
 calls=[]
 def callback(uc,pc,n,arg):
  if 0x900e18<=pc<0x90129c:return
  if pc==0x1000000:return
  x0=uc.reg_read(R.UC_ARM64_REG_X0);x1=uc.reg_read(R.UC_ARM64_REG_X1)
  value=0;label=None
  if pc==0x901938:value=mounted;label='check-mounted'
  elif pc==0x9015ec:value=unmount;label='unmount'
  elif pc==0x1000800:uc.mem_write(x1,struct.pack('<I',kind));value=block if path else 0;label='block-device-path'
  elif pc==0x901448:value=size;label='block-device-size'
  elif pc==0x409f30:uc.mem_write(x0,b'/dev/sda\0')
  elif pc==0x778434:
   txt=bytes(uc.mem_read(x1,200)).split(b'\0')[0].decode();label=txt
   value=mkfs if txt.startswith('mkfs.') else partition if 'fdisk' in txt else 0
  elif pc==0x9008b4:value=mount;label='remount'
  elif pc in (0x40c064,0x74654c,0x74649c,0x710a38,0x4120b4):pass
  else:raise RuntimeError('Unstubbed native call '+hex(pc))
  if label:calls.append(label)
  uc.reg_write(R.UC_ARM64_REG_X0,value);uc.reg_write(R.UC_ARM64_REG_PC,uc.reg_read(R.UC_ARM64_REG_LR))
 u.hook_add(unicorn.UC_HOOK_CODE,callback);u.emu_start(0x900e18,0x1000000,count=10000)
 assert u.reg_read(R.UC_ARM64_REG_PC)==0x1000000
 return {'result':u.reg_read(R.UC_ARM64_REG_W0),'calls':calls}
scenarios={'busy_unmount':emulate(unmount=0),'missing_path':emulate(path=0),
'unknown_size':emulate(size=0),'mkfs_failure':emulate(mkfs=1),
'remount_failure':emulate(mount=0),'success_xqd':emulate(),'success_nvme':emulate(kind=3)}
assert {k:v['result'] for k,v in scenarios.items()}=={'busy_unmount':2,'missing_path':6,'unknown_size':6,'mkfs_failure':5,'remount_failure':3,'success_xqd':1,'success_nvme':1}
assert scenarios['busy_unmount']['calls']==['check-mounted','unmount']
print(json.dumps({'evidence':'static and isolated native CPU emulation; no real card I/O',
'input':{'name':STOCK.name,'sha256':SHA},
'windows':{k:{'start':hex(a),'end':hex(z),'sha256':hashlib.sha256(read(a,z-a)).hexdigest()} for k,(a,z) in windows.items()},
'pins':{hex(k):read(k,4).hex() for k in checks},'scenarios':scenarios},ensure_ascii=False,indent=2))
