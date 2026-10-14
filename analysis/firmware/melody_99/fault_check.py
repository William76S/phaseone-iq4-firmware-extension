#!/usr/bin/env python3
"""Reproduce null-native-TLS crash and audit the stock event enqueue alternative.
No hardware calls. OS mutex/condition operations and consumer wait are stubs.
"""
from pathlib import Path
import hashlib,json,struct,sys
import unicorn
from unicorn import arm64_const as a64
ROOT=Path(__file__).resolve().parents[3]
sys.path.insert(0,str(ROOT/'analysis/firmware/audio_probe'))
from buzzer_check import Image,STOCK_SHA
def lock_case(image,registered):
    u=unicorn.Uc(unicorn.UC_ARCH_ARM64,unicorn.UC_MODE_ARM)
    for p,n in [(0x710000,0x4000),(0x70f000,4096),(0x1000000,4096),
                (0x2000000,0x4000),(0x3000000,0x10000)]:u.mem_map(p,n)
    u.mem_write(0x710000,image.read(0x710000,0x4000))
    tls=0x2000000;thread=0x2001000;mutex=0x2002000
    u.mem_write(tls+0x10,struct.pack('<Q',thread if registered else 0))
    u.reg_write(a64.UC_ARM64_REG_TPIDR_EL0,tls)
    u.reg_write(a64.UC_ARM64_REG_SP,0x300f000)
    u.reg_write(a64.UC_ARM64_REG_LR,0x1000000)
    u.reg_write(a64.UC_ARM64_REG_X0,mutex)
    events=[];fault=[]
    def code(uc,pc,size,unused):
        if pc==0x70fafc:events.append({'stub':'resource history check'})
        elif pc==0x71242c:events.append({'stub':'POSIX mutex lock','address':hex(uc.reg_read(a64.UC_ARM64_REG_X0))})
        else:return
        uc.reg_write(a64.UC_ARM64_REG_PC,uc.reg_read(a64.UC_ARM64_REG_LR))
    def invalid(uc,access,address,size,value,unused):
        fault.append({'pc':hex(uc.reg_read(a64.UC_ARM64_REG_PC)),'address':hex(address),'size':size,'value':value})
        return False
    def writes(uc,access,address,size,value,unused):
        if address==thread+0xb4:events.append({'native_thread_state_write':value})
    u.hook_add(unicorn.UC_HOOK_CODE,code)
    u.hook_add(unicorn.UC_HOOK_MEM_WRITE_UNMAPPED,invalid)
    u.hook_add(unicorn.UC_HOOK_MEM_WRITE,writes)
    error=None
    try:u.emu_start(0x712130,0x1000000,count=2000)
    except unicorn.UcError as e:error=str(e)
    if registered:
        assert not fault and not error
        assert u.reg_read(a64.UC_ARM64_REG_PC)==0x1000000
        assert struct.unpack('<I',u.mem_read(thread+0xb4,4))[0]==1
        assert struct.unpack('<Q',u.mem_read(mutex+0x48,8))[0]==thread
    else:
        assert len(fault)==1 and fault[0]=={'pc':'0x712164','address':'0xb4','size':4,'value':2}
        assert not any(e.get('stub')=='POSIX mutex lock' for e in events)
    return {'native_thread_tls_nonnull':registered,'events':events,'fault':fault,'error':error,
            'scope':'Original lock and getter instructions; resource-history and actual POSIX mutex operation intercepted.'}
def fixture(image):
    u=unicorn.Uc(unicorn.UC_ARCH_ARM64,unicorn.UC_MODE_ARM)
    for p in image.loads:
        if p[0]!=1:continue
        start=p[3]&~4095;end=(p[3]+p[6]+4095)&~4095
        u.mem_map(start,end-start);u.mem_write(p[3],image.read(p[3],p[5]))
    u.mem_map(0x5000000,0x10000);u.mem_map(0x6000000,0x10000);u.mem_map(0x7000000,0x10000)
    u.reg_write(a64.UC_ARM64_REG_TPIDR_EL0,0x5000000)
    u.reg_write(a64.UC_ARM64_REG_SP,0x600f000)
    u.reg_write(a64.UC_ARM64_REG_LR,0x7000000)
    return u
def put(u,p,v):u.mem_write(p,struct.pack('<Q',v))
def word(u,p):return struct.unpack('<Q',u.mem_read(p,8))[0]
def node(u,p,vt,payload=0):
    put(u,p,vt);put(u,p+8,p);put(u,p+16,p);put(u,p+24,payload)
def container(u,p,vt):
    put(u,p,vt);put(u,p+8,0xc22908);node(u,p+16,0xc22960)
