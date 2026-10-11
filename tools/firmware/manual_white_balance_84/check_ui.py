#!/usr/bin/env python3
"""Verify exact-stock Manual WB UI pins and hook ABIs; optionally regenerate.

Offline only: this reads the immutable stock ELF, never opens a camera.
"""
from pathlib import Path
import argparse
import hashlib
import json
import re
import struct

ROOT=Path(__file__).resolve().parents[3]
STOCK=ROOT/'analysis/firmware/extracted/P1Linux_6.03.21.bin'
SHA='9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb'
PINFILE=Path(__file__).with_name('ui_pins.h')
EVIDENCE=ROOT/'analysis/firmware/manual_white_balance/ui/UI_CONTRACT.json'
# Hook sites are verified offline, excluded from runtime pins because the
# authorized loader replaces exactly these instructions before menu creation.
HOOKS=[('lv_append',0x4ee924,'e5dbff97',0x4e58b8,'iq4_manual_wb_append_lv_84',2),
       ('iq_append',0x4f0e74,'91d2ff97',0x4e58b8,'iq4_manual_wb_append_iq_84',2),
       ('enum_icon_init',0x4b81f4,'93000094',0x4b8440,'iq4_manual_wb_icon_init_84',1)]
PINS=[('submenu_ctor',0x4e5744,0x30),('item_ctor',0x4e9d30,0x30),
      ('append',0x4e58b8,0x38),('numeric_ctor',0x545600,0x74),
      ('numeric_repeat',0x545768,0x54),('numeric_tap',0x545830,0xcc),
      ('numeric_hold',0x545904,0x128),('dialog_show',0x4e12c8,0x38),
      ('dialog_title',0x4fa65c,0x2c),('dialog_panel',0x4f6870,0x18),
      ('manager_style',0x4f6938,0x18),('text_ctor',0x4ad164,0xcc),
      ('text_set',0x457b10,0x48),('attach',0x4ab898,0x64),
      ('widget_link',0x70c6c8,0xbc),('menu_node_ctor',0x4e62ac,0x40),('menu_event',0x4e6004,0x18),
      ('event_notify',0x70f2f8,0x1e8),('item_enabled',0x4e9e28,0x5c),
      ('icon_update',0x4b8440,0x4c),('icon_draw',0x4add30,0x30),
      ('enum_index',0x5aef54,0x50),('fill',0x46f370,0x30),
      ('submenu_vtable',0xb8f9a8,24*8),('item_vtable',0xb90738,22*8),
      ('icon_vtable',0xb848e0,46*8),('wb_metadata',0xf51fb8,9*24)]

def load():
    b=STOCK.read_bytes()
    if len(b)!=11874544 or hashlib.sha256(b).hexdigest()!=SHA:
        raise SystemExit('stock identity mismatch')
    phoff=struct.unpack_from('<Q',b,32)[0]
    segments=[struct.unpack_from('<IIQQQQQQ',b,phoff+i*56)
              for i in range(struct.unpack_from('<H',b,56)[0])]
    return b,[s for s in segments if s[0]==1]

def span(b,segments,address,size):
    offsets=[s[2]+address-s[3] for s in segments
             if s[3]<=address and address+size<=s[3]+s[5]]
    if len(offsets)!=1:raise ValueError(f'no unique file span at {address:#x}')
    return b[offsets[0]:offsets[0]+size]

def branch(address,b):
    w=struct.unpack('<I',b)[0]
    if w&0xfc000000!=0x94000000:raise ValueError('expected BL')
    n=w&0x3ffffff
    if n&0x2000000:n-=0x4000000
    return address+4*n

