#!/usr/bin/env python3
"""Offline XF AF inventory and bounded instruction audit; never connects to a camera."""
from pathlib import Path
import argparse,hashlib,io,json,re,struct,zipfile
ROOT=Path(__file__).resolve().parents[3]
FWP_SHA='3dfb12c9417d60a0838a5abbfe3adccba2f242a79bab5f9ffa312be097571252'
CPU_SHA='4c59fb48427f58cc0af758801f02a80c8082698301cd3276db0fe6a75ce652f6'
def sha(b):return hashlib.sha256(b).hexdigest()
def decode(s):
 out=bytearray();pos=0;flags=0;ring=0xfee
 while pos<len(s):
  flags>>=1
  if not flags&0x100:flags=s[pos]|0xff00;pos+=1
  a=s[pos];pos+=1
  if flags&1:out.append(a);ring=(ring+1)&4095
  else:
   assert pos<len(s)
   b=s[pos];pos+=1;index=a|((b&240)<<4);n=(b&15)+3
   src=len(out)+index-ring-(4096 if ring<=index else 0)
   for k in range(n):out.append(out[src+k] if 0<=src+k<len(out) else 0)
   ring=(ring+n)&4095
  assert len(out)<=4*1024*1024
 return bytes(out)
def original_decode(d,s):
 from unicorn import Uc,UC_ARCH_ARM,UC_MODE_THUMB
 from unicorn.arm_const import UC_ARM_REG_R0,UC_ARM_REG_R1,UC_ARM_REG_R2,UC_ARM_REG_SP,UC_ARM_REG_LR,UC_ARM_REG_PC
 u=Uc(UC_ARCH_ARM,UC_MODE_THUMB)
 for addr,size in [(0x08000000,0x2000),(0x10000000,0x200000),(0x20000000,0x400000),(0x30000000,0x10000),(0x40000000,0x1000)]:u.mem_map(addr,size)
 u.mem_write(0x08000000,d[0x410:0x119c]);u.mem_write(0x10000000,s)
 for reg,val in [(UC_ARM_REG_R0,0x20000000),(UC_ARM_REG_R1,0x10000000),(UC_ARM_REG_R2,len(s)),(UC_ARM_REG_SP,0x3000ff00),(UC_ARM_REG_LR,0x40000001)]:u.reg_write(reg,val)
 u.emu_start(0x08000c1d,0x40000000,count=100000000)
 assert u.reg_read(UC_ARM_REG_PC)==0x40000000
 n=u.reg_read(UC_ARM_REG_R0);assert n<=0x400000
 return bytes(u.mem_read(0x20000000,n))
