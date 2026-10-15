#!/usr/bin/env python3
"""Run freshly compiled production ARM adapter against native-byte fixtures.

Native formatting, StateTime locking/getter, self-read and body display ownership are
explicit service doubles. No sensor, display renderer or OS thread is executed.
"""
import importlib.util
import json
from pathlib import Path
import struct
import subprocess
import tempfile
from unicorn import Uc,UC_ARCH_ARM64,UC_MODE_ARM,UC_HOOK_CODE
from unicorn.arm64_const import *

ROOT=Path(__file__).resolve().parents[3]
spec=importlib.util.spec_from_file_location('native96',ROOT/'analysis/firmware/low_latency_preparation_96/inspect_native.py')
native=importlib.util.module_from_spec(spec);spec.loader.exec_module(native)
stock=native.Image(ROOT/'analysis/firmware/extracted/P1Linux_6.03.21.bin')

def elf(path):
    data=path.read_bytes();ph=struct.unpack_from('<Q',data,32)[0]
    ents,count=struct.unpack_from('<HH',data,54)
    loads=[s for i in range(count) if (s:=struct.unpack_from('<IIQQQQQQ',data,ph+i*ents))[0]==1]
    sh=struct.unpack_from('<Q',data,40)[0];size,n=struct.unpack_from('<HH',data,58)
    sections=[struct.unpack_from('<IIQQQQIIQQ',data,sh+i*size) for i in range(n)]
    syms={}
    for s in sections:
        if s[1]!=2:continue
        names=sections[s[6]];strings=data[names[4]:names[4]+names[5]]
        for i in range(0,s[5],s[9]):
            name,_,_,section,value,_=struct.unpack_from('<IBBHQQ',data,s[4]+i)
            if name and section:syms[strings[name:strings.index(0,name)].decode()]=value
    return data,loads,syms

def check(binary,display_owned,state):
    data,loads,syms=elf(binary);u=Uc(UC_ARCH_ARM64,UC_MODE_ARM)
    images=[(stock.data,stock.loads),(data,loads)]
    pages=sorted({page for _,segments in images for seg in segments
                  for page in range(seg[3]&~4095,(seg[3]+seg[6]+4095)&~4095,4096)})
    start=previous=pages[0]
    for page in pages[1:]+[pages[-1]+8192]:
        if page!=previous+4096:
            u.mem_map(start,previous+4096-start);start=page
        previous=page
    for blob,segments in images:
        for seg in segments:u.mem_write(seg[3],blob[seg[2]:seg[2]+seg[5]])
    control,child,dto,stack,end=0x10000000,0x10001000,0x10002000,0x20008000,0x20010000
    u.mem_map(control,0x10000);u.mem_map(stack-0x8000,0x20000)
    put=lambda p,f,*v:u.mem_write(p,struct.pack(f,*v))
    put(control,'<Q',0xbadbb0);put(control+0x80,'<Q',0xbadd10)
    put(control+0x98,'<Q',child);put(control+0x288,'<Q',dto)
    put(child,'<Q',0xba6ef8);put(dto,'<Q',0xbb2078)
    put(control+0x2c8,'<IBB',45,1,0)
    args=[control+0x2a1,32,0xbadab0,0xbadaa8,45]
    regs=[UC_ARM64_REG_X0,UC_ARM64_REG_X1,UC_ARM64_REG_X2,UC_ARM64_REG_X3,UC_ARM64_REG_X4]
    for reg,v in zip(regs,args):u.reg_write(reg,v)
    preserved={getattr(native.unicorn.arm64_const,'UC_ARM64_REG_X%d'%i):0xaabb0000+i for i in range(19,30)}
    for reg,v in preserved.items():u.reg_write(reg,v)
    u.reg_write(UC_ARM64_REG_SP,stack);u.reg_write(UC_ARM64_REG_LR,end)
    u.reg_write(UC_ARM64_REG_CPACR_EL1,3<<20)
    services={v:k for k,v in syms.items() if k in ['iq4_standby_display_body_102','iq4_native_self_read_01','memcmp','memcpy']}
    formatted=[];getters=[]
    def ret(value):
        u.reg_write(UC_ARM64_REG_X0,value&0xffffffffffffffff)
        u.reg_write(UC_ARM64_REG_PC,u.reg_read(UC_ARM64_REG_LR))
    def call(_u,pc,_size,_user):
        a=[u.reg_read(reg) for reg in regs]
        if pc==0x409f30:
            assert a==args;assert u.reg_read(UC_ARM64_REG_SP)%16==0
            u.mem_write(a[0],b'45s\0');formatted.append(a);ret(3)
        elif pc==0x58661c:
            assert a[0]==dto;getters.append(a[0]);u.reg_write(UC_ARM64_REG_X1,0x123456789abcdef0)
            ret(0xabcdef1200000000|state)
        elif pc in services:
            name=services[pc]
            if name=='iq4_standby_display_body_102':ret(display_owned)
            elif name=='iq4_native_self_read_01':
                try:u.mem_write(a[2],bytes(u.mem_read(a[1],a[3])));ret(1)
                except Exception:ret(0)
            elif name=='memcmp':ret(int(bytes(u.mem_read(a[0],a[2]))!=bytes(u.mem_read(a[1],a[2]))))
            elif name=='memcpy':u.mem_write(a[0],bytes(u.mem_read(a[1],a[2])));ret(a[0])
    u.hook_add(UC_HOOK_CODE,call)
    u.emu_start(syms['iq4_standby_timer_text_96'],end,count=50000)
    assert u.reg_read(UC_ARM64_REG_PC)==end
    suppressed=display_owned and state==1
    assert u.reg_read(UC_ARM64_REG_X0)==(0 if suppressed else 3)
    assert bytes(u.mem_read(control+0x2a1,1))==(b'\0' if suppressed else b'4')
    assert struct.unpack('<I',u.mem_read(control+0x2c8,4))[0]==(0 if suppressed else 45)
    assert u.reg_read(UC_ARM64_REG_SP)==stack
    for reg,v in preserved.items():assert u.reg_read(reg)==v
    assert len(formatted)==1 and len(getters)==int(bool(display_owned))

def main():
    integration=json.loads((ROOT/'tools/firmware/low_latency_preparation_96/timer_integration.json').read_text())
    zig=ROOT/'build/dependencies/zig-local/zig'
    with tempfile.TemporaryDirectory(prefix='iq4-timer-abi-') as temporary:
        out=Path(temporary);(out/'deps').mkdir();obj=out/'timer.o'
        args=[a.replace('${ROOT}',str(ROOT)).replace('${ZIG}',str(zig)).replace('${OUT}',str(out)).replace('${OBJECT}',str(obj)) for a in integration['objects'][0]['argv_template']]
        subprocess.run(args,check=True)
        stubs=out/'services.S';stubs.write_text('.text\n'+''.join('.global '+name+'\n'+name+':\n ret\n' for name in ['iq4_standby_display_body_102','iq4_native_self_read_01','memcmp','memcpy']))
        binary=out/'adapter.elf'
        subprocess.run([str(zig),'cc','-target','aarch64-linux-gnu.2.28','-nostdlib','-static',str(obj),str(stubs),'-Wl,-e,iq4_standby_timer_text_96','-o',str(binary)],check=True)
        for display_owned,state in [(0,1),(1,1),(1,2),(1,3)]:check(binary,display_owned,state)
    print('production ARM timer adapter: original snprintf arguments, 16-byte StateTime return, callee-saved/SP preservation, owned-body/Original/long/black PASS')

if __name__=='__main__':main()
