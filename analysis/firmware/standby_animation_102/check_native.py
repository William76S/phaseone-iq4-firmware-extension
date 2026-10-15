#!/usr/bin/env python3
"""Execute original WB-independent capture-button ctor/event bytes offline.

Uses the frozen 7.1.8 production timer object, not a reimplementation. OS timer,
observer queue, allocation and state DTO notification are explicit doubles;
neither a camera nor display or electrical synchronization is exercised.
"""
from pathlib import Path
import argparse, hashlib, importlib.util, json, struct, subprocess, tempfile
from unicorn import Uc, UC_ARCH_ARM64, UC_MODE_ARM, UC_HOOK_CODE
from unicorn.arm64_const import *

ROOT=Path(__file__).resolve().parents[3]
spec=importlib.util.spec_from_file_location('timerabi',ROOT/'tools/firmware/low_latency_preparation_96/test_timer_ui_abi.py')
abi=importlib.util.module_from_spec(spec);spec.loader.exec_module(abi)
stock=abi.stock
REGS=[UC_ARM64_REG_X0,UC_ARM64_REG_X1,UC_ARM64_REG_X2,UC_ARM64_REG_X3,UC_ARM64_REG_X4,UC_ARM64_REG_X5,UC_ARM64_REG_X6,UC_ARM64_REG_X7]
OBJ=ROOT/'build/repro7.1.8/objects/185/timer_ui.o'
OBJ_SHA='4cca9092806c488a0ee08cfa50b7a1c978217515dfde49d213ed7852cd1b03fa'

