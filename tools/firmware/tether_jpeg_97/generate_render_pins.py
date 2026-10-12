#!/usr/bin/env python3
"""Regenerate renderer pins only from the hash-bound stock User ELF."""
from pathlib import Path
import hashlib,struct
root=Path(__file__).resolve().parents[3]
d=(root/'analysis/firmware/extracted/P1Linux_6.03.21.bin').read_bytes()
assert hashlib.sha256(d).hexdigest()=='9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb'
phoff=struct.unpack_from('<Q',d,32)[0];psz,pnum=struct.unpack_from('<HH',d,54)
ps=[struct.unpack_from('<IIQQQQQQ',d,phoff+i*psz) for i in range(pnum)]
def span(va,n):
 for p in ps:
  if p[0]==1 and p[3]<=va and va+n<=p[3]+p[5]:return d[p[2]+va-p[3]:p[2]+va-p[3]+n]
 raise ValueError(hex(va))
ranges=[(0x98cf48,0x4c),(0x98cf94,0x8c),(0x98d0d8,0x104),(0x98d62c,0x54),(0x98d680,0x2d0),(0x98ddac,0x48),(0x98de78,0x58),(0x98def0,0x6c),(0xdce100,0x58),(0x4979d0,0x70),(0x497a9c,0x5c)]
o=['#ifndef IQ4_TETHER_RENDER_PINS97_H','#define IQ4_TETHER_RENDER_PINS97_H','/* Stock User SHA2569b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb.',' * Exact codec construction/encode/unwind,0x480 delete extent, VT and IFMtry-lock.',' * Shared renderer additionally verifies its complete RAW/request/consumer pins. */','struct TetherRenderPin97 {uintptr_t va;size_t bytes;const unsigned char *data;};']
for i,(va,n) in enumerate(ranges):
 b=span(va,n);o+=['static const unsigned char TetherRenderBytes97_%d[]={'%i]
 for k in range(0,n,16):o+=['    '+','.join('0x%02x'%v for v in b[k:k+16])+',']
 o+=['};']
o+=['static const TetherRenderPin97 TetherRenderPins97[]={']
for i,(va,n) in enumerate(ranges):o+=['    {0x%x,%d,TetherRenderBytes97_%d},'%(va,n,i)]
o+=['};','#endif']
(root/'tools/firmware/tether_jpeg_97/render_pins.h').write_text('\n'.join(o)+'\n')

import json
(root/'tools/firmware/tether_jpeg_97/render_ranges.json').write_text(json.dumps({'input_sha256':hashlib.sha256(d).hexdigest(),'ranges':[dict(va=hex(va),size=n,sha256=hashlib.sha256(span(va,n)).hexdigest()) for va,n in ranges]},indent=2)+'\n')
