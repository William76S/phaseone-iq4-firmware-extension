#!/usr/bin/env python3
"""Regenerate narrowly scoped IQP worker ABI pins from the exact stock ELF."""
import hashlib, importlib.util, pathlib, sys
root = pathlib.Path(__file__).resolve().parents[3]
spec = importlib.util.spec_from_file_location('elf', root/'tools/firmware/f1_user_elf_append_03/elf_append.py')
m = importlib.util.module_from_spec(spec);sys.modules[spec.name]=m;spec.loader.exec_module(m)
source = pathlib.Path(sys.argv[1]) if len(sys.argv)>1 else root/'analysis/firmware/extracted/P1Linux_6.03.21.bin'
data=source.read_bytes()
assert hashlib.sha256(data).hexdigest()=='9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb'
# No patched callsite is included in runtime original-code checks.
ranges=[(0x8de410,12),(0x8de47c,60),(0x8de4bc,32),(0x8dbfa0,8),
 (0x8dbfac,20),(0x8dbbf4,40),(0x8dc024,16),(0x8dcc8c,12),
 (0x8dcda0,24),(0x85f538,16),(0x42f9ec,64),(0x8dcf98,20),
 (0x41e040,8),(0x8c5370,24),(0x8c631c,68)]
# ELF sections are deliberately avoided: program headers describe mapped VAs.
import struct
phoff=struct.unpack_from('<Q',data,32)[0];ents,num=struct.unpack_from('<HH',data,54)
segs=[]
for i in range(num):
 typ,flags,off,va,pa,fs,ms,align=struct.unpack_from('<IIQQQQQQ',data,phoff+i*ents)
 if typ==1:segs.append((va,off,fs))
def get(va,n):
 for base,off,size in segs:
  if base<=va and va+n<=base+size:return data[off+va-base:off+va-base+n]
 raise ValueError(hex(va))
out=['#pragma once','#include <stdint.h>','#include <stddef.h>',
 'struct TetherRouterPin97 {uintptr_t va;size_t size;const unsigned char *bytes;};']
for i,(va,n) in enumerate(ranges):out.append('static const unsigned char tr97_%d[]={%s};'%(i,','.join('0x%02x'%b for b in get(va,n))))
out.append('static const TetherRouterPin97 tether_router_pins97[]={')
for i,(va,n) in enumerate(ranges):out.append('{0x%x,%d,tr97_%d},'%(va,n,i))
out.append('};')
pathlib.Path(__file__).with_name('router_pins.h').write_text('\n'.join(out)+'\n')
