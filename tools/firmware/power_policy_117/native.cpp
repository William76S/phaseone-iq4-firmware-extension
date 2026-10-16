#include "native.h"
#include "runtime.h"
#include "../native_runtime_01/self_read.h"
#include <string.h>

namespace {
/* This scope is deliberately independent of capture class and camera type.
 * Even an unrecognized native resource requests full performance first.
 * enter/leave must not throw or call a native resource API. Their disabled
 * implementation is an inexpensive atomic check; an enabled enter synchronizes
 * restoration with the controller's downshift I/O gate. */
struct Identity {uintptr_t table,name;unsigned actual,requested;};
static constexpr Identity ids[]={
    {0xdb6a20,0x9f3fd8,0x320,0x240}, // AsynchronousWithTimer: Working
    {0xdb6628,0x9f3fd0,0x320,0x240}, // Asynchronous: PL
    {0xdb6e20,0x9f4df8,0x29c,0x2a0}, // synchronous PowerControl: PL_MGT_EN
};
static uintptr_t owners[3];
static unsigned poisoned,checked;
template<class T>static T load(const T *p){return __atomic_load_n(p,__ATOMIC_ACQUIRE);}
template<class T>static void store(T *p,T v){__atomic_store_n(p,v,__ATOMIC_RELEASE);}
static bool copy(uintptr_t p,void *out,size_t n){
    return p>=4096 && p<=UINTPTR_MAX-n &&
           iq4_native_self_read_01(nullptr,p,out,n)==1;
}
template<class T>static bool scalar(uintptr_t p,T &out){return copy(p,&out,sizeof out);}
static bool identify(uintptr_t api,unsigned i){
    uintptr_t table=0,name=0;
    return !(api&7)&&scalar(api,table)&&scalar(api+0x68,name)&&
           table==ids[i].table&&name==ids[i].name;
}
static unsigned bound(){
    unsigned v=0;
    for(unsigned i=0;i<3;++i)if(load(&owners[i]))v|=1u<<i;
    return v;
}
/* Binding observes only exact process-lifetime objects from main(). The saved
 * pointer is never passed into native code. Every idle observation revalidates
 * type and literal identity using bounded self reads. Missing/bad/reused memory
 * is unknown, never idle. No resource mutex is taken: the async Request hook
 * is itself called with that mutex held. */
static void bind(uintptr_t api,uintptr_t callback,unsigned slot,uint64_t client){
    if(bound()==7||load(&poisoned))return;
    if(api<4096||(api&7)||api>UINTPTR_MAX-0x340)return;
    uintptr_t name=0;
    if(!scalar(api+0x68,name))return;
    for(unsigned i=0;i<3;++i){
        if(name!=ids[i].name)continue;
        uintptr_t method=0;uint32_t mask=0;
        if(!identify(api,i)||!scalar(ids[i].table+slot,method)||method!=callback||
           client>=32||!scalar(api+0x17c,mask)||!(mask&(1u<<client))){
            store(&poisoned,1u);return;
        }
        uintptr_t previous=0;
        if(!__atomic_compare_exchange_n(&owners[i],&previous,api,false,
                                       __ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE)&&previous!=api)
            store(&poisoned,1u);
        return;
    }
}
/* PL/Working begin with an initial owner in their constructor; a post-boot
 * idle run need not have observed a subsequent Request hook. The original
 * process-wide DeviceRequest list supplies this read-only discovery fallback.
 * Finish and validate the whole bounded traversal before publishing bindings. */
static bool discover(){
    uintptr_t head=0,tail=0,head_after=0,tail_after=0;
    if(!scalar(0x41fc5e8,head)||!scalar(0x41fc5f0,tail)||!head||!tail)return false;
    uintptr_t found[3]={},seen[128]={},p=head;unsigned count=0;
    while(p){
        if(count==128||p<4096||(p&7)||p>UINTPTR_MAX-0x340)return false;
        for(unsigned n=0;n<count;++n)if(seen[n]==p)return false;
        seen[count++]=p;
        uintptr_t name=0,next=0,next_again=0;
        if(!scalar(p+0x68,name)||!scalar(p+0x170,next))return false;
        for(unsigned i=0;i<3;++i)if(name==ids[i].name){
            if(found[i]||!identify(p,i))return false;
            found[i]=p;
        }
        if(!scalar(p+0x170,next_again)||next!=next_again||(!next&&p!=tail))return false;
        p=next;
    }
    if(!scalar(0x41fc5e8,head_after)||!scalar(0x41fc5f0,tail_after)||
       head!=head_after||tail!=tail_after||!found[0]||!found[1]||!found[2])return false;
    for(unsigned i=0;i<3;++i){
        uintptr_t previous=0;
        if(!__atomic_compare_exchange_n(&owners[i],&previous,found[i],false,
                                       __ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE)&&previous!=found[i]){
            store(&poisoned,1u);return false;
        }
    }
    return true;
}
struct State {uintptr_t api;uint32_t mask,requested,actual;uint8_t shutdown;};
static bool observe(unsigned i,State &s){
    s={};s.api=load(&owners[i]);
    if(!s.api||!identify(s.api,i)||!scalar(s.api+0x17c,s.mask)||
       !scalar(s.api+0x178,s.shutdown)||!scalar(s.api+ids[i].actual,s.actual))return false;
    if(i==2){uint8_t request=0;if(!scalar(s.api+ids[i].requested,request))return false;s.requested=request;}
    else if(!scalar(s.api+ids[i].requested,s.requested))return false;
    return s.shutdown==0 && s.mask==0 && s.requested==0 && s.actual==0;
}
static bool same(const State&a,const State&b){
    return a.api==b.api&&a.mask==b.mask&&a.requested==b.requested&&
           a.actual==b.actual&&a.shutdown==b.shutdown;
}
static uintptr_t target(unsigned i);
static bool hooks_present(){
    constexpr uintptr_t sites[]={0x8ca6cc,0x8ca9cc};
    for(unsigned i=0;i<2;++i){
        const int64_t delta=(int64_t)target(i)-(int64_t)sites[i];
        if((delta&3)||delta<-(INT64_C(1)<<27)||delta>=(INT64_C(1)<<27))return false;
        const uint32_t expected=0x94000000u|((uint32_t)(delta/4)&0x03ffffffu);
        uint32_t got=0;if(!scalar(sites[i],got)||got!=expected)return false;
    }
    return true;
}
#ifdef IQ4_DVFS_NATIVE_HOST117
extern "C" int iq4_dvfs_native_host_pins_117(void);
static bool pins(){return iq4_dvfs_native_host_pins_117()!=0;}
extern "C" uintptr_t iq4_dvfs_native_host_target_117(unsigned);
static uintptr_t target(unsigned i){return iq4_dvfs_native_host_target_117(i);}
#else
#include "native_pins.h"
static bool pins(){
    unsigned char b[64];
    for(const auto&p:dvfs_native_pins117)for(size_t i=0;i<p.size;i+=sizeof b){
        size_t n=p.size-i;if(n>sizeof b)n=sizeof b;
        if(!copy(p.va+i,b,n)||!iq4_dvfs_native_pin_117(p.va+i,b,p.bytes+i,n))return false;
    }
    return true;
}
static uintptr_t target(unsigned i){
    return i?(uintptr_t)&iq4_dvfs_native_request_wait_117:(uintptr_t)&iq4_dvfs_native_request_117;
}
#endif
}