def main():
 p=argparse.ArgumentParser();p.add_argument('--fwp',type=Path,default=ROOT/'analysis/firmware/vendor_downloads/stock_fwp_01/XFSystem8.02.0.fwp');p.add_argument('--output',type=Path,default=ROOT/'analysis/firmware/xf_focus_152/EVIDENCE.json');p.add_argument('--verify-native',action='store_true');args=p.parse_args()
 raw=args.fwp.read_bytes();assert sha(raw)==FWP_SHA
 z=zipfile.ZipFile(io.BytesIO(raw));assert z.testzip() is None
 pkg=z.read('FW5.00.5.FWR');zf=zipfile.ZipFile(io.BytesIO(pkg));assert zf.testzip() is None
 d=zf.read('CpuBoard.bin');assert sha(d)==CPU_SHA
 components=[dict(name=n,bytes=len(zf.read(n)),sha256=sha(zf.read(n))) for n in zf.namelist()]
 image=bytearray(0x200000);image[:0xd8c]=d[0x410:0x119c];image[0xd8c:0xd90]=d[0x119c:0x11a0];segments=[]
 for off in range(0x11f4,0x1260,12):
  dest,src,n=struct.unpack_from('<III',d,off);assert src+n<=len(d);out=decode(d[src:src+n]);verified=False
  if n and args.verify_native:assert original_decode(d,d[src:src+n])==out;verified=True
  segments.append(dict(table_offset=hex(off),destination=hex(dest),compressed_bytes=n,decoded_bytes=len(out),sha256=sha(out),original_decompressor_matches=verified))
  if 0x08000000<=dest<0x08200000:
   assert dest-0x08000000+len(out)<=len(image);image[dest-0x08000000:dest-0x08000000+len(out)]=out
 names=['AFAlgorithm','AFCalibration','AFExposureMeter','AFFrameManager','AFImgLoader','AFMath.cpp','AFMotor','AFEncoderCpuBoard','AFMotorPwmCpuBoard','AFSensor','Ar0134','AFCtrlSm','AFCtrlRemoteSm','AFStrategyRecovery','AFStrategyRecoveryAssistLight','AFStrategyTarget','AFStrategyTargetAssistLight','AFRecomposeEventHandler','FocusAdjustBacklashCompensator','FocusTrimController','FocusStackingCalculatorSimple','LensDB.cpp','MsbLensController.cpp']
 records={}
 strings=[(0x8000000+m.start(),m.group().decode()) for m in re.finditer(rb'[ -~]{4,}',image)]
 for name in names:
  matches=[hex(va) for va,s in strings if s==name];assert matches,name;records[name]=matches
 terms=['MicronsPerDefocusUnit','DefocusPerEncoderTick','AFResultAge','EncoderSpeed','EndstopLowDetect','EndstopHighDetect','NearTargetEvent','need two valid target','runtime exceeed 1ms','dofThreshold','AFMotorPwmCpuBoard -','AFImgLoader - dma timeout','FPGA AF PLL','Backlash','FocusAdjust, compensated','No internal model']
 diagnostics=[dict(address=hex(va),text=s) for va,s in strings if any(t in s for t in terms)]
 from capstone import Cs,CS_ARCH_ARM,CS_MODE_THUMB
 cs=Cs(CS_ARCH_ARM,CS_MODE_THUMB);windows=[]
 for label,lo,hi in [('motor request clamp',0x8037f9e,0x8037fe2),('PWM period configuration',0x8038c04,0x8038c4e),('PWM signed permille',0x8038c4e,0x8038d2a),('direction-change backlash compensation',0x8055168,0x80551f8),('recovery measurement validity gate',0x803fae4,0x803fb94),('recovery search state',0x803fb94,0x803fc5a)]:
  chunk=bytes(image[lo-0x8000000:hi-0x8000000]);ins=[dict(address=hex(i.address),mnemonic=i.mnemonic,operands=i.op_str) for i in cs.disasm(chunk,lo)];assert ins and int(ins[-1]['address'],16)>=hi-4
  windows.append(dict(label=label,address=hex(lo),end=hex(hi),sha256=sha(chunk),instructions=ins))
 assert struct.unpack_from('<f',image,0x38db4)[0]==1000.0
 assert struct.unpack_from('<I',image,0x38138)[0]==0xfffffc18
 back=(ROOT/'analysis/firmware/extracted/P1Linux_6.03.21.bin').read_bytes()
 back_names=['RemoteFocus','AutoFocusMode','AutoFocusDrive','AutoFocusReleasePriority','FocusTrim','FocusEncoderPosition']
 back_inventory={n:hex(back.index(n.encode()+b'\0')) for n in back_names}
 report=dict(level='static plus original decompressor host execution when requested; no AF hardware execution',camera_accessed=False,production_modified=False,FWP_sha256=sha(raw),XF_FWR_sha256=sha(pkg),manifest=zf.read('Manifest.xml').decode(),components=components,segments=segments,module_names_not_full_source=records,diagnostic_strings_not_runtime_measurements=diagnostics,code_windows=windows,IQ4_User_sha256=sha(back),IQ4_file_offsets_only=back_inventory,limitations=['No focus timing or lens movement measured','No hardware register writes, calibration access or firmware patch','Strings establish named modules, not every internal algorithm','Motor permille is normalized drive, not a measured lens-speed limit','No claim that generic MSB lens classes each use the same physical motor path'])
 args.output.parent.mkdir(parents=True,exist_ok=True);args.output.write_text(json.dumps(report,ensure_ascii=False,indent=2)+'\n');print('PASS: XF package, six non-empty compressed segments, AF module inventory and six instruction windows; device untouched')
if __name__=='__main__':main()
