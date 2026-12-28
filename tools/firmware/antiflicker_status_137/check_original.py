#!/usr/bin/env python3
"""Bind the original flicker setting and status-bar UI; no device access."""
from pathlib import Path
import importlib.util,argparse,json,struct,hashlib
ROOT=Path(__file__).resolve().parents[3]
spec=importlib.util.spec_from_file_location('wb84',ROOT/'tools/firmware/manual_white_balance_84/check_ui.py');base=importlib.util.module_from_spec(spec);spec.loader.exec_module(base)
PINS=[('status_ctor_before_hook',0x551db8,0x20c),('status_ctor_after_hook',0x551fc8,0x24c),
 ('main_status_layout',0x4ee044,0x128),('status_layout',0x55227c,0x258),('status_primary',0xba8318,44*8),('status_observer',0xba8478,5*8),
 ('status_destructors',0x55448c,0x88),('status_events',0x552ba8,0x340),
 ('stack_ctor',0x4d0698,0x9c),('stack_append',0x4d0978,0x70),
 ('text_ctor',0x4ad164,0xcc),('text_font',0x457b58,0x48),('text_set',0x457b10,0x48),
 ('subscribe',0x70fed8,0x58),('frequency_ctor',0x57f338,0x24),('frequency_get',0x587390,0x34),
 ('frequency_vtable',0xbb2218,0x98),('frequency_metadata',0xf52510,72),('frequency_DTO',0x59624c,0x34),
 ('context_XF_arg',0x426ffc,0x54),('context_groups',0x430eac,0x3c),('shutter_properties',0x57ed8c,0x80),('camera_type_ctor',0x580708,0x24),('shutter_mode_ctor',0x580858,0x24),('XF_properties',0x60574c,0x48),('shutter_get',0x453240,0x34),('camera_type_get',0x495448,0x34),('bool_get',0x41497c,0x34),('u32_get',0x414b28,0x34),('widget_invalidate',0x4ac06c,0x88),('capture_frequency_snapshot',0x82a3f0,0x20),('electronic_selection',0x8f73b4,0xb8),('XF_frequency_sync',0x8f7484,0x1b8)]
PINS.append(('text_invalidate_slot',0xb846f0+0xa8,8))
HOOK=dict(va=0x551fc4,old_hex='ae000094',original_target=0x55227c,target_symbol='iq4_antiflicker_status_layout_137')
def main():
 ap=argparse.ArgumentParser();ap.add_argument('--write',action='store_true');ap.add_argument('--user',type=Path);ap.add_argument('--link-report',type=Path);a=ap.parse_args()
 data,segs=base.load();assert base.span(data,segs,HOOK['va'],4).hex()==HOOK['old_hex']
 assert base.branch(HOOK['va'],bytes.fromhex(HOOK['old_hex']))==HOOK['original_target']
 assert struct.unpack('<Q',base.span(data,segs,0xb846f0+0xa8,8))[0]==0x4ac06c
 meta=[struct.unpack('<IIIIII',base.span(data,segs,0xf52510+i*24,24)) for i in range(3)]
 assert [r[4] for r in meta]==[0,50,60]
 records=[dict(name=n,va=hex(v),size=s,bytes=base.span(data,segs,v,s).hex()) for n,v,s in PINS]
 lines=['/* Generated from hash-bound stock User by check_original.py. */','#pragma once',
 'struct FlickerPin137 {uintptr_t va;size_t size;const unsigned char*bytes;};']
 for i,r in enumerate(records):lines.append('static const unsigned char flicker_bytes137_%d[]={%s};'%(i,','.join('0x%02x'%v for v in bytes.fromhex(r['bytes']))))
 lines.append('static const FlickerPin137 flicker_pins137[]={')
 for i,r in enumerate(records):lines.append('{%s,%d,flicker_bytes137_%d}, /* %s */'%(r['va'],r['size'],i,r['name']))
 lines+=['};',''];header='\n'.join(lines);path=Path(__file__).with_name('pins.h')
 if a.write:
  path.write_text(header)
  (ROOT/'analysis/firmware/antiflicker_status_137/NATIVE_CONTRACT.json').write_text(json.dumps(dict(level='static native contracts',stock_sha256=base.SHA,hook=HOOK,setting={'camera_group_offset':'0x2560','native_event_vtable':'0xbb2218','native_getter':'0x587390','values':[0,50,60],'XF_mirror':'0x8f7484','capture_snapshot':'0x82a3f0'},layout='Append after SD to verified left native stack; native main layout is battery/camera/XQD/SD with20px margins/gaps. Existing icons and right stack unchanged.',display='One active route: ShutterMode2 or TechCam3+ES uses CameraEventGroup frequency in yellow; otherwise enabled XF frequency in blue. Off/unknown blank. Observe all six existing properties through the existing UI queue.',context={'camera_offset':'0x20','XF_offset':'0x40','XF_group_vtable':'0xbd5758','XF_enabled_offset':'0x1bb0','XF_frequency_offset':'0x1c88'},colours={'ES_ARGB':[255,255,255,0],'XF_ARGB':[255,0,174,239]},pins=records,camera_accessed=False),indent=2)+'\n')
 else:assert path.read_text()==header
 if a.user:
  user=a.user.read_bytes();ss=base.segments(user)
  for n,v,s in PINS:assert base.span(user,ss,v,s)==base.span(data,segs,v,s),n
  report=json.loads((a.link_report or a.user.with_name('LINK_REPORT.json')).read_text())
  actual=base.span(user,ss,HOOK['va'],4)
  assert base.branch(HOOK['va'],actual)==report['own_symbols'][HOOK['target_symbol']]
 print(json.dumps({'passed':True,'windows':len(PINS),'hook':HOOK,'User_sha256':hashlib.sha256(a.user.read_bytes()).hexdigest() if a.user else None,'camera_accessed':False}))
if __name__=='__main__':main()
