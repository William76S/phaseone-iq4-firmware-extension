#!/usr/bin/env python3
"""Run the actual original shutter-button draw, recording its text output.

OS/graphics/font/allocation services and ownership are explicit doubles. The
native draw branch and freshly compiled production filter run as ARM code.
"""
from pathlib import Path
import hashlib, importlib.util, json, struct, subprocess, tempfile
from unicorn import Uc, UC_ARCH_ARM64, UC_MODE_ARM, UC_HOOK_CODE
from unicorn.arm64_const import *

ROOT=Path(__file__).resolve().parents[3]
sp=importlib.util.spec_from_file_location('abi96',ROOT/'tools/firmware/low_latency_preparation_96/test_timer_ui_abi.py')
abi=importlib.util.module_from_spec(sp);sp.loader.exec_module(abi)
STOCK=abi.stock
REGS=[UC_ARM64_REG_X0,UC_ARM64_REG_X1,UC_ARM64_REG_X2,UC_ARM64_REG_X3,UC_ARM64_REG_X4,UC_ARM64_REG_X5,UC_ARM64_REG_X6,UC_ARM64_REG_X7]

def draw(binary,policy,native_state,patched=True,delay=False,foreign_parent=False):
    data,loads,symbols=abi.elf(binary);u=Uc(UC_ARCH_ARM64,UC_MODE_ARM)
    pages=sorted({p for _,segments in [(STOCK.data,STOCK.loads),(data,loads)] for s in segments
                  for p in range(s[3]&~4095,(s[3]+s[6]+4095)&~4095,4096)})
    start=last=pages[0]
    for p in pages[1:]+[pages[-1]+8192]:
        if p!=last+4096:u.mem_map(start,last+4096-start);start=p
        last=p
    for blob,segments in [(STOCK.data,STOCK.loads),(data,loads)]:
        for s in segments:u.mem_write(s[3],blob[s[2]:s[2]+s[5]])
    parent,child,state_dto,numeric=0x10000000,0x10001000,0x10002000,0x10003000
    canvas,box,clip,outbox=0x10004000,0x10005000,0x10006000,0x10007000
    stack,end=0x20008000,0x20010000
    u.mem_map(parent,0x10000);u.mem_map(stack-0x8000,0x20000)
    put=lambda p,f,*v:u.mem_write(p,struct.pack(f,*v))
    integer=lambda p:struct.unpack('<I',u.mem_read(p,4))[0]
    put(parent,'<Q',0xbadbb0 if not foreign_parent else 0xbadbb8)
    put(parent+0x80,'<Q',0xbadd10);put(parent+0x98,'<Q',child)
    put(parent+0x280,'<QQ',numeric,state_dto)
    put(parent+0x2c8,'<IBB',17,1,int(delay));u.mem_write(parent+0x2a1,b'17s\0')
    put(child,'<QQ',0xba6ef8,parent)
    put(child+0x98,'<Q',numeric);put(child+0xa0,'<Q',0x10009000)
    put(child+0xa8,'<II',0x518,0x519);put(child+0xb0,'<Q',0x1000a000)
    put(child+0xb8,'<I',6);put(child+0xc0,'<Q',parent+0x2a1)
    put(state_dto,'<Q',0xbb2078);put(numeric,'<Q',0x9f1c50);put(numeric+0xc0,'<I',17000)
    put(box,'<6I',0,0,50,50,170,170);put(clip,'<6I',0,0,0,0,800,480)
    if patched:
        target=symbols['iq4_standby_timer_button_value_105'];delta=target-0x54a6bc
        assert delta%4==0 and -(1<<27)<=delta<(1<<27)
        put(0x54a6bc,'<I',0x94000000|((delta>>2)&0x3ffffff))
    services={a:n for n,a in symbols.items() if n in ['iq4_standby_display_policy_105','iq4_standby_display_body_102','iq4_native_self_read_01','memcmp','memcpy']}
    formatted=[];drawn=[];queries=0;seen=[]
    def ret(v=0):
        u.reg_write(UC_ARM64_REG_X0,v&0xffffffffffffffff);u.reg_write(UC_ARM64_REG_PC,u.reg_read(UC_ARM64_REG_LR))
    def call(_u,pc,_n,_unused):
        nonlocal queries
        a=[u.reg_read(r) for r in REGS]
        if pc==0x54a6bc:seen.append('numeric_formatter')
        if pc==0x56e360:seen.append('elapsed_formatter')
        if pc==0x457940:u.mem_write(a[0],bytes(u.mem_read(a[1],8)));ret(a[0])
        elif pc==0x457d54:u.mem_write(a[0],bytes(u.mem_read(a[1],24)));ret(a[0])
        elif pc==0x457ca4:ret()
        elif pc==0x4600e0:ret(a[0] if integer(a[0])<integer(a[1]) else a[1])
        elif pc in [0x470d60,0x4702b8,0x471a68,0x4782e8]:ret()
        elif pc==0x480ab0:
            put(a[2],'<6I',0,0,0,0,170,170);ret(1)
        elif pc==0x4ac660:ret(0)
        elif pc==0x6b99b4:ret(0x1000b000)
        elif pc==0x414b28:assert a[0]==numeric;ret(integer(numeric+0xc0))
        elif pc==0x58661c:
            assert a[0]==state_dto;u.reg_write(UC_ARM64_REG_X1,0);ret(native_state)
        elif pc==0x409f30:
            f=bytes(u.mem_read(a[2],8)).split(b'\0')[0];assert f==b'%ds'
            seconds=a[3]&0xffffffff;seconds=seconds-(1<<32) if seconds&(1<<31) else seconds
            text=str(seconds).encode()+b's';u.mem_write(a[0],text+b'\0')
            formatted.append({'format':f.decode(),'size':a[1],'seconds':seconds,'buffer_is_member':a[0]==parent+0x2a1});ret(len(text))
        elif pc==0x47b1cc:
            text=bytes(u.mem_read(a[7],32)).split(b'\0')[0].decode();drawn.append(text);ret()
        elif pc in services:
            name=services[pc]
            if name in ['iq4_standby_display_policy_105','iq4_standby_display_body_102']:queries+=1;ret(policy)
            elif name=='iq4_native_self_read_01':
                try:u.mem_write(a[2],bytes(u.mem_read(a[1],a[3])));ret(1)
                except Exception:ret(0)
            elif name=='memcmp':ret(int(bytes(u.mem_read(a[0],a[2]))!=bytes(u.mem_read(a[1],a[2]))))
            elif name=='memcpy':u.mem_write(a[0],bytes(u.mem_read(a[1],a[2])));ret(a[0])
    u.hook_add(UC_HOOK_CODE,call)
    for r,v in zip(REGS,[child,canvas,box,clip]):u.reg_write(r,v)
    u.reg_write(UC_ARM64_REG_X8,outbox);u.reg_write(UC_ARM64_REG_SP,stack);u.reg_write(UC_ARM64_REG_LR,end)
    u.reg_write(UC_ARM64_REG_CPACR_EL1,3<<20);u.emu_start(0x549f24,end,count=100000)
    assert u.reg_read(UC_ARM64_REG_PC)==end and u.reg_read(UC_ARM64_REG_SP)==stack
    assert formatted==[{'format':'%ds','size':10,'seconds':17,'buffer_is_member':False}]
    assert seen==['numeric_formatter'] # The old elapsed hook is never visited.
    hidden=patched and not delay and not foreign_parent and ((native_state==1 and policy&1) or (native_state==2 and policy&2))
    assert drawn==['' if hidden else '17s'],drawn
    assert integer(numeric+0xc0)==17000 and integer(parent+0x2c8)==17
    return {'patched':patched,'policy_service_double':policy,'native_state':native_state,'delay':delay,
            'foreign_parent':foreign_parent,'format_calls':formatted,'drawn_text':drawn,'formatter_sites_visited':seen,
            'ownership_queries':queries,'numeric_dto_ms_after':integer(numeric+0xc0),
            'elapsed_member_after':bytes(u.mem_read(parent+0x2a1,4)).decode(),'native_counter_after':integer(parent+0x2c8)}