def contract(b,segments):
    hooks=[]
    for name,va,original,target,symbol,arity in HOOKS:
        data=span(b,segments,va,4)
        if data.hex()!=original or branch(va,data)!=target:raise ValueError(name+' original BL mismatch')
        hooks.append(dict(name=name,va=hex(va),original=original,target=hex(target),symbol=symbol,arguments=arity))
    pins=[dict(name=n,va=hex(a),size=s,bytes=span(b,segments,a,s).hex(),
               sha256=hashlib.sha256(span(b,segments,a,s)).hexdigest()) for n,a,s in PINS]
    return dict(stock_sha256=SHA,stock_bytes=len(b),level='exact stock static analysis; host adapter validation only',
      hooks=hooks,pins=pins,
      wb=dict(title_id=107,custom3_label_id=116,manual_title_id=1260,enum_value=7,presentation_index=8,
              property_vtable='0xbbb8c8',property_metadata='0xf51fb8',metadata_count=9,
              property_offsets={'raw':8,'metadata':16,'count':24,'title':28}),
      trees=[dict(entry='LV shortcut',ctor='0x4ee870',first_dto='U + 8'),
             dict(entry='IQ Settings',ctor='0x4f0d88',first_dto='U + 8')],
      native_numeric=dict(bytes=288,ctor='0x545600',manager_offset=176,panel_offset=216,
        adjustment_offset=264,adjustment_vtable_increment_offset=96,
        completion='iq4_manual_wb_refresh_ui_84',menu_event_offset=96,
        event_notify='0x70f2f8',item_enabled_offset=96,
        tap='0x545830',hold='0x545904',repeat='0x545768',title='0x4fa65c',
        value_label_ctor='0x4ad164',value_label_set='0x457b10',
        retained_text=True,arrow_writes='shared draft only; Apply invokes backend once'),
      preset_selector=dict(leaf_vtable='0xb8fde8',bytes=40,property_offset=24,index_offset=32,
        mode_images=False,selected_check_image=225,
        evidence=[dict(va=hex(a),size=n,bytes=span(b,segments,a,n).hex())
          for a,n in [(0x4e6504,0x5c),(0x4e6bf0,0x58),(0x4e6c8c,0x34)]]),
      native_icon=dict(control_vtable='0xb86c20',property_offset=184,child_offset=200,
        child_vtable='0xb848f0',header='0xb848e0',cells=46,draw_offset=160,
        rectangle_bytes=24,rectangle_vtable='0xb73b98',colour_bytes=4,colour_offset=140,parent_offset=8,
        parent_link_store='0x70c770',attach_vtable_link_offset=80,
        stock_draw='0x4add30',fill='0x46f370'))

def header(c):
    lines=['/* Generated by check_ui.py --write from immutable P1Linux 6.03.21. */',
      '#ifndef IQ4_MANUAL_WHITE_BALANCE_UI_PINS84_H','#define IQ4_MANUAL_WHITE_BALANCE_UI_PINS84_H',
      '#include <stddef.h>','#include <stdint.h>',
      'struct ManualWbUiPin84 { uintptr_t va; size_t size; const unsigned char *bytes; };']
    for i,p in enumerate(c['pins']):
        data=bytes.fromhex(p['bytes']);lines.append(f'static const unsigned char manual_wb_ui_bytes84_{i}[]={{')
        for offset in range(0,len(data),16):lines.append('  '+','.join(f'0x{x:02x}' for x in data[offset:offset+16])+',')
        lines.append('};')
    lines.append('static const ManualWbUiPin84 manual_wb_ui_pins84[]={')
    for i,p in enumerate(c['pins']):lines.append(f'  {{{p["va"]},sizeof(manual_wb_ui_bytes84_{i}),manual_wb_ui_bytes84_{i}}}, /* {p["name"]} */')
    lines+=['};','#endif',''];return '\n'.join(lines)

def main():
    parser=argparse.ArgumentParser(description=__doc__);parser.add_argument('--write',action='store_true');a=parser.parse_args()
    b,s=load();c=contract(b,s);h=header(c);j=json.dumps(c,ensure_ascii=False,indent=2)+'\n'
    if a.write:
        PINFILE.write_text(h);EVIDENCE.parent.mkdir(parents=True,exist_ok=True);EVIDENCE.write_text(j)
    else:
        if PINFILE.read_text()!=h or EVIDENCE.read_text()!=j:raise SystemExit('UI pins/evidence stale')
    # Static ABI conditions that distinguish correct native controls from menu-only mocks.
    assert struct.unpack('<Q',span(b,s,0xb848f0+0xa0,8))[0]==0x4add30
    assert struct.unpack('<Q',span(b,s,0xb86c20+0x50,8))[0]==0x70c6c8
    assert span(b,s,0x70c770,4).hex()=='010400f9'
    assert struct.unpack('<Q',span(b,s,0xb8f9b8+0x70,8))[0]==0x4e6004
    assert struct.unpack('<Q',span(b,s,0xb90748+0x60,8))[0]==0x4e9e28
    assert struct.unpack('<Q',span(b,s,0xbbb8c8+0x90,8))[0]==0x5aef54
    row=span(b,s,0xf51fb8+8*24,24)
    assert struct.unpack_from('<I',row)[0]==116 and struct.unpack_from('<I',row,16)[0]==7
    source=Path(__file__).with_name('ui.cpp').read_text()
    assert '0x4fa65c' in source and '0x4fa66c' not in source
    assert 'iq4_manual_wb_apply_84' in source and source.count('iq4_manual_wb_apply_84(')==1
    print(f'Manual WB UI: {len(c["hooks"])} exact BL hooks; {len(c["pins"])} native pins verified ({SHA}).')
if __name__=='__main__':main()
