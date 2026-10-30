#!/usr/bin/env python3
"""Execute the actual linked ARM64 film-grain routine in Unicorn; never a camera.

Heap and memcpy/memset/free are bounded host substitutes at the exact original
PLT aliases. This verifies target code/relocations/numerics, not target timing.
"""
import argparse
import ctypes as C
import hashlib
import json
from pathlib import Path
import struct
from unicorn import Uc, UC_ARCH_ARM64, UC_MODE_ARM, UC_HOOK_CODE
from unicorn.arm64_const import *

ROOT=Path(__file__).resolve().parents[3]


def sha(b):return hashlib.sha256(b).hexdigest()


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--build',type=Path,default=Path('build/repro7.05.19'))
    parser.add_argument('--out',type=Path,default=Path(__file__).with_name('TARGET.json'))
    args=parser.parse_args();base=ROOT/args.build
    build=json.loads((base/'linked/BUILD.json').read_text())
    link=json.loads((base/'linked/LINK_REPORT.json').read_text())
    spec=json.loads((base/'INPUTS.json').read_text())
    user=(ROOT/build['User']['path']).read_bytes();assert sha(user)==build['User']['sha256']==link['candidate_sha256']
    entry=link['own_symbols']['iq4_grain_rgb_143']
    aliases={v['symbol']:v['va'] for v in spec['aliases'] if v['symbol'] in ('malloc','free','memcpy','memset')}
    assert len(aliases)==4
    ph=struct.unpack_from('<Q',user,32)[0];num=struct.unpack_from('<H',user,56)[0]
    segments=[struct.unpack_from('<II6Q',user,ph+i*56) for i in range(num)]
    segments=[s for s in segments if s[0]==1]
    lib=C.CDLL(str(ROOT/'build/grain143/libgrain.dylib'));fn=lib.iq4_grain_rgb_143
    fn.argtypes=[C.c_uint64,C.c_void_p,C.c_size_t,C.c_size_t,C.c_void_p,C.c_size_t,C.c_size_t,C.c_uint32,C.c_uint32,C.c_void_p]
    fn.restype=C.c_int;results=[]
    for name,w,h,cfg,fail in [('off',31,17,0,False),('fine',192,128,(143<<32)|2,False),
                             ('coarse',192,128,(143<<32)|6,False),('filament_partial_edges',2050,17,(144<<32)|3,False),
                             ('portrait_odd_stride',129,193,(145<<32)|7,False),('allocation_failure',32,24,(146<<32)|2,True)]:
        stride=w*3+5;n=stride*h;source=bytearray([0x99])*n
        for y in range(h):
            for x in range(w):
                rgb=(255,255,255) if name.startswith('filament') and x==999 and y&1 else ((x*13+y*29)%256,(x*31+y*7)%256,(x*3+y*47)%256)
                source[y*stride+x*3:y*stride+x*3+3]=bytes(rgb)
        expected=(C.c_uint8*n)(*([0xa5]*n));buf=(C.c_uint8*n).from_buffer(source)
        host_result=3 if fail else fn(cfg,buf,n,stride,expected,n,stride,w,h,None)
        if fail:expected=(C.c_uint8*n)(*([0xa5]*n))
        u=Uc(UC_ARCH_ARM64,UC_MODE_ARM);ranges=[]
        for _,_,off,va,_,filesz,memsz,_ in sorted(segments,key=lambda s:s[3]):
            start,end=va&~4095,(va+memsz+4095)&~4095
            if ranges and start<=ranges[-1][1]:ranges[-1][1]=max(end,ranges[-1][1])
            else:ranges.append([start,end])
        for start,end in ranges:u.mem_map(start,end-start)
        for _,_,off,va,_,filesz,memsz,_ in segments:
            u.mem_write(va,user[off:off+filesz])
        src=0x20000000;dst=0x22000000;stack=0x24000000;heap=0x26000000;done=0x28000000
        for addr,size in ((src,(n+4095)&~4095),(dst,(n+4095)&~4095),(stack,0x10000),(heap,0x1000000),(done,4096)):u.mem_map(addr,size)
        u.mem_write(src,bytes(source));u.mem_write(dst,bytes([0xa5])*n)
        sp=stack+0xf000;u.mem_write(sp,struct.pack('<QQ',h,0))
        for reg,value in zip((UC_ARM64_REG_X0,UC_ARM64_REG_X1,UC_ARM64_REG_X2,UC_ARM64_REG_X3,UC_ARM64_REG_X4,UC_ARM64_REG_X5,UC_ARM64_REG_X6,UC_ARM64_REG_X7),(cfg,src,n,stride,dst,n,stride,w)):u.reg_write(reg,value)
        u.reg_write(UC_ARM64_REG_SP,sp);u.reg_write(UC_ARM64_REG_LR,done);u.reg_write(UC_ARM64_REG_CPACR_EL1,3<<20)
        allocations=[];freed=[];next_heap=heap

        def external(uc,address,size,symbol):
            nonlocal next_heap
            a,b,c=[uc.reg_read(r) for r in (UC_ARM64_REG_X0,UC_ARM64_REG_X1,UC_ARM64_REG_X2)]
            result=a
            if symbol=='malloc':
                assert 0<a<0x800000
                if fail:result=0
                else:
                    result=next_heap;next_heap+=(a+63)&~63;assert next_heap<heap+0x1000000
                    allocations.append((result,a));uc.mem_write(result,b'\xcc'*a)
            elif symbol=='free':
                assert not a or any(p==a for p,_ in allocations)
                if a:assert a not in freed;freed.append(a)
            elif symbol=='memcpy':assert c<=n+0x800000;uc.mem_write(a,bytes(uc.mem_read(b,c)))
            elif symbol=='memset':assert c<=0x800000;uc.mem_write(a,bytes([b&255])*c)
            uc.reg_write(UC_ARM64_REG_X0,result);uc.reg_write(UC_ARM64_REG_PC,uc.reg_read(UC_ARM64_REG_LR))

        for symbol,address in aliases.items():u.hook_add(UC_HOOK_CODE,external,user_data=symbol,begin=address,end=address)
        u.emu_start(entry,done,count=100000000)
        assert u.reg_read(UC_ARM64_REG_PC)==done,name
        value=u.reg_read(UC_ARM64_REG_X0)&0xffffffff;value=value-(1<<32) if value>>31 else value
        actual=bytes(u.mem_read(dst,n));assert value==host_result,(name,value,host_result)
        assert actual==bytes(expected),name
        assert bytes(u.mem_read(src,n))==source,name
        assert len(allocations)==len(freed),name
        results.append(dict(name=name,width=w,height=h,stride=stride,result=value,
                            output_sha256=sha(actual),allocation_bytes=[n for _,n in allocations],
                            all_released=True,host_target_bit_exact=True,source_unchanged=True))
        print('PASS linked ARM64',name,flush=True)
    title_cases=[]
    wrapper=link['own_symbols']['iq4_l10n_language_wrapper_70']
    helper=link['own_symbols']['iq4_l10n_title_text_70']
    resume=next(a['va'] for a in spec['aliases'] if a['symbol']=='iq4_stock_language_resume_70')
    for title in (0,115,116,117,1251,1252,1275,1276,1278,1279,1283,1284,1285,1286,1287):
        custom=title==116 or 1252<=title<=1286;expected=helper if custom else resume
        u.reg_write(UC_ARM64_REG_SP,sp);u.reg_write(UC_ARM64_REG_X0,src);u.reg_write(UC_ARM64_REG_X1,title)
        u.emu_start(wrapper,expected,count=100)
        assert u.reg_read(UC_ARM64_REG_PC)==expected,title
        assert u.reg_read(UC_ARM64_REG_SP)==sp-(0 if custom else 16),title
        assert u.reg_read(UC_ARM64_REG_X0)==src and u.reg_read(UC_ARM64_REG_X1)==title
        title_cases.append(dict(title=title,private_handler=custom,arguments_preserved=True))
    print('PASS linked ARM64 title dispatch, including LUT library and all glow and grain titles',flush=True)
    report=dict(evidence_level='host_ARM64_emulation_of_linked_User',User=build['User'],entry=hex(entry),
                aliases=aliases,cases=results,camera_accessed=False,target_hardware_timing=False,
                title_dispatch=title_cases,
                original_hooks=[h for h in spec['BL_hooks'] if any(t in h.get('target_symbol','') for t in ('iq4_stock_jpeg_encode_write','iq4_new_raw_enqueue','iq4_tether_store'))],
                limitations=['Heap/libc calls are host substitutes; this is not a camera boot or native memory-pressure test.',
                             'Native renderer, storage/UI and Capture One are not executed in this check.'])
    args.out.parent.mkdir(parents=True,exist_ok=True);args.out.write_text(json.dumps(report,indent=2)+'\n')


if __name__=='__main__':main()
