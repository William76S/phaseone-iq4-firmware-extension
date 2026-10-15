#!/usr/bin/env python3
"""Check portrait capture pins against exact original and current hook list.

Read-only except the requested output JSON. No firmware patching/device I/O.
"""
from pathlib import Path
import argparse, ast, hashlib, importlib.util, json, struct
ROOT=Path(__file__).resolve().parents[3]
SHA='9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb'
def main():
 ap=argparse.ArgumentParser(description=__doc__);ap.add_argument('--output',type=Path);args=ap.parse_args()
 stock=(ROOT/'analysis/firmware/extracted/P1Linux_6.03.21.bin').read_bytes();assert len(stock)==11874544 and hashlib.sha256(stock).hexdigest()==SHA
 off=struct.unpack_from('<Q',stock,32)[0];size,count=struct.unpack_from('<HH',stock,54)
 ph=[struct.unpack_from('<IIQQQQQQ',stock,off+i*size)for i in range(count)]
 def span(va,n):
  for p in ph:
   if p[0]==1 and p[3]<=va and va+n<=p[3]+p[5]:
    start=p[2]+va-p[3];return stock[start:start+n]
  raise ValueError(hex(va))
 path=ROOT/'tools/firmware/f1_f3_f4_user_integration_05/verify_runtime_pins.py'
 spec=importlib.util.spec_from_file_location('pin_parse_101',path);module=importlib.util.module_from_spec(spec);spec.loader.exec_module(module)
 header=ROOT/'tools/firmware/perspective_90/capture_pins.h';actual=module.parse(header)
 generator=ROOT/'tools/firmware/perspective_90/make_capture_pins.py'
 tree=ast.parse(generator.read_text());windows=next(ast.literal_eval(n.value)for n in tree.body if isinstance(n,ast.Assign)and any(isinstance(x,ast.Name)and x.id=='WINDOWS'for x in n.targets))
 assert[(va,len(raw))for va,raw in actual]==windows
 build_spec=ROOT/'tools/repro/production_spec.json';production=json.loads(build_spec.read_text());hooks=production['BL_hooks']+production['auxiliary_hooks']
 findings=[]
 for va,raw in actual:
  assert 0<len(raw)<=64 and raw==span(va,len(raw))
  conflicts=[{'address':hex(h['va']),'symbol':h['target_symbol']}for h in hooks if h['va']<va+len(raw)and h['va']+4>va]
  assert not conflicts,(hex(va),conflicts)
  findings.append({'address':hex(va),'bytes':len(raw),'sha256':hashlib.sha256(raw).hexdigest(),'matches_stock':True,'hook_conflicts':conflicts})
 record={'verification_level':'read-only static pin and hook-closure audit','camera_accessed':False,'hardware_acceptance':False,
  'stock_sha256':SHA,'headers':[{'path':str(p.relative_to(ROOT)),'sha256':hashlib.sha256(p.read_bytes()).hexdigest()}for p in[header,generator]],
  'production_spec_sha256':hashlib.sha256(build_spec.read_bytes()).hexdigest(),'current_hook_count':len(hooks),'windows':findings,'all_passed':True}
 if args.output:args.output.write_text(json.dumps(record,indent=2)+'\n')
 print(f'PASS {len(windows)} original capture/orientation pin windows <=64 bytes; no overlap with {len(hooks)} current hooks')
if __name__=='__main__':main()
