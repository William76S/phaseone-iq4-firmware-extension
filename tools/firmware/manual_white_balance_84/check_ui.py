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
REVISION=ROOT/'analysis/firmware/manual_white_balance/ui/runtime_pin_grid_fix'
EVIDENCE=ROOT/'analysis/firmware/manual_white_balance_ui_fix_86/UI_CONTRACT.json'
FIXTURE=REVISION/'linked_user_fixture.h'
LEGACY_AUDIT=REVISION/'LEGACY_RUNTIME_AUDIT.json'
LEGACY_USER=ROOT/'build/repro7.0.12/linked/P1Linux_RatioMask_JPEG_7.00.12.bin'
LEGACY_REPORT=ROOT/'build/repro7.0.12/linked/LINK_REPORT.json'
LEGACY_SHA='74193065393ab7d9337cfb7145ddd81f464736e171f7ecf504f04d591d2dc337'
SHOW_BRIDGE=(0x4e12f8,'40003fd6','iq4_capture_mode_show_79')
# The shared native UILabel renderer is also used by Delay Capture tools.
# Runtime accepts its exact original instruction or this precisely linked B;
# a final image that registers the hook must contain the registered target.
SHARED_LABEL_BRANCH=(0x4ad4ec,'e00f41f9','iq4_delay_tool_label_wrapper_107')
SHARED_ICON_BRANCH=(0x4addf0,'e02740f9','iq4_standby_image_draw_wrapper_108')
# Hook sites are verified offline, excluded from runtime pins because the
# authorized loader replaces exactly these instructions before menu creation.
HOOKS=[('lv_append',0x4ee924,'e5dbff97',0x4e58b8,'iq4_manual_wb_append_lv_84',2),
       ('iq_append',0x4f0e74,'91d2ff97',0x4e58b8,'iq4_manual_wb_append_iq_84',2),
       ('enum_icon_init',0x4b81f4,'93000094',0x4b8440,'iq4_manual_wb_icon_init_84',1),
       ('grid_cell_ctor',0x508640,'8afdff97',0x507c68,'iq4_manual_wb_grid_ctor_84',6),
       ('autosave_target_ctor',0x64f964,'2921fd97',0x597e08,'iq4_manual_wb_autosave_ctor_86',6),
       ('replay_picker_target',0x5026dc,'23040094',0x503768,'iq4_manual_wb_picker_target_86',1),
       ('lv_picker_target',0x51ceb0,'2e9aff97',0x503768,'iq4_manual_wb_picker_target_86',1)]
PINS=[('submenu_ctor',0x4e5744,0x30),('item_ctor',0x4e9d30,0x30),
      ('append',0x4e58b8,0x38),('numeric_ctor',0x545600,0xd0),
      ('numeric_repeat',0x545768,0x54),('numeric_tap',0x545830,0xcc),
      ('numeric_hold',0x545904,0x128),('dialog_show_before_bridge',0x4e12c8,0x30),
      ('dialog_show_after_bridge',0x4e12fc,4),
      ('dialog_title',0x4fa65c,0x2c),('dialog_panel',0x4f6870,0x18),
      ('manager_style',0x4f6938,0x18),('text_ctor',0x4ad164,0xcc),
      ('text_set',0x457b10,0x48),('attach',0x4ab898,0x64),
      ('widget_link',0x70c6c8,0xbc),('menu_node_ctor',0x4e62ac,0x40),('menu_event',0x4e6004,0x18),
      ('event_notify',0x70f2f8,0x1e8),('item_enabled',0x4e9e28,0x5c),
      ('icon_update',0x4b8440,0x4c),('icon_draw',0x4add30,0xf0),
      ('enum_index',0x5aef54,0x50),('fill',0x46f370,0x30),
      ('submenu_vtable',0xb8f9a8,24*8),('item_vtable',0xb90738,22*8),
      ('icon_vtable',0xb848e0,46*8),('wb_metadata',0xf51fb8,9*24),
      ('grid_cell_ctor',0x507c68,0x408),('grid_panel_ctor',0x4ae624,0x3c),
      ('wb_icon_map',0xb91718,11*8),('menu_list_ctor',0x4e621c,0x30),
      ('menu_inner_ctor',0x4cf204,0x30),('menu_sentinel_ctor',0x70b9f0,0x28),
      ('wb_enum_ctor',0x597e08,0x50),('ui_queue_identity',0x4ed5bc,0x48),
      ('ui_manager_bind',0x4edbf4,0x54),('manager_queue_base',0x4e1b54,0x18),
      ('manager_vtable',0x4e1ba8,0x10),('observer_queue',0x70fe3c,0x44),
      ('stepper_ctor',0x4d277c,0x514),('stepper_repeat',0x4d2c90,0x54),
      ('stepper_events',0x4d2ce4,0x38c),('stepper_destructors',0x4d3a04,0xb8),
      ('stepper_vtable',0xb8c498,47*8),('title_id_setter',0x4fa688,0x2c),
      ('text_font_id',0x457b58,0x48),('font_lookup',0x6b99b4,0x300),('text_draw',0x4ad450,0xc8),('autosave_metadata',0xf54490,72),
      ('picker_enum_getter',0x503768,0x34),
      ('replay_picker_switch',0x5026e0,0x28),('lv_picker_switch',0x51ceb4,0x28)]

