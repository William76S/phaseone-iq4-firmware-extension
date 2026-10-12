#include "trace.h"
#include "../native_runtime_01/self_read.h"
#include <stddef.h>
#include <string.h>

namespace {
struct Entry {unsigned sequence;uint64_t count,first_ns,last_ns;unsigned value,clock_error,dropped;};
static Entry entries[IQ4_TRACE99_KIND_COUNT];
static unsigned checked;
template<class T>static T get(const T *p){return __atomic_load_n(p,__ATOMIC_ACQUIRE);}
template<class T>static void put(T *p,T v){__atomic_store_n(p,v,__ATOMIC_RELEASE);}
#ifdef IQ4_STANDBY_TRACE_HOST99
extern "C" int standby_trace99_host_pins(void);
extern "C" uint64_t standby_trace99_host_clock(void);
extern "C" uintptr_t standby_trace99_host_call(uintptr_t,uintptr_t,uintptr_t);
static bool pins(){return standby_trace99_host_pins()!=0;}
static uintptr_t native(uintptr_t f,uintptr_t a,uintptr_t b=0){return standby_trace99_host_call(f,a,b);}
#else
#include "pins.h"
static bool pins(){
    unsigned char b[64];
    for(const auto &p:trace_pins99)for(size_t i=0;i<p.size;i+=sizeof b){
        size_t n=p.size-i;if(n>sizeof b)n=sizeof b;
        if(iq4_native_self_read_01(nullptr,p.va+i,b,n)!=1||memcmp(b,p.bytes+i,n))return false;
    }
    return true;
}
static uintptr_t native(uintptr_t f,uintptr_t a,uintptr_t b=0){
    return ((uintptr_t(*)(uintptr_t,uintptr_t))f)(a,b);
}
#endif
static uintptr_t word(uintptr_t p){
    uintptr_t a=0,b=0;
    return p>=4096&&p<=UINTPTR_MAX-sizeof a&&
        iq4_native_self_read_01(nullptr,p,&a,sizeof a)==1&&
        iq4_native_self_read_01(nullptr,p,&b,sizeof b)==1&&a==b?a:0;
}
static void observe(unsigned kind,unsigned value){
    Entry &e=entries[kind];unsigned sequence=get(&e.sequence);
    /* IRQ producers must never wait on a UI reader or another producer. */
    if((sequence&1)||!__atomic_compare_exchange_n(&e.sequence,&sequence,sequence+1,
            false,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE)){
        __atomic_add_fetch(&e.dropped,1u,__ATOMIC_RELAXED);return;
    }
    const uint64_t now=iq4_standby_trace_clock_99();
    const uint64_t count=get(&e.count);
    put(&e.count,count+1);
    if(!count)put(&e.first_ns,now);
    if(!now||(get(&e.last_ns)&&now<get(&e.last_ns)))put(&e.clock_error,1u);
    put(&e.last_ns,now);put(&e.value,value);put(&e.sequence,sequence+2);
}
}

extern "C" int iq4_standby_trace_prepare_99(){
    if(get(&checked))return 1;
    if(!pins())return 0;
    put(&checked,1u);return 1;
}
extern "C" int iq4_standby_trace_available_99(){return get(&checked)?1:0;}
extern "C" void iq4_standby_trace_arm_99(unsigned owned){
    if(get(&checked))observe(IQ4_TRACE99_ARM_CALL,owned?1u:0u);
}

extern "C" uint64_t iq4_standby_trace_clock_99(){
#ifdef IQ4_STANDBY_TRACE_HOST99
    return standby_trace99_host_clock();
#else
    struct {int64_t seconds,nanoseconds;} t;
    register long x8 __asm__("x8")=113;
    register long x0 __asm__("x0")=1; // Linux AArch64 CLOCK_MONOTONIC
    register long x1 __asm__("x1")=(long)&t;
    __asm__ volatile("svc 0":"+r"(x0):"r"(x8),"r"(x1):"memory","cc");
    if(x0||t.seconds<0||t.nanoseconds<0||t.nanoseconds>=1000000000||
       (uint64_t)t.seconds>UINT64_MAX/UINT64_C(1000000000))return 0;
    const uint64_t seconds=(uint64_t)t.seconds*UINT64_C(1000000000);
    if((uint64_t)t.nanoseconds>UINT64_MAX-seconds)return 0;
    return seconds+(uint64_t)t.nanoseconds;
#endif
}

extern "C" int iq4_standby_trace_snapshot_99(unsigned kind,Iq4StandbyTrace99 *out){
    if(kind>=IQ4_TRACE99_KIND_COUNT||!out)return 0;
    Entry &e=entries[kind];
    for(unsigned attempt=0;attempt<3;++attempt){
        const unsigned first=get(&e.sequence);if(first&1)continue;
        Iq4StandbyTrace99 value={get(&e.count),get(&e.first_ns),get(&e.last_ns),
            get(&e.value),get(&e.clock_error),get(&e.dropped)};
        if(first==get(&e.sequence)){*out=value;return 1;}
    }
    return 0;
}

extern "C" uintptr_t iq4_standby_trace_pl_99(void *event,uintptr_t handler,unsigned index){
    /* All uninteresting PL events (including every LV sensor frame) go
     * straight through without clock, pin checks, or object reads. */
    const unsigned kind=index==4?IQ4_TRACE99_DONE_FLUSHING:
        index==8?IQ4_TRACE99_XTRIG_START:index==9?IQ4_TRACE99_XTRIG_END:IQ4_TRACE99_KIND_COUNT;
    if(kind<IQ4_TRACE99_KIND_COUNT&&get(&checked)&&word(handler)==0xc46998&&
       word(handler+0x18+(uintptr_t)index*8)==(uintptr_t)event&&event)
        observe(kind,1);
    // Unconditional original delivery, including pin/identity/clock failures.
    return native(0x70f2f8,(uintptr_t)event);
}

extern "C" uintptr_t iq4_standby_trace_igloo_99(void *property,unsigned value,
                                               uintptr_t handler,unsigned index){
    if(index==0x17&&value<=1&&get(&checked)&&word(handler)==0xc46d60){
        const uintptr_t group=word(handler+0x2c0);
        if(group>=4096&&group<=UINTPTR_MAX-0x1b8&&group+0x1b8==(uintptr_t)property&&
           word((uintptr_t)property)==0x9f18e0)observe(IQ4_TRACE99_MULTI_XTRIG,value);
    }
    return native(0x4149b0,(uintptr_t)property,value);
}
