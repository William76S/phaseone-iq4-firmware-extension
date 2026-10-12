#include "runtime.h"
#include "../native_runtime_01/self_read.h"
#include <stddef.h>
#include <string.h>

/* Native event owners retain every DTO/snapshot. No camera pointer is retained
 * by the UI, and the capture thread never follows a borrowed UI/interface. */
namespace {
static unsigned mode,epoch=1,halt,dispatch_state,touched;
static unsigned transaction; // 0 idle, 1 requested, 2 native plan, 3 completed
static uintptr_t requested_cm,requested_interface;
static unsigned requested_epoch,queued_epoch,done_epoch;
static uintptr_t body_cm; // accessed on CM thread; identity read atomically
static unsigned body_epoch,body_waited,body_canceled;
[[maybe_unused]] static unsigned checked;
static unsigned power_request, power_deferred, signal_deferred;
template<class T> static T get(const T *p){return __atomic_load_n(p,__ATOMIC_ACQUIRE);}
template<class T> static void put(T *p,T v){__atomic_store_n(p,v,__ATOMIC_RELEASE);}
#ifdef IQ4_STANDBY_HOST96
extern "C" uintptr_t standby96_host_call(uintptr_t,uintptr_t,uintptr_t,uintptr_t,uintptr_t,uintptr_t);
extern "C" int standby96_host_pins(void);
static uintptr_t call(uintptr_t f,uintptr_t a=0,uintptr_t b=0,uintptr_t c=0,uintptr_t d=0,uintptr_t e=0){return standby96_host_call(f,a,b,c,d,e);}
static bool pins(){return standby96_host_pins()!=0;}
#else
#include "pins.h"
static uintptr_t call(uintptr_t f,uintptr_t a=0,uintptr_t b=0,uintptr_t c=0,uintptr_t d=0,uintptr_t e=0){
    return ((uintptr_t(*)(uintptr_t,uintptr_t,uintptr_t,uintptr_t,uintptr_t))f)(a,b,c,d,e);
}
static bool pins(){
    if(get(&checked))return true;
    unsigned char b[64];
    for(const auto &p:standby_pins96)for(size_t i=0;i<p.size;i+=sizeof b){
        size_t n=p.size-i;if(n>sizeof b)n=sizeof b;
        if(iq4_native_self_read_01(nullptr,p.va+i,b,n)!=1||memcmp(b,p.bytes+i,n))return false;
    }
    put(&checked,1u);return true;
}
#endif
static bool read(uintptr_t p,void *out,size_t n){
    unsigned char b[16];return p>=4096&&n&&n<=sizeof b&&p<=UINTPTR_MAX-n&&
        iq4_native_self_read_01(nullptr,p,out,n)==1&&
        iq4_native_self_read_01(nullptr,p,b,n)==1&&!memcmp(out,b,n);
}
static uintptr_t word(uintptr_t p){uintptr_t v=0;return read(p,&v,8)?v:0;}
static uint32_t number(uintptr_t p){uint32_t v=~0u;read(p,&v,4);return v;}
static unsigned byte(uintptr_t p){unsigned char v=255;read(p,&v,1);return v;}
static bool object(uintptr_t p,uintptr_t vt){return word(p)==vt;}
static int boolean(uintptr_t p){
    if(!object(p,0x9f18e0))return -1;
    const uintptr_t v=call(0x41497c,p);return v<=1?(int)v:-1;
}
static void setbool(uintptr_t p,bool v){call(0x4149b0,p,v);}
static bool live(unsigned generation){return get(&mode)==1&&!get(&halt)&&get(&epoch)==generation;}
static void cancel(){put(&mode,0u);__atomic_add_fetch(&epoch,1u,__ATOMIC_ACQ_REL);}
/* Only native ordinary sensor mode and production-disabled configuration.
 * All checks are repeated at native plan entry, before extending any wait. */
static bool ordinary_config(uintptr_t settings,uintptr_t production){
    return settings>=4096&&production>=4096&&
        number(settings+0xf08)==0&&number(settings+0x3798)==0&&
        boolean(production+0xe0)==0&&number(production+0x13a8)==0&&
        number(production+0x1488)==0;
}
static bool live_view_off(uintptr_t i,uintptr_t cm){
    const uintptr_t lv=word(i+0x618);
    return object(lv,0xbd5758)&&boolean(lv+0x11c0)==0&&
        boolean(lv+0x1520)==0&&boolean(lv+0x15f8)==0&&boolean(lv+0x16d0)==0&&
        boolean(cm+0x488)==0&&boolean(cm+0x560)==0&&boolean(cm+0x710)==0&&
        byte(cm+0x8113)==0;
}
static bool environment(uintptr_t i){
    const uintptr_t cm=word(i+0x670),s=word(i+0x608),p=word(i+0x600),xt=word(i+0x648);
    const uintptr_t camera=word(i+0x398),db=word(i+0x3a8),tool=word(i+0x388);
    return object(i,0xdc2400)&&object(cm,0xd73008)&&camera==s+0x748&&
        call(0x495448,camera)==3&&boolean(s+0x670)==0&&
        ordinary_config(s,p)&&boolean(tool)==0&&
        live_view_off(i,cm)&&number(s+0x28c0)<=1000&&
        boolean(db+0xa30)==0&&byte(i+0x698)==0&&byte(i+0x6ac)==0&&
        xt>=4096&&byte(xt+0xe18)==0&&word(i+0x3e0)>=0xe0+4096&&
        boolean(word(i+0x3e0))==0&&boolean(word(i+0x3e0)-0xe0+8)==0;
}
static bool idle(uintptr_t i){
    const uintptr_t cm=word(i+0x670),db=word(i+0x3a8),lv=word(i+0x618);
    return byte(i+0x390)==0&&boolean(cm+0x7e8)==1&&
        boolean(cm+0x8c0)==0&&boolean(db)==0&&boolean(lv+0xe0)==0;
}
static bool ordinary_plan(uintptr_t cm){
    uint32_t plan[4];const uint32_t wanted[4]={1,9,0,0};
    return object(cm,0xd73008)&&read(cm+0x2718,plan,sizeof plan)&&!memcmp(plan,wanted,sizeof plan)&&
        byte(cm+0x26aa)==0&&number(cm+0x26fc)<=3&&byte(cm+0x2708)==0&&
        byte(cm+0x270b)==0&&byte(cm+0x270c)==1&&
        ordinary_config(word(cm+0x80f0),word(cm+0x80f8));
}
static bool scoped(uintptr_t thread){return thread&&get(&body_cm)==thread;}
static bool canceled(uintptr_t cm){
    return !live(body_epoch)||boolean(cm+0xb48)!=0||boolean(cm+0x560)!=0||boolean(cm+0x488)!=0;
}
static void abort_owned(uintptr_t cm){body_canceled=1;setbool(cm+0xb48,true);}
/* CM (1) and interface Done (4) can overlap as in native dispatch. Closing
 * (2) excludes new work atomically and waits for both existing callbacks. */
static bool dispatch_enter(unsigned bit){
    unsigned state=get(&dispatch_state);
    do{
        if(state&(2u|bit))return false;
    }while(!__atomic_compare_exchange_n(&dispatch_state,&state,state|bit,false,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE));
    return true;
}
static void dispatch_leave(unsigned bit){__atomic_fetch_and(&dispatch_state,~bit,__ATOMIC_RELEASE);}
}