def enqueue_case(image):
    u=fixture(image);thread,event,entry,observer=0x5001000,0x5002000,0x5003000,0x5004000
    put(u,thread,0xc23b98);container(u,thread+0x40,0xc23bc0);container(u,thread+0x68,0xc23bc0)
    put(u,event,0xc237a0);container(u,event+0x88,0xc23800)
    put(u,entry,0xc23c90);put(u,entry+8,event);put(u,entry+0x30,thread);put(u,entry+0x40,observer)
    node(u,entry+0x10,0xb8fb20,entry);node(u,entry+0x48,0xc23cb8,entry);node(u,entry+0x68,0xc23cb8,entry)
    head=event+0x98;put(u,head+8,entry+0x10);put(u,head+16,entry+0x10)
    put(u,entry+0x18,head);put(u,entry+0x20,head)
    head=thread+0x78;put(u,head+8,entry+0x68);put(u,head+16,entry+0x68)
    put(u,entry+0x70,head);put(u,entry+0x78,head)
    put(u,observer,0x5005000);put(u,observer+8,thread)
    operations=[];tls_reads=[]
    def code(uc,pc,size,unused):
        if pc==0x713f60:tls_reads.append(pc)
        if pc==0x6ba0b0:uc.reg_write(a64.UC_ARM64_REG_X0,1)
        elif pc in [0x40aae0,0x40a730,0x40ad80]:
            operations.append({'operation':{0x40aae0:'pthread_mutex_lock',0x40a730:'pthread_mutex_unlock',0x40ad80:'pthread_cond_signal'}[pc],
                               'address':hex(uc.reg_read(a64.UC_ARM64_REG_X0))})
            uc.reg_write(a64.UC_ARM64_REG_X0,0)
        else:return
        uc.reg_write(a64.UC_ARM64_REG_PC,uc.reg_read(a64.UC_ARM64_REG_LR))
    u.hook_add(unicorn.UC_HOOK_CODE,code)
    u.reg_write(a64.UC_ARM64_REG_X0,event);u.emu_start(0x70f2f8,0x7000000,count=10000)
    assert u.reg_read(a64.UC_ARM64_REG_PC)==0x7000000
    assert not tls_reads and word(u,thread+0x58)==entry+0x48
    assert u.mem_read(entry+0x38,1)==b'\1'
    assert any(x['operation']=='pthread_cond_signal' for x in operations)
    return {'level':'Original notify, listener, queue insertion and list instructions; only POSIX calls and weak-pthread availability stubbed',
       'native_tls_pointer':0,'tls_getter_calls':len(tls_reads),'queued_entry_matches':True,
       'pending_byte':1,'operations':operations},u,(thread,event,entry,observer)
def callback_case(image):
    _,u,(thread,event,entry,observer)=enqueue_case(image)
    put(u,0x5000010,thread);put(u,0x5005010,0x7000100)
    u.reg_write(a64.UC_ARM64_REG_SP,0x600f000);u.reg_write(a64.UC_ARM64_REG_LR,0x7000000)
    u.reg_write(a64.UC_ARM64_REG_X0,thread);calls=[];waits=[]
    def code(uc,pc,size,unused):
        if pc==0x71384c:
            waits.append(pc)
            if len(waits)>1:uc.emu_stop();return
            uc.reg_write(a64.UC_ARM64_REG_X0,entry)
        elif pc==0x7000100:
            calls.append({'observer':hex(uc.reg_read(a64.UC_ARM64_REG_X0)),
                          'event':hex(uc.reg_read(a64.UC_ARM64_REG_X1))})
            # Substitute only custom callback with the audited original lock.
            uc.reg_write(a64.UC_ARM64_REG_X0,0x5006000)
            uc.reg_write(a64.UC_ARM64_REG_PC,0x712130);return
        elif pc==0x71242c:uc.reg_write(a64.UC_ARM64_REG_X0,0)
        else:return
        uc.reg_write(a64.UC_ARM64_REG_PC,uc.reg_read(a64.UC_ARM64_REG_LR))
    u.hook_add(unicorn.UC_HOOK_CODE,code)
    u.emu_start(0x70ff84,0x7000000,count=20000)
    assert calls==[{'observer':hex(observer),'event':hex(event)}]
    assert struct.unpack('<I',u.mem_read(thread+0xb4,4))[0]==1
    assert word(u,0x5006048)==thread
    return {'scope':'Actual original event-loop dispatch and original mutex/TLS code; event wait and custom callback entry substituted',
       'callback_arguments':calls,'native_mutex_owner_is_buzzer_thread':True,'native_thread_state_after_lock':1}
