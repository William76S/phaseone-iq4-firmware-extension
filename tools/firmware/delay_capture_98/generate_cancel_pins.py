#!/usr/bin/env python3
"""Freeze exact stock instructions for the TechCam delay cancellation hooks."""
from pathlib import Path
import hashlib,json,struct
ROOT=Path(__file__).resolve().parents[3]
SHA='9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb'
RANGES=[('techcam_remote_delay_route',0x8f7d68,0xf4),
 ('techcam_delay_timer_observer',0x8f844c,0x114),
 ('timer_start',0x715948,0x2c),('timer_stop',0x715974,0x24),
 ('timer_native_stop_queue',0x716268,0x74),
 ('timer_single_fire',0x715de4,0x1e0),
 ('timer_observer_binding',0x8f64ac,0x30),
 ('time_to_capture_init',0x57f3c8,0x24),
 ('remote_capture_bool_setter',0x4149b0,0x80),
 ('time_to_capture_name',0xbb1638,20)]
HOOKS=[{'va':'0x8f7e10','kind':'bl','target':'iq4_delay_timer_arm_105'},
 {'va':'0x8f8460','kind':'b','target':'iq4_delay_tick_wrapper_105'},
 {'va':'0x8f7de4','kind':'bl','target':'iq4_delay_start_wrapper_105'}]
def image():
 data=(ROOT/'analysis/firmware/extracted/P1Linux_6.03.21.bin').read_bytes()
 assert len(data)==11874544 and hashlib.sha256(data).hexdigest()==SHA
 phoff=struct.unpack_from('<Q',data,32)[0];size,count=struct.unpack_from('<HH',data,54)
 loads=[s for i in range(count) if (s:=struct.unpack_from('<IIQQQQQQ',data,phoff+i*size))[0]==1]
 def read(va,n):
  for s in loads:
   if s[3]<=va and va+n<=s[3]+s[5]: return data[s[2]+va-s[3]:s[2]+va-s[3]+n]
  raise ValueError(hex(va))
 return read
if __name__=='__main__':
 read=image();out=['/* Generated from the immutable stock User; do not edit. */',
 'struct DelayCancelPin105 {uintptr_t va;size_t size;const unsigned char *bytes;};']
 windows=[]
 for i,(name,va,size) in enumerate(RANGES):
  data=read(va,size)
  out+=['/* '+name+' */','static const unsigned char DelayCancelBytes105_'+str(i)+'[]={'+','.join('0x%02x'%v for v in data)+'};']
  windows.append({'name':name,'va':hex(va),'bytes':size,'prebytes':data.hex(),'sha256':hashlib.sha256(data).hexdigest()})
 out+=['static const DelayCancelPin105 delay105_pins[]={']
 out += ['{0x%x,%d,DelayCancelBytes105_%d},'%(va,size,i) for i,(_,va,size) in enumerate(RANGES)]
 out+=['};','']
 (ROOT/'tools/firmware/delay_capture_98/cancel_pins.h').write_text('\n'.join(out))
 for h in HOOKS:h['oldhex']=read(int(h['va'],16),4).hex()
 manifest={'level':'static','original_sha256':SHA,'bytes':11874544,'camera_accessed':False,'hardware_acceptance':False,'windows':windows,'hooks':HOOKS,
 'native_symbols':{'iq4_delay_native_tick_continue_105':'0x8f8464','iq4_delay_native_event_continue_105':'0x8f6658'},
 'abi':{'arm':'void(timer, uint32 milliseconds); same original BL Timer.Start ABI',
 'tick':'B mid-function, original frame=[sp+0x88] interface; full volatile+NZCV preservation; resume0x8f8464 / consume0x8f6658'}}
 (ROOT/'analysis/firmware/delay_cancel_105/native_ranges.json').write_text(json.dumps(manifest,indent=2)+'\n')