extern "C" unsigned iq4_standby_mode_96(){return get(&mode);}
extern "C" void iq4_standby_set_mode_96(unsigned wanted){
    if(wanted>1||get(&halt)||!pins())return;
    if(wanted==get(&mode))return;
    /* An old canceled native transaction must finish before a new selection
     * is accepted. Otherwise its abort cleanup can clear the newer mode. */
    if(wanted&&(get(&transaction)||get(&body_cm)))return;
    if(wanted)put(&touched,1u);
    __atomic_add_fetch(&epoch,1u,__ATOMIC_ACQ_REL);put(&mode,wanted);
}

extern "C" void *iq4_standby_interface_wait_96(void *owner,unsigned timeout){
    const uintptr_t i=(uintptr_t)owner;
    if(!pins()||!object(i,0xdc2400))return (void*)call(0x71384c,i,timeout);
    for(;;){
        /* Consume no native observer here: non-NULL returns to the original
         * dispatcher, including Done and the RemoteCapture=false it enqueues. */
        const unsigned phase=get(&transaction);
        const bool may_request=!get(&halt)&&((get(&mode)==1&&phase==0)||phase==3)&&environment(i)&&idle(i);
        /* Periodic native events can prevent a 500-ms quiet interval forever.
         * Probe briefly only for an otherwise-ready request; NULL below still
         * requires fresh environment, idle, receipt and generation checks.
         * Completed canceled work also drains while Original is selected. */
        void *event=(void*)call(0x71384c,i,may_request?1:500);
        if(event){
            const uintptr_t cm=word(i+0x670);
            if(get(&transaction)==3&&get(&requested_cm)==cm&&
               (uintptr_t)event==word(i+0x728)&&boolean(cm+0xa70)==1)
                put(&done_epoch,get(&requested_epoch));
            if((uintptr_t)event==word(i+0x790)&&get(&mode))cancel();
            if(get(&mode)&&get(&transaction)&&!environment(i))cancel();
            return event;
        }
        if(get(&halt))continue;
        if(!environment(i)){
            if(get(&transaction)&&get(&mode))cancel();
            continue;
        }
        if(!idle(i))continue;
        if(get(&transaction)==3){
            /* Idle is observed only after native Done/false and queue drain.
             * A stale generation may finish but cannot grant a new request. */
            const unsigned generation=get(&requested_epoch);
            if(get(&queued_epoch)!=generation||get(&done_epoch)!=generation)cancel();
            put(&transaction,0u);
        }
        if(get(&mode)!=1||get(&transaction))continue;
        const unsigned generation=get(&epoch);
        put(&queued_epoch,0u);put(&done_epoch,0u);
        put(&requested_cm,word(i+0x670));put(&requested_interface,i);put(&requested_epoch,generation);
        put(&transaction,1u);
        if(!live(generation)){put(&transaction,0u);continue;}
        setbool(word(i+0x618)+0xe0,true);
    }
}

