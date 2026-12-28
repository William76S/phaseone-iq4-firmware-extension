#!/usr/bin/env python3
"""Original pin windows; Exact registered branches and original-byte windows."""
from pathlib import Path
import argparse, hashlib, importlib.util, json, struct, sys
R=Path(__file__).resolve().parents[3]
def row(p):
 p=Path(p).resolve();b=p.read_bytes();return dict(path=str(p.relative_to(R)),bytes=len(b),sha256=hashlib.sha256(b).hexdigest())
def module(name,p):
 sp=importlib.util.spec_from_file_location(name,R/p);m=importlib.util.module_from_spec(sp);sys.modules[name]=m;sp.loader.exec_module(m);return m
def main():
 ap=argparse.ArgumentParser();ap.add_argument('--build',required=True);ap.add_argument('--header',action='append',required=True);a=ap.parse_args();out=R/a.build
 b=json.loads((out/'BUILD.json').read_text());s=json.loads((R/b['spec']['path']).read_text());r=json.loads((out/'LINK_REPORT.json').read_text())
 assert row(R/b['User']['path'])==b['User'] and row(R/b['stock']['path'])==b['stock']
 backend=module('pin77_elf','tools/firmware/f1_user_elf_append_03/elf_append.py');parser=module('pin77_parser','tools/firmware/f1_f3_f4_user_integration_05/verify_runtime_pins.py')
 elf=backend.Elf((R/b['User']['path']).read_bytes(),2);stock=backend.Elf((R/b['stock']['path']).read_bytes(),2)
 hooks={h['va']:h for h in r['hooks']+r['auxiliary_hooks']};expected={h['va']:h for h in s['BL_hooks']+s['auxiliary_hooks']};registered={x['hook']['va'] for delta in ['delta_from75','delta_from77','delta_from78','delta_from79','delta_from80','delta_from806','delta_from807','delta_from809','delta_from84','delta_from85','delta_from86','delta_from90','delta_from96','delta_from97','delta_from98','delta_from99','delta_from100','delta_from117','delta_from123','delta_from137','delta_from157'] for x in s.get(delta,{}).get('new_hooks',[])};new={va:expected[va]for va in registered}
 exceptions={}
 for va,h in new.items():
  linked=hooks[va];assert linked['symbol']==h['target_symbol'] and linked['old_bytes']==h['old_hex']
  n=elf.va_offset(va,4);o=stock.va_offset(va,4);code=elf.data[n:n+4];before=stock.data[o:o+4]
  assert before.hex()==h['old_hex'] and code.hex()==linked['new_bytes']
  w=struct.unpack('<I',code)[0];kind=h.get('branch_kind','BL');assert w&0xfc000000==(0x14000000 if kind=='B'else 0x94000000)
  im=w&0x3ffffff;im=im-(1<<26)if im&(1<<25)else im
  assert va+im*4==linked['new_target']==r['own_symbols'][h['target_symbol']]
  exceptions[va]=(before,code)
 groups=[];adjusted=[]
 for header in dict.fromkeys(a.header):
  p=R/header;windows=[]
  for va,expected in parser.parse(p):
   original=bytes(expected);wanted=bytearray(original);local=[]
   for at,(before,after)in exceptions.items():
    if va<=at<va+len(wanted):
     assert at+4<=va+len(wanted)
     assert original[at-va:at-va+4]==before,'Header did not bind original registered branch'
     wanted[at-va:at-va+4]=after;local.append(at)
   if local:
    off=stock.va_offset(va,len(original));assert stock.data[off:off+len(original)]==original
    adjusted.append(dict(header=header,va=hex(va),bytes=len(original),only_registered_branch_bytes=[hex(x)for x in local]))
   off=elf.va_offset(va,len(wanted));windows.append(dict(va=hex(va),bytes=len(wanted),matches=elf.data[off:off+len(wanted)]==wanted))
  groups.append(dict(header=row(p),windows=windows))
 report=dict(User=b['User'],groups=groups,total_windows=sum(len(g['windows'])for g in groups),all_match=all(w['matches']for g in groups for w in g['windows']),adjusted_windows=adjusted,registered_extension_hooks_verified=list(map(hex,new)),all_other_pin_bytes_original=True,static_only=True,target_executed=False)
 (out/'ORIGINAL_PIN_CHECK.json').write_text(json.dumps(report,indent=2)+'\n');assert report['all_match']
 print(report['total_windows'],'original windows and exact registered extension branches pass')
if __name__=='__main__':main()
