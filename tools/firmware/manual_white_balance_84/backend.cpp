#include "backend.h"
#include "conversion.h"
#include "conversion_pins.h"
#include "backup.h"
#include "../native_runtime_01/self_read.h"
#include <stddef.h>
#include <string.h>
#if !defined(IQ4_MANUAL_WB_BACKEND_HOST84) && (!defined(__aarch64__) || !defined(__linux__))
#error "Production WB backend requires AArch64 Linux; use explicit synthetic host ports for tests."
#endif
extern "C" void iq4_manual_wb_refresh_ui_84(void);
#ifndef IQ4_MANUAL_WB_BACKEND_HOST84
extern "C" long iq4_native_original_syscall_01(long,...);
#endif

namespace {
static_assert(sizeof(uintptr_t)==8,"stock pointer ABI");
struct Rgb { float r,g,b; };
static_assert(sizeof(Rgb)==12,"stock WbStruct is an AArch64 three-float HFA");
#include "backend_pins.h"
constexpr uintptr_t ctor_ui=0x595bf0, ctor_processor=0x7e1fe4;
constexpr uintptr_t mode_get=0x503768, mode_set=0x50385c;
constexpr uintptr_t rgb_get=0x6a8c84, rgb_set=0x6a8ce8, current_thread=0x710b0c;
struct Binding { uintptr_t ui,raw,processor,helper,queue,handler,handler_queue; unsigned invalid,hold,busy; uint64_t last_write; };
static Binding binding;
struct Pick { Iq4WbReadout88 value; uint32_t origin; int status; };
struct Applied { Iq4ManualWbValues84 values; Rgb rgb; bool valid; };
static Applied last_applied; // Protected by Guard; exact draft only while C3 RGB agrees.
static Pick last_pick; // UI-owner RAM only. Never inferred from C1/C2/C3 at boot.
struct NativeObserver {const uintptr_t *vt;uintptr_t queue;const char *name;void *extension;};
struct Wake {alignas(16) unsigned char event[0xb8];NativeObserver observer;uintptr_t table[5];uintptr_t queue;unsigned attempted,ready;};
static Wake wake;
static Wake ui_wake;
struct Snapshot {uint32_t mode;Rgb active,custom3;};
struct Request {unsigned state;int status;int32_t kelvin,tint;unsigned early_refresh;Snapshot submitted;};
static Request request; /* 0 idle/completed, 1 queued, 2 running; one resident request. */
#ifdef IQ4_MANUAL_WB_BACKEND_HOST84
extern "C" uintptr_t iq4_manual_wb_backend_test_target_84(uintptr_t);
extern "C" uint64_t iq4_manual_wb_backend_test_clock_84(void);
#endif
template<class F> static F native(uintptr_t address) {
#ifdef IQ4_MANUAL_WB_BACKEND_HOST84
    address=iq4_manual_wb_backend_test_target_84(address);
#endif
    return reinterpret_cast<F>(address);
}
static bool pointer(uintptr_t p,size_t n=8) { return p>=4096 && !(p&7) && p<=UINTPTR_MAX-n; }
static int bytes(uintptr_t p,void *out,size_t n) {
    return p>=4096 && p<=UINTPTR_MAX-n && iq4_native_self_read_01(nullptr,p,out,n)==1;
}
template<class T> static bool stable(uintptr_t p,T *out) {
    T a,b;
    if(!bytes(p,&a,sizeof a)||!bytes(p,&b,sizeof b)||memcmp(&a,&b,sizeof a))return false;
    *out=a;return true;
}
static bool equals(uintptr_t p,uintptr_t expected) { uintptr_t v;return stable(p,&v)&&v==expected; }
static bool pins() {
#ifndef IQ4_MANUAL_WB_BACKEND_HOST84
    constexpr uintptr_t sites[]={0x6a8ae4,0x6a8b74,0x6a8bb4};
    for(uintptr_t site:sites) {
        uint32_t call;
        if(!stable(site,&call)||(call&0xfc000000u)!=0x94000000u)return false;
        int64_t delta=call&0x3ffffffu;
        if(delta&0x2000000)delta-=0x4000000;
        const int64_t target=site==0x6a8ae4?reinterpret_cast<int64_t>(&iq4_manual_wb_active_mode_157):
                                                reinterpret_cast<int64_t>(&iq4_manual_wb_slot_157);
        if(static_cast<int64_t>(site)+4*delta!=target)return false;
    }
#endif
    unsigned char a[512],b[512];
    for(const auto &pin:iq4_manual_wb_backend_pins_84) {
        if(pin.length>sizeof a||!bytes(pin.va,a,pin.length)||!bytes(pin.va,b,pin.length)||
           memcmp(a,b,pin.length)||memcmp(a,pin.bytes,pin.length))return false;
    }
    for(const auto &pin:iq4_manual_wb_conversion_pins84) {
        uint32_t word;
        if(!stable(pin.address,&word)||word!=pin.word)return false;
    }
    return true;
}
static bool ui_rgb(uintptr_t ui,uintptr_t raw,uint32_t label) {
    uint32_t id;
    return equals(ui,0xbbb510)&&equals(ui+8,raw)&&stable(ui+0x10,&id)&&id==label&&
        equals(raw,0xbb3db8)&&equals(0xbb3db8+0x40,0x52147c)&&equals(0xbb3db8+0x48,0x50379c);
}
static bool settings_identity(uintptr_t ui,uintptr_t raw) {
    uint32_t count,label;
    const uintptr_t mode_ui=ui+8;
    /* 597e08 stores metadata at DTO+10, count at +18 and ID at +1c.
     * This nested enum has a different layout from the RGB DTO at 598234. */
    return pointer(ui,0x688)&&pointer(raw,0x4a8)&&equals(ui,0xbb98e0)&&equals(raw,0xbb19d8)&&
        equals(mode_ui,0xbbb8c8)&&equals(mode_ui+8,raw+8)&&equals(mode_ui+0x10,0xf51fb8)&&
        stable(mode_ui+0x18,&count)&&count==9&&stable(mode_ui+0x1c,&label)&&label==107&&
        equals(raw+8,0xbb3f58)&&equals(0xbb3f58+0x40,mode_get)&&equals(0xbb3f58+0x48,mode_set)&&
        ui_rgb(ui+0x308,raw+0xe8,117)&&ui_rgb(ui+0x3e8,raw+0x1d8,118)&&
        ui_rgb(ui+0x4c8,raw+0x2c8,119)&&ui_rgb(ui+0x5a8,raw+0x3b8,120);
}
static bool finite(float f) { uint32_t u;memcpy(&u,&f,sizeof u);return (u&0x7f800000u)!=0x7f800000u; }
static bool original_rgb(const Rgb &v) { return finite(v.r)&&finite(v.g)&&finite(v.b); }
static bool new_rgb(const Rgb &v) {
    return original_rgb(v)&&v.r>0&&v.g>0&&v.b>0&&v.r<=8&&v.g<=8&&v.b<=8;
}
static bool same_rgb(const Rgb &a,const Rgb &b) { return !memcmp(&a,&b,sizeof a); }
static uint64_t clock_ns() {
#ifdef IQ4_MANUAL_WB_BACKEND_HOST84
    return iq4_manual_wb_backend_test_clock_84();
#else
    struct Timespec {int64_t sec,nsec;} now;
    if(iq4_native_original_syscall_01(113,1,&now)||now.sec<0||now.nsec<0||
       now.nsec>=1000000000||now.sec>INT64_MAX/1000000000)return 0;
    return uint64_t(now.sec)*1000000000+uint64_t(now.nsec);
#endif
}
struct Guard {
    bool owned;
    Guard():owned(!__atomic_exchange_n(&binding.busy,1u,__ATOMIC_ACQUIRE)){}
    ~Guard(){if(owned)__atomic_store_n(&binding.busy,0u,__ATOMIC_RELEASE);}
    void release(){if(owned){__atomic_store_n(&binding.busy,0u,__ATOMIC_RELEASE);owned=false;}}
};
static int gate(bool worker=false,bool picker=false) {
    if(__atomic_load_n(&binding.hold,__ATOMIC_ACQUIRE))return IQ4_MANUAL_WB_UNKNOWN_BACKEND84;
    if(__atomic_load_n(&binding.invalid,__ATOMIC_ACQUIRE))return IQ4_MANUAL_WB_IDENTITY_BACKEND84;
    uintptr_t ui=__atomic_load_n(&binding.ui,__ATOMIC_ACQUIRE),raw=__atomic_load_n(&binding.raw,__ATOMIC_ACQUIRE);
    uintptr_t ctx=__atomic_load_n(&binding.processor,__ATOMIC_ACQUIRE),helper=__atomic_load_n(&binding.helper,__ATOMIC_ACQUIRE);
    if(!ui||!raw||!ctx||!helper||!binding.handler||!binding.handler_queue)return IQ4_MANUAL_WB_UNBOUND_BACKEND84;
    if(!pins()||!settings_identity(ui,raw)||!pointer(ctx,0x160)||!pointer(helper,0x38)||
       (!picker&&!equals(ctx+0x158,helper))||!equals(binding.handler,0xc04970)||
       !equals(binding.handler+8,binding.handler_queue)||!equals(binding.handler_queue,0xc23b98))return IQ4_MANUAL_WB_IDENTITY_BACKEND84;
    uintptr_t queue=native<uintptr_t(*)()>(current_thread)();
    if(worker)return queue==binding.handler_queue?1:IQ4_MANUAL_WB_THREAD_BACKEND84;
    if(!pointer(queue)||!equals(queue,0xb91f48))return IQ4_MANUAL_WB_THREAD_BACKEND84;
    if(binding.queue&&queue!=binding.queue)return IQ4_MANUAL_WB_THREAD_BACKEND84;
    binding.queue=queue;
    return 1;
}
static bool get_rgb(uintptr_t ui,Rgb *out) {
    Rgb a=native<Rgb(*)(uintptr_t)>(rgb_get)(ui),b=native<Rgb(*)(uintptr_t)>(rgb_get)(ui);
    if(!original_rgb(a)||!same_rgb(a,b))return false;
    *out=a;return true;
}
static bool get_mode(uint32_t *out) {
    uint32_t a=native<uint32_t(*)(uintptr_t)>(mode_get)(binding.raw+8);
    uint32_t b=native<uint32_t(*)(uintptr_t)>(mode_get)(binding.raw+8);
    if(a!=b||a>8)return false;*out=a;return true;
}
static bool snapshot(Snapshot *out,bool complete=true) {
    Snapshot a,b;
    if(!get_mode(&a.mode)||!get_rgb(binding.ui+0x308,&a.active)||!get_rgb(binding.ui+0x5a8,&a.custom3)||
       !get_mode(&b.mode)||a.mode!=b.mode||!get_rgb(binding.ui+0x308,&b.active)||
       !get_rgb(binding.ui+0x5a8,&b.custom3)||!same_rgb(a.active,b.active)||!same_rgb(a.custom3,b.custom3))return false;
    /* While enum7 is selected, the native handler's slot and active value must
     * agree before a write can safely be restored using ordinary setters. */
    if(complete&&a.mode==7&&!same_rgb(a.active,a.custom3))return false;
    if(complete&&(a.mode==5||a.mode==6)) {
        Rgb selected;
        if(!get_rgb(binding.ui+(a.mode==5?0x3e8:0x4c8),&selected)||!same_rgb(selected,a.active))return false;
    }
    if(!get_mode(&b.mode)||a.mode!=b.mode)return false;
    *out=a;return true;
}
enum WriteStep157 {NoWrite157,Mode157,Active157,Custom157};
static bool set_mode_if157(uint32_t expected,uint32_t mode,WriteStep157 *step=nullptr,uint64_t now=0) {
    auto setter=native<void(*)(uintptr_t,uint32_t)>(mode_set);
    uint32_t live;
    if(!get_mode(&live)||live!=expected)return false;
    // A throwing getter has not written anything. Once inside the setter,
    // even a throw may follow a mutation and must respect the rate limit.
    if(step){binding.last_write=now;*step=Mode157;}
    setter(binding.raw+8,mode);
    return true;
}
// Only SettingsHandlers writes this record. Its delayed active-RGB listener
// can see a later preset even though the RGB change belongs to Manual/C3.
struct ActiveChange157 {Rgb value;bool pending;};
static ActiveChange157 active_change157,delivery157;
static void set_rgb(uintptr_t ui,const Rgb &rgb) {
    if(ui==binding.ui+0x308){
        Rgb old;
        if(!get_rgb(ui,&old)||!same_rgb(old,rgb))active_change157={rgb,true};
    }
    native<void(*)(uintptr_t,Rgb)>(rgb_set)(ui,rgb);
}
static bool verify(uint32_t mode,const Rgb &active,const Rgb &custom3,bool complete=true) {
    Snapshot readback;
    return snapshot(&readback,complete)&&readback.mode==mode&&same_rgb(readback.active,active)&&same_rgb(readback.custom3,custom3);
}
static bool restore157(const Snapshot &before,const Rgb &draft,WriteStep157 step){
    Snapshot current;
    if(gate(true)!=1||!snapshot(&current,false))return false;
    // Only undo values this request could have written. A later preset
    // owns its mode even if it arrived inside a native setter.
    if(current.mode==7){
        if((!same_rgb(current.active,before.active)&&(step<Active157||!same_rgb(current.active,draft)))||
           (!same_rgb(current.custom3,before.custom3)&&(step<Custom157||!same_rgb(current.custom3,draft))))return false;
        set_rgb(binding.ui+0x5a8,before.custom3);
        if(!snapshot(&current,false)||!same_rgb(current.custom3,before.custom3))return false;
        if(current.mode==7){
            if(!same_rgb(current.active,before.active)&&!same_rgb(current.active,draft))return false;
            const bool restored=set_mode_if157(7,before.mode);
            if(!snapshot(&current,false))return false;
            if(!restored&&current.mode==7)return false;
            if(current.mode==before.mode){
                if(!same_rgb(current.active,before.active)&&!same_rgb(current.active,draft))return false;
                set_rgb(binding.ui+0x308,before.active);
                return verify(before.mode,before.active,before.custom3);
            }
        }
    }
    // Native listeners read the final properties on their queue. Never
    // change a newer mode or set either C1 or C2 directly.
    if(step==Custom157&&same_rgb(current.custom3,draft)&&!same_rgb(before.custom3,draft)){
        set_rgb(binding.ui+0x5a8,before.custom3);
        if(!snapshot(&current,false)||!same_rgb(current.custom3,before.custom3))return false;
    }
    if(step>=Active157&&same_rgb(current.active,draft)){
        Rgb target=before.active;
        if(current.mode==5||current.mode==6){
            if(!get_rgb(binding.ui+(current.mode==5?0x3e8:0x4c8),&target))return false;
        }
        if(!same_rgb(target,draft)){
            if(!verify(current.mode,draft,current.custom3,false))return false;
            set_rgb(binding.ui+0x308,target);
            return verify(current.mode,target,current.custom3);
        }
    }
    return true;
}
static int rollback(const Snapshot &before,const Rgb &draft,WriteStep157 step) {
    try {
        if(restore157(before,draft,step))return IQ4_MANUAL_WB_NATIVE_BACKEND84;
    } catch (...) {}
    __atomic_store_n(&binding.hold,1u,__ATOMIC_RELEASE);
    return IQ4_MANUAL_WB_UNKNOWN_BACKEND84;
}
/* Verify the exact native event/observer/queue registration under the original
 * queue-global recursive mutex. No private list implementation or allocation. */
static int registered(const Wake &wake) {
    uintptr_t engine,p,tail,prev,next,back,vt,entry,event,queue,observer;uint32_t kind;
    if(!stable(0xf553d0,&kind)||kind!=1||!stable(0xf553a8,&engine)||!engine)return -1;
    int result=-1;bool locked=false;
    try {
        native<void(*)(uintptr_t)>(0x71242c)(0xf553c0);locked=true;
        const uintptr_t head=wake.queue+0x78;prev=head;
        unsigned count=0,found=0;
        if(!stable(head+8,&p)||!stable(head+16,&tail))goto done;
        while(p!=head) {
            if(++count>4096||!pointer(p,32)||!stable(p,&vt)||vt!=0xc23cb8||
               !stable(p+8,&next)||!stable(p+16,&back)||back!=prev||!stable(p+24,&entry)||
               !pointer(entry,0x88)||p!=entry+0x68||!stable(next+16,&back)||back!=p||
               !stable(entry+8,&event)||!stable(entry+0x30,&queue)||queue!=wake.queue||
               !stable(entry+0x40,&observer))goto done;
            if(event==(uintptr_t)wake.event&&observer==(uintptr_t)&wake.observer&&++found>1)goto done;
            prev=p;p=next;
        }
        if(prev==tail)result=found?1:0;
    done:;
    } catch (...) {result=-1;}
    if(locked)try {if(native<int(*)(uintptr_t)>(0x40a730)(0xf553c0))result=-1;}catch(...){result=-1;}
    return result;
}
static void no_dtor(NativeObserver*){}
static void notified(NativeObserver*,void*);
static void ui_notified(NativeObserver*,void*);
static bool attach_wake(Wake &wake,uintptr_t queue,void(*callback)(NativeObserver*,void*)) {
    if(wake.attempted)return wake.ready==1;
    wake.attempted=1;
    wake.queue=queue;
    native<void(*)(void*,const char*)>(0x70f12c)(wake.event,"IQ4ManualWhiteBalance84");
    if(!equals((uintptr_t)wake.event,0xc237a0))return false;
    native<void(*)(void*,const char*,uintptr_t)>(0x70fe3c)(&wake.observer,"IQ4ManualWhiteBalance84",queue);
    if(wake.observer.queue!=queue)return false;
    wake.table[0]=0;wake.table[1]=0xc23ab0;wake.table[2]=(uintptr_t)no_dtor;
    wake.table[3]=(uintptr_t)no_dtor;wake.table[4]=(uintptr_t)callback;
    wake.observer.vt=wake.table+2;wake.observer.extension=&wake;
    if(registered(wake)!=0)return false;
    native<void(*)(void*,void*)>(0x70fed8)(&wake.observer,wake.event);
    if(registered(wake)!=1)return false;
    __atomic_store_n(&wake.ready,1u,__ATOMIC_RELEASE);return true;
}
}

