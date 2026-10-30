#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-only
"""Extract unchanged numerical TS functions for Node's native type stripping.

Does not execute firmware patch/install functions or rewrite the reference.
"""
from pathlib import Path
import argparse


def main():
    p = argparse.ArgumentParser()
    p.add_argument('output', type=Path)
    a = p.parse_args()
    root = Path(__file__).resolve().parents[3]
    source = (root / 'third_party/ricoh-grmod-halation-12c58a5d/core/src/fw/aspect/halation.ts').read_text()
    upper = source[source.index('export const HALATION ='):source.index('export function halationModule()')]
    lower = source[source.index('const c8 ='):]
    driver = '''
import {readFileSync, writeFileSync} from 'node:fs';
const args=process.argv.slice(2);
if(args[0]==='tables') {
 writeFileSync(args[1],new Uint8Array(PLAIN_LIGHT.table.buffer));
 const a=halationLut('red'), b=halationLut('white').subarray(0,LUT_N);
 const out=new Uint8Array(a.length+b.length);out.set(a);out.set(b,a.length);writeFileSync(args[2],out);
} else {
 const [input,output,W,H,L,colour]=args;
 const w=Number(W),h=Number(H),level=Number(L) as HalationLevel;
 const data=readFileSync(input), Y=new Uint8Array(data.subarray(0,w*h)), C=new Uint8Array(data.subarray(w*h));
 halateYcc(Y,C,w,h,level,PLAIN_LIGHT,colour==='bloom'?'white':'red');
 const out=new Uint8Array(2*w*h);out.set(Y);out.set(C,w*h);writeFileSync(output,out);
}
'''
    a.output.parent.mkdir(parents=True, exist_ok=True)
    a.output.write_text('// SPDX-License-Identifier: GPL-2.0-only\n' + upper + lower + driver)


if __name__ == '__main__':
    main()
