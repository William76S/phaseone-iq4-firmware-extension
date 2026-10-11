#!/usr/bin/env python3
"""Finite read-only proof of the exact native card-directory enumeration ABI.

Python standard library only. Never executes stock User or accesses a camera.
"""
from __future__ import annotations
import argparse
import hashlib
import json
from pathlib import Path
import struct
import sys

ROOT = Path(__file__).resolve().parents[3]
sys.path.insert(0, str(ROOT / "tools/firmware/f1_user_elf_append_03"))
from elf_append import Elf, BASE_SHA, BASE_SIZE

WINDOWS = (
 ("find_first_stat_and_open_contract",0x826010,0x70,"7d68b2669a3b8d02defde97da4f907ddcee23f09ab113a9b9d9b482ab62c16d9"),
 ("find_open_literal_path_resolve",0x826518,0x20,"4c0913a4f70ee97b350ba0ace1349c4fcf9edda37a3611d339bba842fe05aef3"),
 ("find_open_stat_return_zero",0x826568,0x54,"5f66980c00fc67e205d5bfcbc90de20ebc6514a3372c5bba7b23866a348e3585"),
 ("find_open_directory",0x8266b0,0x78,"3bedae6ec5bafe5f3a5e17bbdbbcb7f4dbc78139b2be9f7a078f3447649f965b"),
 ("next_readdir_handle",0x826098,0x38,"5c3af6a3ee80d7cd0fb333df62593620fc52129e7ad00c63e1eec5eead6057b5"),
 ("next_filename_copy",0x8260d8,0x30,"ad35ab562f48c43323b4f591f14032c49f50a9f7eda7ba1bc6d54f80b04daa2c"),
 ("next_size_type_timestamp",0x826328,0x40,"a5928a30f7c317d7b29582de1cb0b4e6254e2be28fb8122f037fd41fffa88f79"),
 ("original_current_directory_scan",0x4936ac,0x54,"1c8184ed9ce6b41cf26daf7f53ddb6d7eb83b88997e563e48d7efd9020c7a3c5"),
)
CALLS = ((0x826040,0x8264f8),(0x826528,0x827348),(0x826570,0x9ef138),
         (0x8266c0,0x40a070),(0x8260b0,0x40a610),(0x8263b0,0x409e90))


def audit(root: Path) -> dict:
 data=(root/"analysis/firmware/extracted/P1Linux_6.03.21.bin").read_bytes()
 assert len(data)==BASE_SIZE and hashlib.sha256(data).hexdigest()==BASE_SHA
 e=Elf(data,2)
 def span(va,n):
  offset=e.va_offset(va,n);return data[offset:offset+n]
 windows=[]
 for label,va,n,expected in WINDOWS:
  actual=hashlib.sha256(span(va,n)).hexdigest();assert actual==expected,(label,"pin changed")
  windows.append(dict(role=label,va=hex(va),bytes=n,sha256=actual))
 calls=[]
 for va,target in CALLS:
  opcode=struct.unpack("<I",span(va,4))[0];assert opcode>>26==0x25
  delta=opcode&0x3ffffff
  if delta&0x2000000:delta-=0x4000000
  assert va+delta*4==target;calls.append(dict(va=hex(va),target=hex(target)))
 # Resolve actual AArch64 PLT references through RELA symbol identities.
 symbols=e.symbols(e.index(".dynsym"));relas=e.section_bytes(e.index(".rela.plt"))
 relocations={}
 for at in range(0,len(relas),24):
  slot,info,_=struct.unpack_from("<QQq",relas,at);relocations[slot]=symbols[info>>32][6]
 def imported(va):
  adrp,load,_,branch=struct.unpack("<IIII",span(va,16))
  assert adrp&0x9f00001f==0x90000010 and load&0xffc003ff==0xf9400211 and branch==0xd61f0220
  immediate=((adrp>>29)&3)|(((adrp>>5)&0x7ffff)<<2)
  if immediate&0x100000:immediate-=0x200000
  slot=(va&~4095)+immediate*4096+((load>>10)&0xfff)*8
  return relocations[slot]
 imports=[]
 for va,name in ((0x40ad10,"__xstat"),(0x40a070,"opendir"),(0x40a610,"readdir"),(0x409e90,"closedir")):
  assert imported(va)==name;imports.append(dict(plt_va=hex(va),name=name))
 # The native scan formats only its selected current directory, with no glob.
 assert span(0xb7e978,3)==b"%s\0"
 # __xstat shim preserves the path and status arguments and sets ABI version 0.
 assert span(0x9ef138,16)==bytes.fromhex("e20301aae10300aa00008052f36ee817")
 # Real FindNext publishes all file fields used by the extension.
 fields={0x82609c:0xf940a000,0x826334:0xb9010401,0x826350:0x39042001,
         0x826358:0x91044000}
 for va,opcode in fields.items():assert struct.unpack("<I",span(va,4))[0]==opcode,hex(va)
 return dict(schema="iq4_native_cold_jpeg_directory_static_v1",result="PASS",level="static",
  camera_accessed=False,hardware_acceptance=False,input=dict(path="analysis/firmware/extracted/P1Linux_6.03.21.bin",bytes=len(data),sha256=BASE_SHA),
  windows=windows,calls=calls,imports=imports,
  directory_format="%s; exact selected directory, not a wildcard pattern",
  find_first="826010 calls 8264f8 with open=true; resolve exact path, __xstat literal path, opendir exact directory, then one FindNext; no glob expansion; opendir failure can still return 1, so FileInfo+140 must be nonzero",
  file_layout=dict(bytes=0x150,name=0,size=0x104,is_directory=0x108,timestamp=0x110,search_handle=0x140),
  boundaries="Current native-selected folder only; original RAW records are never synthesized/adopted/changed; native ABI and pins are static evidence, not camera acceptance")


def main():
 parser=argparse.ArgumentParser();parser.add_argument("--root",type=Path,default=ROOT);parser.add_argument("--output",type=Path);args=parser.parse_args()
 result=audit(args.root)
 if args.output:
  args.output.parent.mkdir(parents=True,exist_ok=True);args.output.write_text(json.dumps(result,indent=2)+"\n")
 print(f"PASS {len(result['windows'])} native cold scan windows; {len(result['calls'])} call targets; {len(result['imports'])} imported stat/directory identities; exact directory contract")

if __name__=="__main__":main()