def case(binary,size,waiting,state=1):
    data,loads,syms=abi.elf(binary);u=Uc(UC_ARCH_ARM64,UC_MODE_ARM)
    pages=sorted({p for _,segments in [(stock.data,stock.loads),(data,loads)] for s in segments
                  for p in range(s[3]&~4095,(s[3]+s[6]+4095)&~4095,4096)})
    first=last=pages[0]
    for p in pages[1:]+[pages[-1]+8192]:
        if p!=last+4096:u.mem_map(first,last+4096-first);first=p
        last=p
    for blob,segments in [(stock.data,stock.loads),(data,loads)]:
        for s in segments:u.mem_write(s[3],blob[s[2]:s[2]+s[5]])
    control,child,dto=0x10000000,0x10001000,0x10002000
    remote,ready,sequence,tool,exposure=0x10003000,0x10004000,0x10005000,0x10006000,0x10007000
    stack,end,timer_event=0x20008000,0x20010000,0x10009000
    u.mem_map(control,0x10000);u.mem_map(stack-0x8000,0x20000)
    put=lambda a,f,*v:u.mem_write(a,struct.pack(f,*v))
    word=lambda a:struct.unpack('<Q',u.mem_read(a,8))[0]
    integer=lambda a:struct.unpack('<I',u.mem_read(a,4))[0]
    byte=lambda a:u.mem_read(a,1)[0]
    for p in [remote,ready,sequence,tool]:put(p,'<Q',0x9f18e0)
    put(exposure,'<Q',0x9f1a50)
    fmt_calls=[];timer_calls=[];image_calls=[];waiting_reads=0
    bool_event=word(0x9f18e0+0x10)
    dto_event=word(0xbb2078+0x10)
    services={v:k for k,v in syms.items() if k in ['iq4_standby_waiting_96','iq4_standby_display_body_102','iq4_native_self_read_01','memcmp','memcpy']}
    def ret(v=0):
        u.reg_write(UC_ARM64_REG_X0,v&0xffffffffffffffff)
        u.reg_write(UC_ARM64_REG_PC,u.reg_read(UC_ARM64_REG_LR))
    def call(_u,pc,_size,_user):
        nonlocal waiting_reads
        a=[u.reg_read(r) for r in REGS]
        if pc in [0x581c9c,0x70f12c,0x70fe3c,0x715800,0x70fed8,0x4af694,0x4ab898]:ret()
        elif pc==0x4ab740:
            put(a[0]+0x38,'<II',a[1],a[2]);ret()
        elif pc==0x415354:
            put(a[0],'<Q',0x9f18e0);put(a[0]+0xc0,'<B',a[2]);ret()
        elif pc==0x409e60:assert a[0]==0xe8;ret(child)
        elif pc in [bool_event,dto_event,0x417fe4]:ret(a[0]+8)
        elif pc==0x45ac24:ret(timer_event)
        elif pc==0x41497c:ret(byte(a[0]+0xc0))
        elif pc==0x4149b0:put(a[0]+0xc0,'<B',a[1]&1);ret()
        elif pc==0x715948:timer_calls.append({'this':hex(a[0]),'ms':a[1]});ret()
        elif pc==0x54aa0c:image_calls.append(a[:3]);ret()
        elif pc==0x58661c:
            u.reg_write(UC_ARM64_REG_X1,0);ret(state)
        elif pc==0x409f30:
            f=bytes(u.mem_read(a[2],8)).split(b'\0')[0]
            if f==b'%s%us':assert a[3]==0xbadaa8;s=a[4]
            elif f==b'%us':s=a[3]
            else:raise AssertionError(f)
            text=str(s).encode()+b's';u.mem_write(a[0],text+b'\0')
            fmt_calls.append({'buffer_offset':a[0]-control,'size':a[1],'format':f.decode(),'prefix':hex(a[3]) if f==b'%s%us' else None,'seconds':s})
            ret(len(text))
        elif pc in services:
            name=services[pc]
            if name in ['iq4_standby_waiting_96','iq4_standby_display_body_102']:waiting_reads+=1;ret(waiting)
            elif name=='iq4_native_self_read_01':
                try:u.mem_write(a[2],bytes(u.mem_read(a[1],a[3])));ret(1)
                except Exception:ret(0)
            elif name=='memcmp':ret(int(bytes(u.mem_read(a[0],a[2]))!=bytes(u.mem_read(a[1],a[2]))))
            elif name=='memcpy':u.mem_write(a[0],bytes(u.mem_read(a[1],a[2])));ret(a[0])
    u.hook_add(UC_HOOK_CODE,call)
    def run(entry,args):
        for r,v in zip(REGS,args):u.reg_write(r,v)
        u.reg_write(UC_ARM64_REG_SP,stack);u.reg_write(UC_ARM64_REG_LR,end)
        u.reg_write(UC_ARM64_REG_CPACR_EL1,3<<20)
        u.emu_start(entry,end,count=100000)
        assert u.reg_read(UC_ARM64_REG_PC)==end and u.reg_read(UC_ARM64_REG_SP)==stack
    run(0x581d24,[dto,0xbb1650,0,0,1])
    put(stack,'<QQQQB',ready,sequence,tool,dto,0)
    run(0x56d590,[control,size,size,0x10008000,0x1000a000,0x1000b000,remote,exposure])
    constructor={'main_vtable':hex(word(control)),'secondary_vtable':hex(word(control+0x80)),
                 'child_vtable':hex(word(child)),'state_vtable':hex(word(dto)),
                 'image_enabled':byte(control+0xa0),'static_resource':integer(child+0xac),
                 'text_buffer_offset':0x2a1}
    assert constructor['main_vtable']=='0xbadbb0' and constructor['secondary_vtable']=='0xbadd10'
    assert constructor['child_vtable']=='0xba6ef8' and constructor['state_vtable']=='0xbb2078'
    # Exact original event installs each enum's presentation fields.
    run(0x56da68,[control,dto+8])
    before={'state':state,'direction':byte(control+0x2cc),'delay':byte(control+0x2cd),
            'image_enabled':byte(control+0xa0),'status_resource':integer(control+0x2c4),
            'seconds':integer(control+0x2c8),'bound_exposure':hex(word(child+0x98))}
    # Redirect only the deployed call-site to freshly linked frozen 7.1.8 code.
    target=syms['iq4_standby_timer_text_96'];delta=target-0x56e360
    assert delta%4==0 and -(1<<27)<=delta<(1<<27)
    put(0x56e360,'<I',0x94000000|((delta>>2)&0x3ffffff))
    run(0x56da68,[control,timer_event])
    text=bytes(u.mem_read(control+0x2a1,32)).split(b'\0')[0].decode()
    suppressed=waiting and state==1
    assert text==('' if suppressed else ('1s' if state in [1,2] else '0s'))
    assert word(child+0xc0)==control+0x2a1
    assert not image_calls
    return {'size':size,'ownership_predicate_service':waiting,'constructor':constructor,'after_state_event':before,
            'native_format_calls':fmt_calls,'timer_rearms':timer_calls,'status_image_calls':image_calls,
            'waiting_query_count':waiting_reads,'display_text':text,
            'seconds_after_tick':integer(control+0x2c8),'level':'native CPU instructions with explicit service doubles'}