def consumer_repost_case(image):
    _,u,(thread,event,entry,observer)=enqueue_case(image)
    put(u,0x5000010,thread);u.mem_write(thread+0xb4,struct.pack('<I',1))
    def invoke(pc,args):
        u.reg_write(a64.UC_ARM64_REG_SP,0x600f000);u.reg_write(a64.UC_ARM64_REG_LR,0x7000000)
        for i,v in enumerate(args):u.reg_write(getattr(a64,'UC_ARM64_REG_X'+str(i)),v)
        u.emu_start(pc,0x7000000,count=20000)
        assert u.reg_read(a64.UC_ARM64_REG_PC)==0x7000000
        return u.reg_read(a64.UC_ARM64_REG_X0)
    first=invoke(0x71384c,[thread,0])
    assert first==entry and u.mem_read(entry+0x38,1)==b'\0'
    assert word(u,thread+0x58)==thread+0x50
    # Dispatch has not returned to the loop; this is the callback-ack window.
    invoke(0x70f2f8,[event])
    assert word(u,thread+0x58)==entry+0x48 and u.mem_read(entry+0x38,1)==b'\1'
    second=invoke(0x71384c,[thread,0])
    assert second==entry and u.mem_read(entry+0x38,1)==b'\0'
    return {'scope':'Actual original GetNextEvent and notify instructions, only external POSIX primitives substituted',
       'entry_pending_cleared_before_observer_dispatch':True,'repost_in_callback_ack_window_is_queued':True,
       'same_entry_delivered_twice':True}
def unsubscribe_queued_case(image):
    _,u,(thread,event,entry,observer)=enqueue_case(image)
    container(u,0x3eac918,0xc23bc0)
    u.reg_write(a64.UC_ARM64_REG_SP,0x600f000);u.reg_write(a64.UC_ARM64_REG_LR,0x7000000)
    u.reg_write(a64.UC_ARM64_REG_X0,observer);u.reg_write(a64.UC_ARM64_REG_X1,event)
    u.emu_start(0x70ff08,0x7000000,count=20000)
    assert u.reg_read(a64.UC_ARM64_REG_PC)==0x7000000
    assert word(u,event+0xa0)==event+0x98
    assert word(u,thread+0x80)==thread+0x78
    assert word(u,thread+0x58)==entry+0x48
    assert u.mem_read(entry+0x38,1)==b'\1'
    return {'scope':'Actual original unsubscribe/list detach instructions; only external POSIX primitives substituted',
       'event_listener_detached':True,'receiver_subscription_detached':True,
       'ready_queue_node_still_present':True,'entry_pending_still_set':True,
       'implication':'Unsubscribe is not a pending-delivery drain. Require acknowledgement before unsubscribe/free/rebind.'}
def main():
    image=Image(ROOT/'analysis/firmware/extracted/P1Linux_6.03.21.bin')
    generic,_,_=enqueue_case(image)
    ranges=[('CMutex_lock',0x712130,0x712204),('CThread_current',0x710b0c,0x710b20),('CThread_TLS_getter',0x713f60,0x713f74),('Igloo_mutex_adapter',0x77d658,0x77d67c),('Igloo_audio_register_cached_write',0x77c764,0x77c7ec),('original_event_loop',0x70ff84,0x710060),('observer_binding',0x70fe3c,0x70fe80),('native_next_event',0x71384c,0x7139ac),('notify',0x70f2f8,0x70f4e4),('unsubscribe',0x71015c,0x710304)]
    data={'stock_sha256':STOCK_SHA,'device_access':False,'source_ranges':[{'name':n,'start':hex(a),'end_exclusive':hex(b),'sha256':hashlib.sha256(image.read(a,b-a)).hexdigest()} for n,a,b in ranges],'null_tls_lock':lock_case(image,False),
          'nonnull_tls_lock':lock_case(image,True),'generic_pthread_event_post':generic,
          'original_buzzer_callback_context':callback_case(image),
          'consumer_repost_contract':consumer_repost_case(image),
          'unsubscribe_pending_contract':unsubscribe_queued_case(image),
          'conclusion':'Generic pthread may enqueue this stock event using POSIX locks; stock Igloo tone must execute on the existing registered native Buzzer thread.',
          'limits':['No real audio or device scheduler observed.','Fixture nonnull native-thread structure is only a contract control, never a fake-TLS deployment suggestion.','Observer/event backing memory must remain resident until actual callback acknowledgement and active borrowers drain.']}
    Path(__file__).with_name('fault_evidence.json').write_text(json.dumps(data,indent=2)+'\n')
    print(json.dumps({'cases':6,'null_tls_fault':data['null_tls_lock']['fault'],
      'generic_notify_without_native_tls':generic['queued_entry_matches'],'buzzer_callback_mutex_owner_correct':True,'device_access':False}))
if __name__=='__main__':main()
