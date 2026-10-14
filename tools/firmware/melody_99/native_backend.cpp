#include "native_backend.h"
#include "runtime.h"
#include "../native_runtime_01/self_read.h"
#include <string.h>
extern "C" int iq4_f4_thread_create_02(uint64_t *,void *(*)(void *),void *,int *);
extern "C" int iq4_f4_thread_join_02(uint64_t,void **,int *);
namespace {
struct Binding {
    uintptr_t object,igloo,retired;
    unsigned closing,borrowers,warnings,tone_lock,lifecycle_lock,retire_lock,created;
    uint64_t thread;
};
static Binding binding;
[[maybe_unused]] static unsigned checked;
#ifdef IQ4_MELODY_NATIVE_HOST99
extern "C" int iq4_melody_test_pins_99(void);
extern "C" void iq4_melody_test_ctor_99(void *,void *,void *);
extern "C" void iq4_melody_test_call_99(uintptr_t,void *,uint32_t,uint32_t);
extern "C" void iq4_melody_test_sleep_99(uint32_t);
static int pins(){return iq4_melody_test_pins_99();}
static void native_ctor(void *p,void *db,void *igloo){iq4_melody_test_ctor_99(p,db,igloo);}
static void native_call(uintptr_t fn,void *p,uint32_t a=0,uint32_t b=0){iq4_melody_test_call_99(fn,p,a,b);}
static int sleep_ms(uint32_t ms){try{iq4_melody_test_sleep_99(ms);return 1;}catch(...){return 0;}}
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
    uintptr_t actual,wrapper,table,transport,spi,fields,path;
    uint32_t count,speed;int32_t fd;uint8_t mode,bits;
    return p<=UINTPTR_MAX-0x28&&igloo>=4096&&igloo<=UINTPTR_MAX-0xa8&&
        object(p,0xdbdb50)&&word(p+0x20,&actual)&&actual==igloo&&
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
static int ready(void *){
    if(!borrow())return 0;
    int ok=0;try{ok=!load(&binding.warnings)&&pins()&&identity(load(&binding.object),load(&binding.igloo));}catch(...){ok=0;}
    release();return ok;
}
static int tone(void *,uint32_t pitch,uint32_t ms,uint32_t epoch){
    if(!ms||ms>20||pitch<100||pitch>4000||!borrow())return 0;
    if(!wait_lock(&binding.tone_lock)){release();return 0;}
    int ok=0;
    try{if(!load(&binding.closing)&&!load(&binding.warnings)&&iq4_melody_active_99(epoch)&&
        identity(load(&binding.object),load(&binding.igloo))){
        native_call(0x8e54c8,(void*)load(&binding.object),pitch,ms);ok=1;
    }}catch(...){
        /* Native tone's final disable may not have run if an exception
         * interrupted the call. Reuse its proven zero-duration stop path. */
        try{native_call(0x8e54c8,(void*)load(&binding.object),0,0);}catch(...){}
        ok=0;
    }
    store(&binding.tone_lock,0u);release();return ok;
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
    while(load(&binding.borrowers))if(!sleep_ms(1))return false;
    /* The join and every warning/tone borrow have returned before releasing
     * the sole object binding. Join failure retains it, including delete. */
    if(!wait_lock(&binding.lifecycle_lock))return false;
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
        store(&binding.closing,0u);store(&binding.lifecycle_lock,0u);
        if(!iq4_melody_bind_99(&backend)){
            if(wait_lock(&binding.lifecycle_lock)){store(&binding.closing,1u);store(&binding.object,(uintptr_t)0);store(&binding.igloo,(uintptr_t)0);store(&binding.lifecycle_lock,0u);}
        }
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
extern "C" void iq4_melody_buzzer_base_dtor_99(void *p){if(retire((uintptr_t)p))native_call(0x8e5158,p);}
extern "C" void iq4_melody_buzzer_nondelete_99(void *p){if(retire((uintptr_t)p))native_call(0x8e5470,p);}
extern "C" void iq4_melody_buzzer_delete_99(void *p,size_t bytes){if(retire((uintptr_t)p))native_call(0x409de0,p,(uint32_t)bytes);}
