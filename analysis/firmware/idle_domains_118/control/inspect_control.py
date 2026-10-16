#!/usr/bin/env python3
"""Exact original User power-control audit. Offline; no device or sysfs I/O."""
from pathlib import Path
import hashlib,json,struct
from capstone import Cs,CS_ARCH_ARM64,CS_MODE_LITTLE_ENDIAN
ROOT=Path(__file__).resolve().parents[4]
SRC=ROOT/'analysis/firmware/extracted/P1Linux_6.03.21.bin'
EXPECTED='9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb'
def sha(b):return hashlib.sha256(b).hexdigest()
def main():
 b=SRC.read_bytes();assert sha(b)==EXPECTED and len(b)==11874544
 po=struct.unpack_from('<Q',b,32)[0];ps,pn=struct.unpack_from('<HH',b,54)
 loads=[struct.unpack_from('<II6Q',b,po+i*ps) for i in range(pn)]
 def read(a,n):
  for t,f,o,v,p,s,m,al in loads:
   if t==1 and v<=a and a+n<=v+s:return b[o+a-v:o+a-v+n]
  raise ValueError(hex(a))
 md=Cs(CS_ARCH_ARM64,CS_MODE_LITTLE_ENDIAN)
 def ins(a):return next(md.disasm(read(a,4),a))
 def verify(a,mn,op):
  i=ins(a);assert (i.mnemonic,i.op_str)==(mn,op),(hex(a),i.mnemonic,i.op_str)
  return {'va':hex(a),'bytes':i.bytes.hex(),'mnemonic':mn,'operands':op}
 points=[
 (0x78c390,'bl','#0x8d0be8'),(0x78c3a4,'b.eq','#0x78c3d8'),
 (0x78c3d4,'b','#0x78c498'),(0x78c3dc,'ldrb','w0, [x0, #0x1e9]'),
 (0x78c3ec,'b.eq','#0x78c488'),(0x78c410,'bl','#0x8cf5c4'),
 (0x78c474,'bl','#0x8cf604'),(0x78c478,'bl','#0x71724c'),
 (0x78c484,'str','w1, [x0, #0x1e4]'),(0x78c490,'mov','w1, #0'),
 (0x78c494,'bl','#0x8cb66c'),(0x5ed634,'mov','w2, #0x2710'),
 (0x5ed654,'mov','w2, #0'),(0x5ed674,'mov','w2, #0'),
 (0x5ed694,'mov','w2, #1'),(0x8ce720,'mov','w2, #0'),
 (0x8ce72c,'bl','#0x8cea5c'),(0x8cea08,'bl','#0x41497c'),
 (0x8cea24,'bl','#0x41497c'),(0x8cea40,'bl','#0x41497c'),
 (0x8ceb10,'bl','#0x8ca888'),(0x8ceb6c,'bl','#0x8ca888'),
 (0x8ceba4,'bl','#0x8ca708'),(0x8cec1c,'bl','#0x8ca598'),
 (0x8cec3c,'bl','#0x8ca708'),(0x8ced98,'bl','#0x8ca708'),
 ]
 checks=[verify(*p) for p in points]
 ranges=[('PL_drain_skip_release_and_actual_state',0x78c37c,0x78c498),
 ('power_setting_defaults',0x5ed628,0x5ed6a8),
 ('power_setting_reader',0x8ce9e8,0x8cea5c),
 ('coordinator_retention_rules',0x8cea74,0x8ceda8)]
 windows=[]
 for name,a,z in ranges:
  raw=read(a,z-a);windows.append({'name':name,'start':hex(a),'end':hex(z),'sha256':sha(raw),'instructions':[{'va':hex(i.address),'text':i.mnemonic+' '+i.op_str} for i in md.disasm(raw,a)]})
 labels={}
 for name,a in [('WorkingTime',0xbcbe78),('UseHdmiOverlay',0xbcbe88),('UseHdmiLiveView',0xbcbe98),('UseEthernet',0xbcbea8)]:
  label=read(a,100).split(b'\0')[0].decode('ascii');assert label==name;labels[name]={'va':hex(a),'text':label}
 result={'schema':'iq4_idle_domains_control_118','level':'exact_original_static_only','input':{'name':SRC.name,'bytes':len(b),'sha256':sha(b)},'verified_instructions':checks,'windows':windows,'setting_labels':labels,
 'findings':[
 {'id':'PL_SOFTWARE_OFF_IS_NOT_PHYSICAL_PROOF','evidence':['0x78c474','0x78c478','0x78c494'],'conclusion':'The release wrapper return in w0 is not inspected: the next call replaces it with a timestamp; the API is then published actual=false. The debug skip flag also reaches that publication without a PMU release. A drain-barrier failure instead exits without publication. No evidence that the release has failed on the user camera.'},
 {'id':'HDMI_CAN_RETAIN_GTH','evidence':['0x8cea78','0x8cea84','0x8ceaa8','0x8ceb6c','0x8ceba4'],'conclusion':'Coordinator GTH requirement is working OR UseHdmiOverlay OR UseHdmiLiveView. Idle does not override HDMI demand. Other registered owners remain independent.'},
 {'id':'ETHERNET_IS_INDEPENDENT_OF_IDLE','evidence':['0x5ed694','0x8cea08','0x8cebec','0x8cec1c','0x8cec3c'],'conclusion':'UseEthernet constructor default is true; the coordinator uses this flag independently of the working argument. This does not prove its live value, physical link or measured Ethernet rail power; later settings updates can change it.'},
 {'id':'PRIOR_DVFS_OBSERVATION_BOUNDARY','conclusion':'7.1.22 idle-active/533 MHz feedback supports the linked software gate having observed zero owner/requested/actual on Working, PL and GTH. It does not bypass the distinction above or measure sensor rails, PL rails or clock toggling.'}],
 'camera_accessed':False,'production_modified':False,'hardware_clock_state_measured':False,'power_measured':False}
 out=Path(__file__).with_name('EVIDENCE.json');out.write_text(json.dumps(result,indent=2,ensure_ascii=False)+'\n')
 print(json.dumps({'result':'PASS','verified_instructions':len(checks),'windows':len(windows),'output':str(out.relative_to(ROOT))}))
if __name__=='__main__':main()