def post_flush(image,ready):
    """Return only an explicit flush service result, then stop at integration.

    Mirrors the existing native argument fixture, extending its stop point;
    the returned flush is an invented service boundary, not a hardware edge.
    """
    spec=importlib.util.spec_from_file_location('chain712',ROOT/'analysis/firmware/low_latency_preparation_96/check_capture_wait_chain_712.py')
    import sys
    sys.path.insert(0,str(ROOT/'analysis/firmware/low_latency_preparation_96'))
    chain=importlib.util.module_from_spec(spec);spec.loader.exec_module(chain)
    em=abi.native.Emulator(image);u=em.u;cm=abi.native.OBJECTS
    settings,production,pl,sensor,logger=[cm+o for o in [0x20000,0x30000,0x40000,0x50000,0x60000]]
    em.allowed=[chain.WINDOWS[n] for n in chain.CHAIN_WINDOWS]
    em.put(cm,'<Q',0xd73008);em.put(cm+0x80f0,'<QQ',settings,production)
    em.put(cm+0x10970,'<Q',logger);em.put(cm+0x20a8,'<Q',pl)
    em.put(cm+0x20c0,'<Q',sensor);em.put(cm+0x20c8,'<Q',sensor)
    em.put(sensor,'<Q',cm+0x72000)
    em.put(cm+0x270c,'<B',1);em.put(cm+0x2718,'<4I',1,9,0,0)
    em.put(cm+0x2280,'<Q',25000) # requested 1/40 second; not read-back proof
    for p in [cm+0x1b08,cm+0xb48]:em.put(p,'<Q',cm+0x70000)
    em.put(cm+0x70040,'<Q',0x41497c)
    em.put(cm+0x1b08+0xc0,'<B',ready)
    em.put(cm+0x998,'<Q',cm+0x71000);em.put(cm+0x71048,'<Q',0x4149b0)
    waits=[];states=[];calls=[]
    def callback(_u,pc,_size,_unused):
        if pc in [0x788eb0,0x788f58,0x78917c,0x7891c4,0x789310]:
            observer=u.reg_read(UC_ARM64_REG_X2)
            source=em.get(observer+8,'<Q')
            native_state=em.get(settings+0x2a80,'<I')
            row={'site':hex(pc),'source':'CM+'+hex(source-cm),'timeout_ms':u.reg_read(UC_ARM64_REG_X1),'capture_state':native_state}
            waits.append(row)
            if pc==0x789310:u.emu_stop();return
            assert pc in [0x788eb0,0x788f58],row
            u.reg_write(UC_ARM64_REG_X0,observer);u.reg_write(UC_ARM64_REG_PC,pc+4);return
        if pc==0x799ee0:states.append({'site':hex(pc),'capture_state':em.get(settings+0x2a80,'<I')})
        w=em.get(pc,'<I')
        if w>>26==0b100101:
            imm=w&0x3ffffff;imm=imm-(1<<26) if imm&(1<<25) else imm;target=pc+imm*4
            if target in chain.EXECUTED_CALLS:return
            assert target in chain.STUBBED_CALLS,(hex(target),hex(pc))
            calls.append(hex(target));value=cm if target==0x710b0c else (0xffffffff if target==0x7807d0 else 0)
            u.reg_write(UC_ARM64_REG_X0,value);u.reg_write(UC_ARM64_REG_PC,pc+4)
        elif w&0xfffffc1f==0xd63f0000:
            assert pc in chain.STUBBED_VIRTUAL_SITES|{0x789098},hex(pc)
            calls.append('virtual@'+hex(pc));u.reg_write(UC_ARM64_REG_X0,0);u.reg_write(UC_ARM64_REG_PC,pc+4)
    u.hook_add(UC_HOOK_CODE,callback)
    u.reg_write(UC_ARM64_REG_SP,abi.native.STACK);u.reg_write(UC_ARM64_REG_X0,cm);u.reg_write(UC_ARM64_REG_LR,abi.native.END)
    u.emu_start(0x79c3c8,abi.native.END,count=20000)
    assert waits[-1]['site']=='0x789310' and waits[-1]['source']=='CM+0x1438'
    assert waits[-1]['capture_state']==1
    return {'virtual_ready':ready,'capture_state_publications':states,'waits':waits,
            'controller_callback_after_flush':'0x789098' if 'virtual@0x789098' in calls else None,
            'meaning':'A returned DoneFlushing alone does not end native CaptureExposing; short exposure then waits DoneIntegration.'}

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--current-source',action='store_true',help='Compile current timer source; default uses frozen 7.1.8 object')
    args=parser.parse_args()
    if not args.current_source:assert hashlib.sha256(OBJ.read_bytes()).hexdigest()==OBJ_SHA
    zig=ROOT/'build/dependencies/zig-local/zig'
    with tempfile.TemporaryDirectory(prefix='iq4-native-timer102-') as d:
        out=Path(d);stubs=out/'services.S'
        obj=OBJ
        if args.current_source:
            (out/'deps').mkdir();obj=out/'timer.o'
            integration=json.loads((ROOT/'tools/firmware/low_latency_preparation_96/timer_integration.json').read_text())
            argv=[s.replace('${ROOT}',str(ROOT)).replace('${ZIG}',str(zig)).replace('${OUT}',str(out)).replace('${OBJECT}',str(obj)) for s in integration['objects'][0]['argv_template']]
            subprocess.run(argv,check=True)
        object_hash=hashlib.sha256(obj.read_bytes()).hexdigest()
        stubs.write_text('.text\n'+''.join('.global '+n+'\n'+n+':\n ret\n' for n in ['iq4_standby_waiting_96','iq4_standby_display_body_102','iq4_native_self_read_01','memcmp','memcpy']))
        binary=out/'adapter.elf'
        subprocess.run([str(zig),'cc','-target','aarch64-linux-gnu.2.28','-nostdlib','-static',str(obj),str(stubs),'-Wl,-e,iq4_standby_timer_text_96','-o',str(binary)],check=True)
        cases=[case(binary,size,w,s) for size in [100,170] for w,s in [(0,1),(1,1),(1,2),(1,3)]]
    result={'stock_sha256':hashlib.sha256(stock.data).hexdigest(),'production_timer_object_sha256':object_hash,
            'predicate':'owned ordinary body until return' if args.current_source else 'pre-matching-DoneFlushing',
            'claim':'All native ctor/field/fmt guards match both sizes; suppression works if the ownership predicate returns 1 and CaptureState is 1.',
            'not_proven':'Real device waiting publication, sensor sync, UI display timing; independent spinner is not found.',
            'cases':cases,'post_flush_native_chain':[post_flush(stock,r) for r in [0,1]]}
    if args.current_source:
        old=json.loads(Path(__file__).with_name('NATIVE_EVIDENCE_718.json').read_text())
        result['post_receipt_comparison']=[{
            'size':size,'native_state':1,'old_pre_receipt_predicate':0,
            'old_text':next(c['display_text'] for c in old['cases'] if c['size']==size and c['ownership_predicate_service']==0),
            'new_owned_body_predicate':1,
            'new_text':next(c['display_text'] for c in cases if c['size']==size and c['ownership_predicate_service']==1 and c['after_state_event']['state']==1),
            'ownership_limitation':'Predicate calls are service doubles here; runtime lifecycle cases are separate.'
        } for size in [100,170]]
        compiled=ROOT/'build/repro7.01.9/COMPILE.json'
        if compiled.exists():
            reference=next(v for v in json.loads(compiled.read_text())['objects'] if v['id']==185)['object']
            assert object_hash==reference['sha256']
            result['matches_7019_development_object']=reference
    path=Path(__file__).with_name('NATIVE_EVIDENCE_102.json' if args.current_source else 'NATIVE_EVIDENCE_718.json');path.write_text(json.dumps(result,indent=2)+'\n')
    print(json.dumps({'cases':len(cases),'output':str(path.relative_to(ROOT)),'claim':result['claim']},indent=2))

if __name__=='__main__':main()
