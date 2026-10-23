#!/usr/bin/env python3
"""Exact stock FAT counter/cache evidence. --emulate uses kernel instructions
with memory fixtures and a counter stub; it never mounts or accesses a card.
"""
import argparse
import bisect
import importlib.util
import json
from pathlib import Path
import struct
import zipfile

ROOT=Path(__file__).resolve().parents[3]


def module(name,path):
    spec=importlib.util.spec_from_file_location(name,ROOT/path)
    m=importlib.util.module_from_spec(spec);spec.loader.exec_module(m);return m


def main():
    ap=argparse.ArgumentParser(description=__doc__);ap.add_argument('--emulate',action='store_true');args=ap.parse_args()
    cpu=module('cpu115','analysis/firmware/cpu_frequency_115/probe.py')
    with zipfile.ZipFile(ROOT/'inputs/stock/IQ4_6.03.18.fwr') as z:boot=z.read('Boot_4.00.13.bin')
    assert cpu.sha(boot)==cpu.BOOT_SHA
    p=struct.unpack_from('<16I',boot,0x11c0);k=boot[p[8]*4:p[8]*4+p[0]*4]
    assert cpu.sha(k)==cpu.KERNEL_SHA
    syms=cpu.symbols(k);by={s['name']:s['offset'] for s in syms};offsets=[s['offset'] for s in syms]
    assert by['fat_statfs']==0x2106b0 and by['fat_count_free_clusters']==0x20e468
    # Bind complete functions and the actual usefree/FSINFO branch; do not
    # identify a proprietary kernel solely from upstream source or its banner.
    functions=[]
    for name in ['fat_statfs','fat_count_free_clusters','fat_fill_super','fat_alloc_clusters','fat_free_clusters','fat_clusters_flush']:
        a=by[name];end=offsets[bisect.bisect_right(offsets,a)]
        functions.append(dict(name=name,offset=hex(a),bytes=end-a,sha256=cpu.sha(k[a:end])))
    # Check machine semantics with Capstone rather than an assumed structure.
    from capstone import Cs,CS_ARCH_ARM64,CS_MODE_LITTLE_ENDIAN
    md=Cs(CS_ARCH_ARM64,CS_MODE_LITTLE_ENDIAN)
    required=[(0x2106dc,'ldr','w3, [x21, #0xac]'),
              (0x2106fc,'ldr','w1, [x21, #0xb0]'),
              (0x210760,'bl','#0x20e468'),
              (0x211260,'tbz','w1, #2, #0x21126c'),
              (0x211268,'str','w1, [x19, #0xb0]'),
              (0x211270,'str','w1, [x19, #0xac]')]
    instructions=[]
    for a,mn,op in required:
        ins=next(md.disasm(k[a:a+4],a));assert (ins.mnemonic,ins.op_str)==(mn,op)
        instructions.append(dict(offset=hex(a),mnemonic=mn,args=op,before=k[a:a+4].hex()))
    u=(ROOT/'analysis/firmware/extracted/P1Linux_6.03.21.bin').read_bytes();assert cpu.sha(u)==cpu.USER_SHA
    assert cpu.elf_read(u,0x900c64,4)==bytes.fromhex('040080d2') # original mount data=NULL
    assert cpu.elf_read(u,0xdc3648,6)==b'df %s\0'
    report=dict(level='hash_bound_static_original',camera_accessed=False,kernel_modified=False,
        User_sha256=cpu.USER_SHA,Boot_sha256=cpu.BOOT_SHA,kernel_sha256=cpu.KERNEL_SHA,
        kernel_version='4.19.0-p1-iq4-82477-gff46069',functions=functions,instructions=instructions,
        native_capacity_import='statvfs at0x40b000; original LinuxFileSystem calls0x826bbc and0x826c74',
        inference='df delay can be the first FAT free-cluster scan; deleting df alone can move the same scan to the native capacity query. Firmware does not claim to have timed the individual kernel scan.',
        implementation='After native fsck, independently count actual FAT0 free entries on a readonly exclusively claimed unmounted XQD partition; compare against stable FSINFO and geometry, then select existing usefree only on exact agreement.',
        unchanged=['fsck command and repair','df command','native capacity publication','FAT allocation/free operations','RAW and Black Ref','Boot/FPGA/sensor components'],
        limitations=['device speedup not measured','2s budget checked between read syscalls; cannot preempt a blocked driver syscall','unknown/mismatch/read failure keeps original mount parameters'])
    out=Path(__file__).resolve().parent
    (out/'NATIVE_POLICY.json').write_text(json.dumps(report,indent=2)+'\n')
    if args.emulate:
        native=module('native96','analysis/firmware/low_latency_preparation_96/inspect_native.py')
        from unicorn.arm64_const import UC_ARM64_REG_X19,UC_ARM64_REG_X20,UC_ARM64_REG_X21
        class Image:
            data=k
            loads=[(1,5,0,0,0,len(k),len(k),4096)]
        cases=[]
        for free,valid,expected,recounts in [(0,1,0,0),(123,1,123,0),(0xffffffff,1,123,1),(123,0,123,1)]:
            em=native.Emulator(Image());em.allowed=[(0x2106b0,0x210770)]
            d,sb,sbi,bdev,buf=[native.OBJECTS+n for n in [0x1000,0x2000,0x3000,0x4000,0x5000]]
            for addr,value in [(d+0x68,sb),(sb+0x3f8,sbi),(sb+0xc0,bdev),(sb+0x60,0x4d44),(sbi+0x30,65527)]:em.put(addr,'<Q',value)
            em.put(sbi+4,'<I',65536);em.put(sbi+0xac,'<I',free);em.put(sbi+0xb0,'<I',valid)
            hits=[]
            def recount():
                hits.append(1);em.put(sbi+0xac,'<I',expected);em.put(sbi+0xb0,'<I',1);em.ret()
            em.stubs[0x20e468]=recount
            assert em.run(0x2106b0,d,buf)==0
            assert len(hits)==recounts and em.get(buf+0x20,'<Q')==expected
            cases.append(dict(free=free,valid=valid,available=expected,recount_calls=len(hits)))
        flags=[]
        for option in [0,4]:
            em=native.Emulator(Image());em.allowed=[(0x211230,0x211284)]
            sbi,bh,fsinfo=[native.OBJECTS+n for n in [0x1000,0x2000,0x3000]]
            em.put(bh+0x28,'<Q',fsinfo);em.put(fsinfo,'<I',0x41615252);em.put(fsinfo+0x1e4,'<I',0x61417272)
            em.put(fsinfo+0x1e8,'<I',123);em.put(fsinfo+0x1ec,'<I',2);em.put(sbi+0xe1,'<B',option)
            em.u.reg_write(UC_ARM64_REG_X19,sbi);em.u.reg_write(UC_ARM64_REG_X21,bh)
            em.stubs[0x1656c0]=lambda:em.ret()
            em.run(0x211230,bh,end=0x211284)
            assert em.get(sbi+0xb0,'<I')==bool(option) and em.get(sbi+0xac,'<I')==123
            flags.append(dict(usefree=bool(option),free_valid=em.get(sbi+0xb0,'<I')))
        result=dict(level='original_AArch64_execution_with_memory_fixtures',camera_accessed=False,
            kernel_sha256=cpu.KERNEL_SHA,statfs_cases=cases,FSINFO_import_cases=flags,
            limitation='No real filesystem, disk, driver latency, free-count scan, capture or throughput simulated; recount is an explicit stub.')
        (out/'NATIVE_EXECUTION.json').write_text(json.dumps(result,indent=2)+'\n')
    print(json.dumps(dict(static='PASS',emulated=args.emulate,functions=len(functions))))


if __name__=='__main__':main()
