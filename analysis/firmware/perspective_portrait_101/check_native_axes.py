#!/usr/bin/env python3
"""Finite, read-only native orientation audit; no camera/SDK access.

Runs only original angle calculation, nearest-rotation selection, capture
snapshot and metadata-copy instructions. Physical sensor calibration and
libm calls are explicit host boundaries. Does not render a device JPEG.
"""
from pathlib import Path
import argparse, hashlib, json, math, struct, subprocess, tempfile
from capstone import Cs, CS_ARCH_ARM64, CS_MODE_LITTLE_ENDIAN
from unicorn import Uc, UC_ARCH_ARM64, UC_MODE_ARM, UC_HOOK_CODE
from unicorn.arm64_const import *
ROOT=Path(__file__).resolve().parents[3]
SHA='9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb'
DEFAULT=ROOT/'analysis/firmware/extracted/P1Linux_6.03.21.bin'
WINDOWS={
 'native_gravity_angles':(0x4a7f5c,0x4a8028),
 'angle_pair_publication':(0x4a8114,0x4a8150),
 'nearest_rotation_selection':(0x4a8150,0x4a8290),
 'rotation_degrees_mapping':(0x4a831c,0x4a83a4),
 'pair_actual_storage':(0x4a8b20,0x4a8b30),
 'capture_pose_snapshot':(0x795a9c,0x795ac0),
 'metadata_copy':(0x79ce60,0x79ce7c),
 'rotation_request':(0x48c880,0x48c898),
 'request_to_render_angle':(0x7b7b38,0x7b7b48),
 'pixel_transform_setup':(0x964050,0x964094),
 'pixel_transform_call':(0x964174,0x964190),
 'rotated_rgb_encoder_args':(0x8e1b40,0x8e1b7c),
}
EXPECTED={
 0x4a7fa8:('bl','#0x40b050'), # atan2(Ax,-Ay)
 0x4a7fec:('bl','#0x40a940'), # sqrt(Ax^2+Ay^2)
 0x4a7ffc:('bl','#0x40b050'), # atan2(-Az, hypot(Ax,Ay))
 0x4a8120:('ldr','d0, [sp, #0x70]'),
 0x4a8128:('ldr','d0, [sp, #0x68]'),
 0x4a813c:('bl','#0x4a89a8'),
 0x4a814c:('bl','#0x4a8aa8'),
 0x4a8b28:('str','x1, [x0, #0xc0]'),
 0x4a826c:('b.pl','#0x4a8280'), # equal-distance tie keeps earlier index
 0x4a835c:('mov','w0, #0x5a'),
 0x4a8368:('mov','w0, #0xb4'),
 0x4a8374:('mov','w0, #0x10e'),
 0x48c88c:('ldr','w0, [x0, #0x70]'),
 0x48c890:('scvtf','s0, w0'),
 0x7b7b38:('ldr','w0, [sp, #0x424]'),
 0x7b7b3c:('str','w0, [sp, #0x144]'),
 0x964058:('add','x1, x19, #4'),
 0x964060:('bl','#0x9846c0'),
 0x96418c:('bl','#0x982600'),
 0x8e1b78:('bl','#0x8e1d70'),
 0x795ab4:('ldr','d0, [x1, #0x1a8]'),
 0x795ab8:('rev64','v0.2s, v0.2s'),
 0x79ce78:('bl','#0x710bb0'),
}

