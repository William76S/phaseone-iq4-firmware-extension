#include "native_backend.h"
#include "runtime.h"
#include "../native_runtime_01/self_read.h"
#include <string.h>
extern "C" int iq4_f4_thread_create_02(uint64_t *,void *(*)(void *),void *,int *);
extern "C" int iq4_f4_thread_join_02(uint64_t,void **,int *);
extern "C" int iq4_f4_native_queue_lock_05(uintptr_t);
extern "C" int iq4_f4_native_mutex_unlock_02(uintptr_t,int *);
namespace {
struct Binding {
    uintptr_t object,igloo,retired,receiver;
    unsigned closing,borrowers,warnings,tone_lock,lifecycle_lock,retire_lock,created;
    unsigned event_constructed,subscribed,request_state,cancel_request,request_result;
    uint32_t request_pitch,request_ms,request_epoch;
    uint64_t thread;
};
static Binding binding;
/* The deleting destructor has two separate call sites. A failed first
 * stage must never be retried as a bare operator delete. */
static uintptr_t destroying157,base_done157,delete_ready157;
alignas(16) static unsigned char tone_event_storage[0xb8],tone_observer_storage[0x20];
static void tone_notification(void *,void *);
static void static_observer_dtor(void *){}
static const uintptr_t tone_observer_vtable[5]={0,0xc23ab0,
    (uintptr_t)&static_observer_dtor,(uintptr_t)&static_observer_dtor,
    (uintptr_t)&tone_notification};
[[maybe_unused]] static unsigned checked;
#ifdef IQ4_MELODY_NATIVE_HOST99
extern "C" int iq4_melody_test_pins_99(void);
extern "C" void iq4_melody_test_ctor_99(void *,void *,void *);
extern "C" void iq4_melody_test_call_99(uintptr_t,void *,uint32_t,uint32_t);
extern "C" void iq4_melody_test_sleep_99(uint32_t);
extern "C" uintptr_t iq4_melody_test_current_99(void);
extern "C" void iq4_melody_test_event_ctor_99(void *,const char *);
extern "C" void iq4_melody_test_observer_ctor_99(void *,const char *,void *);
extern "C" void iq4_melody_test_subscribe_99(void *,void *,int);
extern "C" void iq4_melody_test_notify_99(void *);
static int pins(){return iq4_melody_test_pins_99();}
static void native_ctor(void *p,void *db,void *igloo){iq4_melody_test_ctor_99(p,db,igloo);}
static void native_call(uintptr_t fn,void *p,uint32_t a=0,uint32_t b=0){iq4_melody_test_call_99(fn,p,a,b);}
static int sleep_ms(uint32_t ms){try{iq4_melody_test_sleep_99(ms);return 1;}catch(...){return 0;}}
static uintptr_t current(){return iq4_melody_test_current_99();}
static void event_ctor(){iq4_melody_test_event_ctor_99(tone_event_storage,"Melody tone");}
static void observer_ctor(uintptr_t q){iq4_melody_test_observer_ctor_99(tone_observer_storage,"Melody tone",(void*)q);}
static void subscribe(bool on){iq4_melody_test_subscribe_99(tone_observer_storage,tone_event_storage,on);}
static void notify(){iq4_melody_test_notify_99(tone_event_storage);}
#else
#include "native_pins.h"
static int pins(){
    if(__atomic_load_n(&checked,__ATOMIC_ACQUIRE))return 1;
    unsigned char data[32];
    for(const auto &p:MelodyNativePins99)for(size_t i=0;i<p.bytes;i+=sizeof data){
        size_t n=p.bytes-i;if(n>sizeof data)n=sizeof data;
        if(iq4_native_self_read_01(nullptr,p.va+i,data,n)!=1||memcmp(data,p.data+i,n))return 0;
    }
    __atomic_store_n(&checked,1,__ATOMIC_RELEASE);return 1;
}
static void native_ctor(void *p,void *db,void *igloo){((void(*)(void*,void*,void*))0x8e5430)(p,db,igloo);}
static void native_call(uintptr_t fn,void *p,uint32_t a=0,uint32_t b=0){
    if(fn==0x8e54c8)((void(*)(void*,unsigned,unsigned))fn)(p,a,b);
    else if(fn==0x409de0)((void(*)(void*,size_t))fn)(p,(size_t)a);
    else ((void(*)(void*))fn)(p);
}
static int sleep_ms(uint32_t ms){try{((void(*)(unsigned))0x710a38)(ms);return 1;}catch(...){return 0;}}
static uintptr_t current(){return (uintptr_t)((void*(*)())0x710b0c)();}
static void event_ctor(){((void(*)(void*,const char*))0x70f12c)(tone_event_storage,"Melody tone");}
static void observer_ctor(uintptr_t q){((void(*)(void*,const char*,void*))0x70fe3c)(tone_observer_storage,"Melody tone",(void*)q);}
static void subscribe(bool on){((void(*)(void*,void*))(uintptr_t)(on?0x70fed8:0x70ff08))(tone_observer_storage,tone_event_storage);}
static void notify(){((void(*)(void*))0x70f2f8)(tone_event_storage);}
#endif
template<class T>static T load(const T *p){return __atomic_load_n(p,__ATOMIC_ACQUIRE);}
template<class T>static void store(T *p,T v){__atomic_store_n(p,v,__ATOMIC_RELEASE);}
static bool enter(unsigned *p){unsigned z=0;return __atomic_compare_exchange_n(p,&z,1,false,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE);}
static bool wait_lock(unsigned *p){while(!enter(p))if(!sleep_ms(1))return false;return true;}
static bool read(uintptr_t p,void *out,size_t n){
    unsigned char again[8];return n&&n<=8&&p>=4096&&p<=UINTPTR_MAX-n&&
        iq4_native_self_read_01(nullptr,p,out,n)==1&&
        iq4_native_self_read_01(nullptr,p,again,n)==1&&!memcmp(out,again,n);
}
static bool word(uintptr_t p,uintptr_t *v){return read(p,v,8);}
static bool object(uintptr_t p,uintptr_t vt){uintptr_t value;return word(p,&value)&&value==vt;}
static bool identity(uintptr_t p,uintptr_t igloo){
    uintptr_t actual,wrapper,table,transport,spi,fields,path,receiver;
    uint32_t count,speed;int32_t fd;uint8_t mode,bits;
    return p<=UINTPTR_MAX-0x28&&igloo>=4096&&igloo<=UINTPTR_MAX-0xa8&&
        object(p,0xdbdb50)&&word(p+0x20,&actual)&&actual==igloo&&
        word(p+8,&receiver)&&receiver>=4096&&object(receiver,0xc23b98)&&
        word(igloo+0x18,&wrapper)&&wrapper<=UINTPTR_MAX-16&&object(wrapper,0xc43948)&&
        word(wrapper+8,&table)&&table<=UINTPTR_MAX-0x50&&object(table,0x9f13d8)&&
        word(table+0x20,&fields)&&fields==0xf589d8&&
        read(table+0x28,&count,4)&&count==243&&
        word(igloo+0x20,&transport)&&transport<=UINTPTR_MAX-0x18&&object(transport,0x9f1a80)&&
        word(transport+8,&spi)&&spi<=UINTPTR_MAX-0x28&&object(spi,0xc40338)&&
        read(spi+0xc,&fd,4)&&fd>=0&&word(spi+0x10,&path)&&path==0x9f40a0&&
        read(spi+0x18,&mode,1)&&mode==3&&read(spi+0x19,&bits,1)&&bits==8&&
        read(spi+0x1c,&speed,4)&&speed==25000000;
}
/* The context is static. Borrower admission is serialized with retirement;
 * no callback may dereference the native object after admission closes. */
static bool borrow(bool warning=false){
    if(!wait_lock(&binding.lifecycle_lock))return false;
    bool ok=!load(&binding.closing)&&load(&binding.object)>=4096;
    if(ok){__atomic_fetch_add(&binding.borrowers,1,__ATOMIC_ACQ_REL);
        if(warning)__atomic_fetch_add(&binding.warnings,1,__ATOMIC_ACQ_REL);}
    store(&binding.lifecycle_lock,0u);return ok;
}
static void release(bool warning=false){
    if(warning)__atomic_fetch_sub(&binding.warnings,1,__ATOMIC_ACQ_REL);
    __atomic_fetch_sub(&binding.borrowers,1,__ATOMIC_ACQ_REL);
}
/* Prove the subscription really belongs to this resident observer and the
 * already-running native buzzer queue; a void subscribe return is no receipt. */
static int registered(){
    uintptr_t p,tail,prev,next,back,vt,entry,event,q,observer,engine;
    uint32_t kind;unsigned count=0,found=0;int result=-1,rc;
    const uintptr_t receiver=load(&binding.receiver),head=receiver+0x78;
    if(!receiver||receiver>UINTPTR_MAX-0x90||!object(receiver,0xc23b98)||
       !read(0xf553d0,&kind,4)||kind!=1||!word(0xf553a8,&engine)||!engine||
       !iq4_f4_native_queue_lock_05(0xf553c0))return -1;
    prev=head;
    if(!word(head+8,&p)||!word(head+16,&tail))goto done;
    while(p!=head){
        if(++count>4096||p>UINTPTR_MAX-32||!word(p,&vt)||vt!=0xc23cb8||
           !word(p+8,&next)||!word(p+16,&back)||back!=prev||
           !word(p+24,&entry)||entry>UINTPTR_MAX-0x88||p!=entry+0x68||
           !word(entry,&vt)||vt!=0xc23c90||!word(next+16,&back)||back!=p||
           !word(entry+8,&event)||!word(entry+0x30,&q)||q!=receiver||
           !word(entry+0x40,&observer))goto done;
        if(event==(uintptr_t)tone_event_storage&&observer==(uintptr_t)tone_observer_storage&&++found>1)goto done;
        prev=p;p=next;
    }
    if(prev==tail)result=found?1:0;
done:
    if(!iq4_f4_native_mutex_unlock_02(0xf553c0,&rc)||rc)result=-1;
    return result;
}
static int ready(void *){
    if(!borrow())return 0;
    int ok=0;try{ok=load(&binding.subscribed)&&!load(&binding.warnings)&&pins()&&identity(load(&binding.object),load(&binding.igloo))&&registered()==1;}catch(...){ok=0;}
    release();return ok;
}
/* This callback runs on the existing native buzzer event thread. The generic
 * worker never enters the Igloo CMutex, which requires real CThread TLS. */
static void tone_notification(void *observer,void *event){
    if(observer!=tone_observer_storage||event!=tone_event_storage)return;
    unsigned queued=1;
    if(!__atomic_compare_exchange_n(&binding.request_state,&queued,2u,false,
                                   __ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE))return;
    int ok=0;
    const uint32_t pitch=binding.request_pitch,ms=binding.request_ms,epoch=binding.request_epoch;
    if(!load(&binding.cancel_request)&&!load(&binding.closing)&&
       current()==load(&binding.receiver)&&borrow()){
        if(wait_lock(&binding.tone_lock)){
            try{if(!load(&binding.closing)&&!load(&binding.cancel_request)&&
                !load(&binding.warnings)&&iq4_melody_active_99(epoch)&&
                current()==load(&binding.receiver)&&
                identity(load(&binding.object),load(&binding.igloo))){
                native_call(0x8e54c8,(void*)load(&binding.object),pitch,ms);ok=1;
            }}catch(...){
                try{native_call(0x8e54c8,(void*)load(&binding.object),0,0);}catch(...){}
            }
            store(&binding.tone_lock,0u);
        }
        release();
    }
    store(&binding.request_result,(unsigned)ok);
    store(&binding.request_state,3u);
}
static int tone(void *,uint32_t pitch,uint32_t ms,uint32_t epoch){
    if(!ms||ms>20||pitch<100||pitch>4000||!borrow())return 0;
    /* Stop or a new song can cancel the previous generation while its native
     * callback is still running. The single scheduler must wait for that real
     * receipt before admitting the next generation; a busy cancelled slot is
     * not a failure of the newly selected song. Never hold the tone/lifecycle
     * lock here, and never replace a still-queued payload after a timeout. */
    if(load(&binding.cancel_request))for(unsigned elapsed=0;elapsed<500;++elapsed){
        const unsigned pending=load(&binding.request_state);
        if(!pending||pending==3)break;
        if(!iq4_melody_active_99(epoch)||load(&binding.closing)||!sleep_ms(1)){
            release();return 0;
        }
    }
    /* A timed-out request keeps its slot until its actual native callback has
     * acknowledged it. A subsequent request cannot overwrite queued payload. */
    if(load(&binding.request_state)==3&&load(&binding.cancel_request)){
        unsigned done=3;__atomic_compare_exchange_n(&binding.request_state,&done,0u,false,
                                                  __ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE);
    }
    unsigned idle=0;
    if(!load(&binding.subscribed)||!__atomic_compare_exchange_n(&binding.request_state,&idle,4u,false,
                               __ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE)){release();return 0;}
    binding.request_pitch=pitch;binding.request_ms=ms;binding.request_epoch=epoch;
    store(&binding.cancel_request,0u);store(&binding.request_result,0u);
    store(&binding.request_state,1u);
    bool sent=true;try{notify();}catch(...){sent=false;store(&binding.cancel_request,1u);}
    /* No tone or lifecycle lock is held while waiting for the native queue.
     * 500 ms is a scheduling failure bound, not an audio duration. */
    for(unsigned elapsed=0;elapsed<500;++elapsed){
        if(load(&binding.request_state)==3){
            const int result=sent?(int)load(&binding.request_result):0;
            store(&binding.request_state,0u);release();return result;
        }
        if(!iq4_melody_active_99(epoch)||load(&binding.closing)){
            store(&binding.cancel_request,1u);
            // Leave the resident queued slot intact for its late receipt.
            release();return 0;
        }
        if(!sleep_ms(1))break;
    }
    store(&binding.cancel_request,1u);release();return 0;
}
static int rest(void *,uint32_t ms){return ms&&ms<=20?sleep_ms(ms):0;}
static int launch(void *,void *(*entry)(void*),void *arg){
    if(!entry||!wait_lock(&binding.lifecycle_lock))return 0;
    int ok=0;
    if(!load(&binding.closing)&&load(&binding.object)&&!load(&binding.created)){
        int rc=-1;uint64_t id=0;
        if(iq4_f4_thread_create_02(&id,entry,arg,&rc)&&!rc){binding.thread=id;store(&binding.created,1u);ok=1;}
    }
    store(&binding.lifecycle_lock,0u);return ok;
}
static int join(void *){
    if(!load(&binding.created))return 1;
    int rc=-1;void *returned=nullptr;
    if(!iq4_f4_thread_join_02(binding.thread,&returned,&rc)||rc)return 0;
    store(&binding.created,0u);return 1;
}
static const Iq4MelodyBackend99 backend={&binding,ready,tone,rest,launch,join};
static bool retire_impl(uintptr_t p){
    if(!wait_lock(&binding.lifecycle_lock))return false;
    if(load(&binding.object)!=p){store(&binding.lifecycle_lock,0u);return true;}
    store(&binding.closing,1u);store(&binding.lifecycle_lock,0u);
    if(!iq4_melody_shutdown_99())return false;
    store(&binding.cancel_request,1u);
    for(unsigned wait=0;load(&binding.request_state)!=0&&load(&binding.request_state)!=3;++wait){
        if(wait>=500||!sleep_ms(1))return false;
    }
    while(load(&binding.borrowers))if(!sleep_ms(1))return false;
    if(load(&binding.subscribed)){
        const int observed=registered();
        if(observed<0)return false;
        if(observed==1){try{subscribe(false);}catch(...){return false;}}
        if(registered()!=0)return false;
        store(&binding.subscribed,0u);
    }
    /* The join and every warning/tone borrow have returned before releasing
     * the sole object binding. Join failure retains it, including delete. */
    if(!wait_lock(&binding.lifecycle_lock))return false;
    store(&binding.request_state,0u);
    store(&binding.retired,p);store(&binding.object,(uintptr_t)0);store(&binding.igloo,(uintptr_t)0);
    store(&binding.lifecycle_lock,0u);return true;
}
static bool retire(uintptr_t p){
    if(!wait_lock(&binding.retire_lock))return false;
    bool ok=false;try{ok=retire_impl(p);}catch(...){ok=false;}
    store(&binding.retire_lock,0u);return ok;
}
}
extern "C" void iq4_melody_buzzer_ctor_99(void *p,void *db,void *igloo){
    native_ctor(p,db,igloo);
    try{
        if(!pins()||!identity((uintptr_t)p,(uintptr_t)igloo)||!wait_lock(&binding.lifecycle_lock))return;
        if(load(&binding.object)){store(&binding.lifecycle_lock,0u);return;}
        store(&binding.igloo,(uintptr_t)igloo);store(&binding.object,(uintptr_t)p);store(&binding.retired,(uintptr_t)0);
        uintptr_t receiver=0;
        if(!word((uintptr_t)p+8,&receiver)){store(&binding.lifecycle_lock,0u);return;}
        store(&binding.receiver,receiver);
        store(&binding.closing,0u);store(&binding.lifecycle_lock,0u);
        if(!load(&binding.event_constructed)){event_ctor();store(&binding.event_constructed,1u);}
        observer_ctor(receiver);
        const uintptr_t vt=(uintptr_t)(tone_observer_vtable+2),ctx=(uintptr_t)&binding;
        memcpy(tone_observer_storage,&vt,8);memcpy(tone_observer_storage+0x18,&ctx,8);
        uintptr_t observer_queue=0,event_vt=0;
        if(!word((uintptr_t)tone_observer_storage+8,&observer_queue)||observer_queue!=receiver||
           !word((uintptr_t)tone_event_storage,&event_vt)||event_vt!=0xc237a0||registered()!=0)return;
        // If subscribe throws after partial registration, retirement still
        // queries and drains the resident subscription before native free.
        store(&binding.subscribed,1u);
        subscribe(true);
        if(registered()!=1)return;
        // A failed optional binding leaves the native warning owner live.
        // Only actual retirement may bar new borrows and remove the observer.
        (void)iq4_melody_bind_99(&backend);
    }catch(...){/* Original construction remains intact; music unavailable. */}
}
extern "C" void iq4_melody_warning_tone_99(void *p,uint32_t pitch,uint32_t ms,uintptr_t original){
    /* Decide pass-through/owned/retired under the same gate as retirement.
     * Separate atomic loads would permit retirement between the retired and
     * current-object checks, forwarding a just-freed object to native tone. */
    if(!wait_lock(&binding.lifecycle_lock))return;
    const bool owned=load(&binding.object)==(uintptr_t)p;
    if(load(&binding.retired)==(uintptr_t)p||(owned&&load(&binding.closing))){
        store(&binding.lifecycle_lock,0u);return;
    }
    if(owned){__atomic_fetch_add(&binding.borrowers,1,__ATOMIC_ACQ_REL);
        __atomic_fetch_add(&binding.warnings,1,__ATOMIC_ACQ_REL);}
    store(&binding.lifecycle_lock,0u);
    if(!owned){
#ifdef IQ4_MELODY_NATIVE_HOST99
        native_call(original,p,pitch,ms);
#else
        ((void(*)(void*,unsigned,unsigned))original)(p,pitch,ms);
#endif
        return;
    }
    iq4_melody_interrupt_99();
    if(!wait_lock(&binding.tone_lock)){release(true);return;}
    /* Preserve native warning arguments and priority; no music chunk may
     * reacquire this tone channel with the interrupted generation. */
    try{
#ifdef IQ4_MELODY_NATIVE_HOST99
        native_call(original,p,pitch,ms);
#else
        ((void(*)(void*,unsigned,unsigned))original)(p,pitch,ms);
#endif
    }catch(...){
        try{native_call(0x8e54c8,p,0,0);}catch(...){}
        store(&binding.tone_lock,0u);release(true);throw;
    }
    store(&binding.tone_lock,0u);release(true);
}
extern "C" void iq4_melody_buzzer_base_dtor_99(void *p){
    if(!p||!retire((uintptr_t)p))return;
    native_call(0x8e5158,p);
    if(load(&destroying157)==(uintptr_t)p)store(&base_done157,(uintptr_t)p);
}
extern "C" void iq4_melody_buzzer_nondelete_99(void *p){
    uintptr_t empty=0;
    if(!p||!__atomic_compare_exchange_n(&destroying157,&empty,(uintptr_t)p,false,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE))return;
    store(&base_done157,uintptr_t(0));
    if(!retire((uintptr_t)p)){store(&destroying157,uintptr_t(0));return;}
    try{native_call(0x8e5470,p);}
    catch(...){store(&destroying157,uintptr_t(0));throw;}
    if(load(&base_done157)==(uintptr_t)p)store(&delete_ready157,(uintptr_t)p);
    else store(&destroying157,uintptr_t(0));
}
extern "C" void iq4_melody_buzzer_delete_99(void *p,size_t bytes){
    uintptr_t expected=(uintptr_t)p;
    if(!p||!__atomic_compare_exchange_n(&delete_ready157,&expected,uintptr_t(0),false,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE))return;
    store(&destroying157,uintptr_t(0));
    native_call(0x409de0,p,(uint32_t)bytes);
}