def load():
    b=STOCK.read_bytes()
    if len(b)!=11874544 or hashlib.sha256(b).hexdigest()!=SHA:
        raise SystemExit('stock identity mismatch')
    return b,segments(b)

def segments(b):
    phoff=struct.unpack_from('<Q',b,32)[0]
    segments=[struct.unpack_from('<IIQQQQQQ',b,phoff+i*56)
              for i in range(struct.unpack_from('<H',b,56)[0])]
    return [s for s in segments if s[0]==1]

def span(b,segments,address,size):
    offsets=[s[2]+address-s[3] for s in segments
             if s[3]<=address and address+size<=s[3]+s[5]]
    if len(offsets)!=1:raise ValueError(f'no unique file span at {address:#x}')
    return b[offsets[0]:offsets[0]+size]

def branch(address,b,kind='BL'):
    w=struct.unpack('<I',b)[0]
    opcode={'BL':0x94000000,'B':0x14000000}[kind]
    if w&0xfc000000!=opcode:raise ValueError('expected '+kind)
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
      native_tree_layout=dict(parent_vtable='0xb8f9b8',title_offset=20,list_vtable_offset=24,
        list_vtable='0xb8faa0',inner_vtable_offset=32,inner_vtable='0xc22908',
        sentinel_offset=40,sentinel_vtable='0xc22960',first_node_offset=48,last_node_offset=56,
        node_vtable='0xb8f958',node_payload_offset=24,first_child_vtable='0xb8fd40',first_dto_offset=24,
        evidence=[dict(va=hex(a),size=n,bytes=span(b,segments,a,n).hex()) for a,n in
          [(0x4e5744,0x80),(0x4ee870,0xb8),(0x4f0d88,0xf0),(0x595c30,0x34)]]),
      show_bridge=dict(va='0x4e12f8',stock_bytes='40003fd6',stock_instruction='blr x2',
        runtime_required_symbol='iq4_capture_mode_show_79',runtime_required_kind='BL',
        rule='strict stock neighbours plus exact decoded target == linked symbol'),
      native_ui_queue=dict(vtable='0xb91f48',manager_offset=456,manager_vtable='0xb8f358',
        manager_queue_offset=8,manager_must_be_initialized=True),
      native_numeric=dict(bytes=288,ctor='0x545600',manager_offset=176,panel_offset=216,
        adjustment_offset=264,adjustment_vtable_increment_offset=96,
        completion='iq4_manual_wb_refresh_ui_84',menu_event_offset=96,
        event_notify='0x70f2f8',item_enabled_offset=96,
        stepper_ctor='0x4d277c',stepper_bytes=232,stepper_vtable='0xb8c4a8',
        stepper_arrows=[1384,1383],stepper_callbacks=[344,352],
        stepper_center_offset=144,stepper_xy=[10,140],stepper_size=[780,100],
        value_label_stretch_flags=15,value_font_id=5,title_id_cleared=True,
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
        stock_draw='0x4add30',fill='0x46f370',transparent_offset=64,
        background_colour_offset=144,visibility_guard_offset=156,visible_offset=157),
      native_grid=dict(ctor='0x507c68',bytes=176,vtable='0xb96820',property_offset=128,
        presentation_index_offset=136,panel_offset=144,icon_offset=160,
        panel_vtable='0xb84aa0',parent_offset=8,child_vtable='0xb848f0',icon_image_offset=136,
        custom3_image=679,resource_map='0xb91718',custom3_label=116,
        constructor_abi=['x0 cell','x1 DTO','w2 presentation index','x3 style','x4 icon mapping','w5 secondary'],
        image_ctor='0x4adc18',panel_attach='0x507e4c',cell_attach='0x507e74',
        evidence=[dict(va=hex(a),size=n,bytes=span(b,segments,a,n).hex()) for a,n in
          [(0x508618,0x3c),(0x4ed9f8,0x24),(0x4eee04,4),(0x4adc18,0x114)]]))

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