def main():
 ap=argparse.ArgumentParser(description=__doc__);ap.add_argument('--stock',type=Path,default=DEFAULT);ap.add_argument('--output',type=Path);a=ap.parse_args()
 b=a.stock.read_bytes();assert len(b)==11874544 and hashlib.sha256(b).hexdigest()==SHA
 off=struct.unpack_from('<Q',b,32)[0];size,count=struct.unpack_from('<HH',b,54)
 ph=[struct.unpack_from('<IIQQQQQQ',b,off+i*size)for i in range(count)]
 def span(va,n):
  for p in ph:
   if p[0]==1 and p[3]<=va and va+n<=p[3]+p[5]:
    start=p[2]+va-p[3];return b[start:start+n]
  raise ValueError(hex(va))
 md=Cs(CS_ARCH_ARM64,CS_MODE_LITTLE_ENDIAN);instructions={}
 windows=[]
 for label,(first,last)in WINDOWS.items():
  raw=span(first,last-first);ins=list(md.disasm(raw,first));assert len(ins)*4==len(raw)
  instructions.update({i.address:(i.mnemonic,i.op_str)for i in ins})
  windows.append({'label':label,'address':hex(first),'bytes':len(raw),'sha256':hashlib.sha256(raw).hexdigest(),
                  'instructions':[f'{i.address:x}: {i.mnemonic} {i.op_str}'for i in ins]})
 for va,expected in EXPECTED.items():assert instructions.get(va)==expected,(hex(va),instructions.get(va),expected)
 rotations=struct.unpack('<4d',span(0xb83918,32));assert rotations==(0.,90.,180.,270.)
 u=Uc(UC_ARCH_ARM64,UC_MODE_ARM)
 for p in ph:
  if p[0]==1:
   begin=p[3]&~4095;end=(p[3]+p[6]+4095)&~4095
   u.mem_map(begin,end-begin);u.mem_write(p[3],b[p[2]:p[2]+p[5]])
 u.mem_map(0x10000000,0x40000);u.reg_write(UC_ARM64_REG_CPACR_EL1,3<<20)
 stack=0x10030000;cm=0x10000000;group=0x10010000;metadata=0x10012000;payload=0x10013000
 u.mem_write(cm+0x8100,struct.pack('<Q',group));u.mem_write(metadata+0x40,struct.pack('<Q',payload))
 def getd(reg):return struct.unpack('<d',struct.pack('<Q',u.reg_read(reg)))[0]
 def setd(reg,v):u.reg_write(reg,struct.unpack('<Q',struct.pack('<d',v))[0])
 def hook(uc,pc,n,_):
  if pc==0x40b050:setd(UC_ARM64_REG_D0,math.atan2(getd(UC_ARM64_REG_D0),getd(UC_ARM64_REG_D1)))
  elif pc==0x40a940:setd(UC_ARM64_REG_D0,math.sqrt(getd(UC_ARM64_REG_D0)))
  elif pc==0x40a530:
   dest=uc.reg_read(UC_ARM64_REG_X0);src=uc.reg_read(UC_ARM64_REG_X1);count=uc.reg_read(UC_ARM64_REG_X2)
   assert(dest,src,count)==(payload,cm+0x2278,0x24e8);uc.mem_write(dest,bytes(uc.mem_read(src,count)))
  else:return
  uc.reg_write(UC_ARM64_REG_PC,uc.reg_read(UC_ARM64_REG_LR))
 u.hook_add(UC_HOOK_CODE,hook)
 tests=[]
 for roll in(0.,90.,180.,-90.):
  for pitch in(-25.,0.,12.5):
   r=math.radians(roll);p=math.radians(pitch)
   axes=(math.cos(p)*math.sin(r),-math.cos(p)*math.cos(r),-math.sin(p))
   u.reg_write(UC_ARM64_REG_SP,stack);u.mem_write(stack+0x90,struct.pack('<3d',*axes))
   u.emu_start(0x4a7f5c,0x4a8028,count=200)
   native_roll=struct.unpack('<d',u.mem_read(stack+0x70,8))[0];native_pitch=struct.unpack('<d',u.mem_read(stack+0x68,8))[0]
   assert abs(native_roll-roll)<1e-10 and abs(native_pitch-pitch)<1e-10
   u.emu_start(0x4a8150,0x4a8290,count=400)
   closest=struct.unpack('<I',u.mem_read(stack+0x1bc,4))[0]
   u.emu_start(0x4a831c,0x4a83a4,count=50)
   degrees=struct.unpack('<I',u.mem_read(stack+0x1a4,4))[0];assert degrees==[0,90,180,270][closest]
   assert degrees==int(roll)%360
   u.mem_write(group+0x1a8,struct.pack('<ff',native_roll,native_pitch))
   u.reg_write(UC_ARM64_REG_X19,cm);u.reg_write(UC_ARM64_REG_X20,cm+0x8000);u.reg_write(UC_ARM64_REG_X2,cm)
   u.emu_start(0x795a9c,0x795ac0,count=50)
   captured=struct.unpack('<ff',u.mem_read(cm+0x2294,8));assert captured==(pitch,roll)
   u.reg_write(UC_ARM64_REG_X19,cm);u.reg_write(UC_ARM64_REG_X0,metadata)
   u.emu_start(0x79ce68,0x79ce7c,count=200)
   copied=struct.unpack('<ff',u.mem_read(payload+0x1c,8));assert copied==(pitch,roll)
   tests.append({'physical_camera_roll':roll,'synthetic_optical_tilt':pitch,'native_group_roll':native_roll,
                 'native_group_pitch':native_pitch,'native_photo_rotation':degrees,'payload_pitch':copied[0],'payload_roll':copied[1]})
 tie_tests=[]
 for requested in(45.,135.,-45.,-135.,44.9999,45.0001,134.9999,135.0001,-44.9999,-45.0001,-134.9999,-135.0001):
  observed=struct.unpack('<f',struct.pack('<f',requested))[0]
  u.reg_write(UC_ARM64_REG_SP,stack);u.mem_write(stack+0x70,struct.pack('<d',observed))
  u.emu_start(0x4a8150,0x4a8290,count=400)
  u.emu_start(0x4a831c,0x4a83a4,count=50)
  degrees=struct.unpack('<I',u.mem_read(stack+0x1a4,4))[0]
  tie_tests.append({'observable_roll':observed,'native_photo_rotation':degrees})
 # Execute the actual production helper in an ordinary host C process; no
 # guessed reimplementation is used to establish equal-distance tie policy.
 header=ROOT/'tools/firmware/perspective_90/orientation.h'
 fixture='''#include <stdio.h>\n#include <stdlib.h>\n#include "'''+str(header)+'''"\nint main(int n,char **v){for(int i=1;i<n;++i){int32_t angle=-1;if(!pc90_pose_rotation_101(strtof(v[i],0),&angle))return 2;printf("%d\\n",angle);}return 0;}\n'''
 with tempfile.TemporaryDirectory(prefix='iq4-pc-native-axis-')as tmp:
  source=Path(tmp)/'pose.c';exe=Path(tmp)/'pose';source.write_text(fixture)
  subprocess.run(['clang','-std=c11','-O2','-Wall','-Wextra','-Werror',str(source),'-o',str(exe)],check=True,capture_output=True,text=True)
  values=subprocess.run([str(exe)]+[str(x['observable_roll'])for x in tie_tests],check=True,capture_output=True,text=True).stdout.split()
 for case,text in zip(tie_tests,values,strict=True):
  case['production_photo_rotation']=int(text);assert case['native_photo_rotation']==int(text)
 render=(ROOT/'tools/firmware/jpeg_8k_80/render.cpp').read_text()
 for text in('if(job.orientation==90){dx=job.oh-1-y;dy=x;}',
              'else if(job.orientation==270){dx=y;dy=job.ow-1-x;}',
              'job.output.width=job.oh;job.output.height=job.ow;job.output.stride=job.oh*3;'):
  assert text in render
 result={'verification_level':'static original instructions and finite AArch64 emulation','camera_accessed':False,'hardware_acceptance':False,
  'stock_sha256':SHA,'instruction_checks':len(EXPECTED),'native_rotation_table':rotations,'tests':tests,'ties_and_near_boundaries':tie_tests,'windows':windows,
  'boundaries':['synthetic post-calibration gravity vector','Python libm atan2 and sqrt','libc memcpy'],
  'findings':{
   'pitch':'atan2(-Az, sqrt(Ax^2+Ay^2)); optical-axis elevation, invariant under camera roll',
   'roll':'atan2(Ax,-Ay); positive roll +90 selects native rotation 90; negative roll -90 selects270',
   'capture':'original payload+1c freezes native pitch; payload+20 freezes native roll; no axis remap on capture',
   'jpeg_pixels':'stock 4K native consumer passes angle into RGB transform before packed RGB encoder; private24MP copy rotates pixels90CW/270CCW and swapsoutputwidthheight',
   'portrait_geometry':'upright RGB keeps original native pitch sign; quarter-turns swap53.4mm/40.0mm; do not use +/-90deg roll as pitch',
   'raw':'no raw pixel processing, source bytes, calibration, black reference or camera state modified'},
  'source_checks':[{'path':'tools/firmware/jpeg_8k_80/render.cpp','sha256':hashlib.sha256(render.encode()).hexdigest()}],
  'limitations':['physical sensor/calibration sign uses unchanged proven landscape convention; no physical portrait picture was inspected','no device JPEG rendering or threading/lifecycle emulation','LV display direction must be independently mapped into sensor coordinates; do not double rotate RGB'],
  'all_passed':True}
 if a.output:a.output.parent.mkdir(parents=True,exist_ok=True);a.output.write_text(json.dumps(result,indent=2)+'\n')
 print(f'PASS {len(EXPECTED)} exact instructions, {len(tests)} native gravity/rotation/capture cases, {len(tie_tests)} production/native boundary comparisons')
if __name__=='__main__':main()
