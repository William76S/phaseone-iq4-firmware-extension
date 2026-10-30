#!/usr/bin/env python3
"""Read-only stock evidence for pooled photo-node reassignment; no camera I/O."""
from pathlib import Path
import hashlib,json,struct,sys
ROOT=Path(__file__).resolve().parents[3]
sys.path.insert(0,str(ROOT/'tools/firmware/f1_user_elf_append_03'))
from elf_append import Elf,BASE_SHA,BASE_SIZE

def audit():
 data=(ROOT/'analysis/firmware/extracted/P1Linux_6.03.21.bin').read_bytes()
 assert len(data)==BASE_SIZE and hashlib.sha256(data).hexdigest()==BASE_SHA
 elf=Elf(data,2)
 def span(va,n):
  at=elf.va_offset(va,n);return data[at:at+n]
 def words(va,expected):
  assert span(va,4*len(expected))==struct.pack('<'+'I'*len(expected),*expected),hex(va)
 # Native catalog-node acquisition stores its returned node into record+0x20.
 words(0x48ea78,[0xf9401000,0xaa0003e1,0xaa1303e0,0x9410db3b])
 words(0x48ea94,[0xf9401fe0,0xf9400400,0xb9402fe1,0x9410d1e3])
 words(0x48eab4,[0xf9401be0,0x9400028e,0xf9001013])
 # Pool ownership is reference-counted, not a lifetime-stable catalog address.
 words(0x8c6e50,[0x9400011c,0xf94013e0,0xb9402000,0x11000401,0xf94013e0,0xb9002001])
 windows=[]
 for role,va,n in [('catalog_get_and_replace_node',0x48ea60,0x60),('native_pool_reuse',0x8c6d3c,0x190),('metadata_failure_record_flag',0x4890ec,0x3c)]:
  windows.append(dict(role=role,va=hex(va),bytes=n,sha256=hashlib.sha256(span(va,n)).hexdigest()))
 return dict(level='static',stock_sha256=BASE_SHA,windows=windows,checks='passed',camera_accessed=False,
  limitation='The user symptom is not independently reproduced on hardware; the stale-node failure is reproduced with production code and modeled native pools.')
if __name__=='__main__':print(json.dumps(audit(),indent=2))
