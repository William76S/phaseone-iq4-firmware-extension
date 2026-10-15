#!/usr/bin/env python3
"""Regenerate exact supported Delay shortcut icon ABI windows from the stock User."""
from pathlib import Path
import hashlib,json,struct
ROOT=Path(__file__).resolve().parents[3]

def main():
 p=Path(__file__).with_name('integration.json');contract=json.loads(p.read_text());data=(ROOT/'analysis/firmware/extracted/P1Linux_6.03.21.bin').read_bytes();sha=hashlib.sha256(data).hexdigest();assert sha==contract['input_sha256'] and len(data)==11874544
 po=struct.unpack_from('<Q',data,32)[0];ps,pn=struct.unpack_from('<HH',data,54);ss=[struct.unpack_from('<IIQQQQQQ',data,po+i*ps) for i in range(pn)]
 def span(a,n):
  offsets=[s[2]+a-s[3] for s in ss if s[0]==1 and s[3]<=a and a+n<=s[3]+s[5]];assert len(offsets)==1;return data[offsets[0]:offsets[0]+n]
 out=['#ifndef IQ4_DELAY_SHORTCUT_ICON_PINS108_H','#define IQ4_DELAY_SHORTCUT_ICON_PINS108_H','#include <stddef.h>','#include <stdint.h>','/* Exact original User SHA256 '+sha+'; patched BL checked separately. */','struct DelayShortcutIconPin108 {uintptr_t va;size_t size;const unsigned char *bytes;};']
 for i,r in enumerate(contract['ranges']):
  b=span(int(r['va'],0),r['size']);assert hashlib.sha256(b).hexdigest()==r['sha256'];out+=['/* '+r['name']+' */',f'static const unsigned char DelayShortcutIconBytes108_{i}[]={{']+['    '+','.join(f'0x{x:02x}' for x in b[k:k+16])+',' for k in range(0,len(b),16)]+['};']
 out+=['static const DelayShortcutIconPin108 delay_shortcut_icon_pins108[]={']+[f'    {{{r["va"]},{r["size"]},DelayShortcutIconBytes108_{i}}},' for i,r in enumerate(contract['ranges'])]+['};','#endif']
 for h in contract['hooks']:
  a=int(h['va'],0);old=span(a,4);assert old.hex()==h['oldhex'];w=int.from_bytes(old,'little');assert w&0xfc000000==0x94000000;delta=w&0x3ffffff;delta=delta-(1<<26) if delta&(1<<25) else delta;assert a+delta*4==int(h['original_target'],0)
 (ROOT/contract['new_pin_header']).write_text('\n'.join(out)+'\n');print(json.dumps({'windows':len(contract['ranges']),'hooks':len(contract['hooks'])}))
if __name__=='__main__':main()