def linked_audit(user,report,require_hooks=False):
    """Compare runtime windows against the actual patched image, not mocks."""
    b=user.read_bytes();s=segments(b);j=json.loads(report.read_text())
    digest=hashlib.sha256(b).hexdigest()
    assert digest==j['candidate_sha256'] and len(b)==j['candidate_bytes']
    assert j['baseline_sha256']==SHA and j['baseline_bytes']==11874544
    hooks=j['hooks']+j.get('auxiliary_hooks',[])
    # A re-read of the historical image must verify its frozen windows and
    # counts, rather than relabel the current enlarged contract as old proof.
    windows=PINS
    if not require_hooks and digest==LEGACY_SHA:
        windows=[(p.get('name','legacy'),int(p['va'],16),p['size'])
                 for p in json.loads(LEGACY_AUDIT.read_text())['audited_runtime_pins']]
    shared=[]
    for name,va,size in windows:
        collisions=[h for h in hooks if va<h['va']+4 and h['va']<va+size]
        actual=span(b,s,va,size);original=span(*load(),va,size)
        if not collisions:
            assert actual==original, (name,'patched runtime window differs')
            continue
        # Preserve every byte in the old window, substituting only the one
        # complete declared B to this build's own symbol. No broad exclusion.
        assert len(collisions)==1 and name in ('text_draw','icon_draw'), (name,'unexpected runtime hook overlap',collisions)
        site,old,symbol=SHARED_LABEL_BRANCH if name=='text_draw' else SHARED_ICON_BRANCH
        h=collisions[0]
        assert h['va']==site and va<=site and site+4<=va+size, (name,'partial/foreign runtime hook')
        assert h['symbol']==symbol and h['old_bytes']==old and h.get('branch_kind','BL')=='B'
        at=site-va;instruction=actual[at:at+4]
        assert original[at:at+4].hex()==old and h['new_bytes']==instruction.hex()
        target=branch(site,instruction,'B')
        assert target==h['new_target']==j['own_symbols'][symbol], (name,'shared B target mismatch')
        assert actual[:at]==original[:at] and actual[at+4:]==original[at+4:], (name,'shared B neighbour mismatch')
        shared.append(dict(window=name,va=hex(site),kind='B',symbol=symbol,
                           original=old,actual=instruction.hex(),target=hex(target)))
    va,old,symbol=SHOW_BRIDGE
    registered=[h for h in hooks if h['va']==va]
    assert len(registered)==1
    hook=registered[0];data=span(b,s,va,4)
    assert hook['symbol']==symbol and hook['old_bytes']==old and hook['new_bytes']==data.hex()
    target=branch(va,data)
    assert target==hook['new_target']==j['own_symbols'][symbol]
    # The old all-stock window fails at the registered instruction only.
    old_window=span(*load(),0x4e12c8,0x38);new_window=span(b,s,0x4e12c8,0x38)
    mismatches=[hex(0x4e12c8+i) for i,(x,y) in enumerate(zip(old_window,new_window)) if x!=y]
    assert mismatches and all(va<=int(x,16)<va+4 for x in mismatches)
    for name,site,original,callee,sym,arity in HOOKS:
        rows=[h for h in hooks if h['va']==site]
        if not rows and not require_hooks:continue # 7.0.12 predates the grid fix.
        assert len(rows)==1,(name,'missing/duplicated integration hook')
        h=rows[0];actual=span(b,s,site,4)
        assert h['symbol']==sym and h['old_bytes']==original and actual.hex()==h['new_bytes']
        assert branch(site,actual)==j['own_symbols'][sym]==h['new_target']
    result=dict(user_sha256=digest,user_bytes=len(b),registered_hooks=len(hooks),
        strict_runtime_pins=len(windows),runtime_pin_hook_intersections=shared,
        bridge_va=hex(va),bridge_bytes=data.hex(),bridge_target=hex(target),bridge_symbol=symbol,
        legacy_stock_window_would_reject=True,legacy_mismatch_addresses=mismatches,
        runtime_contract_passed=True)
    return result,new_window,target

