#include "runtime.h"
#include "pins.h"
#include "../native_runtime_01/self_read.h"
#include "../f4_native_source_02/native_calls.h"
#include "../low_latency_preparation_96/runtime.h"
#include "../stock_storage_router_55/gallery_lease.h"
#include <stddef.h>
#include <stdint.h>
#include <string.h>

extern "C" uint32_t iq4_extensions_installation_stage_02(void);
namespace {
/* Native reusable dialogs are constructed at boot. Only entering an eligible
 * dialog pauses extension work; confirmation transfers ownership to the real
 * storage worker. Hide, old FormatDone and UI state are not I/O receipts. */
enum Phase {Idle,Shown,Confirmed,Formatting,Changing};
struct Dialog {void *object;uintptr_t manager,group;unsigned card;uint32_t token;};
static Dialog dialogs[2];
static uintptr_t table[67];
static unsigned table_ready,pin_checked,pin_good;
/* Shown can recur between a worker's check and its CAS. Compare the exact
 * card and standby generation in that same atomic handoff. */
static uint64_t reservation157;
static uint64_t reservation_for157(uint32_t token,unsigned card,unsigned phase){
    return ((uint64_t)token<<32)|((uint64_t)card<<8)|phase;
}
static unsigned phase157(uint64_t r){return (unsigned)(r&255);}
static unsigned card157(uint64_t r){return (unsigned)((r>>8)&255);}
static uint32_t token157(uint64_t r){return (uint32_t)(r>>32);}
static bool transition157(uint64_t expected,uint64_t next){
    return __atomic_compare_exchange_n(&reservation157,&expected,next,false,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE);
}

#ifdef IQ4_FORMAT_HOST100
extern "C" int format100_read(uintptr_t,void*,size_t);
extern "C" uintptr_t format100_target(uintptr_t);
extern "C" uintptr_t format100_hook_target(unsigned);
extern "C" uint64_t format100_clock(void);
extern "C" int format100_pause(void);
static int read(uintptr_t p,void *b,size_t n){return format100_read(p,b,n);}
template<class T> static T native(uintptr_t p){return (T)format100_target(p);}
static uintptr_t hook_target(unsigned i){return format100_hook_target(i);}
static uint64_t clock_ns(){return format100_clock();}
static bool pause(){return format100_pause()==1;}
#else
extern "C" long iq4_native_original_syscall_01(long,...);
static int read(uintptr_t p,void *b,size_t n){return iq4_native_self_read_01(nullptr,p,b,n);}
template<class T> static T native(uintptr_t p){return (T)p;}
static uintptr_t hook_target(unsigned i){
    const uintptr_t targets[]={(uintptr_t)&iq4_format_xqd_ctor_100,(uintptr_t)&iq4_format_sd_ctor_100,
        (uintptr_t)&iq4_format_confirm_100,(uintptr_t)&iq4_format_base_dtor_100,
        (uintptr_t)&iq4_format_xqd_100,(uintptr_t)&iq4_format_sd_100,(uintptr_t)&iq4_format_unsaved_157};
    return targets[i];
}
static uint64_t clock_ns(){return iq4_f4_native_clock_02();}
static bool pause(){
    /* Linux AArch64 nanosleep=101. Sleep only on the original format worker;
     * never consume another thread's events or block the UI dispatcher. */
    struct {int64_t seconds,nanoseconds;} requested={0,10000000},remaining={0,0};
    return iq4_native_original_syscall_01(101,&requested,&remaining)==0;
}
#endif
template<class T> static T load(const T *p){return __atomic_load_n(p,__ATOMIC_ACQUIRE);}
template<class T> static void store(T *p,T v){__atomic_store_n(p,v,__ATOMIC_RELEASE);}
static bool rd(uintptr_t p,void *b,size_t n){return p>=4096&&n&&n<=4096&&p<=UINTPTR_MAX-n&&read(p,b,n)==1;}
static bool word(uintptr_t p,uintptr_t *v){uintptr_t b;return rd(p,v,8)&&rd(p,&b,8)&&b==*v;}
static bool pointer(uintptr_t p){return p>=4096&&!(p&7);}
static bool branch(uintptr_t at,uintptr_t target){
    uint32_t a,b;if(!rd(at,&a,4)||!rd(at,&b,4)||a!=b||(a&0xfc000000)!=0x94000000)return false;
    int64_t d=a&0x3ffffff;if(d&0x2000000)d-=0x4000000;
    return (int64_t)at+d*4==(int64_t)target;
}
static bool pins(){
    if(load(&pin_checked))return load(&pin_good)!=0;
    unsigned char b[64];bool ok=true;
    for(const auto &p:format_pins100){
        for(size_t o=0;o<p.size;o+=sizeof b){size_t n=p.size-o;if(n>sizeof b)n=sizeof b;
            if(!rd(p.va+o,b,n)||memcmp(b,p.bytes+o,n)){ok=false;break;}}
        if(!ok)break;
    }
    const uintptr_t sites[]={0x4f056c,0x4f0604,0x524a7c,0x524fbc,0x901f68,0x46bb1c,0x5245f0};
    for(unsigned i=0;ok&&i<7;++i)ok=branch(sites[i],hook_target(i));
    store(&pin_good,ok?1u:0u);store(&pin_checked,1u);return ok;
}
static bool on_ui(uintptr_t manager){
    uintptr_t q,v,back;
    return pointer(manager)&&iq4_f4_native_current_02(&q)==1&&word(q,&v)&&v==0xb91f48&&
        word(q+0x1c8,&back)&&back==manager&&word(manager,&v)&&v==0xb8f358&&word(manager+8,&back)&&back==q;
}
static bool group_shape(uintptr_t group,unsigned expected){
    uintptr_t v;unsigned char kind,again;
    return pointer(group)&&word(group,&v)&&v==0xbca228&&rd(group+0x13f3,&kind,1)&&
        rd(group+0x13f3,&again,1)&&kind==again&&kind==(expected==11?2:4)&&
        word(group+0x7d8,&v)&&v==0x9f18e0;
}
static Dialog *owned(void *object){for(auto &d:dialogs)if(object&&d.object==object)return &d;return nullptr;}
static Dialog *request_owner(void *dto){for(auto &d:dialogs)if(d.object&&(uintptr_t)dto==d.group+0x7d8)return &d;return nullptr;}
static bool bind(Dialog *d){
    uintptr_t v,g;return d&&on_ui(d->manager)&&group_shape(d->group,d->card)&&
        word((uintptr_t)d->object,&v)&&v==(uintptr_t)&table[2]&&
        word((uintptr_t)d->object+0x238,&g)&&g==d->group;
}
static uint32_t acquire(unsigned selected,unsigned next){
    if(!transition157(Idle,Changing))return 0;
    if(iq4_stock_card_maintenance_begin_100(selected)!=1){store(&reservation157,uint64_t(Idle));return 0;}
    const uint32_t token=iq4_standby_maintenance_begin_100();
    if(!token){iq4_stock_card_maintenance_end_100(selected,0);store(&reservation157,uint64_t(Idle));return 0;}
    store(&reservation157,reservation_for157(token,selected,next));return token;
}
static void release(unsigned selected,unsigned expected,uint32_t token,unsigned success){
    if(!token||!transition157(reservation_for157(token,selected,expected),Changing))return;
    iq4_stock_card_maintenance_end_100(selected,success);
    iq4_standby_maintenance_end_100(token);
    store(&reservation157,uint64_t(Idle));
}
// The owned Show and its count getter run on the same UI queue.
static Dialog *showing157;
static void show(void *object){
    Dialog *d=owned(object);
    Dialog *previous=showing157;
    showing157=bind(d)&&pins()?d:nullptr;
    try{native<void(*)(void*)>(0x5245d8)(object);}
    catch(...){showing157=previous;if(d)release(d->card,Shown,d->token,0);throw;}
    showing157=previous;
}
static void hide(void *object){
    Dialog *d=owned(object);
    try{native<void(*)(void*)>(0x524840)(object);}
    catch(...){if(d)release(d->card,Shown,d->token,0);throw;}
    if(d)release(d->card,Shown,d->token,0);
}
static void construct(unsigned selected,void *object,const char *name,void *manager,void *group,const char *label){
    native<void(*)(void*,const char*,void*,void*,const char*)>(0x524060)(object,name,manager,group,label);
    Dialog &d=dialogs[selected==11?0:1];uintptr_t v,g;
    if(d.object||iq4_extensions_installation_stage_02()!=100||!pins()||!pointer((uintptr_t)object)||
        !on_ui((uintptr_t)manager)||!group_shape((uintptr_t)group,selected)||
        !word((uintptr_t)object,&v)||v!=0xb9bf98||
        !word((uintptr_t)object+0x238,&g)||g!=(uintptr_t)group)return;
    if(!table_ready){
        if(!rd(0xb9bf88,table,sizeof table)||table[0]||table[1]!=0xb9c288||
            table[2+0x158/8]!=0x5245d8||table[2+0x160/8]!=0x524840)return;
        table[2+0x158/8]=(uintptr_t)&show;table[2+0x160/8]=(uintptr_t)&hide;table_ready=1;
    }
    d={object,(uintptr_t)manager,(uintptr_t)group,selected,0};
    const uintptr_t own=(uintptr_t)&table[2];memcpy(object,&own,8);
}
struct FormatScope {
    unsigned selected;uint32_t token;
    ~FormatScope(){if(token)release(selected,Formatting,token,0);}
};
static int format(unsigned selected,uintptr_t base){
    /* Failure keeps the native cannot-unmount path; it never reports success,
     * clears foreign handles or executes mkfs without extension quiescence. */
    if(!pointer(base)||!pins())return 2;
    const uint64_t seen=load(&reservation157);uint32_t token=token157(seen);
    if(seen==Idle){token=acquire(selected,Formatting);if(!token)return 2;}
    else{
        if(!token||card157(seen)!=selected||(phase157(seen)!=Confirmed&&phase157(seen)!=Shown)||
            !transition157(seen,reservation_for157(token,selected,Formatting)))return 2;
    }
    FormatScope scope{selected,token};
    const uint64_t start=clock_ns();if(!start)return 2;
    uint64_t last=start;
    auto in_time=[&](){
        const uint64_t now=clock_ns();
        if(now<last||now-start>=UINT64_C(30000000000))return false;
        last=now;return true;
    };
    bool frozen=false;
    for(unsigned attempts=0;attempts<3001;++attempts){
        if(!in_time())return 2;
        if(iq4_standby_maintenance_ready_100(token)==1){
            int ready=iq4_stock_card_maintenance_commit_100(selected);
            if(ready<0)return 2;if(ready==1){frozen=true;break;}
        }
        if(!in_time()||!pause())return 2;
    }
    if(!frozen||!in_time())return 2;
    const int result=native<int(*)(uintptr_t)>(0x900e18)(base);
    /* Match the stock completion classification. In particular native result
     * 3 means erase succeeded but remount failed, not a fabricated full success. */
    release(selected,Formatting,token,result==1||result==3);scope.token=0;return result;
}
}
extern "C" void iq4_format_xqd_ctor_100(void *p,const char *n,void *m,void *g,const char *l){construct(11,p,n,m,g,l);}
extern "C" void iq4_format_sd_ctor_100(void *p,const char *n,void *m,void *g,const char *l){construct(10,p,n,m,g,l);}
extern "C" uint32_t iq4_format_unsaved_157(uintptr_t dto){
    // The storage worker can change UnsavedImages between UI reads. Use
    // exactly the value Show receives, preserving native exceptions.
    const uint32_t unsaved=native<uint32_t(*)(uintptr_t)>(0x414b28)(dto);
    Dialog *d=showing157;
    uintptr_t vt;
    if(!unsaved&&d&&dto==d->group+0x388&&bind(d)&&word(dto,&vt)&&vt==0xc22df8){
        if(const uint32_t token=acquire(d->card,Shown))d->token=token;
    }
    return unsaved;
}
extern "C" void iq4_format_confirm_100(void *dto,unsigned value){
    Dialog *d=request_owner(dto);
    if(value&&bind(d)&&pins()){
        if(d->token)(void)transition157(reservation_for157(d->token,d->card,Shown),
                                       reservation_for157(d->token,d->card,Confirmed));
    }
    try{native<void(*)(void*,unsigned)>(0x4149b0)(dto,value);}
    catch(...){
        /* A setter can enqueue before it throws. Only a validated false DTO
         * permits ending the confirmed gate; a true request belongs to worker. */
        if(d&&bind(d)&&!native<unsigned(*)(void*)>(0x41497c)(dto))release(d->card,Confirmed,d->token,0);
        throw;
    }
}
extern "C" void iq4_format_base_dtor_100(void *object){
    Dialog *d=owned(object);
    if(d){release(d->card,Shown,d->token,0);d->object=nullptr;}
    native<void(*)(void*)>(0x4f8f60)(object);
}
extern "C" int iq4_format_xqd_100(uintptr_t base){return format(11,base);}
extern "C" int iq4_format_sd_100(uintptr_t base){return format(10,base);}
