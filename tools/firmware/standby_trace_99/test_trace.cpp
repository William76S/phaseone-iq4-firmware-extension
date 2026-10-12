#define IQ4_STANDBY_TRACE_HOST99
#include "trace.cpp"
#include <assert.h>
#include <stdio.h>
#include <stdexcept>
#include <vector>

struct Memory {uintptr_t p;size_t n;};
static std::vector<Memory> memory;
static bool good_pins=true,throw_native;
static uint64_t now=1000000;
static unsigned clocks,pin_calls,reads,native_calls;
static uintptr_t got_f,got_a,got_b;
static unsigned char pl[0x88],igloo[0x2d0],group[0x400],events[3][0xb8];
static void add(void *p,size_t n){memory.push_back({(uintptr_t)p,n});}
static void set(uintptr_t p,uintptr_t value){memcpy((void*)p,&value,8);}
extern "C" int iq4_native_self_read_01(void *,uintptr_t p,void *out,size_t n){
    ++reads;
    for(const auto &m:memory)if(p>=m.p&&p-m.p<=m.n&&n<=m.n-(p-m.p)){
        memcpy(out,(void*)p,n);return 1;
    }
    return 0;
}
extern "C" int standby_trace99_host_pins(){++pin_calls;return good_pins;}
extern "C" uint64_t standby_trace99_host_clock(){++clocks;return now;}
extern "C" uintptr_t standby_trace99_host_call(uintptr_t f,uintptr_t a,uintptr_t b){
    ++native_calls;got_f=f;got_a=a;got_b=b;
    if(throw_native)throw std::runtime_error("native");
    return UINT64_C(0xdead123456789abc);
}
static Iq4StandbyTrace99 snap(unsigned kind){Iq4StandbyTrace99 v={};assert(iq4_standby_trace_snapshot_99(kind,&v));return v;}
static void pl_call(unsigned index,void *event){
    const unsigned before=native_calls;
    assert(iq4_standby_trace_pl_99(event,(uintptr_t)pl,index)==UINT64_C(0xdead123456789abc));
    assert(native_calls==before+1&&got_f==0x70f2f8&&got_a==(uintptr_t)event&&got_b==0);
}
static void igloo_call(unsigned value,unsigned index=0x17,void *property=group+0x1b8){
    const unsigned before=native_calls;
    assert(iq4_standby_trace_igloo_99(property,value,(uintptr_t)igloo,index)==UINT64_C(0xdead123456789abc));
    assert(native_calls==before+1&&got_f==0x4149b0&&got_a==(uintptr_t)property&&got_b==value);
}
int main(){
    add(pl,sizeof pl);add(igloo,sizeof igloo);add(group,sizeof group);add(events,sizeof events);
    set((uintptr_t)pl,0xc46998);set((uintptr_t)igloo,0xc46d60);
    set((uintptr_t)igloo+0x2c0,(uintptr_t)group);set((uintptr_t)group+0x1b8,0x9f18e0);
    const unsigned indexes[]={4,8,9};
    for(unsigned i=0;i<3;++i)set((uintptr_t)pl+0x18+8*indexes[i],(uintptr_t)events[i]);
    for(unsigned i=0;i<IQ4_TRACE99_KIND_COUNT;++i)assert(snap(i).count==0);
    // Before UI preparation even the first sync does no pin/read/clock work.
    assert(!iq4_standby_trace_available_99());
    pl_call(4,events[0]);igloo_call(1);iq4_standby_trace_arm_99(1);
    assert(pin_calls==0&&reads==0&&clocks==0&&snap(0).count==0&&snap(3).count==0&&snap(4).count==0);
    good_pins=false;assert(!iq4_standby_trace_prepare_99()&&!iq4_standby_trace_available_99());
    good_pins=true;assert(iq4_standby_trace_prepare_99()&&iq4_standby_trace_available_99());
    const unsigned prepared_checks=pin_calls;
    assert(iq4_standby_trace_prepare_99()&&pin_calls==prepared_checks);
    // Native LV sensor-frame notifications have no tracing overhead beyond dispatch.
    const unsigned p0=pin_calls,r0=reads,c0=clocks;
    pl_call(2,events[0]);assert(pin_calls==p0&&reads==r0&&clocks==c0);
    for(unsigned i=0;i<3;++i){now=1000000+i*100;pl_call(indexes[i],events[i]);
        auto s=snap(i);assert(s.count==1&&s.first_ns==now&&s.last_ns==now&&s.value==1&&!s.clock_error);}
    now=2000000;igloo_call(1);now=2100000;igloo_call(0);
    auto x=snap(3);assert(x.count==2&&x.first_ns==2000000&&x.last_ns==2100000&&x.value==0);
    // External arms are observed for both native/non-owned and Always On calls;
    // this observer never invokes an arm function or any native service.
    const unsigned calls_before_arm=native_calls,reads_before_arm=reads,pins_before_arm=pin_calls;
    now=2200000;iq4_standby_trace_arm_99(0);
    auto arm=snap(IQ4_TRACE99_ARM_CALL);assert(arm.count==1&&arm.value==0&&arm.last_ns==now);
    now=2300000;iq4_standby_trace_arm_99(1);arm=snap(IQ4_TRACE99_ARM_CALL);
    assert(arm.count==2&&arm.value==1&&arm.first_ns==2200000&&arm.last_ns==2300000);
    assert(native_calls==calls_before_arm&&reads==reads_before_arm&&pin_calls==pins_before_arm);
    // Foreign source, bad event binding and failed pins never suppress native delivery.
    checked=0;good_pins=false;assert(!iq4_standby_trace_prepare_99());
    pl_call(4,events[0]);igloo_call(1);good_pins=true;assert(iq4_standby_trace_prepare_99());
    pl_call(4,events[1]);pl_call(4,nullptr);igloo_call(1,0x16);igloo_call(2);igloo_call(1,0x17,group);
    set((uintptr_t)pl,0);pl_call(4,events[0]);set((uintptr_t)pl,0xc46998);
    set((uintptr_t)igloo,0);igloo_call(1);set((uintptr_t)igloo,0xc46d60);
    assert(snap(0).count==1&&snap(3).count==2);
    // Missing/unreadable handler remains a native pass-through.
    const unsigned before=native_calls;
    iq4_standby_trace_pl_99(events[0],0xfffffffffffffff0ULL,4);
    iq4_standby_trace_igloo_99(group+0x1b8,1,0,0x17);assert(native_calls==before+2);
    // A unavailable clock is explicit in telemetry, not a capture error.
    now=0;pl_call(4,events[0]);assert(snap(0).count==2&&snap(0).clock_error&&snap(0).last_ns==0);
    // Producers never spin if another writer owns a record; original event still flows.
    entries[1].sequence=3;pl_call(8,events[1]);assert(entries[1].dropped==1);
    Iq4StandbyTrace99 sentinel={77,0,0,0,0,0};assert(!iq4_standby_trace_snapshot_99(1,&sentinel)&&sentinel.count==77);
    entries[1].sequence=4;assert(snap(1).count==1&&snap(1).dropped==1);
    assert(!iq4_standby_trace_snapshot_99(IQ4_TRACE99_KIND_COUNT,&sentinel)&&!iq4_standby_trace_snapshot_99(0,nullptr));
    // Preserve the native exception contract as well as successful returns.
    throw_native=true;bool caught=false;
    try{iq4_standby_trace_pl_99(events[2],(uintptr_t)pl,9);}catch(const std::runtime_error&){caught=true;}
    assert(caught&&snap(2).count==2);throw_native=false;
    puts("standby_trace99: native delivery, binding, clocks, no-wait counters and failure isolation passed");
}