def frozen_legacy():
    """Keep a real prior image audit usable without retaining the entire ELF."""
    audit=json.loads(LEGACY_AUDIT.read_text())
    assert audit['user_sha256']==LEGACY_SHA and audit['user_bytes']==14421856
    assert audit['bridge_symbol']==SHOW_BRIDGE[2] and audit['bridge_va']==hex(SHOW_BRIDGE[0])
    window=bytes.fromhex(audit['show_window']);target=int(audit['bridge_target'],16)
    assert len(window)==0x38 and window[0x30:0x34].hex()==audit['bridge_bytes']=='4af3f994'
    assert branch(SHOW_BRIDGE[0],window[0x30:0x34])==target==0x435e020
    b,s=load();stock=span(b,s,0x4e12c8,0x38)
    assert window[:0x30]==stock[:0x30] and window[0x34:]==stock[0x34:]
    assert audit['legacy_stock_window_would_reject'] and audit['runtime_contract_passed']
    assert audit['runtime_pin_hook_intersections']==[] and audit['registered_hooks']==94
    for saved in audit['audited_runtime_pins']:
        data=span(b,s,int(saved['va'],16),saved['size'])
        assert hashlib.sha256(data).hexdigest()==saved['sha256']
    # This frozen record was produced after reading the actual final image.
    # It is not relabeled as a fresh full-ELF audit when that file is absent.
    summary={key:audit[key] for key in ['user_sha256','user_bytes','registered_hooks','strict_runtime_pins',
      'runtime_pin_hook_intersections','bridge_va','bridge_bytes','bridge_target','bridge_symbol',
      'legacy_stock_window_would_reject','legacy_mismatch_addresses','runtime_contract_passed']}
    return summary,window,target

def fixture_header(window,target):
    lines=['/* Exact 7.0.12 final User bytes; generated by check_ui.py --write. */',
        '#ifndef IQ4_MANUAL_WB_LINKED_USER_FIXTURE84_H','#define IQ4_MANUAL_WB_LINKED_USER_FIXTURE84_H',
        f'static const uintptr_t ui84_fixture_show_target={hex(target)};',
        'static const unsigned char ui84_fixture_show_window[]={']
    for o in range(0,len(window),16):lines.append('  '+','.join(f'0x{x:02x}' for x in window[o:o+16])+',')
    return '\n'.join(lines+['};','#endif',''])