/* Positive native queue admission, delivered after the original enqueue.
 * The producer freezes the ordinary-photo identity before ownership transfer;
 * this callback stores no image node and never touches its pixels or RAW. */
extern "C" void iq4_standby_raw_queued_96(uintptr_t cm,uint32_t){
    const unsigned phase=get(&transaction);
    if((phase==2||phase==3)&&get(&requested_cm)==cm)
        put(&queued_epoch,get(&requested_epoch));
}

extern "C" void iq4_standby_capture_plan_96(void *owner){
    const uintptr_t cm=(uintptr_t)owner;
    unsigned expected=1;
    const bool owned=get(&requested_cm)==cm&&__atomic_compare_exchange_n(&transaction,&expected,2u,false,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE);
    if(!owned){call(0x79c3c8,cm);return;}
    try{
        if(!live(get(&requested_epoch))||!ordinary_plan(cm)){cancel();setbool(cm+0xb48,true);}
        call(0x79c3c8,cm);
    }catch(...){cancel();put(&transaction,3u);throw;}
    put(&transaction,3u);
}

extern "C" unsigned iq4_standby_capture_body_96(void *owner,unsigned stage){
    const uintptr_t cm=(uintptr_t)owner;
    if(get(&transaction)!=2||get(&requested_cm)!=cm||stage!=1||!ordinary_plan(cm))
        return (unsigned)call(0x799b78,cm,stage);
    body_epoch=get(&requested_epoch);body_waited=0;body_canceled=0;put(&body_cm,cm);
    unsigned result;
    try{result=(unsigned)call(0x799b78,cm,stage);}
    catch(...){put(&body_cm,(uintptr_t)0);cancel();throw;}
    put(&body_cm,(uintptr_t)0);
    /* The return flag requests a following native Black Ref; it is not an
     * error code. Never cancel that stage because the photo needs a black. */
    if(!body_waited||body_canceled)cancel();
    return result;
}

extern "C" void *iq4_standby_snapshot_wait_96(void *thread,unsigned timeout,void *observer,void *abort_dto,unsigned external,void *props,unsigned flush){
    const uintptr_t cm=(uintptr_t)thread,o=(uintptr_t)observer;
    if(!external||!scoped(cm)||(uintptr_t)abort_dto!=cm+0xb48||(uintptr_t)props!=cm+0x2278||
       !object(o,0xc23c90)||word(o+0x30)!=cm||
       word(o+8)!=(flush?cm+0x12c8:cm+0x1b10))
        return (void*)call(0x713a18,cm,timeout,o);
    for(;;){
        if(canceled(cm)){
            /* A real already-arrived sync wins an Off race. No fabricated
             * completion: drain only this exact native observer once. */
            if(flush){void *r=(void*)call(0x713a18,cm,1,o);if(r==observer){body_waited=1;return r;}}
            abort_owned(cm);return nullptr;
        }
        void *result=(void*)call(0x713a18,cm,100,o);
        if(result==observer){if(flush)body_waited=1;return result;}
        if(canceled(cm)){abort_owned(cm);return nullptr;}
        if(result){cancel();return result;}
    }
}