def main():
    integration=json.loads((ROOT/'tools/firmware/low_latency_preparation_96/timer_integration.json').read_text())
    zig=ROOT/'build/dependencies/zig-local/zig'
    with tempfile.TemporaryDirectory(prefix='iq4-shutter-draw105-') as d:
        out=Path(d);(out/'deps').mkdir();obj=out/'timer.o'
        args=[s.replace('${ROOT}',str(ROOT)).replace('${ZIG}',str(zig)).replace('${OUT}',str(out)).replace('${OBJECT}',str(obj)) for s in integration['objects'][0]['argv_template']]
        subprocess.run(args,check=True)
        assembly=out/'services.S';assembly.write_text('.text\n'+''.join('.global '+n+'\n'+n+':\n ret\n' for n in ['iq4_standby_display_policy_105','iq4_native_self_read_01','memcmp','memcpy']))
        binary=out/'adapter.elf'
        subprocess.run([str(zig),'cc','-target','aarch64-linux-gnu.2.28','-nostdlib','-static',str(obj),str(assembly),'-Wl,-e,iq4_standby_timer_button_value_105','-o',str(binary)],check=True)
        cases=[draw(binary,1,1,False),draw(binary,1,1),draw(binary,3,2),draw(binary,1,2),draw(binary,0,1),draw(binary,3,3),draw(binary,3,1,delay=True),draw(binary,3,1,foreign_parent=True)]
        object_sha=hashlib.sha256(obj.read_bytes()).hexdigest()
    report={'level':'host original ARM draw with production ARM filter and explicit graphics/ownership services',
            'stock_sha256':hashlib.sha256(STOCK.data).hexdigest(),'production_object_sha256':object_sha,
            'cases':cases,'conclusion':'The unpatched numeric draw still renders 17s while never entering the old elapsed formatter. The new exact-site filter removes that text only in approved state/policy combinations.',
            'limitation':'Native draw logic is executed, but no actual display, device predicate state or electrical capture is observed.'}
    Path(__file__).with_name('DRAW_EVIDENCE.json').write_text(json.dumps(report,indent=2)+'\n')
    print(json.dumps({'cases':len(cases),'production_object_sha256':object_sha,'output':'analysis/firmware/standby_timer_105/DRAW_EVIDENCE.json'},indent=2))

if __name__=='__main__':main()