def main():
    parser=argparse.ArgumentParser(description=__doc__);parser.add_argument('--write',action='store_true')
    parser.add_argument('--user',type=Path,help='also validate all current hooks and runtime pins in a final User')
    parser.add_argument('--link-report',type=Path,help='LINK_REPORT for --user (defaults to same directory)')
    parser.add_argument('--legacy-user',type=Path,help='optionally re-read the frozen 7.0.12 User for regression')
    parser.add_argument('--legacy-link-report',type=Path,help='LINK_REPORT for --legacy-user')
    a=parser.parse_args()
    b,s=load();c=contract(b,s)
    legacy,window,target=frozen_legacy()
    if a.legacy_user:
        report=a.legacy_link_report or a.legacy_user.with_name('LINK_REPORT.json')
        rechecked,w,t=linked_audit(a.legacy_user,report)
        assert rechecked==legacy and w==window and t==target
        assert hashlib.sha256(report.read_bytes()).hexdigest()==json.loads(LEGACY_AUDIT.read_text())['link_report_sha256']
        print('Optional 7.0.12 final User re-read verified: '+legacy['user_sha256'])
    elif a.legacy_link_report:parser.error('--legacy-link-report requires --legacy-user')
    c['7.0.12_runtime_regression']=legacy
    h=header(c);j=json.dumps(c,ensure_ascii=False,indent=2)+'\n';fixture=fixture_header(window,target)
    if a.write:
        PINFILE.write_text(h);EVIDENCE.parent.mkdir(parents=True,exist_ok=True);EVIDENCE.write_text(j)
        assert FIXTURE.read_text()==fixture, 'Frozen prior User fixture must not change'
    else:
        if PINFILE.read_text()!=h or EVIDENCE.read_text()!=j or FIXTURE.read_text()!=fixture:
            raise SystemExit('UI pins/revision evidence/actual User fixture stale')
    manifest=json.loads((ROOT/'tools/repro/production_spec.json').read_text())
    def dictionaries(value):
        if isinstance(value,dict):
            yield value
            for v in value.values():yield from dictionaries(v)
        elif isinstance(value,list):
            for v in value:yield from dictionaries(v)
    registered=[x for x in dictionaries(manifest) if x.get('va')==SHOW_BRIDGE[0] and 'target_symbol' in x]
    assert registered and all(x['target_symbol']==SHOW_BRIDGE[2] and x['old_hex']==SHOW_BRIDGE[1]
        and x['branch_kind']=='BL' for x in registered)
    assert span(b,s,SHOW_BRIDGE[0],4).hex()==SHOW_BRIDGE[1]
    if a.user:
        current,_,_=linked_audit(a.user,a.link_report or a.user.with_name('LINK_REPORT.json'),True)
        print('Final User runtime pins and UI hooks verified: '+current['user_sha256'])
    elif a.link_report:parser.error('--link-report requires --user')
    # Static ABI conditions that distinguish correct native controls from menu-only mocks.
    assert struct.unpack('<Q',span(b,s,0xb848f0+0xa0,8))[0]==0x4add30
    assert struct.unpack('<Q',span(b,s,0xb86c20+0x50,8))[0]==0x70c6c8
    assert span(b,s,0x70c770,4).hex()=='010400f9'
    assert struct.unpack('<Q',span(b,s,0xb8f9b8+0x70,8))[0]==0x4e6004
    assert struct.unpack('<Q',span(b,s,0xb90748+0x60,8))[0]==0x4e9e28
    assert struct.unpack('<Q',span(b,s,0xbbb8c8+0x90,8))[0]==0x5aef54
    row=span(b,s,0xf51fb8+8*24,24)
    assert struct.unpack_from('<I',row)[0]==116 and struct.unpack_from('<I',row,16)[0]==7
    icon_map=struct.iter_unpack('<II',span(b,s,0xb91718,11*8))
    assert dict(icon_map)[116]==679
    # Actual stores/constructor calls establishing the layout modeled by tests.
    assert span(b,s,0x507cc0,4).hex()=='014000f9' # DTO at cell+0x80
    assert span(b,s,0x507ccc,4).hex()=='018800b9' # index at cell+0x88
    assert span(b,s,0x507d60,4).hex()=='134800f9' # panel at cell+0x90
    assert span(b,s,0x507e08,4).hex()=='135000f9' # icon at cell+0xa0
    assert branch(0x507e74,span(b,s,0x507e74,4))==0x4ab898
    assert span(b,s,0x4edc44,4).hex()=='13e400f9' # manager at queue+0x1c8
    assert span(b,s,0x70fe64,4).hex()=='010400f9' # queue at observer/manager+8
    source=Path(__file__).with_name('ui.cpp').read_text()
    assert '0x4fa65c' in source and '0x4fa66c' not in source
    assert 'iq4_manual_wb_apply_84' in source and source.count('iq4_manual_wb_apply_84(')==1
    print(f'Manual WB UI: {len(c["hooks"])} exact BL hooks; {len(c["pins"])} native pins verified ({SHA}).')
if __name__=='__main__':main()
