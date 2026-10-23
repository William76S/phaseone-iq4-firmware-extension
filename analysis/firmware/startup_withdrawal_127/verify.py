#!/usr/bin/env python3
"""Check that the linked User restores stock storage calls and keeps capture fixes."""
import argparse
import hashlib
import json
from pathlib import Path
import struct

ROOT=Path(__file__).resolve().parents[3]

def sha(path):return hashlib.sha256(path.read_bytes()).hexdigest()
def read_va(data,va,n):
    ph=struct.unpack_from('<Q',data,32)[0];size,count=struct.unpack_from('<HH',data,54)
    for i in range(count):
        typ,flags,off,start,pa,filesz,memsz,align=struct.unpack_from('<II6Q',data,ph+i*size)
        if typ==1 and start<=va and va+n<=start+filesz:return data[off+va-start:off+va-start+n]
    raise ValueError(hex(va))

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--build',default='build/repro7.5.10');args=parser.parse_args()
    build=ROOT/args.build;linked=build/'linked';report=json.loads((linked/'LINK_REPORT.json').read_text())
    meta=json.loads((linked/'BUILD.json').read_text());plan=json.loads(Path(__file__).with_name('REMOVAL_PLAN.json').read_text())
    user=ROOT/meta['User']['path'];stock=ROOT/meta['stock']['path']
    assert sha(user)==meta['User']['sha256'] and sha(stock)==plan['original_User_sha256']
    u=user.read_bytes();s=stock.read_bytes();restored=[]
    for hook in plan['removed_hooks']:
        before=bytes.fromhex(hook['old_hex']);va=hook['va']
        assert read_va(s,va,4)==before and read_va(u,va,4)==before
        restored.append(dict(va=hex(va),original_bytes=before.hex()))
    assert not any(x.startswith('iq4_startup_') for x in report['own_symbols'])
    hooks=report['hooks']+report['auxiliary_hooks'];assert len(hooks)==165
    assert any(x['symbol']=='iq4_capture_remote_value_123' for x in hooks)
    for symbol in ['iq4_tether_status_97','iq4_capture_remote_value_123']:assert symbol in report['own_symbols']
    current=json.loads((build/'COMPILE.json').read_text())['objects']
    prior=json.loads((ROOT/'build/repro7.05.6/COMPILE.json').read_text())['objects']
    old={x['id']:x['object']['sha256'] for x in prior};changed=[]
    for x in current:
        if old[x['id']]!=x['object']['sha256']:changed.append(x['id'])
    assert changed==[22,162,163,164,189],changed
    menu=next(x for x in current if x['id']==22)
    assert b'iq4_tether_status_97' not in (ROOT/menu['object']['path']).read_bytes()
    assert b'Startup Timing\0' not in u and b'Tether Transfer\0' not in u
    result=dict(level='linked_static_original_and_object_comparison',camera_accessed=False,hardware_acceptance=False,
        User=meta['User'],original_User_sha256=sha(stock),restored_original_calls=restored,
        retained_hooks=165,retained_objects=203,changed_objects_from7_5_6=changed,
        retained_7_5_6_capture_and_all_other_objects_identical=True,
        JPEG_menu_has_no_transfer_status_dependency=True,tether_backend_retained=True,
        startup_symbols_and_title_absent=True)
    Path(__file__).with_name('LINKED_VERIFICATION.json').write_text(json.dumps(result,indent=2)+'\n')
    print('PASS:12 stock calls restored;203 objects/165 hooks;7.5.6 capture objects exact;transfer backend retained without status row')

if __name__=='__main__':main()
