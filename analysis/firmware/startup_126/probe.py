#!/usr/bin/env python3
"""Read-only audit of the exact IQ4 ARM64 syscall ABI; no target access."""
import importlib.util
import json
from pathlib import Path
import struct
import zipfile

ROOT=Path(__file__).resolve().parents[3]

def main():
    spec=importlib.util.spec_from_file_location('cpu115',ROOT/'analysis/firmware/cpu_frequency_115/probe.py')
    cpu=importlib.util.module_from_spec(spec);spec.loader.exec_module(cpu)
    with zipfile.ZipFile(ROOT/'inputs/stock/IQ4_6.03.18.fwr') as z:boot=z.read('Boot_4.00.13.bin')
    assert cpu.sha(boot)==cpu.BOOT_SHA
    p=struct.unpack_from('<16I',boot,0x11c0);kernel=boot[p[8]*4:p[8]*4+p[0]*4]
    assert cpu.sha(kernel)==cpu.KERNEL_SHA
    by={s['name']:s['offset'] for s in cpu.symbols(kernel)}
    table=0x7f07b8
    calls=[]
    for number,name in [(29,'__arm64_sys_ioctl'),(56,'__arm64_sys_openat'),(57,'__arm64_sys_close'),
                        (67,'__arm64_sys_pread64'),(80,'__arm64_sys_newfstat'),(113,'__arm64_sys_clock_gettime'),
                        (215,'__arm64_sys_munmap'),(222,'__arm64_sys_mmap')]:
        address=struct.unpack_from('<Q',kernel,table+number*8)[0]
        assert address==cpu.BASE+by[name]
        calls.append(dict(number=number,name=name,kernel_offset=hex(by[name])))
    from capstone import Cs,CS_ARCH_ARM64,CS_MODE_LITTLE_ENDIAN
    dis=Cs(CS_ARCH_ARM64,CS_MODE_LITTLE_ENDIAN)
    # The real kernel uses bit15 (0x8000) to suppress LOOKUP_FOLLOW. It
    # unconditionally supplies bit17 (0x20000) itself as O_LARGEFILE.
    expected=[(0x129940,'orr','w2, w2, #0x20000'),
              (0x1297d4,'tst','x4, #0x8000'),
              (0x1297d8,'csel','w3, w2, w3, eq'),
              (0x1318bc,'stp','w13, w12, [sp, #0x38]')]
    instructions=[]
    for offset,mnemonic,operands in expected:
        ins=next(dis.disasm(kernel[offset:offset+4],offset))
        assert (ins.mnemonic,ins.op_str)==(mnemonic,operands)
        instructions.append(dict(offset=hex(offset),before=kernel[offset:offset+4].hex(),mnemonic=mnemonic,args=operands))
    header=ROOT/'tools/firmware/startup_122/abi_126.h'
    result=dict(level='hash_bound_original_static',camera_accessed=False,kernel_modified=False,
                Boot_sha256=cpu.BOOT_SHA,kernel_sha256=cpu.KERNEL_SHA,syscall_table_offset=hex(table),
                syscalls=calls,instructions=instructions,
                open_flags=dict(previous='0xa0080',corrected='0x88080',nofollow='0x8000',
                                meaning='readonly | exclusive | nofollow | cloexec'),
                header=dict(path=str(header.relative_to(ROOT)),sha256=cpu.sha(header.read_bytes())),
                target_compile_checks=['open flags against target fcntl.h','fstat mode offset16 and size128',
                                       'BLKGETSIZE64 and mmap flags','seven file/memory syscall numbers; clock also bound by original kernel table'],
                limitation='Incorrect nofollow flag is proven. User fallback cause is not determined; the old flag is O_LARGEFILE and alone does not explain rejection. Device admission and startup improvement remain unverified.')
    Path(__file__).with_name('NATIVE_ABI.json').write_text(json.dumps(result,indent=2)+'\n')
    print(json.dumps(dict(static='PASS',syscalls=len(calls),instructions=len(instructions))))

if __name__=='__main__':main()
