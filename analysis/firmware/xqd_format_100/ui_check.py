#!/usr/bin/env python3
"""Stock FormatDialog ABI and private lifecycle pins; no camera access."""
import hashlib,json,struct
from pathlib import Path
import capstone
ROOT=Path(__file__).resolve().parents[3]
p=ROOT/'analysis/firmware/extracted/P1Linux_6.03.21.bin';b=p.read_bytes()
sha='9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb'
assert hashlib.sha256(b).hexdigest()==sha
r=lambda a,n:b[a-0x400000:a-0x400000+n]
m=capstone.Cs(capstone.CS_ARCH_ARM64,capstone.CS_MODE_ARM)
calls={
 'xqd_ctor':(0x4f056c,0x524060,'bdce0094'),
 'sd_ctor':(0x4f0604,0x524060,'97ce0094'),
 'confirm_bool_set':(0x524a7c,0x4149b0,'cdbffb97'),
 'format_base_dtor':(0x524fbc,0x4f8f60,'e94fff97'),
 'xqd_format':(0x901f68,0x900e18,'acfbff97'),
 'sd_format':(0x46bb1c,0x900e18,'bf941294')}
# Use native bytes for the two previously audited format calls, then pin target.
for k in ['xqd_format','sd_format']:
 a,t,_=calls[k];calls[k]=(a,t,r(a,4).hex())
for a,t,h in calls.values():
 assert r(a,4).hex()==h
 q=next(m.disasm(r(a,4),a));assert q.mnemonic=='bl' and q.op_str=='#'+hex(t)
vt=0xb9bf98;head=vt-16;table=struct.unpack('<67Q',r(head,67*8))
assert table[:2]==(0,0xb9c288)
assert table[2+0x158//8]==0x5245d8
assert table[2+0x160//8]==0x524840
assert table[2+0x200//8]==0x524aa4
assert struct.unpack('<q',r(vt+0x208,8))[0]==-0x80
windows={'xqd_ctor_arguments':(0x4f0538,0x4f0574),'sd_ctor_arguments':(0x4f05d4,0x4f060c),
'ctor_header_and_group':(0x524060,0x524124),'show_entry':(0x5245d8,0x524624),
'hide':(0x524840,0x52485c),'confirm':(0x524a30,0x524aa4),
'completion':(0x524aa4,0x524b70),'destructors':(0x524f44,0x525034),
'xqd_available_construct':(0x427478,0x42754c),'removable_available_store':(0x8ff6c0,0x8ff6d8),'storage_group_fields':(0x5e37d0,0x5e3900),
'unsaved_dto':(0x70d220,0x70d284),'unsaved_getter':(0x414b28,0x414b5c),
'jpeg_retry_dispatch':(0x8e0f8c,0x8e10f4),'jpeg_retry_wrap':(0x8e0e94,0x8e0ed4)}
print(json.dumps({'evidence_level':'static exact-input ABI audit',
'input':{'name':p.name,'sha256':sha},
'calls':{k:{'address':hex(a),'target':hex(t),'old_hex':h} for k,(a,t,h) in calls.items()},
'constructor':{'arguments':['x0: this','x1: name string','x2: UI manager','x3: StorageDeviceEventGroup','x4: card label'],
'return_contract':'C++ constructor void; original factory ignores x0 and uses saved x19; do not depend on x0 being this',
'factory_timing':'startup constructs both reusable dialogs; not a user-open entry','object_bytes':0x2b8,'group_field':hex(0x238)},
'vtable':{'address':hex(vt),'header':hex(head),'clone_bytes':67*8,'function_slots':65,'sha256':hashlib.sha256(r(head,67*8)).hexdigest(),
'offset_to_top':table[0],'rtti':hex(table[1]),'show':{'slot':hex(0x158),'function':hex(0x5245d8),'abi':'void(this)'},
'hide':{'slot':hex(0x160),'function':hex(0x524840),'abi':'void(this)'},
'destructor_slots':[hex(table[2]),hex(table[3])],'secondary_tables_must_remain_original':True},
'storage_fields':{'group_vtable':'0xbca228','card_kind_byte':'0x13f3: XQD=2, SD=4','unsaved_images':'group+0x388','unsaved_images_vtable':'0xc22df8','unsaved_images_getter':'0x414b28','available':'group+0x468','present':'group+0x540','format_request':'group+0x7d8','format_done':'group+0x8b0','bool_dto_vtable':'0x9f18e0','bool_getter':'0x41497c'},
'show_gate':'Show reads UnsavedImages at group+0x388; nonzero follows original no-format warning and must not prevent pending JPEG save jobs',
'jpeg_retry':'Native dispatcher accepts result 7, retries same pending index up to 15 times with 600ms timer, then skips temporarily but retains pending256 and wraps to index0 later. An extension preflight must return 7 before Job::start/acquisition/pending retirement.',
'warning':'FormatDone can be retained from a previous operation; dialog state is UI state, not a proof of no filesystem work. Keep a separate confirmed/worker lifecycle.',
'windows':{k:{'start':hex(a),'end':hex(z),'sha256':hashlib.sha256(r(a,z-a)).hexdigest(),'bytes_hex':r(a,z-a).hex()} for k,(a,z) in windows.items()}},indent=2))
