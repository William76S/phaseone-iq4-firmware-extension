#!/usr/bin/env python3
"""Exact-stock melody-menu constructor/navigation ABI, no device access."""
import hashlib,json,re,struct
from pathlib import Path
ROOT=Path(__file__).resolve().parents[3]
STOCK=ROOT/'analysis/firmware/extracted/P1Linux_6.03.21.bin'
SHA='9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb'
PINS=[('system_ctor',0x4f18e4,0x34),('system_last_child',0x4f1d84,0x30),
 ('system_append_tail',0x4f1db8,0x20),('submenu_ctor',0x4e5744,0x80),
 ('item_ctor',0x4e9d30,0x30),('menu_append',0x4e58b8,0x60),
 ('submenu_vtable',0xb8f9a8,24*8),('item_vtable',0xb90738,22*8),
 ('dialog_close_prefix',0x4e1320,0x30),('dialog_close_tail',0x4e1354,0xc),
 ('native_transition',0x4e8010,0xa0),('navigator_pop_prefix',0x4e74a8,0xa8),
 ('navigator_pop_tail',0x4e7554,0x18),('navigator_reset_prefix',0x4e756c,0x94),
 ('navigator_reset_tail',0x4e7604,0x24),('navigator_current',0x4e7628,0x30),
 ('selector_identity',0x4fadb0,0x30),('manager_methods',0xb8f358,7*8),
 ('system_english_entry',0xc11220,16),('system_english',0xc0ba10,16),
 ('event_ctor',0x70f12c,0x50),('event_notify',0x70f2f8,0x60),
 ('observer_ctor',0x70fe3c,0x44),('observer_subscribe',0x70fed8,0x30),
 ('queue_registration_lock',0x71242c,0x50),('queue_registration_unlock',0x40a730,0x10)]
HOOKS=[dict(va='0x4f1db4',old_hex='c1ceff97',original_target='0x4e58b8',target='iq4_melody_system_append_99',args=2,kind='BL'),
 dict(va='0x4e7550',old_hex='b0020094',original_target='0x4e8010',target='iq4_melody_menu_transition_99',args=3,kind='BL'),
 dict(va='0x4e7600',old_hex='84020094',original_target='0x4e8010',target='iq4_melody_menu_transition_99',args=3,kind='BL'),
 dict(va='0x4e1350',old_hex='40003fd6',original_target_register='x2',target='iq4_melody_dialog_close_99',args=3,kind='BLR x2 -> BL')]
def load():
 b=STOCK.read_bytes();assert len(b)==11874544 and hashlib.sha256(b).hexdigest()==SHA
 po=struct.unpack_from('<Q',b,32)[0]
 ph=[struct.unpack_from('<IIQQQQQQ',b,po+i*56) for i in range(struct.unpack_from('<H',b,56)[0])]
 def span(a,n):
  offsets=[s[2]+a-s[3] for s in ph if s[0]==1 and s[3]<=a and a+n<=s[3]+s[5]]
  assert len(offsets)==1;return b[offsets[0]:offsets[0]+n]
 return b,span

def main():
 import argparse
 ap=argparse.ArgumentParser();ap.add_argument('--generate',action='store_true');args=ap.parse_args()
 b,span=load()
 for h in HOOKS:
  at=int(h['va'],0);code=span(at,4);assert code.hex()==h['old_hex']
  if 'original_target' in h:
   w=struct.unpack('<I',code)[0];assert w&0xfc000000==0x94000000
   d=w&0x3ffffff;d=d-(1<<26) if d&(1<<25) else d;assert at+4*d==int(h['original_target'],0)
 # Independently bind factory System title and actual register call sequences.
 assert span(0x4f18f8,4).hex()=='61648052' # mov w1,#0x323
 assert span(0x4f1d98,4).hex()=='61488052' # mov w1,#0x243
 assert span(0xc11220,16)==struct.pack('<QQ',0x323,0xc0ba10)
 # x1=old page/x2=new page; each selected call has no data-dependent action.
 assert span(0x4e7544,12).hex()=='e20300aa e11740f9 e00f40f9'.replace(' ','')
 assert span(0x4e75f4,12).hex()=='e20300aa e11340f9 e00f40f9'.replace(' ','')
 records=[dict(name=n,va=hex(a),size=s,bytes=span(a,s).hex(),sha256=hashlib.sha256(span(a,s)).hexdigest()) for n,a,s in PINS]
 for p in records:
  for h in HOOKS:assert not int(p['va'],0)<=int(h['va'],0)<int(p['va'],0)+p['size']
 evidence=dict(level='exact-stock static analysis and host UI fixture only',stock_sha256=SHA,stock_bytes=len(b),hooks=HOOKS,pins=records,
  menu=dict(entry='Main Menu -> System Settings -> Melody Test',system_title_id=0x323,last_child_title_id=0x243,submenu_bytes=0x118,item_bytes=0x38,items=['Two Tigers','Ode to Joy','Fur Elise','Stop','Playback']),
  navigation=dict(selector_vtable='0xb931b0',navigator_offset='0x128',navigator_vtable='0xb90020',depth_offset='0x348',menu_slots_offset='0x308',depth_limit=7,priority_list='manager+0x50',normal_list='manager+0x78'),
  lifecycle='start posts asynchronous request; Stop/Back/reset/close/other popup stop; native delegate exceptions pass through; status reads never stop')
 pin=ROOT/'tools/firmware/melody_99/ui_pins.h'
 if args.generate:
  lines=['#pragma once','#include <stddef.h>','#include <stdint.h>',f'/* Exact stock SHA-256 {SHA}; hook words separately bind their linked targets. */','struct MelodyUiPin99 {uintptr_t va;size_t size;const unsigned char *bytes;};']
  for i,p in enumerate(records):lines.append(f'static const unsigned char melody_ui_data99_{i}[]={{'+','.join('0x'+p['bytes'][j:j+2] for j in range(0,len(p['bytes']),2))+'};')
  lines.append('static const MelodyUiPin99 melody_ui_pins99[]={'+','.join('{'+p['va']+','+str(p['size'])+f',melody_ui_data99_{i}'+'}' for i,p in enumerate(records))+'};')
  pin.write_text('\n'.join(lines)+'\n')
  (Path(__file__).with_name('ui_native.json')).write_text(json.dumps(evidence,indent=2)+'\n')
 else:
  text=pin.read_text()
  for i,p in enumerate(records):
   m=re.search(r'melody_ui_data99_'+str(i)+r'\[\]=\{([^}]+)\}',text);assert m
   assert bytes(int(s,0) for s in m[1].split(','))==bytes.fromhex(p['bytes'])
 print(json.dumps({'passed':True,'level':'static only','pins':len(records),'hooks':len(HOOKS),'stock_sha256':SHA}))
if __name__=='__main__':main()
