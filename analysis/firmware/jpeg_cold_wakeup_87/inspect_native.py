#!/usr/bin/env python3
"""Read-only exact-stock proof for cold JPEG scheduling and pair flags."""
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
 def words(va,expected):assert span(va,4*len(expected))==struct.pack('<'+'I'*len(expected),*expected),hex(va)
 # The task requests timeout zero; its caller immediately uses the result.
 words(0x8e0c28,[0xf94017e0,0x52800001,0x97f8cb07,0xf9001be0,0xf9401be0,0x97f8bc60])
 # Native scan selector treats both SD RAW (4) and JPEG (16) as SD fs/dir.
 words(0x4935dc,[0xb9402be0,0x7100101f,0x540000c0,0x7100401f,0x54000080,0x7100081f,0x54000120])
 words(0x4935fc,[0xf9401fe0,0xf943d000,0xf9010fe0,0xf9401fe0,0xf943d800,0xf9012fe0])
 # Native matching-basename path ORs the requested presence bit into +0xe.
 words(0x4938a8,[0x39403801,0x13001c22,0xb9402be1,0x13001c21,0x2a010041,0x13001c21,0x12001c21,0x39003801])
 windows=[]
 for role,va,n in [('worker_wait_and_consumer',0x8e0c28,0x18),('native_SD_JPEG_selector',0x4935dc,0x80),('native_pair_match_and_presence',0x493828,0xa4),('native_refresh_notification',0x492d30,0x70)]:
  windows.append(dict(role=role,va=hex(va),bytes=n,sha256=hashlib.sha256(span(va,n)).hexdigest()))
 return dict(stock_sha256=BASE_SHA,windows=windows,checks='passed',level='static',camera_accessed=False,
  limitations='Does not execute the camera scheduler or prove hardware replay acceptance.')
if __name__=='__main__':print(json.dumps(audit(),indent=2))