extern "C" void iq4_standby_arm_96(void *pl,unsigned manual,uint64_t exposure,uint64_t delay,unsigned external){
    const uintptr_t cm=get(&body_cm);
    if(external&&cm&&call(0x710b0c)==cm&&word(cm+0x20a8)==(uintptr_t)pl&&canceled(cm)){
        abort_owned(cm);return;
    }
    call(0x7856b8,(uintptr_t)pl,manual,exposure,delay,external);
}

/* Full CM callback gate, including deferred sensor-power timer events.
 * Atomic close and admission exclude the queued-start/teardown race. */
extern "C" void iq4_standby_cm_event_96(void *cm,void *event,uintptr_t original){
    if(original!=0x79cb08){call(original,(uintptr_t)cm,(uintptr_t)event);return;}
    /* Account for native callbacks from startup: enabling standby while one
     * is already running must not make accepted shutdown see false quiet.
     * Untouched Original mode never closes this admission gate. */
    if(!dispatch_enter(1u))return;
    try{call(original,(uintptr_t)cm,(uintptr_t)event);}
    catch(...){dispatch_leave(1u);throw;}
    dispatch_leave(1u);
}

/* Called only at the native interface Done resume site. A completed owned
 * request entered with Live View off. Its stale pause-history byte must not
 * restore Live View after Off, so use current native request/running states,
 * not the current standby generation. Do not modify the native history byte.
 * Only this interface-thread callback follows requested_interface. */
extern "C" void iq4_standby_resume_lv_96(void *owner){
    if(!dispatch_enter(4u))return;
    try{
        const uintptr_t cm=(uintptr_t)owner,i=get(&requested_interface);
        const bool owned_off=get(&transaction)==3&&get(&requested_cm)==cm&&
            call(0x710b0c)==i&&object(i,0xdc2400)&&object(cm,0xd73008)&&
            word(i+0x670)==cm&&live_view_off(i,cm);
        if(!owned_off)call(0x79d830,cm);
    }catch(...){dispatch_leave(4u);throw;}
    dispatch_leave(4u);
}
extern "C" unsigned iq4_standby_power_request_96(unsigned request){
    if(request>=1&&request<=3){
        cancel();
        /* The native pending dialog can retry with request 2 even when the
         * deferred caller requested signal shutdown (3). Preserve that first
         * accepted intent in both our retry and the native entry's w1. */
        if(get(&power_deferred))return get(&power_request);
        put(&power_request,request);
    }
    return request;
}
extern "C" unsigned iq4_standby_power_gate_96(){
    if(!get(&touched))return 1;
    cancel();put(&halt,1u);
    const unsigned quiet=(__atomic_fetch_or(&dispatch_state,2u,__ATOMIC_ACQ_REL)&5u)==0;
    put(&power_deferred,quiet?0u:1u);return quiet;
}
extern "C" void iq4_standby_emergency_96(){cancel();put(&halt,1u);}

/* Manager-thread retry; keep servicing native events, particularly thermal
 * shutdown, instead of blocking that thread waiting for the CM callback. */
extern "C" void *iq4_standby_manager_wait_96(void *manager,unsigned timeout){
    const uintptr_t d=(uintptr_t)manager;
    void *event=(void*)call(0x71384c,d,(get(&power_deferred)||get(&signal_deferred))?100:timeout);
    if(!event&&get(&dispatch_state)==2&&object(d,0xc07738)){
        if(get(&power_deferred))call(0x6b5028,d,get(&power_request));
        /* This runs on the manager's own thread after native shutdown has
         * returned. A failed checked read retains the acknowledgment and a
         * finite next wait; it must neither call NULL nor release signal exit. */
        if(!get(&power_deferred)&&get(&signal_deferred)){
            const uintptr_t dto=word(d+0x3ac28),vt=word(dto);
            const uintptr_t setter=word(vt+0x48);
            if(dto>=4096&&vt>=4096&&setter>=4096){
                call(setter,dto,0);
                put(&signal_deferred,0u);
            }
        }
    }
    return event;
}
extern "C" void iq4_standby_signal_ack_96(void *dto,unsigned value,uintptr_t original){
    if(!value&&get(&power_deferred)){put(&signal_deferred,1u);return;}
    call(original,(uintptr_t)dto,value);
    if(!value)put(&signal_deferred,0u);
}