extern "C" unsigned iq4_dvfs_native_bound_117(){return bound();}
extern "C" int iq4_dvfs_native_idle_117(){
    if(load(&poisoned))return 0;
    if(!load(&checked)){if(!hooks_present()||!pins())return 0;store(&checked,1u);}
    if(bound()!=7&&!discover())return 0;
    State a[3],b[3];
    for(unsigned i=0;i<3;++i)if(!observe(i,a[i]))return 0;
    for(unsigned i=0;i<3;++i)if(!observe(i,b[i])||!same(a[i],b[i]))return 0;
    return !load(&poisoned);
}

extern "C" uint64_t iq4_dvfs_native_request_117(uintptr_t api,uint64_t first,
                                                uint64_t client,uintptr_t callback){
    Iq4DvfsWork117 work;
    bind(api,callback,0x10,client);
    return ((uint64_t(*)(uintptr_t,uint64_t,uint64_t))callback)(api,first,client);
}
extern "C" uint64_t iq4_dvfs_native_request_wait_117(uintptr_t api,uint64_t first,
                         uint64_t client,uint64_t timeout,uintptr_t callback){
    Iq4DvfsWork117 work;
    bind(api,callback,0x28,client);
    return ((uint64_t(*)(uintptr_t,uint64_t,uint64_t,uint64_t))callback)(api,first,client,timeout);
}

extern "C" int iq4_dvfs_native_pin_117(uintptr_t va,const void *got_,
                                         const void *original_,size_t n){
    if(!got_||!original_||!n||va>UINTPTR_MAX-n)return 0;
    const auto *got=(const unsigned char*)got_,*original=(const unsigned char*)original_;
    constexpr uintptr_t sites[]={0x8ca6cc,0x8ca9cc};
    constexpr uint32_t old[]={0xd63f0060,0xd63f0080};
    uint32_t replacement[2]={},observed[2]={};
    for(unsigned i=0;i<2;++i){
        if(va>=sites[i]+4||va+n<=sites[i])continue;
        const uintptr_t destination=target(i);
        const int64_t delta=(int64_t)destination-(int64_t)sites[i];
        if((delta&3)||delta<-(INT64_C(1)<<27)||delta>=(INT64_C(1)<<27))return 0;
        replacement[i]=0x94000000u|((uint32_t)(delta/4)&0x03ffffffu);
        if(va<=sites[i]&&sites[i]+4<=va+n)
            memcpy(&observed[i],got+(sites[i]-va),4);
        else if(!copy(sites[i],&observed[i],4))return 0;
        if(observed[i]!=old[i]&&observed[i]!=replacement[i])return 0;
    }
    for(size_t k=0;k<n;++k){
        bool matched=false;
        for(unsigned i=0;i<2;++i)if(va+k>=sites[i]&&va+k<sites[i]+4){
            const unsigned shift=(unsigned)(va+k-sites[i])*8;
            if(original[k]!=(unsigned char)(old[i]>>shift))return 0;
            if(got[k]!=(unsigned char)(observed[i]>>shift))return 0;
            matched=true;break;
        }
        if(!matched&&got[k]!=original[k])return 0;
    }
    return 1;
}
#ifdef IQ4_DVFS_NATIVE_HOST117
extern "C" void iq4_dvfs_native_reset_host_117(){
    for(auto&o:owners)store(&o,(uintptr_t)0);
    store(&poisoned,0u);store(&checked,0u);
}
#endif