extern "C" uint32_t iq4_manual_wb_active_mode_157(uintptr_t source,uintptr_t getter){
    const uint32_t mode=native<uint32_t(*)(uintptr_t)>(getter)(source);
    const uintptr_t q=__atomic_load_n(&binding.handler_queue,__ATOMIC_ACQUIRE);
    if(q&&source==__atomic_load_n(&binding.raw,__ATOMIC_ACQUIRE)+8&&getter==mode_get&&
       native<uintptr_t(*)()>(current_thread)()==q){
        // Every active event passes here, including Auto or a fixed preset
        // for which no slot setter follows. Never carry one into a later edit.
        delivery157=active_change157;
        active_change157.pending=false;
        if(mode!=5&&mode!=6)delivery157.pending=false;
    }
    return mode;
}
extern "C" void iq4_manual_wb_slot_157(uintptr_t target,Iq4ManualWbRgb84 value) {
    const Rgb rgb{value.r,value.g,value.b};
    const uintptr_t ui=__atomic_load_n(&binding.ui,__ATOMIC_ACQUIRE);
    const uintptr_t q=__atomic_load_n(&binding.handler_queue,__ATOMIC_ACQUIRE);
    if(ui&&q&&(target==ui+0x3e8||target==ui+0x4c8)&&
       native<uintptr_t(*)()>(current_thread)()==q){
        const ActiveChange157 change=delivery157;
        delivery157.pending=false;
        // Consume only our exact delayed value on a different, newly
        // selected private slot. Forward C3 and all independent updates.
        if(change.pending&&same_rgb(change.value,rgb))return;
    }
    native<void(*)(uintptr_t,Rgb)>(rgb_set)(target,rgb);
}
extern "C" void iq4_manual_wb_bind_84(uintptr_t ui,uintptr_t raw) {
    /* Constructor exceptions preserve the original startup unwind. */
    native<void(*)(uintptr_t,uintptr_t)>(ctor_ui)(ui,raw);
    if(!pins()||!settings_identity(ui,raw)||(binding.ui&&(binding.ui!=ui||binding.raw!=raw))) {
        __atomic_store_n(&binding.invalid,1u,__ATOMIC_RELEASE);return;
    }
    __atomic_store_n(&binding.raw,raw,__ATOMIC_RELEASE);
    __atomic_store_n(&binding.ui,ui,__ATOMIC_RELEASE);
}
extern "C" void iq4_manual_wb_processor_84(uintptr_t ctx,uintptr_t helper) {
    native<void(*)(uintptr_t,uintptr_t)>(ctor_processor)(ctx,helper);
    if(!pins()||!pointer(ctx,0x160)||!pointer(helper,0x38)||!equals(ctx+0x158,helper)||
       (binding.processor&&(binding.processor!=ctx||binding.helper!=helper))) {
        __atomic_store_n(&binding.invalid,1u,__ATOMIC_RELEASE);return;
    }
    __atomic_store_n(&binding.helper,helper,__ATOMIC_RELEASE);
    __atomic_store_n(&binding.processor,ctx,__ATOMIC_RELEASE);
}
extern "C" void iq4_manual_wb_handler_84(uintptr_t handler,uintptr_t queue,uintptr_t mode,
                                        uintptr_t active,uintptr_t c1,uintptr_t c2,uintptr_t c3) {
    native<void(*)(uintptr_t,uintptr_t,uintptr_t,uintptr_t,uintptr_t,uintptr_t,uintptr_t)>(0x6a8734)
        (handler,queue,mode,active,c1,c2,c3);
    if(!pins()||!pointer(handler,0x40)||!pointer(queue,0x1a8)||!equals(handler,0xc04970)||
       !equals(handler+8,queue)||!equals(queue,0xc23b98)||mode!=binding.raw+8||active!=binding.ui+0x308||
       c1!=binding.ui+0x3e8||c2!=binding.ui+0x4c8||c3!=binding.ui+0x5a8||binding.handler) {
        __atomic_store_n(&binding.invalid,1u,__ATOMIC_RELEASE);return;
    }
    __atomic_store_n(&binding.handler_queue,queue,__ATOMIC_RELEASE);
    __atomic_store_n(&binding.handler,handler,__ATOMIC_RELEASE);
    try {if(!attach_wake(wake,queue,notified))__atomic_store_n(&binding.invalid,1u,__ATOMIC_RELEASE);}
    catch(...){__atomic_store_n(&binding.invalid,1u,__ATOMIC_RELEASE);}
}
extern "C" int iq4_manual_wb_get_84(int32_t *kelvin,int32_t *tint) {
    if(!kelvin||!tint||kelvin==tint)return IQ4_MANUAL_WB_VALUE_BACKEND84;
    if(__atomic_load_n(&request.state,__ATOMIC_ACQUIRE))return IQ4_MANUAL_WB_BUSY_BACKEND84;
    Guard guard;if(!guard.owned)return IQ4_MANUAL_WB_BUSY_BACKEND84;
    try {
        int g=gate();if(g!=1)return g;
        Rgb rgb;
        if(!get_rgb(binding.ui+0x5a8,&rgb))return IQ4_MANUAL_WB_NATIVE_BACKEND84;
        if(!new_rgb(rgb))return IQ4_MANUAL_WB_VALUE_BACKEND84;
        if(last_applied.valid && same_rgb(rgb,last_applied.rgb)) {
            *kelvin=last_applied.values.kelvin;*tint=last_applied.values.tint_tenths;return 1;
        }
        last_applied.valid=false;
        int32_t k,t;
        const float channels[3]={rgb.r,rgb.g,rgb.b};
        int decoded=iq4_manual_wb_inverse_84(binding.processor,channels,&k,&t);
        if(decoded!=IQ4_MANUAL_WB_OK84){
            if(decoded==IQ4_MANUAL_WB_UNSUPPORTED84||decoded==IQ4_MANUAL_WB_NUMERIC_REJECTED84)
                return IQ4_MANUAL_WB_CONVERSION_BACKEND84;
            return IQ4_MANUAL_WB_NATIVE_BACKEND84;
        }
        Iq4ManualWbValues84 values{k,t};
        if(iq4_manual_wb_values_valid_84(&values)!=1)return IQ4_MANUAL_WB_VALUE_BACKEND84;
        *kelvin=k;*tint=t;return 1;
    } catch (...) {return IQ4_MANUAL_WB_NATIVE_BACKEND84;}
}
extern "C" int iq4_manual_wb_available_84(void) {
    if(__atomic_load_n(&request.state,__ATOMIC_ACQUIRE))return IQ4_MANUAL_WB_BUSY_BACKEND84;
    Guard guard;if(!guard.owned)return IQ4_MANUAL_WB_BUSY_BACKEND84;
    try {
        int g=gate();if(g!=1)return g;
        Snapshot original;if(!snapshot(&original))return IQ4_MANUAL_WB_NATIVE_BACKEND84;
        float channels[3];
        if(iq4_manual_wb_forward_84(binding.processor,5000,0,channels)!=1)return IQ4_MANUAL_WB_CONVERSION_BACKEND84;
        const Rgb rgb{channels[0],channels[1],channels[2]};
        return new_rgb(rgb)?1:IQ4_MANUAL_WB_VALUE_BACKEND84;
    } catch (...) {return IQ4_MANUAL_WB_NATIVE_BACKEND84;}
}
static int commit(int32_t kelvin,int32_t tint) {
    Iq4ManualWbValues84 values{kelvin,tint};
    if(iq4_manual_wb_values_valid_84(&values)!=1)return IQ4_MANUAL_WB_VALUE_BACKEND84;
    Guard guard;if(!guard.owned)return IQ4_MANUAL_WB_BUSY_BACKEND84;
    const Snapshot before=request.submitted;
    Rgb rgb{};WriteStep157 step=NoWrite157;
    try {
        int g=gate(true);if(g!=1)return g;
        uint64_t now=clock_ns();if(!now)return IQ4_MANUAL_WB_NATIVE_BACKEND84;
        if(binding.last_write&&(now<binding.last_write||now-binding.last_write<500000000ull))return IQ4_MANUAL_WB_RATE_BACKEND84;
        float channels[3];
        if(iq4_manual_wb_forward_84(binding.processor,kelvin,tint,channels)!=1)return IQ4_MANUAL_WB_CONVERSION_BACKEND84;
        rgb={channels[0],channels[1],channels[2]};
        if(!new_rgb(rgb))return IQ4_MANUAL_WB_VALUE_BACKEND84;
        if(!verify(before.mode,before.active,before.custom3))return IQ4_MANUAL_WB_NATIVE_BACKEND84;
        Iq4ManualWbBackup84 backup;
        backup.mode=before.mode;memcpy(backup.active,&before.active,sizeof before.active);
        memcpy(backup.custom3,&before.custom3,sizeof before.custom3);
        if(iq4_manual_wb_backup_84(&backup)!=1)return IQ4_MANUAL_WB_BACKUP_BACKEND84;
        /* Backup may take time. Revalidate the exact UI owner, types and
         * pre-write values before the first setter. */
        g=gate(true);if(g!=1)return g;
        if(!verify(before.mode,before.active,before.custom3))return IQ4_MANUAL_WB_NATIVE_BACKEND84;
        now=clock_ns();if(!now)return IQ4_MANUAL_WB_NATIVE_BACKEND84;
        if(binding.last_write&&(now<binding.last_write||now-binding.last_write<500000000ull))return IQ4_MANUAL_WB_RATE_BACKEND84;
        if(!set_mode_if157(before.mode,7,&step,now))return IQ4_MANUAL_WB_NATIVE_BACKEND84;
        if(!verify(7,before.active,before.custom3,false))return rollback(before,rgb,step);
        step=Active157;
        set_rgb(binding.ui+0x308,rgb);
        if(!verify(7,rgb,before.custom3,false))return rollback(before,rgb,step);
        step=Custom157;
        set_rgb(binding.ui+0x5a8,rgb);
        if(!verify(7,rgb,rgb))return rollback(before,rgb,step);
        last_applied={values,rgb,true};
        return 1;
    } catch (...) {return step!=NoWrite157?rollback(before,rgb,step):IQ4_MANUAL_WB_NATIVE_BACKEND84;}
}
namespace {
static void notified(NativeObserver *observer,void *event) {
    if(observer!=&wake.observer||event!=wake.event||!__atomic_load_n(&wake.ready,__ATOMIC_ACQUIRE))return;
    unsigned expected=1;
    if(!__atomic_compare_exchange_n(&request.state,&expected,2u,false,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE))return;
    int status=commit(request.kelvin,request.tint);
    if(__atomic_load_n(&binding.hold,__ATOMIC_ACQUIRE))status=IQ4_MANUAL_WB_UNKNOWN_BACKEND84;
    // Keep this transaction pending until the first completion post returns.
    // A later Apply must never inherit an exception from this delivery.
    try {native<void(*)(void*)>(0x70f2f8)(ui_wake.event);}
    catch(...) {
        __atomic_store_n(&binding.hold,1u,__ATOMIC_RELEASE);
        status=IQ4_MANUAL_WB_UNKNOWN_BACKEND84;
    }
    __atomic_store_n(&request.status,status,__ATOMIC_RELEASE);
    __atomic_store_n(&request.state,0u,__ATOMIC_SEQ_CST);
    if(__atomic_exchange_n(&request.early_refresh,0u,__ATOMIC_SEQ_CST)){
        // The UI consumed the first event before its posting call returned.
        // This extra redraw has no authority to alter the published result.
        try {native<void(*)(void*)>(0x70f2f8)(ui_wake.event);}
        catch(...) {/* The next UI poll reads the already committed status. */}
    }
}
static void ui_notified(NativeObserver *observer,void *event) {
    if(observer!=&ui_wake.observer||event!=ui_wake.event||
       !__atomic_load_n(&ui_wake.ready,__ATOMIC_ACQUIRE))return;
    try {
        uintptr_t q=native<uintptr_t(*)()>(current_thread)();
        if(q!=ui_wake.queue||!equals(q,0xb91f48))return;
        if(__atomic_load_n(&request.state,__ATOMIC_SEQ_CST)==2u){
            __atomic_store_n(&request.early_refresh,1u,__ATOMIC_SEQ_CST);
            if(__atomic_load_n(&request.state,__ATOMIC_SEQ_CST)==2u)return;
        }
        iq4_manual_wb_refresh_ui_84();
    } catch(...) {/* UI polling still reads the durable-in-process result. */}
}
}
extern "C" int iq4_manual_wb_apply_84(int32_t kelvin,int32_t tint) {
    Iq4ManualWbValues84 values{kelvin,tint};
    if(iq4_manual_wb_values_valid_84(&values)!=1)return IQ4_MANUAL_WB_VALUE_BACKEND84;
    if(__atomic_load_n(&request.state,__ATOMIC_ACQUIRE))return IQ4_MANUAL_WB_BUSY_BACKEND84;
    Guard guard;if(!guard.owned)return IQ4_MANUAL_WB_BUSY_BACKEND84;
    if(__atomic_load_n(&request.state,__ATOMIC_ACQUIRE))return IQ4_MANUAL_WB_BUSY_BACKEND84;
    try {
        int g=gate();if(g!=1)return g;
        if(!__atomic_load_n(&wake.ready,__ATOMIC_ACQUIRE)||registered(wake)!=1||
           !attach_wake(ui_wake,binding.queue,ui_notified)||registered(ui_wake)!=1)return IQ4_MANUAL_WB_IDENTITY_BACKEND84;
        // A queued Apply cannot adopt a later preset as its baseline.
        if(!snapshot(&request.submitted))return IQ4_MANUAL_WB_NATIVE_BACKEND84;
        request.kelvin=kelvin;request.tint=tint;
        __atomic_store_n(&request.status,IQ4_MANUAL_WB_PENDING84,__ATOMIC_RELEASE);
        __atomic_store_n(&request.state,1u,__ATOMIC_RELEASE);
        guard.release();
        try {native<void(*)(void*)>(0x70f2f8)(wake.event);}
        catch (...) {
            /* Delivery may already be queued. Keep resident request/observer,
             * latch unknown and prohibit any retry or subsequent write. */
            __atomic_store_n(&binding.hold,1u,__ATOMIC_RELEASE);
            __atomic_store_n(&request.status,IQ4_MANUAL_WB_UNKNOWN_BACKEND84,__ATOMIC_RELEASE);
            return IQ4_MANUAL_WB_UNKNOWN_BACKEND84;
        }
        return IQ4_MANUAL_WB_PENDING84;
    } catch (...) {return IQ4_MANUAL_WB_NATIVE_BACKEND84;}
}
extern "C" int iq4_manual_wb_status_84(void) {
    try {
        if(__atomic_load_n(&binding.hold,__ATOMIC_ACQUIRE))return IQ4_MANUAL_WB_UNKNOWN_BACKEND84;
        if(__atomic_load_n(&binding.invalid,__ATOMIC_ACQUIRE)||!pins()||
           !binding.ui||!binding.handler_queue)return IQ4_MANUAL_WB_POLL_UNAVAILABLE157;
        uintptr_t q=native<uintptr_t(*)()>(current_thread)();
        if(!pointer(q)||!equals(q,0xb91f48)||(binding.queue&&q!=binding.queue))return IQ4_MANUAL_WB_POLL_UNAVAILABLE157;
        if(__atomic_load_n(&request.state,__ATOMIC_ACQUIRE))return IQ4_MANUAL_WB_PENDING84;
        return __atomic_load_n(&request.status,__ATOMIC_ACQUIRE);
    } catch (...) {return IQ4_MANUAL_WB_POLL_UNAVAILABLE157;}
}
namespace {
static void observe_pick(const Iq4ManualWbRgb84 &rgb, uint32_t origin) {
    // Run only at the two pinned completion calls, including auto-save Off.
    // All native calls and return values belong to the caller as before.
    last_pick.status=IQ4_MANUAL_WB_CONVERSION_BACKEND84;
    last_pick.origin=origin;
    // The exact UI sample supersedes the last pick even if its conversion
    // helper is temporarily unreadable. No conversion until it is verified.
    if(!equals(binding.processor+0x158,binding.helper))return;
    Iq4WbReadout88 value;
    if(iq4_manual_wb_readout_88(binding.processor,&rgb,&value)==1) {
        last_pick.value=value;last_pick.status=1;
    }
}
}
extern "C" Iq4ManualWbRgb84 iq4_manual_wb_pick_lv_88(uintptr_t property) {
    const auto rgb=native<Iq4ManualWbRgb84(*)(uintptr_t)>(0x52147c)(property);
    try {
        if(property==binding.raw+0x4a8 && gate(false,true)==1) {
            if(equals(property,0xbb3db8))observe_pick(rgb,1);
            else last_pick.status=IQ4_MANUAL_WB_NATIVE_BACKEND84;
        }
    } catch(...) { last_pick.status=IQ4_MANUAL_WB_NATIVE_BACKEND84; }
    return rgb; // Preserve s0/s1/s2, even when the readout is unavailable.
}
extern "C" uintptr_t iq4_manual_wb_pick_replay_88(uintptr_t handle) {
    const uintptr_t result=native<uintptr_t(*)(uintptr_t)>(0x48dbd4)(handle);
    try {
        uint8_t valid;Iq4ManualWbRgb84 rgb;
        if(pointer(result,0xa0) && gate(false,true)==1 && stable(result+0x90,&valid) && valid==1){
            if(stable(result+0x94,&rgb))observe_pick(rgb,2);
            else last_pick.status=IQ4_MANUAL_WB_NATIVE_BACKEND84;
        }
    } catch(...) { last_pick.status=IQ4_MANUAL_WB_NATIVE_BACKEND84; }
    return result; // The native shared handle owns this object; retain nothing.
}
extern "C" int iq4_manual_wb_last_pick_88(Iq4WbReadout88 *out,uint32_t *origin) {
    if(!out||!origin)return IQ4_MANUAL_WB_VALUE_BACKEND84;
    try {
        const int result=gate();if(result!=1)return result;
        if(last_pick.status==1){*out=last_pick.value;*origin=last_pick.origin;}
        return last_pick.status;
    } catch(...) {return IQ4_MANUAL_WB_NATIVE_BACKEND84;}
}
#ifdef IQ4_MANUAL_WB_BACKEND_HOST84
extern "C" void iq4_manual_wb_backend_reset_test_84(void) {memset(&binding,0,sizeof binding);memset(&wake,0,sizeof wake);memset(&ui_wake,0,sizeof ui_wake);memset(&request,0,sizeof request);memset(&last_pick,0,sizeof last_pick);memset(&last_applied,0,sizeof last_applied);active_change157={};delivery157={};}
#endif
