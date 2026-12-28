/* Native service protocol fixture: memory and OS waits are host-owned. */
#define IQ4_STANDBY_HOST96
#include "runtime.cpp"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <vector>
#include <stdexcept>
#include <thread>
#include <atomic>

struct Memory {uintptr_t p;size_t n;};
static std::vector<Memory> memory;
struct Response {unsigned timeout;uintptr_t result;bool off;bool reenable=false;uintptr_t asserted_request=0;bool maintenance=false;bool lv_enter=false;bool do_lv=false;};
static std::vector<Response> queue_replies,snapshot_replies;
static size_t queue_index,snapshot_index;
static uintptr_t iface,cm,settings,production,lv,db,manager,tool,sequence,dual,flush_observer,virtual_observer;
static uintptr_t current_thread;
static unsigned camera_type,remote_starts,plan_calls,body_calls,body_result,arm_calls,bool_writes,resume_calls,last_body_stage;
static unsigned camera_type_reads;
static bool good_pins,run_capture,queue_photo,throw_plan,throw_body,off_after_arm;
static bool periodic_queue;
static unsigned queue_clock,producer_next,producer_events;
static uint64_t diagnostic_clock;
static unsigned stop_during_request157,unstable_read157,pending_reads157;
static unsigned trace_arms,trace_owned_arms;
static unsigned performance_entered,performance_left,performance_active,idle_cm_events;
static uint32_t last_maintenance_token;
static bool pause_during_request157;
extern "C" void iq4_dvfs_enter_117(){++performance_entered;++performance_active;}
extern "C" void iq4_dvfs_leave_117(){assert(performance_active);--performance_active;++performance_left;}
extern "C" uint64_t iq4_standby_trace_clock_99(void){
    if(pause_during_request157&&get(&transaction)==1){
        pause_during_request157=false;
        std::thread ui([]{last_maintenance_token=iq4_standby_maintenance_begin_100();});
        ui.join();
    }
    if(stop_during_request157&&get(&transaction)==1){
        std::thread closer([]{
            if(stop_during_request157==1){
                iq4_standby_power_request_96(2);
                assert(iq4_standby_power_gate_96()==0); // Publication still owns the gate.
            }else if(stop_during_request157==2)iq4_standby_set_mode_96(0);
            else iq4_standby_emergency_96();
        });
        closer.join();stop_during_request157=0;
    }
    return __atomic_add_fetch(&diagnostic_clock,100u,__ATOMIC_RELAXED);
}
extern "C" void iq4_standby_trace_arm_99(unsigned owned){assert(owned<=1);++trace_arms;trace_owned_arms+=owned;}
static uintptr_t make(size_t n) {void *p=calloc(1,n);assert(p);memory.push_back({(uintptr_t)p,n});return (uintptr_t)p;}
template<class T>static void write(uintptr_t p,T value){memcpy((void*)p,&value,sizeof value);}
static void bool_object(uintptr_t p,bool value){write<uintptr_t>(p,0x9f18e0);write<unsigned char>(p+0xc0,value);}
static void assert_display_body(unsigned expected){
    const unsigned writes=bool_writes,arms=arm_calls,starts=remote_starts;
    const uint64_t clock=diagnostic_clock;
    assert(iq4_standby_display_body_102()==expected);
    assert(bool_writes==writes&&arm_calls==arms&&remote_starts==starts&&diagnostic_clock==clock);
}
extern "C" int iq4_native_self_read_01(void*,uintptr_t p,void *out,size_t n) {
    if(unstable_read157&&p==cm+0x8113&&n==1&&mode==1&&!transaction&&++pending_reads157==2){
        if(unstable_read157==1)write<unsigned char>(p,1);
        else return 0;
    }
    for(const auto &b:memory)if(p>=b.p&&p+n>=p&&p+n<=b.p+b.n){memcpy(out,(void*)p,n);return 1;}
    return 0;
}
extern "C" int standby96_host_pins(){return good_pins;}
static uintptr_t reply(std::vector<Response>& replies,size_t& index,unsigned timeout){
    assert(index<replies.size());const Response r=replies[index++];
    if(r.timeout==~0u)assert(timeout==1||timeout==500);else assert(r.timeout==timeout);
    if(r.off){iq4_standby_set_mode_96(0);assert(!iq4_standby_waiting_96());assert_display_body(0);assert(!iq4_standby_display_policy_105());}
    if(r.reenable){iq4_standby_set_mode_96(1);assert(mode==0);}
    if(r.asserted_request)write<unsigned char>(r.asserted_request,1);
    if(r.maintenance){last_maintenance_token=iq4_standby_maintenance_begin_100();assert(last_maintenance_token&&mode==1);assert_display_body(0);}
    if(r.lv_enter)write<unsigned char>(cm+0x488+0xc0,1);
    if(r.do_lv)write<unsigned char>(lv+0x11c0+0xc0,1);
    return r.result;
}
extern "C" uintptr_t standby96_host_call(uintptr_t f,uintptr_t a,uintptr_t b,uintptr_t c,uintptr_t d,uintptr_t e) {
    switch(f){
    case 0x41497c:assert(word(a)==0x9f18e0);return byte(a+0xc0);
    case 0x4149b0:assert(word(a)==0x9f18e0&&b<=1);++bool_writes;write<unsigned char>(a+0xc0,b);if(a==lv+0xe0&&b)++remote_starts;return 0;
    case 0x495448:assert(a==settings+0x748);++camera_type_reads;return camera_type;
    case 0x71384c:
        assert(a==iface);
        if(periodic_queue){
            if(producer_next<=queue_clock+b){
                queue_clock=producer_next;producer_next+=100;++producer_events;
                return 0x50001000;
            }
            queue_clock+=(unsigned)b;return 0;
        }
        return reply(queue_replies,queue_index,(unsigned)b);
    case 0x713a18:assert(a==cm&&(c==flush_observer||c==virtual_observer));return reply(snapshot_replies,snapshot_index,(unsigned)b);
    case 0x710b0c:return current_thread;
    case 0x79d830:assert(a==cm);++resume_calls;return 0;
    case 0x7856b8:assert(a==word(cm+0x20a8)&&b==0&&c==1000&&d==0&&e==1);++arm_calls;if(off_after_arm)iq4_standby_set_mode_96(0);return 0;
    case 0x79c3c8:
        assert(performance_active==1); // Before all original plan work, including exceptions.
        assert(a==cm);++plan_calls;if(throw_plan)throw std::runtime_error("native plan");
        if(run_capture){
            const unsigned result=iq4_standby_capture_body_96((void*)cm,number(cm+0x2718));assert(result==body_result);
            if(queue_photo)iq4_standby_raw_queued_96(cm,42);
        }
        return 0;
    case 0x79cb08:
        assert(a==cm&&!performance_active);++idle_cm_events;return 0;
    case 0x799b78:
        assert(a==cm);++body_calls;last_body_stage=(unsigned)b;
        if(throw_body)throw std::runtime_error("native body");
        if(run_capture){
            assert(b==1||b==6);
            assert(iq4_standby_waiting_96()==(unsigned)(get(&mode)==1&&get(&transaction)==2&&get(&body_cm)==cm));
            assert_display_body((unsigned)(get(&body_cm)==cm&&get(&transaction)==2&&live(get(&requested_epoch))));
            assert(iq4_standby_display_policy_105()==(get(&body_cm)==cm&&live(get(&requested_epoch))?3u:0u));
            void *ready=iq4_standby_snapshot_wait_96((void*)cm,0,(void*)virtual_observer,(void*)(cm+0xb48),1,(void*)(cm+0x2278),0);
            if(ready){
                assert(ready==(void*)virtual_observer);
                iq4_standby_arm_96((void*)word(cm+0x20a8),0,1000,0,1);
                void *flushed=iq4_standby_snapshot_wait_96((void*)cm,2000,(void*)flush_observer,(void*)(cm+0xb48),1,(void*)(cm+0x2278),1);
                if(flushed==(void*)flush_observer){
                    assert(!iq4_standby_waiting_96());
                    // A real synchronization receipt ends only the pre-sync
                    // filter: native long-exposure progress must be visible.
                    assert(iq4_standby_display_policy_105()==(get(&body_cm)==cm&&live(get(&requested_epoch))?1u:0u));
                    // Native integration/readout remains inside the ordinary
                    // body after DoneFlushing. Presentation ownership survives
                    // that receipt only while the same body/generation is live.
                    assert_display_body((unsigned)(get(&body_cm)==cm&&get(&transaction)==2&&live(get(&requested_epoch))));
                }
            }
        }
        return body_result;
    default:assert(!"unexpected native function");return 0;
    }
}
static void reset(){
    assert(performance_entered==performance_left&&!performance_active);
    performance_entered=performance_left=idle_cm_events=0;
    for(const auto &m:memory)free((void*)m.p);memory.clear();queue_replies.clear();snapshot_replies.clear();
    queue_index=snapshot_index=0;mode=halt=dispatch_state=touched=transaction=0;epoch=1;
    requested_cm=requested_interface=requested_db=body_cm=0;requested_epoch=queued_epoch=done_epoch=body_epoch=body_waited=body_canceled=0;
    checked=power_request=power_deferred=signal_deferred=waiting_epoch=0;
    maintenance_serial=maintenance_token=maintenance_ack=maintenance_generation=maintenance_cancel_epoch=0;
    lv_generation=lv_cancel_epoch=0;
    stop_record=scope_failure=0;diagnostic_lock=0;diagnostic={};diagnostic_clock=0;
    trace_arms=trace_owned_arms=0;
    last_maintenance_token=0;
    diagnostic_dropped=diagnostic_lifecycle_loss=diagnostic_rejection_loss=0;
    diagnostic_timing_generation=diagnostic_rejection_generation=0;
    camera_type=3;remote_starts=plan_calls=body_calls=body_result=arm_calls=bool_writes=resume_calls=last_body_stage=0;
    good_pins=true;run_capture=queue_photo=throw_plan=throw_body=off_after_arm=false;
    periodic_queue=false;queue_clock=producer_events=0;producer_next=100;
    iface=make(0x900);cm=make(0x8200);settings=make(0x3900);production=make(0x1600);
    current_thread=cm;
    lv=make(0x1900);db=make(0xc00);manager=make(0x300);tool=make(0xd0);sequence=make(0xf00);dual=make(0x200);
    flush_observer=make(0x40);virtual_observer=make(0x40);
    write<uintptr_t>(iface,0xdc2400);write<uintptr_t>(cm,0xd73008);write<uintptr_t>(lv,0xbd5758);
    write<uintptr_t>(manager,0xc07738);write<uintptr_t>(manager+0x1a8,db);write<uintptr_t>(manager+0x1b0,db+0xd8);
    write<uintptr_t>(iface+0x670,cm);write<uintptr_t>(iface+0x608,settings);write<uintptr_t>(iface+0x600,production);
    write<uintptr_t>(iface+0x618,lv);write<uintptr_t>(iface+0x648,sequence);write<uintptr_t>(iface+0x398,settings+0x748);
    write<uintptr_t>(iface+0x3a8,db);write<uintptr_t>(iface+0x388,tool);write<uintptr_t>(iface+0x3e0,dual+0xe0);
    write<uintptr_t>(iface+0x728,make(0x40));write<uintptr_t>(iface+0x790,make(0x40));
    write<uintptr_t>(lv+0x7a8,0xbc3b60);write<uintptr_t>(sequence+0xd58,0xbc3b60);
    write<uintptr_t>(cm+0x80f0,settings);write<uintptr_t>(cm+0x80f8,production);write<uintptr_t>(cm+0x20a8,make(0x100));
    write<uintptr_t>(settings+0xe48,0xbb33f8);
    for(uintptr_t p:{settings+0x670,production+0xe0,tool,lv+0x11c0,lv+0x1520,lv+0x15f8,lv+0x16d0,
                    cm+0x488,cm+0x560,cm+0x710,cm+0x8c0,cm+0xb48,cm+0xa70,db+0xa30,db,lv+0xe0,dual+0xe0,dual+8})bool_object(p,false);
    bool_object(cm+0x7e8,true);bool_object(db+0xd8,true);write<uint32_t>(settings+0x28c0,0);
    write<uint32_t>(cm+0x2718,1);write<uint32_t>(cm+0x271c,9);write<unsigned char>(cm+0x270c,1);
    write<uintptr_t>(flush_observer,0xc23c90);write<uintptr_t>(flush_observer+8,cm+0x12c8);write<uintptr_t>(flush_observer+0x30,cm);
    write<uintptr_t>(virtual_observer,0xc23c90);write<uintptr_t>(virtual_observer+8,cm+0x1b10);write<uintptr_t>(virtual_observer+0x30,cm);
    assert(environment(iface)&&idle(iface)&&ordinary_plan(cm));
    camera_type_reads=0;
}
static void request_only(){
    iq4_standby_set_mode_96(1);assert(iq4_standby_mode_96()==1);
    const uintptr_t event=0x10001234;
    queue_replies={{1,0,false},{500,event,false}};queue_index=0;
    assert(iq4_standby_interface_wait_96((void*)iface,0)==(void*)event);
    assert(transaction==1&&remote_starts==1&&requested_cm==cm&&requested_db==db);
    const unsigned writes=bool_writes,arms=arm_calls;
    assert(iq4_standby_display_policy_105()==3&&bool_writes==writes&&arm_calls==arms);
}
static void enable_and_request(){
    request_only();
    /* Native dispatcher is the owner of these transitions. */
    write<unsigned char>(iface+0x390,1);write<unsigned char>(cm+0x7e8+0xc0,0);
    write<unsigned char>(lv+0xe0+0xc0,0);
}
static void completed_idle(){
    write<unsigned char>(iface+0x390,0);write<unsigned char>(cm+0x7e8+0xc0,1);
    write<unsigned char>(lv+0xe0+0xc0,0);write<unsigned char>(cm+0xa70+0xc0,1);
}
static void done_event(){
    queue_replies={{1,word(iface+0x728),false}};queue_index=0;
    assert(iq4_standby_interface_wait_96((void*)iface,0)==(void*)word(iface+0x728));
}
static void ordinary_frame(bool queued=true){
    enable_and_request();run_capture=true;queue_photo=queued;body_result=1;
    snapshot_replies={{100,0,false},{100,virtual_observer,false},{100,0,false},{100,0,false},{100,flush_observer,false}};
    iq4_standby_capture_plan_96((void*)cm);
    assert(snapshot_index==5&&plan_calls==1&&body_calls==1&&arm_calls==1&&transaction==3&&mode==1&&body_cm==0);
    assert(body_waited==1&&!body_canceled&&!iq4_standby_waiting_96()); // Native result1 preserves Black Ref.
    assert_display_body(0); // Body exit cannot hide the following Black Ref.
    assert(!iq4_standby_display_policy_105());
    completed_idle();
}
static iq4_standby_diagnostics96 diagnostics(){
    iq4_standby_diagnostics96 result{};assert(iq4_standby_diagnostics_96(&result)==1);
    assert(result.version==2&&result.size==sizeof result);
    return result;
}
static void assert_stop(unsigned reason,unsigned phase,unsigned field=0,unsigned detail=0){
    const auto d=diagnostics();
    assert(d.stop_reason==reason&&d.stop_phase==phase&&d.stop_field==field&&d.stop_detail==detail);
}
static void last_stop_diagnostics(){
    const uintptr_t event=0x31005000;
    reset();enable_and_request();
    write<unsigned char>(settings+0x670+0xc0,1);
    queue_replies={{500,event,false}};queue_index=0;
    assert(iq4_standby_interface_wait_96((void*)iface,0)==(void*)event);
    assert(!mode&&transaction==1);
    assert_stop(IQ4_STANDBY_STOP_ENVIRONMENT96,1,IQ4_STANDBY_FIELD_ES96,IQ4_STANDBY_REJECT_ES96);

    // Native cleanup reports Abort after the actual environment rejection.
    // Restoring native readiness also overwrites the live admission display;
    // neither action may replace the cause that made Always On turn off.
    queue_replies={{500,word(iface+0x790),false}};queue_index=0;
    assert(iq4_standby_interface_wait_96((void*)iface,0)==(void*)word(iface+0x790));
    write<unsigned char>(settings+0x670+0xc0,0);completed_idle();
    assert(environment(iface)&&idle(iface));
    assert(diagnostics().reject_reason==IQ4_STANDBY_REJECT_NONE96);
    assert_stop(IQ4_STANDBY_STOP_ENVIRONMENT96,1,IQ4_STANDBY_FIELD_ES96,IQ4_STANDBY_REJECT_ES96);
    iq4_standby_set_mode_96(0);iq4_standby_set_mode_96(2);iq4_standby_set_mode_96(1);
    assert(!mode&&transaction==1); // A pending native owner refuses re-enable.
    assert_stop(IQ4_STANDBY_STOP_ENVIRONMENT96,1,IQ4_STANDBY_FIELD_ES96,IQ4_STANDBY_REJECT_ES96);

    // The canceled generation and missing RAW receipt are secondary failures.
    iq4_standby_capture_plan_96((void*)cm);assert(transaction==3&&plan_calls==1);
    done_event();queue_replies={{1,0,false},{500,event,false}};queue_index=0;
    assert(iq4_standby_interface_wait_96((void*)iface,0)==(void*)event);
    assert(!transaction&&!mode);
    assert_stop(IQ4_STANDBY_STOP_ENVIRONMENT96,1,IQ4_STANDBY_FIELD_ES96,IQ4_STANDBY_REJECT_ES96);
    iq4_standby_set_mode_96(1);assert(mode==1);assert_stop(IQ4_STANDBY_STOP_NONE96,0);

    // A native abort with no earlier failure is itself a useful first cause.
    reset();enable_and_request();queue_replies={{500,word(iface+0x790),false}};queue_index=0;
    assert(iq4_standby_interface_wait_96((void*)iface,0)==(void*)word(iface+0x790));
    assert_stop(IQ4_STANDBY_STOP_NATIVE_ABORT96,1);
    assert(iq4_standby_power_request_96(3)==3);
    assert_stop(IQ4_STANDBY_STOP_NATIVE_ABORT96,1);

    // A lost admission record must never turn a stale success into the
    // retained stop detail after the UI reader releases the diagnostic lock.
    reset();enable_and_request();assert(environment(iface));
    put(&diagnostic_lock,1u);write<unsigned char>(settings+0x670+0xc0,1);
    assert(!environment(iface));put(&diagnostic_lock,0u);cancel_environment();
    assert_stop(IQ4_STANDBY_STOP_ENVIRONMENT96,1,0,IQ4_STANDBY_REJECT_INVALID96);

    // Report actual rejected plan words/flags, not a generic unexplained
    // idle state after the native abort and Done sequence has completed.
    struct PlanFailure {size_t offset;uint32_t value;unsigned field;bool byte_value;};
    const PlanFailure failures[]={
        {0x2718,6,2,false},{0x271c,8,3,false},{0x2720,9,4,false},{0x2724,3,5,false},
        {0x26aa,1,6,true},{0x26fc,6,7,false},{0x2708,1,8,true},
        {0x270b,1,9,true},{0x270c,0,10,true}
    };
    for(const auto &failure:failures){
        reset();enable_and_request();
        if(failure.byte_value)write<unsigned char>(cm+failure.offset,failure.value);
        else write<uint32_t>(cm+failure.offset,failure.value);
        iq4_standby_capture_plan_96((void*)cm);
        assert(!mode&&transaction==3&&plan_calls==1&&!body_calls&&!arm_calls&&boolean(cm+0xb48)==1);
        assert_stop(IQ4_STANDBY_STOP_PLAN96,2,failure.field,failure.value);
        queue_replies={{500,word(iface+0x790),false}};queue_index=0;
        assert(iq4_standby_interface_wait_96((void*)iface,0)==(void*)word(iface+0x790));
        assert_stop(IQ4_STANDBY_STOP_PLAN96,2,failure.field,failure.value);
    }
    reset();enable_and_request();write<uint32_t>(settings+0xf08,3);
    iq4_standby_capture_plan_96((void*)cm);
    assert_stop(IQ4_STANDBY_STOP_PLAN96,2,11,0);

    // Native pause/abort remains a terminal rejection. A typed LV request
    // instead suspends intent, while still canceling the owned preparation.
    for(unsigned n=0;n<3;++n){
        reset();enable_and_request();run_capture=true;
        const uintptr_t offsets[]={0xb48,0x560,0x488};
        write<unsigned char>(cm+offsets[n]+0xc0,1);
        iq4_standby_capture_plan_96((void*)cm);
        assert(mode==(n==2?2u:0u)&&body_canceled&&!snapshot_index&&!arm_calls&&transaction==3);
        if(n==2){assert(lv_cancel_epoch==requested_epoch);assert_stop(IQ4_STANDBY_STOP_NONE96,0);}
        else assert_stop(IQ4_STANDBY_STOP_BODY_CANCELED96,2,52+n,1);
    }
    reset();enable_and_request();run_capture=true;write<uintptr_t>(cm+0x560,0);
    iq4_standby_capture_plan_96((void*)cm);
    assert_stop(IQ4_STANDBY_STOP_BODY_CANCELED96,2,53,~0u);

    // An unmatched observer delegates to the unmodified native timeout.
    // The eventual no-sync stop must retain why the extended wait was skipped.
    for(unsigned n=0;n<3;++n){
        reset();enable_and_request();run_capture=true;
        if(n==0)write<uintptr_t>(virtual_observer,0);
        if(n==1)write<uintptr_t>(virtual_observer+0x30,cm+8);
        if(n==2)write<uintptr_t>(virtual_observer+8,cm+0x12c8);
        snapshot_replies={{0,0,false}};
        iq4_standby_capture_plan_96((void*)cm);
        assert(!mode&&snapshot_index==1&&!arm_calls&&!body_canceled&&transaction==3);
        assert_stop(IQ4_STANDBY_STOP_NO_SYNC96,2,45+n,0);
        completed_idle();done_event();
        queue_replies={{1,0,false},{500,event,false}};queue_index=0;
        assert(iq4_standby_interface_wait_96((void*)iface,0)==(void*)event);
        assert_stop(IQ4_STANDBY_STOP_NO_SYNC96,2,45+n,0);
        iq4_standby_set_mode_96(1);assert(mode==1&&!scope_failure);
        assert_stop(IQ4_STANDBY_STOP_NONE96,0);
    }
}
static void rejection_diagnostics(){
    struct Rejection {unsigned reason,field;};
    const Rejection expected[]={
        {IQ4_STANDBY_REJECT_ES96,IQ4_STANDBY_FIELD_ES96},
        {IQ4_STANDBY_REJECT_RAW_MODE96,IQ4_STANDBY_FIELD_SENSOR_MODE96},
        {IQ4_STANDBY_REJECT_DUAL96,IQ4_STANDBY_FIELD_SENSOR_MODE96},
        {IQ4_STANDBY_REJECT_TOOLS96,IQ4_STANDBY_FIELD_FRAME_AVERAGING_MODE96},
        {IQ4_STANDBY_REJECT_PRODUCTION96,IQ4_STANDBY_FIELD_PRODUCTION_ACTIVE96},
        {IQ4_STANDBY_REJECT_PRODUCTION96,IQ4_STANDBY_FIELD_PRODUCTION_FRAME_AVERAGE96},
        {IQ4_STANDBY_REJECT_PRODUCTION96,IQ4_STANDBY_FIELD_PRODUCTION_COMPARE_IMAGE96},
        {IQ4_STANDBY_REJECT_TOOLS96,IQ4_STANDBY_FIELD_TOOL96},
        {IQ4_STANDBY_REJECT_DELAY96,IQ4_STANDBY_FIELD_DELAY96},
        {IQ4_STANDBY_REJECT_DB_BLOCKED96,IQ4_STANDBY_FIELD_DB_BLOCKED96},
        {IQ4_STANDBY_REJECT_SEQUENCE96,IQ4_STANDBY_FIELD_SEQUENCE_FIRST96},
        {IQ4_STANDBY_REJECT_SEQUENCE96,IQ4_STANDBY_FIELD_SEQUENCE_SECOND96},
        {IQ4_STANDBY_REJECT_SEQUENCE96,IQ4_STANDBY_FIELD_XT_SEQUENCE96},
        {IQ4_STANDBY_REJECT_TOOLS96,IQ4_STANDBY_FIELD_FRAME_AVERAGING_PROGRESS96},
        {IQ4_STANDBY_REJECT_TOOLS96,IQ4_STANDBY_FIELD_FRAME_AVERAGING_ACTIVE96},
        {IQ4_STANDBY_REJECT_INVALID96,IQ4_STANDBY_FIELD_ES96},
        {IQ4_STANDBY_REJECT_INVALID96,IQ4_STANDBY_FIELD_LV_GROUP96},
        {IQ4_STANDBY_REJECT_CAMERA_TYPE96,IQ4_STANDBY_FIELD_CAMERA96}
    };
    for(unsigned n=0;n<sizeof expected/sizeof *expected;++n){
        reset();iq4_standby_set_mode_96(1);
        switch(n){
        case 0:write<unsigned char>(settings+0x670+0xc0,1);break;
        case 1:write<uint32_t>(settings+0xf08,4);break;
        case 2:write<uint32_t>(settings+0xf08,3);break;
        case 3:write<uint32_t>(settings+0x3798,1);break;
        case 4:write<unsigned char>(production+0xe0+0xc0,1);break;
        case 5:write<uint32_t>(production+0x13a8,1);break;
        case 6:write<uint32_t>(production+0x1488,1);break;
        case 7:write<unsigned char>(tool+0xc0,1);break;
        case 8:write<uint32_t>(settings+0x28c0,1001);break;
        case 9:write<unsigned char>(db+0xa30+0xc0,1);break;
        case 10:write<unsigned char>(iface+0x698,1);break;
        case 11:write<unsigned char>(lv+0x868,1);break;
        case 12:write<unsigned char>(sequence+0xe18,1);break;
        case 13:write<unsigned char>(dual+0xe0+0xc0,1);break;
        case 14:write<unsigned char>(dual+8+0xc0,1);break;
        case 15:write<uintptr_t>(settings+0x670,0);break;
        case 16:write<uintptr_t>(lv,0);break;
        case 17:camera_type=1;break;
        }
        queue_replies={{500,0x30003000,false}};
        assert(iq4_standby_interface_wait_96((void*)iface,0)==(void*)0x30003000);
        const auto d=diagnostics();assert(d.reject_reason==expected[n].reason&&d.reject_field==expected[n].field);
        assert(!d.request_count&&!d.arm_count&&!d.flush_count&&!d.raw_queued_count&&!d.done_count);
        assert(d.mode==1&&d.phase==0&&!remote_starts&&!bool_writes);
    }
    const unsigned lv_fields[]={IQ4_STANDBY_FIELD_DO_LIVE_VIEW96,IQ4_STANDBY_FIELD_LV_ACTIVE96,
        IQ4_STANDBY_FIELD_CAMERA_LV_REQUEST96,IQ4_STANDBY_FIELD_LV_FULLY_OPEN96,IQ4_STANDBY_FIELD_CM_LV96,
        IQ4_STANDBY_FIELD_CM_PAUSE96,IQ4_STANDBY_FIELD_CM_RUNNING96,IQ4_STANDBY_FIELD_CM_LV_PENDING96};
    for(unsigned n=0;n<8;++n){
        reset();const uintptr_t fields[]={lv+0x11c0+0xc0,lv+0x1520+0xc0,lv+0x15f8+0xc0,lv+0x16d0+0xc0,
            cm+0x488+0xc0,cm+0x560+0xc0,cm+0x710+0xc0,cm+0x8113};
        write<unsigned char>(fields[n],1);assert(!environment(iface));
        const auto d=diagnostics();assert(d.reject_reason==IQ4_STANDBY_REJECT_LV96&&d.reject_field==lv_fields[n]);
    }
    const Rejection idle_expected[]={
        {IQ4_STANDBY_REJECT_BUSY96,IQ4_STANDBY_FIELD_INTERFACE_BUSY96},
        {IQ4_STANDBY_REJECT_UNREADY96,IQ4_STANDBY_FIELD_CM_READY96},
        {IQ4_STANDBY_REJECT_UNREADY96,IQ4_STANDBY_FIELD_DB_READY96},
        {IQ4_STANDBY_REJECT_REMOTE_PENDING96,IQ4_STANDBY_FIELD_CM_START96},
        {IQ4_STANDBY_REJECT_REMOTE_PENDING96,IQ4_STANDBY_FIELD_DB_DO_CAPTURE96},
        {IQ4_STANDBY_REJECT_REMOTE_PENDING96,IQ4_STANDBY_FIELD_REMOTE_CAPTURE96}
    };
    for(unsigned n=0;n<6;++n){
        reset();const uintptr_t fields[]={iface+0x390,cm+0x7e8+0xc0,db+0xd8+0xc0,cm+0x8c0+0xc0,db+0xc0,lv+0xe0+0xc0};
        write<unsigned char>(fields[n],n==1||n==2?0:1);assert(environment(iface)&&!idle(iface));
        const auto d=diagnostics();assert(d.reject_reason==idle_expected[n].reason&&d.reject_field==idle_expected[n].field);
    }
    reset();write<unsigned char>(settings+0x670+0xc0,1);write<unsigned char>(lv+0x11c0+0xc0,1);
    assert(!environment(iface));assert(diagnostics().reject_reason==IQ4_STANDBY_REJECT_ES96);
    write<unsigned char>(settings+0x670+0xc0,0);assert(!environment(iface));
    assert(diagnostics().reject_reason==IQ4_STANDBY_REJECT_LV96);
    write<unsigned char>(lv+0x11c0+0xc0,0);assert(environment(iface)&&idle(iface));
    assert(diagnostics().reject_reason==IQ4_STANDBY_REJECT_NONE96);
}

static void cold_capture_settings(){
    const uintptr_t event=0x31002000;
    // Native new/constructor does not initialize this observer cache. A
    // poisoned cache must not require a sacrificial native capture first.
    for(unsigned char poison:{1,0xa5,0xff}){
        reset();write<unsigned char>(iface+0x6ac,poison);
        assert(byte(iface+0x6ac)!=0); // The former admission predicate rejects.
        ordinary_frame();done_event();
        assert(remote_starts==1&&arm_calls==1&&mode==1&&transaction==3);
        queue_replies={{1,0,false},{500,event,false}};queue_index=0;
        assert(iq4_standby_interface_wait_96((void*)iface,0)==(void*)event);
        assert(remote_starts==2&&transaction==1&&mode==1);
        assert(byte(iface+0x6ac)==poison); // Never repair native state by writing it.
    }
    // Both live command payloads and the initialized in-progress byte still
    // exclude pending/active native sequence work even when the cache is zero.
    for(unsigned n=0;n<3;++n){
        reset();const uintptr_t fields[]={iface+0x698,lv+0x868,sequence+0xe18};
        write<unsigned char>(fields[n],1);iq4_standby_set_mode_96(1);
        queue_replies={{500,event,false}};queue_index=0;
        assert(iq4_standby_interface_wait_96((void*)iface,0)==(void*)event);
        assert(mode==1&&!transaction&&!remote_starts&&!bool_writes);
        write<unsigned char>(fields[n],0);request_only();
        assert(remote_starts==1&&transaction==1);
    }
    // A producer can assert a command while the empty-queue probe runs. The
    // post-wait admission check must not borrow that command's capture.
    for(unsigned n=0;n<2;++n){
        reset();const uintptr_t request=n?sequence+0xe18:lv+0x868;
        iq4_standby_set_mode_96(1);
        queue_replies={{1,0,false,false,request},{500,event,false}};queue_index=0;
        assert(iq4_standby_interface_wait_96((void*)iface,0)==(void*)event);
        assert(byte(request)==1&&mode==1&&!transaction&&!remote_starts&&!bool_writes);
        write<unsigned char>(request,0);request_only();
        assert(remote_starts==1&&transaction==1);
    }
    // A same-offset byte in an unknown object is not an admitted command.
    for(unsigned n=0;n<2;++n){
        reset();write<uintptr_t>(n?sequence+0xd58:lv+0x7a8,0);
        iq4_standby_set_mode_96(1);queue_replies={{500,event,false}};queue_index=0;
        assert(iq4_standby_interface_wait_96((void*)iface,0)==(void*)event);
        assert(diagnostics().reject_reason==IQ4_STANDBY_REJECT_INVALID96);
        assert(mode==1&&!transaction&&!remote_starts&&!bool_writes);
    }
}

static void ordinary_sensor_modes(){
    const uintptr_t event=0x31004000;
    // Exercise native format mappings, not just a zero-initialized setting.
    // A minute of empty sync waits is simulated, with no wall-clock sleeping.
    for(unsigned sensor:{0u,1u,2u}){
        reset();write<uint32_t>(settings+0xf08,sensor);
        assert(environment(iface)&&ordinary_plan(cm));
        enable_and_request();run_capture=true;queue_photo=true;body_result=1;
        snapshot_replies={{100,virtual_observer,false}};
        for(unsigned n=0;n<650;++n)snapshot_replies.push_back({100,0,false});
        snapshot_replies.push_back({100,flush_observer,false});
        iq4_standby_capture_plan_96((void*)cm);
        assert(mode==1&&transaction==3&&arm_calls==1&&body_waited&&!body_canceled);
        assert(snapshot_index==652&&remote_starts==1);
        // The native result requesting Black Ref and its stages stay intact.
        run_capture=false;
        for(unsigned stage:{8u,5u,9u})
            assert(iq4_standby_capture_body_96((void*)cm,stage)==1&&!body_cm);
        completed_idle();done_event();
        queue_replies={{1,0,false},{500,event,false}};queue_index=0;
        assert(iq4_standby_interface_wait_96((void*)iface,0)==(void*)event);
        assert(mode==1&&transaction==1&&remote_starts==2);
        const auto d=diagnostics();
        assert(d.request_count==2&&d.arm_count==1&&d.raw_queued_count==1&&d.done_count==1);
        assert(number(settings+0xf08)==sensor); // No format rewrite.
    }
    for(unsigned sensor:{3u,4u,5u,0xffffffffu}){
        reset();write<uint32_t>(settings+0xf08,sensor);
        iq4_standby_set_mode_96(1);queue_replies={{500,event,false}};
        assert(iq4_standby_interface_wait_96((void*)iface,0)==(void*)event);
        assert(mode==1&&!transaction&&!remote_starts&&!bool_writes);
        assert(!ordinary_plan(cm));
        assert(diagnostics().reject_reason==(sensor==3?IQ4_STANDBY_REJECT_DUAL96:IQ4_STANDBY_REJECT_RAW_MODE96));
        // An intervening native mode change cannot inherit an admitted token.
        reset();write<uint32_t>(settings+0xf08,1);enable_and_request();
        write<uint32_t>(settings+0xf08,sensor);
        iq4_standby_capture_plan_96((void*)cm);
        assert(mode==0&&transaction==3&&plan_calls==1&&!arm_calls&&boolean(cm+0xb48)==1);
    }
    // Same-offset data with an incorrect enum type must never grant admission.
    reset();write<uintptr_t>(settings+0xe48,0);iq4_standby_set_mode_96(1);
    queue_replies={{500,event,false}};
    assert(iq4_standby_interface_wait_96((void*)iface,0)==(void*)event);
    assert(diagnostics().reject_reason==IQ4_STANDBY_REJECT_INVALID96);
    assert(!transaction&&!remote_starts&&!bool_writes&&!ordinary_plan(cm));
}

static void stage_six_plan(){
    write<uint32_t>(cm+0x26fc,4);write<uint32_t>(cm+0x2718,6);
}
static void ordinary_stage_six(){
    const uintptr_t event=0x31006000;
    // The native class-4 plan is a photo plan, with stage 6 as its outer
    // stage. Dispatch that actual word rather than silently testing stage 1.
    reset();stage_six_plan();enable_and_request();
    for(unsigned frame=1;frame<=2;++frame){
        run_capture=true;queue_photo=true;body_result=frame==1?1:0;
        snapshot_index=0;snapshot_replies={{100,virtual_observer,false}};
        for(unsigned n=0;n<650;++n)snapshot_replies.push_back({100,0,false});
        snapshot_replies.push_back({100,flush_observer,false});
        iq4_standby_capture_plan_96((void*)cm);
        assert(last_body_stage==6&&snapshot_index==652&&mode==1&&transaction==3);
        assert(arm_calls==frame&&body_waited&&!body_canceled&&queued_epoch==requested_epoch);
        auto d=diagnostics();assert(d.raw_queued_count==frame&&d.flush_count==frame&&d.done_count==frame-1);
        assert_stop(IQ4_STANDBY_STOP_NONE96,0);
        // The native Black Ref return and unrelated stages retain their
        // result, without adding an owned arm, flush, or photo receipt.
        run_capture=false;
        for(unsigned stage:{3u,5u,8u,9u}){
            assert(iq4_standby_capture_body_96((void*)cm,stage)==body_result);
            assert(last_body_stage==stage&&!body_cm&&mode==1);
        }
        assert(arm_calls==frame&&diagnostics().raw_queued_count==frame);
        completed_idle();done_event();assert(done_epoch==requested_epoch);
        queue_replies={{1,0,false},{500,event,false}};queue_index=0;
        assert(iq4_standby_interface_wait_96((void*)iface,0)==(void*)event);
        assert(mode==1&&transaction==1&&remote_starts==frame+1);
        d=diagnostics();assert(d.request_count==frame+1&&d.arm_count==frame&&d.raw_queued_count==frame&&d.done_count==frame);
        assert(!queued_epoch&&!done_epoch); // A new request cannot reuse old receipts.
        write<unsigned char>(iface+0x390,1);write<unsigned char>(cm+0x7e8+0xc0,0);
        write<unsigned char>(lv+0xe0+0xc0,0);write<unsigned char>(cm+0xa70+0xc0,0);
    }

    // Sync/flush alone never invents a RAW enqueue. A false Done payload or
    // an unrelated observer likewise cannot authorize the next request.
    for(unsigned missing=0;missing<3;++missing){
        reset();stage_six_plan();enable_and_request();run_capture=true;queue_photo=missing!=0;
        snapshot_replies={{100,virtual_observer,false},{100,flush_observer,false}};
        iq4_standby_capture_plan_96((void*)cm);
        assert(mode==1&&body_waited&&transaction==3&&last_body_stage==6);
        assert(diagnostics().raw_queued_count==(missing!=0?1u:0u));
        assert((queued_epoch!=0)==(missing!=0));completed_idle();
        if(missing==0)done_event();
        else {
            if(missing==1)write<unsigned char>(cm+0xa70+0xc0,0);
            const uintptr_t observed=missing==1?word(iface+0x728):event;
            queue_replies={{1,observed,false}};queue_index=0;
            assert(iq4_standby_interface_wait_96((void*)iface,0)==(void*)observed);
            assert(!done_epoch&&!diagnostics().done_count&&remote_starts==1);
        }
        queue_replies={{1,0,false},{500,event,false}};queue_index=0;
        assert(iq4_standby_interface_wait_96((void*)iface,0)==(void*)event);
        assert(!mode&&!transaction&&remote_starts==1);
        assert_stop(IQ4_STANDBY_STOP_RECEIPT96,3,0,missing==0?1:2);
    }

    // Accept a complete class/plan pair only. Class 5's black-only plan,
    // malformed tails and every special plan flag remain native-only.
    for(unsigned fault=0;fault<12;++fault){
        reset();stage_six_plan();enable_and_request();unsigned field=2,detail=1;
        switch(fault){
        case 0:write<uint32_t>(cm+0x2718,1);break;
        case 1:write<uint32_t>(cm+0x26fc,0);detail=6;break;
        case 2:write<uint32_t>(cm+0x26fc,5);write<uint32_t>(cm+0x2718,8);
               write<uint32_t>(cm+0x271c,3);write<uint32_t>(cm+0x2720,9);detail=8;break;
        case 3:write<uint32_t>(cm+0x271c,8);field=3;detail=8;break;
        case 4:write<uint32_t>(cm+0x2720,9);field=4;detail=9;break;
        case 5:write<uint32_t>(cm+0x2724,1);field=5;break;
        case 6:write<unsigned char>(cm+0x26aa,1);field=6;break;
        case 7:write<unsigned char>(cm+0x2708,1);field=8;break;
        case 8:write<unsigned char>(cm+0x270b,1);field=9;break;
        case 9:write<unsigned char>(cm+0x270c,0);field=10;detail=0;break;
        case 10:write<uint32_t>(settings+0xf08,3);field=11;detail=0;break;
        case 11:write<unsigned char>(production+0xe0+0xc0,1);field=11;detail=0;break;
        }
        iq4_standby_capture_plan_96((void*)cm);
        assert(!mode&&transaction==3&&plan_calls==1&&!body_calls&&!arm_calls&&boolean(cm+0xb48)==1);
        assert_stop(IQ4_STANDBY_STOP_PLAN96,2,field,detail);
    }

    // A correctly shaped plan does not grant ownership to the wrong outer
    // stage or CM. Their original wait still receives its zero timeout.
    for(unsigned mismatch=0;mismatch<3;++mismatch){
        reset();if(mismatch!=1)stage_six_plan();enable_and_request();transaction=2;
        const unsigned stage=mismatch==0?1:6;
        if(mismatch==2)requested_cm=cm+8;
        run_capture=true;snapshot_replies={{0,0,false}};
        assert(iq4_standby_capture_body_96((void*)cm,stage)==0);
        assert(snapshot_index==1&&last_body_stage==stage&&!body_cm&&!body_waited&&!arm_calls&&mode==1);
        assert(!diagnostics().raw_queued_count&&!diagnostics().flush_count);
        if(mismatch<2)assert((uint32_t)scope_failure==32&&(uint32_t)(scope_failure>>32)==stage);
        else assert(!scope_failure);
        assert_stop(IQ4_STANDBY_STOP_NONE96,0);
    }

    // Cancellation is still finite before/after the stage-6 arm, and native
    // exceptions unwind ownership without being mistaken for successful RAW.
    for(unsigned at=0;at<2;++at){
        reset();stage_six_plan();enable_and_request();run_capture=true;
        snapshot_replies=at==0?std::vector<Response>{{100,0,true}}:
            std::vector<Response>{{100,virtual_observer,false},{100,0,true}};
        iq4_standby_capture_plan_96((void*)cm);
        assert(last_body_stage==6&&!mode&&transaction==3&&body_canceled&&!body_cm&&arm_calls==at);
        assert(!queued_epoch&&!diagnostics().raw_queued_count);
        assert_stop(IQ4_STANDBY_STOP_BODY_CANCELED96,2,51,0);
    }
    for(unsigned body_exception=0;body_exception<2;++body_exception){
        reset();stage_six_plan();enable_and_request();run_capture=true;
        throw_body=body_exception;throw_plan=!body_exception;bool threw=false;
        try{iq4_standby_capture_plan_96((void*)cm);}catch(const std::runtime_error&){threw=true;}
        assert(threw&&!mode&&transaction==3&&!body_cm&&!arm_calls&&!queued_epoch);
        assert_stop(body_exception?IQ4_STANDBY_STOP_BODY_EXCEPTION96:IQ4_STANDBY_STOP_PLAN_EXCEPTION96,2);
    }
}

static void ready_rejection_recovery(){
    const uintptr_t event=0x31001000;
    // Cold manager readiness is stronger than CM readiness alone. No remote
    // request is issued while native storage/manager admission remains false.
    reset();iq4_standby_set_mode_96(1);write<unsigned char>(db+0xd8+0xc0,0);
    queue_replies={{500,0,false},{500,event,false}};
    assert(iq4_standby_interface_wait_96((void*)iface,0)==(void*)event);
    assert(mode==1&&!transaction&&!remote_starts&&!bool_writes);
    assert(diagnostics().reject_field==IQ4_STANDBY_FIELD_DB_READY96);

    // Ready can fall after publication. The exact manager rejection marks the
    // request, without changing DTOs or using absent RAW/Done as failure.
    reset();request_only();const unsigned generation=requested_epoch;
    write<unsigned char>(db+0xc0,1);write<unsigned char>(db+0xd8+0xc0,0);
    current_thread=manager;const unsigned writes_before=bool_writes;
    iq4_standby_request_rejected_96((void*)manager);
    assert(transaction==4&&requested_epoch==generation&&epoch==generation&&mode==1&&bool_writes==writes_before);
    iq4_standby_request_rejected_96((void*)manager);assert(transaction==4);
    // A subsequent external/native plan cannot inherit the rejected token.
    current_thread=cm;iq4_standby_capture_plan_96((void*)cm);
    assert(plan_calls==1&&transaction==4&&mode==1&&!body_cm&&!arm_calls);
    iq4_standby_raw_queued_96(cm,42);assert(!queued_epoch&&!diagnostics().raw_queued_count);
    current_thread=iface;write<unsigned char>(cm+0xa70+0xc0,1);
    queue_replies={{500,word(iface+0x728),false}};queue_index=0;
    assert(iq4_standby_interface_wait_96((void*)iface,0)==(void*)word(iface+0x728));
    assert(transaction==4&&remote_starts==1&&!done_epoch&&!diagnostics().done_count);
    // Native manager clear alone is insufficient while RemoteCapture is true.
    write<unsigned char>(db+0xc0,0);write<unsigned char>(db+0xd8+0xc0,1);
    queue_replies={{500,0,false},{500,event,false}};queue_index=0;
    assert(iq4_standby_interface_wait_96((void*)iface,0)==(void*)event&&transaction==4&&remote_starts==1);
    write<unsigned char>(lv+0xe0+0xc0,0);
    queue_replies={{1,event,false},{1,0,false},{500,event,false}};queue_index=0;
    assert(iq4_standby_interface_wait_96((void*)iface,0)==(void*)event&&transaction==4&&remote_starts==1);
    assert(iq4_standby_interface_wait_96((void*)iface,0)==(void*)event&&transaction==1&&remote_starts==2);
    assert(mode==1&&requested_epoch==generation&&!queued_epoch&&!done_epoch&&!arm_calls);
    assert(diagnostics().request_count==2&&!diagnostics().done_count&&!diagnostics().raw_queued_count);

    // An empty interface queue does not substitute for either native Ready or
    // the timer's RemoteCapture=false. Both independently keep phase4 pending.
    for(unsigned pending=0;pending<2;++pending){
        reset();request_only();write<unsigned char>(db+0xc0,1);current_thread=manager;
        iq4_standby_request_rejected_96((void*)manager);current_thread=iface;
        write<unsigned char>(db+0xc0,0);
        write<unsigned char>(db+0xd8+0xc0,pending==0?0:1);
        write<unsigned char>(lv+0xe0+0xc0,pending==1?1:0);
        queue_replies={{500,0,false},{500,event,false}};queue_index=0;
        assert(iq4_standby_interface_wait_96((void*)iface,0)==(void*)event&&transaction==4&&remote_starts==1);
    }

    // Off before or after the rejection retires that generation only. A quick
    // re-enable is refused until the native false transitions and queue drain.
    for(unsigned off_before=0;off_before<2;++off_before){
        reset();request_only();write<unsigned char>(db+0xc0,1);current_thread=manager;
        if(off_before)iq4_standby_set_mode_96(0);
        iq4_standby_request_rejected_96((void*)manager);
        if(!off_before)iq4_standby_set_mode_96(0);
        const unsigned off_generation=epoch;
        iq4_standby_set_mode_96(1);assert(mode==0&&epoch==off_generation&&transaction==4);
        write<unsigned char>(db+0xc0,0);write<unsigned char>(lv+0xe0+0xc0,0);current_thread=iface;
        queue_replies={{1,0,false},{500,event,false}};queue_index=0;
        assert(iq4_standby_interface_wait_96((void*)iface,0)==(void*)event);
        assert(!transaction&&!mode&&epoch==off_generation&&remote_starts==1);
        iq4_standby_set_mode_96(1);assert(mode==1&&epoch!=off_generation);
        queue_replies={{1,0,false},{500,event,false}};queue_index=0;
        assert(iq4_standby_interface_wait_96((void*)iface,0)==(void*)event&&transaction==1&&remote_starts==2);
    }
    reset();request_only();write<unsigned char>(db+0xc0,1);current_thread=manager;
    iq4_standby_request_rejected_96((void*)manager);current_thread=iface;
    write<unsigned char>(db+0xc0,0);write<unsigned char>(lv+0xe0+0xc0,0);
    queue_replies={{1,0,true},{500,event,false}};queue_index=0;
    assert(iq4_standby_interface_wait_96((void*)iface,0)==(void*)event);
    assert(!transaction&&!mode&&remote_starts==1); // Off during the empty probe.

    // Neither a different manager thread/DTO nor a stale false notification is
    // this rejection. The manager hook never dereferences the retained I/CM.
    for(unsigned invalid=0;invalid<6;++invalid){
        reset();request_only();write<unsigned char>(db+0xc0,1);current_thread=manager;
        if(invalid==0)current_thread=cm;
        if(invalid==1)write<uintptr_t>(manager,0);
        if(invalid==2)write<uintptr_t>(manager+0x1a8,db+8);
        if(invalid==3)write<uintptr_t>(manager+0x1b0,db+0x1b0);
        if(invalid==4)write<unsigned char>(db+0xc0,0);
        if(invalid==5)write<uintptr_t>(db,0);
        const unsigned writes=bool_writes;
        iq4_standby_request_rejected_96((void*)manager);
        assert(transaction==1&&mode==1&&bool_writes==writes&&remote_starts==1);
    }
    reset();request_only();write<unsigned char>(db+0xc0,1);current_thread=manager;
    requested_interface=0xdead0000;requested_cm=0xbeef0000;
    iq4_standby_request_rejected_96((void*)manager);assert(transaction==4);

    // Retirement is confined to the original interface owner and bindings.
    for(unsigned invalid=0;invalid<4;++invalid){
        reset();request_only();write<unsigned char>(db+0xc0,1);current_thread=manager;
        iq4_standby_request_rejected_96((void*)manager);current_thread=iface;
        write<unsigned char>(db+0xc0,0);write<unsigned char>(lv+0xe0+0xc0,0);
        if(invalid==0)current_thread=manager;
        if(invalid==1)requested_interface=iface+8;
        if(invalid==2)requested_cm=cm+8;
        if(invalid==3)requested_db=db+8;
        const unsigned timeout=invalid==1?500:1;
        queue_replies={{timeout,0,false},{timeout,event,false}};queue_index=0;
        assert(iq4_standby_interface_wait_96((void*)iface,0)==(void*)event);
        assert(transaction==4&&mode==1&&remote_starts==1);
    }

    // Native admitted/completed plans and Black Ref stages are not converted
    // into rejected requests. Original mode also has no token to retire.
    for(unsigned phase:{0u,2u,3u}){
        reset();if(phase)request_only();transaction=phase;
        write<unsigned char>(db+0xc0,1);current_thread=manager;
        const unsigned before=epoch,writes=bool_writes;
        iq4_standby_request_rejected_96((void*)manager);
        assert(transaction==phase&&epoch==before&&bool_writes==writes);
        iq4_standby_capture_plan_96((void*)cm);
        assert(transaction==phase&&plan_calls==1);
        body_result=1;
        for(unsigned stage:{8u,5u,9u})assert(iq4_standby_capture_body_96((void*)cm,stage)==1&&!body_cm);
        assert(body_calls==3);
    }
}
static void original_cleanup_isolation(){
    const uintptr_t event=0x51001000;
    // Original must return native events without reading capture admission or
    // mutating settings. The bounded wait remains necessary to notice enable.
    reset();write<unsigned char>(settings+0x670+0xc0,1);
    queue_replies={{500,0,false},{500,event,false}};
    assert(iq4_standby_interface_wait_96((void*)iface,0)==(void*)event);
    assert(!camera_type_reads&&!bool_writes&&!remote_starts&&!transaction);

    // Completed/canceled and rejected owned requests must retire after native
    // cleanup even if the user selects a configuration excluded by Always On.
    // Previously the admission gate held the old ownership into Original.
    for(unsigned outcome=0;outcome<3;++outcome)for(unsigned excluded=0;excluded<6;++excluded){
        reset();
        if(outcome==2){
            request_only();write<unsigned char>(db+0xc0,1);current_thread=manager;
            iq4_standby_request_rejected_96((void*)manager);assert(transaction==4);
            write<unsigned char>(db+0xc0,0);write<unsigned char>(lv+0xe0+0xc0,0);
        }else if(outcome==1){
            enable_and_request();run_capture=true;snapshot_replies={{100,0,true}};
            iq4_standby_capture_plan_96((void*)cm);
            assert(body_canceled&&!body_waited&&!iq4_standby_waiting_96());completed_idle();
        }else{ordinary_frame();done_event();}
        iq4_standby_set_mode_96(0);current_thread=iface;
        if(excluded==0)write<unsigned char>(settings+0x670+0xc0,1);
        if(excluded==1)write<unsigned char>(lv+0x1520+0xc0,1);
        if(excluded==2)write<uint32_t>(settings+0x28c0,2000);
        if(excluded==3)write<uint32_t>(settings+0xf08,3);
        if(excluded==4)write<unsigned char>(tool+0xc0,1);
        if(excluded==5)write<unsigned char>(production+0xe0+0xc0,1);
        const unsigned writes=bool_writes,reads=camera_type_reads;
        queue_replies={{1,event,false},{1,0,false},{500,event,false}};queue_index=0;
        assert(iq4_standby_interface_wait_96((void*)iface,0)==(void*)event&&transaction);
        assert(iq4_standby_interface_wait_96((void*)iface,0)==(void*)event&&!transaction);
        assert(!mode&&remote_starts==1&&bool_writes==writes&&camera_type_reads==reads);
        const auto before=diagnostics();
        // A later factory capture is independent, including its 10s wait and
        // Done/LV completion. Old ownership must not swallow or count either.
        run_capture=false;iq4_standby_capture_plan_96((void*)cm);
        snapshot_replies={{10000,flush_observer,false}};snapshot_index=0;
        assert(iq4_standby_snapshot_wait_96((void*)cm,10000,(void*)flush_observer,
            (void*)(cm+0xb48),1,(void*)(cm+0x2278),1)==(void*)flush_observer);
        iq4_standby_raw_queued_96(cm,43);
        queue_replies={{500,word(iface+0x728),false}};queue_index=0;
        assert(iq4_standby_interface_wait_96((void*)iface,0)==(void*)word(iface+0x728));
        iq4_standby_resume_lv_96((void*)cm);
        const auto after=diagnostics();
        assert(resume_calls==1&&!transaction&&!mode&&bool_writes==writes&&remote_starts==1);
        assert(after.raw_queued_count==before.raw_queued_count&&after.done_count==before.done_count&&
            after.flush_count==before.flush_count&&after.request_count==before.request_count);
    }
    // Removing the configuration gate must not retire while any native Ready
    // or request-cleanup condition still says the old operation is pending.
    for(unsigned pending=0;pending<4;++pending){
        reset();ordinary_frame();done_event();iq4_standby_set_mode_96(0);
        write<unsigned char>(settings+0x670+0xc0,1);
        const uintptr_t fields[]={cm+0x7e8+0xc0,db+0xd8+0xc0,lv+0xe0+0xc0,iface+0x390};
        write<unsigned char>(fields[pending],pending<2?0:1);
        queue_replies={{500,0,false},{500,event,false}};queue_index=0;
        assert(iq4_standby_interface_wait_96((void*)iface,0)==(void*)event);
        assert(transaction==3&&!mode&&remote_starts==1);
    }
    // Deterministic native-owner handoffs between the interface phase sample
    // and its retirement decision. The late phase must not skip idle checks
    // or infer a missing Done receipt before native cleanup has even run.
    for(unsigned rejected=0;rejected<2;++rejected){
        reset();enable_and_request();current_thread=iface;
        transaction=rejected?1:2;const unsigned sampled=transaction;
        transaction=rejected?4:3; // Manager/CM publishes after the sample.
        const unsigned generation=epoch,writes=bool_writes;
        assert(!retire_completed(iface,sampled));
        assert(transaction==(rejected?4u:3u)&&mode==1&&epoch==generation&&bool_writes==writes);
        assert_stop(IQ4_STANDBY_STOP_NONE96,0);
        // A fresh completion sample also waits for actual native idle.
        assert(!retire_completed(iface,transaction));
        assert(transaction==(rejected?4u:3u)&&mode==1&&epoch==generation);
        completed_idle();queued_epoch=done_epoch=requested_epoch;
        assert(retire_completed(iface,transaction)&&!transaction&&mode==1&&remote_starts==1);
    }
}
static void card_maintenance_pause(){
    const uintptr_t event=0x51009000;
    // Untouched Original is acknowledged by the actual interface thread,
    // even when card maintenance makes the combined DbReady false.
    reset();current_thread=iface;const unsigned writes=bool_writes;
    uint32_t token=iq4_standby_maintenance_begin_100();assert(token&&!mode);
    assert(!iq4_standby_maintenance_ready_100(token)&&!iq4_standby_maintenance_begin_100());
    write<unsigned char>(db+0xd8+0xc0,0);
    queue_replies={{1,0,false},{1,event,false}};queue_index=0;
    assert(iq4_standby_interface_wait_96((void*)iface,0)==(void*)event);
    assert(iq4_standby_maintenance_ready_100(token)&&bool_writes==writes&&!remote_starts);
    for(unsigned in_flight:{1u,2u,4u}){
        put(&dispatch_state,in_flight);assert(!iq4_standby_maintenance_ready_100(token));
    }
    put(&dispatch_state,0u);
    iq4_standby_maintenance_end_100(token+1);assert(iq4_standby_maintenance_ready_100(token));
    iq4_standby_maintenance_end_100(token);assert(!iq4_standby_maintenance_ready_100(token)&&!mode);

    // Every real capture barrier and the interface owner are mandatory.
    for(unsigned blocked=0;blocked<8;++blocked){
        reset();current_thread=iface;token=iq4_standby_maintenance_begin_100();assert(token);
        const uintptr_t offsets[]={iface+0x390,iface+0x698,cm+0x7e8+0xc0,cm+0x8c0+0xc0,db+0xc0,lv+0xe0+0xc0};
        if(blocked<6)write<unsigned char>(offsets[blocked],blocked==2?0:1);
        if(blocked==6)put(&body_cm,cm);
        if(blocked==7)current_thread=cm;
        const unsigned timeout=blocked==7?1u:500u;
        queue_replies={{timeout,0,false},{timeout,event,false}};queue_index=0;
        assert(iq4_standby_interface_wait_96((void*)iface,0)==(void*)event);
        assert(!iq4_standby_maintenance_ready_100(token)&&!mode&&!remote_starts);
    }

    // A specifically canceled pre-sync request keeps Always On selected,
    // but a fabricated idle state without the real Done cannot release it.
    reset();enable_and_request();token=iq4_standby_maintenance_begin_100();assert(token&&mode==1);
    iq4_standby_capture_plan_96((void*)cm);
    assert(mode==1&&transaction==3&&boolean(cm+0xb48)==1&&!queued_epoch);
    assert_stop(IQ4_STANDBY_STOP_NONE96,0);completed_idle();current_thread=iface;
    write<unsigned char>(db+0xd8+0xc0,0);
    queue_replies={{1,0,false},{1,event,false}};queue_index=0;
    assert(iq4_standby_interface_wait_96((void*)iface,0)==(void*)event);
    assert(transaction==3&&!iq4_standby_maintenance_ready_100(token)&&mode==1);
    done_event();assert(done_epoch==requested_epoch);
    queue_replies={{1,0,false},{1,event,false}};queue_index=0;
    assert(iq4_standby_interface_wait_96((void*)iface,0)==(void*)event);
    assert(!transaction&&mode==1&&iq4_standby_maintenance_ready_100(token)&&remote_starts==1);
    iq4_standby_maintenance_end_100(token);write<unsigned char>(db+0xd8+0xc0,1);
    write<unsigned char>(cm+0xb48+0xc0,0); // Original owner clears its abort DTO.
    queue_replies={{1,0,false},{500,event,false}};queue_index=0;
    assert(iq4_standby_interface_wait_96((void*)iface,0)==(void*)event&&transaction==1&&remote_starts==2&&mode==1);

    // Pause may arrive after real preparation while the CM waits for sync.
    // A sync already returned by the native observer still wins that race;
    // it retains the frame and RAW receipt rather than inventing cancellation.
    for(unsigned sync_wins=0;sync_wins<2;++sync_wins){
        reset();enable_and_request();run_capture=true;queue_photo=sync_wins;
        snapshot_replies={{100,virtual_observer,false},
            {100,sync_wins?flush_observer:0,false,false,0,true}};
        iq4_standby_capture_plan_96((void*)cm);
        token=last_maintenance_token;
        assert(token&&mode==1&&transaction==3&&arm_calls==1&&snapshot_index==2);
        assert(body_waited==sync_wins&&body_canceled==!sync_wins);
        assert(diagnostics().flush_count==sync_wins&&diagnostics().raw_queued_count==sync_wins);
        completed_idle();current_thread=iface;write<unsigned char>(db+0xd8+0xc0,0);done_event();
        queue_replies={{1,0,false},{1,event,false}};queue_index=0;
        assert(iq4_standby_interface_wait_96((void*)iface,0)==(void*)event);
        assert(mode==1&&!transaction&&iq4_standby_maintenance_ready_100(token)&&remote_starts==1);
        assert_stop(IQ4_STANDBY_STOP_NONE96,0);
    }

    for(bool stage6:{false,true})for(bool prearm:{false,true}){
        reset();if(stage6)stage_six_plan();
        enable_and_request();run_capture=true;queue_photo=false;body_result=1;
        if(prearm)snapshot_replies={{100,virtual_observer,false,false,0,true},{1,flush_observer,false}};
        else snapshot_replies={{100,virtual_observer,false},{100,flush_observer,false,false,0,true}};
        iq4_standby_capture_plan_96((void*)cm);token=last_maintenance_token;
        assert(token&&body_waited&&body_canceled==prearm&&!queued_epoch);
        assert(!maintenance_cancel_epoch&&arm_calls==!prearm);
        completed_idle();current_thread=iface;done_event();
        queue_replies={{1,0,false},{1,event,false}};queue_index=0;
        assert(iq4_standby_interface_wait_96((void*)iface,0)==(void*)event);
        assert(!transaction&&!mode&&iq4_standby_maintenance_ready_100(token)&&remote_starts==1);
        assert_stop(IQ4_STANDBY_STOP_RECEIPT96,3,0,1);
        iq4_standby_maintenance_end_100(token);
    }
    // An early End does not abandon cancellation or restore a stale epoch.
    reset();enable_and_request();token=iq4_standby_maintenance_begin_100();iq4_standby_maintenance_end_100(token);
    iq4_standby_capture_plan_96((void*)cm);assert(mode==1&&transaction==3);
    completed_idle();current_thread=iface;write<unsigned char>(db+0xd8+0xc0,0);done_event();
    queue_replies={{1,0,false},{500,event,false}};queue_index=0;
    assert(iq4_standby_interface_wait_96((void*)iface,0)==(void*)event&&!transaction&&mode==1&&remote_starts==1);
    assert(!maintenance_generation&&!maintenance_cancel_epoch&&!iq4_standby_maintenance_ready_100(token));

    // Explicit Original, real exceptions, power and thermal behavior win over
    // maintenance; End never turns a user-selected or safety stop back on.
    reset();enable_and_request();token=iq4_standby_maintenance_begin_100();iq4_standby_set_mode_96(0);
    iq4_standby_capture_plan_96((void*)cm);completed_idle();current_thread=iface;done_event();
    queue_replies={{1,0,false},{1,event,false}};queue_index=0;
    assert(iq4_standby_interface_wait_96((void*)iface,0)==(void*)event&&iq4_standby_maintenance_ready_100(token));
    iq4_standby_maintenance_end_100(token);assert(!mode&&!transaction&&remote_starts==1);
    reset();enable_and_request();token=iq4_standby_maintenance_begin_100();throw_plan=true;
    try{iq4_standby_capture_plan_96((void*)cm);assert(false);}catch(const std::runtime_error&){}
    assert(!mode&&!iq4_standby_maintenance_ready_100(token));assert_stop(IQ4_STANDBY_STOP_PLAN_EXCEPTION96,2);
    iq4_standby_maintenance_end_100(token);assert(!mode);
    reset();enable_and_request();token=iq4_standby_maintenance_begin_100();iq4_standby_power_request_96(2);
    assert(!mode&&!iq4_standby_maintenance_ready_100(token));iq4_standby_maintenance_end_100(token);assert(!mode);
    reset();enable_and_request();token=iq4_standby_maintenance_begin_100();iq4_standby_emergency_96();
    assert(!mode&&halt&&!iq4_standby_maintenance_ready_100(token));iq4_standby_maintenance_end_100(token);assert(!mode);

    // A normally completed frame with no RAW queue receipt is still a real
    // capture failure, not a maintenance cancellation exemption.
    reset();ordinary_frame(false);token=iq4_standby_maintenance_begin_100();current_thread=iface;done_event();
    queue_replies={{1,0,false},{1,event,false}};queue_index=0;
    assert(iq4_standby_interface_wait_96((void*)iface,0)==(void*)event&&!mode&&!transaction);
    assert_stop(IQ4_STANDBY_STOP_RECEIPT96,3,0,1);
    puts("PASS card maintenance: native owner/Done drain, user intent, storage-unready, late cancellation and safety stops");
}
static void display_body_ownership(){
    reset();assert_display_body(0); // Untouched Original.
    enable_and_request();assert(transaction==1);assert_display_body(0);
    // Model the exact atomics published by an admitted ordinary body. The
    // query follows no borrowed native object and changes no capture state.
    put(&transaction,2u);put(&body_cm,cm);put(&waiting_epoch,requested_epoch);
    assert(iq4_standby_waiting_96());assert_display_body(1);
    put(&waiting_epoch,0u); // Successful native flush, not whole-body Done.
    assert(!iq4_standby_waiting_96());assert_display_body(1);
    put(&body_cm,(uintptr_t)0);assert_display_body(0);
    put(&body_cm,cm);put(&transaction,3u);assert_display_body(0);
    put(&transaction,4u);assert_display_body(0); // Rejected request.
    put(&transaction,2u);put(&requested_cm,cm+8);assert_display_body(0);
    put(&requested_cm,cm);put(&requested_epoch,epoch+1);assert_display_body(0);
    put(&requested_epoch,epoch);put(&halt,1u);assert_display_body(0);
    put(&halt,0u);put(&maintenance_token,1u);assert_display_body(0);
    put(&maintenance_token,0u);put(&mode,0u);assert_display_body(0);
    put(&mode,1u);put(&requested_epoch,0u);assert_display_body(0);
    reset();ordinary_frame();assert_display_body(0);
}
static void lv_select(bool active){
    for(uintptr_t p:{lv+0x11c0+0xc0,lv+0x1520+0xc0,lv+0x15f8+0xc0,lv+0x16d0+0xc0,
                    cm+0x488+0xc0,cm+0x8113})write<unsigned char>(p,active?1:0);
}
static void lv_interface(bool probe=false){
    const uintptr_t event=0x5100b000;
    current_thread=iface;queue_replies.clear();queue_index=0;
    if(probe)queue_replies.push_back({~0u,0,false});
    queue_replies.push_back({~0u,event,false});
    assert(iq4_standby_interface_wait_96((void*)iface,0)==(void*)event);
    assert(queue_index==queue_replies.size());
}
static void live_view_suspend_resume(){
    for(unsigned trial=1;trial<=5;++trial){
        reset();iq4_standby_set_mode_96(1);lv_select(true);lv_interface();
        assert(mode==2&&!transaction&&!remote_starts);lv_select(false);
        stop_during_request157=trial<=3?trial:0;
        unstable_read157=trial>3?trial-3:0;pending_reads157=0;lv_interface(true);
        assert(!transaction&&!remote_starts&&!stop_during_request157);
        if(trial==1)assert(dispatch_state==2&&halt&&power_deferred);
        if(trial>3)assert(pending_reads157>=2);
        unstable_read157=0;
    }
    // A UI request can arrive while the native interface wait is blocked,
    // before EnableLiveView reaches the CM. Observe its positive current
    // group field on both the event and timeout returns. Treating the new LV
    // field as a generic admission error would erase the remembered mode.
    for(unsigned phase:{1u,2u})for(unsigned nonnull=0;nonnull<2;++nonnull){
        reset();enable_and_request();
        if(phase==2){put(&transaction,2u);put(&body_cm,cm);put(&waiting_epoch,requested_epoch);}
        current_thread=iface;const uintptr_t event=0x5100c000;
        queue_replies={{500,nonnull?event:0,false,false,0,false,false,true}};queue_index=0;
        if(!nonnull)queue_replies.push_back({500,event,false});
        assert(iq4_standby_interface_wait_96((void*)iface,0)==(void*)event);
        assert(boolean(cm+0x488)==0&&boolean(lv+0x11c0)==1);
        assert(mode==2&&transaction==phase&&iq4_standby_mode_96()==1&&!iq4_standby_active_103());
        assert(lv_generation==requested_epoch&&!lv_cancel_epoch&&remote_starts==1&&!iq4_standby_waiting_96());
        assert_stop(IQ4_STANDBY_STOP_NONE96,0);
    }
    // The displayed mode is the user's intent. LV owns its ordinary shutter
    // and video actions while the automatic mechanical preparation is paused.
    reset();iq4_standby_set_mode_96(1);const unsigned selected_epoch=epoch;
    lv_select(true);lv_interface();
    assert(mode==2&&iq4_standby_mode_96()==1&&!iq4_standby_active_103());
    assert(epoch==selected_epoch&&!transaction&&!remote_starts&&!bool_writes);
    for(unsigned n=0;n<3;++n)lv_interface(true);
    assert(mode==2&&!transaction&&!remote_starts&&!bool_writes);
    lv_select(false);lv_interface(true);
    assert(mode==1&&iq4_standby_active_103()&&transaction==1&&remote_starts==1&&epoch!=selected_epoch);
    for(unsigned n=0;n<3;++n)lv_interface(true);
    assert(mode==1&&transaction==1&&remote_starts==1); // One resumed publication.

    // Entering LV after remote publication cancels that exact native owner.
    // Neither fabricated idle nor a false Done can retire it and create a
    // second request. A real Done and native cleanup can retire while LV stays
    // open; the remembered selection is restored only after every current LV
    // request/running flag has returned false.
    reset();enable_and_request();const unsigned old_epoch=requested_epoch;
    lv_select(true);lv_interface();
    assert(mode==2&&iq4_standby_mode_96()==1&&!iq4_standby_active_103());
    assert(epoch==old_epoch&&lv_generation==old_epoch&&!lv_cancel_epoch&&transaction==1);
    current_thread=cm;iq4_standby_capture_plan_96((void*)cm);
    assert(transaction==3&&mode==2&&boolean(cm+0xb48)==1&&!queued_epoch&&!arm_calls&&lv_cancel_epoch==old_epoch);
    completed_idle();lv_interface(true);
    assert(transaction==3&&mode==2&&remote_starts==1&&!done_epoch);
    write<unsigned char>(cm+0xa70+0xc0,0);
    queue_replies={{~0u,word(iface+0x728),false}};queue_index=0;
    assert(iq4_standby_interface_wait_96((void*)iface,0)==(void*)word(iface+0x728));
    lv_interface(true);assert(transaction==3&&mode==2&&!done_epoch);
    write<unsigned char>(cm+0xa70+0xc0,1);
    queue_replies={{~0u,word(iface+0x728),false}};queue_index=0;
    assert(iq4_standby_interface_wait_96((void*)iface,0)==(void*)word(iface+0x728));
    assert(done_epoch==old_epoch);lv_interface(true);
    assert(!transaction&&mode==2&&remote_starts==1&&!lv_cancel_epoch);
    assert_stop(IQ4_STANDBY_STOP_NONE96,0);
    lv_select(false);write<unsigned char>(lv+0x16d0+0xc0,1);
    write<unsigned char>(cm+0xb48+0xc0,0);lv_interface(true);
    assert(mode==2&&!transaction&&remote_starts==1);
    write<unsigned char>(lv+0x16d0+0xc0,0);lv_interface(true);
    assert(mode==1&&transaction==1&&remote_starts==2&&requested_epoch!=old_epoch);
    assert(!queued_epoch&&!done_epoch&&!lv_generation);

    // LV can reach the CM before any interface observation or body entry.
    // The owned plan then aborts without entering an image body; its real Done
    // must still drain as an intentional pre-sync cancellation, not a missing
    // RAW failure that permanently turns the remembered mode off.
    reset();enable_and_request();write<unsigned char>(cm+0x488+0xc0,1);
    iq4_standby_capture_plan_96((void*)cm);
    assert(mode==2&&transaction==3&&!body_calls&&lv_cancel_epoch==requested_epoch);
    completed_idle();current_thread=iface;
    queue_replies={{~0u,word(iface+0x728),false}};queue_index=0;
    assert(iq4_standby_interface_wait_96((void*)iface,0)==(void*)word(iface+0x728));
    lv_interface(true);assert(mode==2&&!transaction&&remote_starts==1);
    lv_select(false);write<unsigned char>(cm+0xb48+0xc0,0);lv_interface(true);
    assert(mode==1&&transaction==1&&remote_starts==2);
    assert_stop(IQ4_STANDBY_STOP_NONE96,0);

    // Several LV visits must each suspend one current request, not accumulate
    // a stale cancel token or duplicate a previously acknowledged generation.
    reset();enable_and_request();
    for(unsigned visit=0;visit<3;++visit){
        const unsigned previous=requested_epoch;
        lv_select(true);lv_interface();assert(mode==2&&transaction==1);
        current_thread=cm;iq4_standby_capture_plan_96((void*)cm);
        assert(transaction==3&&mode==2&&lv_cancel_epoch==previous);
        completed_idle();current_thread=iface;
        queue_replies={{~0u,word(iface+0x728),false}};queue_index=0;
        assert(iq4_standby_interface_wait_96((void*)iface,0)==(void*)word(iface+0x728));
        lv_interface(true);assert(!transaction&&mode==2&&remote_starts==visit+1);
        lv_select(false);write<unsigned char>(cm+0xb48+0xc0,0);lv_interface(true);
        assert(mode==1&&transaction==1&&remote_starts==visit+2&&requested_epoch!=previous);
        assert(!lv_generation&&!lv_cancel_epoch&&!queued_epoch&&!done_epoch);
        write<unsigned char>(iface+0x390,1);write<unsigned char>(cm+0x7e8+0xc0,0);
        write<unsigned char>(lv+0xe0+0xc0,0);write<unsigned char>(cm+0xa70+0xc0,0);
    }

    // A native Not-ready rejection has no image/Done receipt, but its false
    // transitions still drain before LV can close and publish a new request.
    reset();request_only();write<unsigned char>(db+0xc0,1);current_thread=manager;
    iq4_standby_request_rejected_96((void*)manager);assert(transaction==4);
    lv_select(true);lv_interface();assert(mode==2&&transaction==4);
    lv_interface(true);assert(transaction==4&&remote_starts==1);
    write<unsigned char>(db+0xc0,0);write<unsigned char>(lv+0xe0+0xc0,0);
    lv_interface(true);assert(!transaction&&mode==2&&remote_starts==1);
    lv_select(false);lv_interface(true);assert(transaction==1&&mode==1&&remote_starts==2);

    // The CM can observe EnableLiveView before the interface notification.
    // Cover both preparation and the armed, pre-flush sync wait; cleanup still
    // requires the real Done. Returning Black Ref remains a native flag.
    for(unsigned armed=0;armed<2;++armed){
        reset();enable_and_request();run_capture=true;body_result=1;
        snapshot_replies.clear();snapshot_index=0;
        if(armed)snapshot_replies.push_back({100,virtual_observer,false});
        snapshot_replies.push_back({100,0,false,false,0,false,true});
        iq4_standby_capture_plan_96((void*)cm);
        assert(transaction==3&&mode==2&&body_canceled&&!body_waited&&!queued_epoch);
        assert(arm_calls==armed&&!iq4_standby_waiting_96()&&!iq4_standby_active_103());
        assert(lv_cancel_epoch==requested_epoch&&!body_cm);
        completed_idle();lv_interface(true);assert(transaction==3&&remote_starts==1);
        queue_replies={{~0u,word(iface+0x728),false}};queue_index=0;
        assert(iq4_standby_interface_wait_96((void*)iface,0)==(void*)word(iface+0x728));
        lv_interface(true);assert(!transaction&&mode==2&&remote_starts==1);
        lv_select(false);write<unsigned char>(cm+0xb48+0xc0,0);lv_interface(true);
        assert(transaction==1&&mode==1&&remote_starts==2);
        assert_stop(IQ4_STANDBY_STOP_NONE96,0);
    }

    // Sync received by the exact observer wins an LV race. That completed
    // photo is never excused from the RAW receipt requirement by suspension.
    for(unsigned queued=0;queued<2;++queued){
        reset();enable_and_request();run_capture=true;queue_photo=queued;body_result=1;
        snapshot_replies={{100,virtual_observer,false},{100,flush_observer,false,false,0,false,true}};
        iq4_standby_capture_plan_96((void*)cm);
        assert(body_waited&&!body_canceled&&arm_calls==1&&transaction==3);
        assert(diagnostics().flush_count==1&&diagnostics().raw_queued_count==queued);
        completed_idle();current_thread=iface;
        queue_replies={{~0u,word(iface+0x728),false}};queue_index=0;
        assert(iq4_standby_interface_wait_96((void*)iface,0)==(void*)word(iface+0x728));
        lv_interface(true);assert(!transaction&&remote_starts==1);
        if(queued){assert(mode==2);assert_stop(IQ4_STANDBY_STOP_NONE96,0);}
        else{assert(!mode&&!lv_generation);assert_stop(IQ4_STANDBY_STOP_RECEIPT96,3,0,1);}
        lv_select(false);lv_interface(true);
        assert(remote_starts==(queued?2u:1u)&&mode==(queued?1u:0u));
    }

    // Explicit Original cancels remembered intent even though the user mode
    // getter intentionally stays Always On while LV is open. No LV callback,
    // card-maintenance End, power or safety completion can switch it back on.
    for(unsigned stop=0;stop<4;++stop){
        reset();iq4_standby_set_mode_96(1);lv_select(true);lv_interface();assert(mode==2);
        uint32_t token=0;
        if(stop==0)iq4_standby_set_mode_96(0);
        if(stop==1){token=iq4_standby_maintenance_begin_100();assert(token);iq4_standby_set_mode_96(0);}
        if(stop==2)iq4_standby_power_request_96(2);
        if(stop==3)iq4_standby_emergency_96();
        assert(!mode&&!iq4_standby_mode_96()&&!iq4_standby_active_103()&&!lv_generation);
        if(token)iq4_standby_maintenance_end_100(token);
        lv_select(false);lv_interface(true);
        assert(!mode&&!transaction&&!remote_starts&&!bool_writes);
    }

    // The exact interface AbortCapture command is explicit user intent,
    // distinct from the native abort notifications caused by our LV pause.
    // It defeats auto-resume before or after the CM has actually canceled the
    // pre-sync request; the latter cleanup marker still needs real Done.
    for(unsigned canceled_before=0;canceled_before<2;++canceled_before){
        reset();enable_and_request();lv_select(true);lv_interface();assert(mode==2);
        if(canceled_before){current_thread=cm;iq4_standby_capture_plan_96((void*)cm);assert(transaction==3&&lv_cancel_epoch==requested_epoch);}
        current_thread=iface;queue_replies={{~0u,word(iface+0x790),false}};queue_index=0;
        assert(iq4_standby_interface_wait_96((void*)iface,0)==(void*)word(iface+0x790));
        assert(!mode&&!lv_generation&&!iq4_standby_mode_96());
        assert_stop(IQ4_STANDBY_STOP_NATIVE_ABORT96,canceled_before?3u:1u);
        if(!canceled_before){current_thread=cm;iq4_standby_capture_plan_96((void*)cm);assert(transaction==3);}
        completed_idle();current_thread=iface;
        queue_replies={{~0u,word(iface+0x728),false}};queue_index=0;
        assert(iq4_standby_interface_wait_96((void*)iface,0)==(void*)word(iface+0x728));
        lv_select(false);write<unsigned char>(cm+0xb48+0xc0,0);lv_interface(true);
        assert(!mode&&!transaction&&remote_starts==1);
        assert_stop(IQ4_STANDBY_STOP_NATIVE_ABORT96,canceled_before?3u:1u);
    }

    // Maintenance and LV suspend independently. Ending maintenance while LV
    // still owns the camera does not prepare; closing LV during maintenance
    // likewise waits for its exact token release and actual camera/storage
    // readiness, rather than reviving an old rejected admission.
    for(unsigned lv_first=0;lv_first<2;++lv_first){
        reset();iq4_standby_set_mode_96(1);lv_select(true);lv_interface();assert(mode==2);
        const uint32_t token=iq4_standby_maintenance_begin_100();assert(token);
        lv_interface(true);assert(!remote_starts&&!transaction);
        if(lv_first){lv_select(false);lv_interface(true);assert(!remote_starts);iq4_standby_maintenance_end_100(token);}
        else{iq4_standby_maintenance_end_100(token);lv_interface(true);assert(mode==2&&!remote_starts);lv_select(false);}
        write<unsigned char>(db+0xd8+0xc0,0);lv_interface(true);assert(!remote_starts);
        write<unsigned char>(db+0xd8+0xc0,1);lv_interface(true);
        assert(mode==1&&transaction==1&&remote_starts==1);
    }

    // Real, unrelated configuration and capture failures are not LV intent.
    // The next LV close must not suppress their stop reason or auto-re-enable.
    reset();enable_and_request();write<unsigned char>(settings+0x670+0xc0,1);
    lv_interface();assert(!mode&&transaction==1);assert_stop(IQ4_STANDBY_STOP_ENVIRONMENT96,1,IQ4_STANDBY_FIELD_ES96,IQ4_STANDBY_REJECT_ES96);
    write<unsigned char>(settings+0x670+0xc0,0);lv_select(true);lv_interface();
    current_thread=cm;iq4_standby_capture_plan_96((void*)cm);completed_idle();lv_select(false);lv_interface(true);
    assert(!mode&&!transaction&&remote_starts==1);
    reset();iq4_standby_set_mode_96(1);lv_select(true);lv_interface();
    write<uintptr_t>(lv,0);lv_interface(true);
    assert(!mode&&!lv_generation&&!remote_starts);
    write<uintptr_t>(lv,0xbd5758);lv_select(false);lv_interface(true);
    assert(!mode&&!remote_starts);
    puts("PASS LV suspension: retained user choice, exact native Done drain, one resumed request, receipt failures and explicit/safety stops");
}
static void capture_performance_lifetime(){
    // Ordinary ready/timer notifications that do not enter a real plan must
    // not reset DVFS idle dwell. Original native dispatch still runs.
    reset();for(unsigned i=0;i<100;++i)iq4_standby_cm_event_96((void*)cm,(void*)0x20001000,0x79cb08);
    assert(idle_cm_events==100&&!performance_entered&&!performance_left);
    // Original and extension-owned captures share the same complete scope.
    // This fixture delegates native processing; it checks that no RAW class,
    // independent Black Ref, FA or Dual setting bypasses the performance hold.
    for(unsigned owned=0;owned<2;++owned)for(unsigned kind=0;kind<5;++kind){
        reset();if(owned)enable_and_request();
        if(kind==1)write<uint32_t>(cm+0x26fc,4);
        if(kind==2)write<uint32_t>(cm+0x26fc,5);
        if(kind==3)write<uint32_t>(settings+0x3798,1);
        if(kind==4)write<uint32_t>(settings+0xf08,3);
        iq4_standby_capture_plan_96((void*)cm);
        assert(plan_calls==1&&performance_entered==1&&performance_left==1&&!performance_active);
    }
    for(unsigned owned=0;owned<2;++owned)for(unsigned body=0;body<2;++body){
        reset();if(owned)enable_and_request();
        run_capture=body;throw_body=body;throw_plan=!body;bool caught=false;
        try{iq4_standby_capture_plan_96((void*)cm);}catch(const std::runtime_error&){caught=true;}
        assert(caught&&plan_calls==1&&performance_entered==1&&performance_left==1&&!performance_active);
    }
    reset();puts("PASS capture performance lifetime: idle CM notifications do not boost; Original/owned RAW, Black Ref, FA/Dual delegation and plan/body exceptions balance scope");
}
static void maintenance_overlap157(){
    for(unsigned trial: {0u,1u,2u,3u,4u,5u}){
        reset();
        unsigned token=0;
        if(trial==4||trial==5){
            iq4_standby_set_mode_96(1);
            pause_during_request157=true;
            lv_interface(true);
            token=last_maintenance_token;
            assert(token);
            lv_interface(true);
            assert(iq4_standby_maintenance_ready_100(token)&&!maintenance_generation);
            assert(!transaction&&!remote_starts);
            iq4_standby_maintenance_end_100(token);
            token=0;
            if(trial==5){iq4_standby_set_mode_96(0);iq4_standby_set_mode_96(1);}
            lv_interface(true);assert(remote_starts==1&&transaction==1);
            write<unsigned char>(iface+0x390,1);write<unsigned char>(cm+0x7e8+0xc0,0);
            write<unsigned char>(lv+0xe0+0xc0,0);
        }else enable_and_request();
        current_thread=cm;
        run_capture=true;queue_photo=trial==3;
        const bool sync=trial==2||trial==3;
        snapshot_replies={{100,virtual_observer,false},{100,sync?flush_observer:0,false,false,0,false,true}};
        iq4_standby_capture_plan_96((void*)cm);
        assert(transaction==3&&body_waited==sync&&body_canceled==!sync);
        completed_idle();current_thread=iface;
        queue_replies={{~0u,word(iface+0x728),false}};queue_index=0;
        assert(iq4_standby_interface_wait_96((void*)iface,0)==(void*)word(iface+0x728));
        assert(mode==2&&done_epoch==requested_epoch);
        lv_select(false);write<unsigned char>(cm+0xb48+0xc0,0);
        if(trial>=1&&trial<=3){token=iq4_standby_maintenance_begin_100();assert(token);}
        lv_interface(true);
        if(token){
            assert(iq4_standby_maintenance_ready_100(token));
            iq4_standby_maintenance_end_100(token);
            lv_interface(true);
        }
        assert(!maintenance_generation);
        if(trial==2)assert(!mode&&remote_starts==1&&diagnostics().stop_reason==IQ4_STANDBY_STOP_RECEIPT96);
        else assert(mode==1&&remote_starts==2&&!diagnostics().stop_reason);
    }
    reset();
    puts("PASS standby LV pause, maintenance and pre-publication interruption preserve only exact cancellation");
}
int main(){
    maintenance_overlap157();
    capture_performance_lifetime();
    live_view_suspend_resume();
    display_body_ownership();
    card_maintenance_pause();
    original_cleanup_isolation();
    assert(iq4_standby_diagnostics_96(nullptr)==0);rejection_diagnostics();cold_capture_settings();ordinary_sensor_modes();ordinary_stage_six();ready_rejection_recovery();last_stop_diagnostics();
    reset();good_pins=false;iq4_standby_set_mode_96(1);assert(mode==0);
    queue_replies={{700,0x12345678,false}};assert(iq4_standby_interface_wait_96((void*)iface,700)==(void*)0x12345678);
    reset();iq4_standby_set_mode_96(2);assert(mode==0);iq4_standby_set_mode_96(1);unsigned generation=epoch;
    iq4_standby_set_mode_96(1);assert(epoch==generation);iq4_standby_set_mode_96(0);assert(mode==0&&epoch!=generation);
    reset();snapshot_replies={{2000,flush_observer,false}};
    assert(iq4_standby_snapshot_wait_96((void*)cm,2000,(void*)flush_observer,(void*)(cm+0xb48),1,(void*)(cm+0x2278),1)==(void*)flush_observer);
    assert(snapshot_index==1&&!body_waited); // Unowned external branch unchanged.
    assert(diagnostics().flush_count==0);
    iq4_standby_arm_96((void*)word(cm+0x20a8),0,1000,0,1);
    assert(arm_calls==1&&trace_arms==1&&!trace_owned_arms&&!diagnostics().arm_count);
    body_result=1;assert(iq4_standby_capture_body_96((void*)cm,8)==1&&body_calls==1&&body_cm==0);
    iq4_standby_capture_plan_96((void*)cm);assert(plan_calls==1&&transaction==0);
    for(unsigned failure=0;failure<5;++failure){
        reset();iq4_standby_set_mode_96(1);
        if(failure==0)write<unsigned char>(settings+0x670+0xc0,1); // Electronic shutter.
        if(failure==1)write<uint32_t>(settings+0x28c0,1001); // Native delayed capture.
        if(failure==2)write<unsigned char>(db+0xa30+0xc0,1); // Native capture blocked.
        if(failure==3)write<unsigned char>(dual+0xe0+0xc0,1);
        if(failure==4)camera_type=1;
        queue_replies={{500,0,false},{500,0x12345678,false}};
        assert(iq4_standby_interface_wait_96((void*)iface,0)==(void*)0x12345678);
        assert(remote_starts==0&&transaction==0);
    }
    reset();ordinary_frame();done_event();assert(done_epoch==requested_epoch&&queued_epoch==requested_epoch);
    auto d=diagnostics();
    assert(d.mode==1&&d.phase==3&&d.epoch==epoch&&d.request_count==1&&d.arm_count==1&&d.flush_count==1&&d.raw_queued_count==1&&d.done_count==1);
    assert(d.timing_valid==31&&d.request_ns==100&&d.arm_ns==200&&d.flush_ns==300&&d.request_to_arm_ns==100&&d.arm_to_flush_ns==100);
    assert(trace_arms==1&&trace_owned_arms==1);
    queue_replies={{1,0x20001000,false},{1,0,false},{500,0x20002000,false}};queue_index=0;
    assert(iq4_standby_interface_wait_96((void*)iface,0)==(void*)0x20001000&&remote_starts==1);
    assert(iq4_standby_interface_wait_96((void*)iface,0)==(void*)0x20002000&&remote_starts==2&&transaction==1);
    d=diagnostics();assert(d.request_count==2&&d.arm_count==1&&d.timing_valid==1&&d.request_ns==400&&!d.arm_ns&&!d.flush_ns);
    assert(!d.request_to_arm_ns&&!d.arm_to_flush_ns);
    for(unsigned missing=0;missing<2;++missing){
        reset();ordinary_frame(missing!=0);if(missing==0)done_event();
        queue_replies={{1,0,false},{500,0x30001000,false}};queue_index=0;
        assert(iq4_standby_interface_wait_96((void*)iface,0)==(void*)0x30001000);
        assert(mode==0&&transaction==0&&remote_starts==1);
    }
    reset();ordinary_frame();done_event();iq4_standby_set_mode_96(0);
    queue_replies={{1,0,false},{500,0x30002000,false}};queue_index=0;
    assert(iq4_standby_interface_wait_96((void*)iface,0)==(void*)0x30002000&&remote_starts==1&&mode==0);
    for(unsigned at=0;at<2;++at){
        reset();enable_and_request();run_capture=true;body_result=0;
        snapshot_replies=at==0?std::vector<Response>{{100,0,true}}:
            std::vector<Response>{{100,virtual_observer,false},{100,0,true}};
        iq4_standby_capture_plan_96((void*)cm);
        assert(mode==0&&body_canceled&&boolean(cm+0xb48)==1&&transaction==3&&body_cm==0);
        assert(arm_calls==at);
        assert(trace_arms==at&&trace_owned_arms==at);
        d=diagnostics();assert(d.request_count==1&&d.arm_count==at&&!d.flush_count&&!d.raw_queued_count&&!d.done_count);
        assert_stop(IQ4_STANDBY_STOP_BODY_CANCELED96,2,51,0);
    }
    reset();enable_and_request();run_capture=true;
    /* Switch Original just after native arm; an already queued physical
     * sync is consumed once, with 1ms, and native exposure can finish. */
    off_after_arm=true;snapshot_replies={{100,virtual_observer,false},{1,flush_observer,false}};
    iq4_standby_capture_plan_96((void*)cm);
    assert(mode==0&&snapshot_index==2&&arm_calls==1&&body_waited==1&&!body_canceled&&body_cm==0);
    d=diagnostics();assert(d.arm_count==1&&d.flush_count==1&&d.timing_valid==31);
    reset();enable_and_request();write<uint32_t>(cm+0x2718,8);
    iq4_standby_capture_plan_96((void*)cm);
    assert(mode==0&&plan_calls==1&&transaction==3&&boolean(cm+0xb48)==1);
    reset();enable_and_request();throw_plan=true;bool threw=false;
    try{iq4_standby_capture_plan_96((void*)cm);}catch(const std::runtime_error&){threw=true;}
    assert(threw&&mode==0&&transaction==3);
    /* Off cannot be immediately replaced by a new generation while the old
     * native request/body is still draining. After completion the interface
     * retires it even amid periodic notifications, then On becomes available. */
    reset();enable_and_request();iq4_standby_set_mode_96(0);
    generation=epoch;iq4_standby_set_mode_96(1);
    assert(mode==0&&epoch==generation&&transaction==1);
    iq4_standby_capture_plan_96((void*)cm);
    assert(mode==0&&transaction==3);
    completed_idle();generation=epoch;iq4_standby_set_mode_96(1);
    assert(mode==0&&epoch==generation);
    periodic_queue=true;
    assert(iq4_standby_interface_wait_96((void*)iface,0)==(void*)0x50001000);
    assert(transaction==0&&mode==0&&remote_starts==1&&queue_clock==100);
    iq4_standby_set_mode_96(1);assert(mode==1);
    for(unsigned at=0;at<2;++at){
        reset();enable_and_request();run_capture=true;
        snapshot_replies=at==0?std::vector<Response>{{100,0,true,true}}:
            std::vector<Response>{{100,virtual_observer,false},{100,0,true,true}};
        iq4_standby_capture_plan_96((void*)cm);
        assert(mode==0&&transaction==3&&body_cm==0&&body_canceled);
        completed_idle();queue_replies={{1,0,false},{500,0x30002500,false}};queue_index=0;
        assert(iq4_standby_interface_wait_96((void*)iface,0)==(void*)0x30002500);
        assert(transaction==0&&remote_starts==1);
        iq4_standby_set_mode_96(1);assert(mode==1);
    }
    /* Native LV stop leaves the resume-history byte set, despite all current
     * LV request/running DTOs being off. It must not prevent the first request
     * or revive that old LV at the owned Done boundary. */
    reset();write<unsigned char>(cm+0x8112,1);ordinary_frame();done_event();
    current_thread=iface;iq4_standby_resume_lv_96((void*)cm);
    assert(!resume_calls&&dispatch_state==0&&byte(cm+0x8112)==1);
    iq4_standby_set_mode_96(0);iq4_standby_resume_lv_96((void*)cm);
    assert(!resume_calls); // Off does not turn the same completed capture into LV.
    write<unsigned char>(lv+0x11c0+0xc0,1);iq4_standby_resume_lv_96((void*)cm);
    assert(resume_calls==1); // A real new LV request retains native handling.
    write<unsigned char>(lv+0x11c0+0xc0,0);transaction=0;
    iq4_standby_resume_lv_96((void*)cm);assert(resume_calls==2); // Unowned unchanged.
    transaction=3;current_thread=cm;iq4_standby_resume_lv_96((void*)cm);
    assert(resume_calls==3); // Interface pointer is never followed on CM thread.
    current_thread=iface;write<uintptr_t>(iface+0x670,0);
    iq4_standby_resume_lv_96((void*)cm);assert(resume_calls==4);

    /* The history flag is allowed; every real live/pending state still blocks
     * preparation. In particular removing history must not admit actual LV. */
    for(unsigned flag=0;flag<8;++flag){
        reset();write<unsigned char>(cm+0x8112,1);iq4_standby_set_mode_96(1);
        const uintptr_t states[]={lv+0x11c0+0xc0,lv+0x1520+0xc0,lv+0x15f8+0xc0,lv+0x16d0+0xc0,
                                  cm+0x488+0xc0,cm+0x560+0xc0,cm+0x710+0xc0,cm+0x8113};
        write<unsigned char>(states[flag],1);
        queue_replies={{500,0,false},{500,0x30003000,false}};
        assert(iq4_standby_interface_wait_96((void*)iface,0)==(void*)0x30003000);
        assert(mode==(flag<=4||flag==7?2u:1u)&&iq4_standby_mode_96()==1&&!transaction&&!remote_starts);
    }

    /* Periodic notifications never leave a 500ms gap, but do leave the queue
     * empty. The fixture advances time according to the requested wait and
     * delivers actual scheduled events, rather than predetermined NULLs. */
    reset();iq4_standby_set_mode_96(1);periodic_queue=true;
    assert(iq4_standby_interface_wait_96((void*)iface,0)==(void*)0x50001000);
    assert(remote_starts==1&&transaction==1&&producer_events==1&&queue_clock==100);
    assert(iq4_standby_interface_wait_96((void*)iface,0)==(void*)0x50001000);
    assert(remote_starts==1&&producer_events==2&&queue_clock==200);

    // Queued observers must still be dispatched before the short empty probe.
    reset();iq4_standby_set_mode_96(1);
    queue_replies={{1,0x40001000,false},{1,0x40002000,false},{1,0,false},{500,0x40003000,false}};
    assert(iq4_standby_interface_wait_96((void*)iface,0)==(void*)0x40001000&&!remote_starts);
    assert(iq4_standby_interface_wait_96((void*)iface,0)==(void*)0x40002000&&!remote_starts);
    assert(iq4_standby_interface_wait_96((void*)iface,0)==(void*)0x40003000&&remote_starts==1);
    // Requested phase stays on the slower wait; no duplicate arm or hot loop.
    queue_replies={{500,0,false},{500,0x40004000,false}};queue_index=0;
    assert(iq4_standby_interface_wait_96((void*)iface,0)==(void*)0x40004000&&remote_starts==1);
    reset();iq4_standby_set_mode_96(1);
    queue_replies={{1,0,true},{500,0x40005000,false}};
    assert(iq4_standby_interface_wait_96((void*)iface,0)==(void*)0x40005000);
    assert(!mode&&!transaction&&!remote_starts); // Recheck mode after empty probe.

    // More than the original 10 seconds of modeled external waiting: every
    // wait is still cancellable and only the real sync permits completion.
    reset();enable_and_request();run_capture=true;queue_photo=true;
    snapshot_replies.push_back({100,virtual_observer,false});
    for(unsigned n=0;n<150;++n)snapshot_replies.push_back({100,0,false});
    snapshot_replies.push_back({100,flush_observer,false});
    iq4_standby_capture_plan_96((void*)cm);
    assert(snapshot_index==152&&mode==1&&body_waited&&!body_canceled&&arm_calls==1);
    d=diagnostics();assert(d.flush_count==1&&d.arm_count==1); // Timeouts never manufacture receipt counts.

    // The copy is coherent while independent native owners update counters.
    // No native getter/clock or firmware writes are issued by the snapshot API.
    reset();requested_cm=cm;transaction=2;const unsigned writes_before=bool_writes;
    std::atomic<bool> started{false},finished{false};
    std::thread producer([&]{started=true;for(unsigned n=0;n<10000;++n)iq4_standby_raw_queued_96(cm,n);finished=true;});
    while(!started.load()){} uint64_t previous=0;
    do{if(iq4_standby_diagnostics_96(&d)){assert(d.raw_queued_count>=previous&&d.raw_queued_count<=10000);previous=d.raw_queued_count;}}while(!finished.load());
    producer.join();d=diagnostics();assert(d.raw_queued_count+d.reserved==10000&&bool_writes==writes_before);
    const uint64_t observed=d.raw_queued_count;
    iq4_standby_raw_queued_96(cm+8,1);assert(diagnostics().raw_queued_count==observed);
    // Missing or nonmonotonic clock readings cannot produce a duration.
    reset();diagnostic_request();diagnostic_clock=UINT64_MAX-99;diagnostic_arm();
    d=diagnostics();assert(d.timing_valid==1&&!d.arm_ns&&!d.request_to_arm_ns);
    diagnostic_clock=0;diagnostic_arm();diagnostic_clock=UINT64_MAX-49;diagnostic_flush();
    d=diagnostics();assert((d.timing_valid&4u)&&!(d.timing_valid&16u)&&!d.arm_to_flush_ns);
    // Contention never spins, fabricates a counter, or combines a missed new
    // request/arm with timestamps from the preceding successful transaction.
    for(unsigned lost=0;lost<5;++lost){
        reset();diagnostic_request();diagnostic_arm();diagnostic_flush();
        d=diagnostics();assert(d.timing_valid==31);
        put(&diagnostic_lock,1u);
        const auto untouched=d;assert(iq4_standby_diagnostics_96(&d)==0&&!memcmp(&d,&untouched,sizeof d));
        if(lost==0)diagnostic_request();
        if(lost==1)diagnostic_arm();
        if(lost==2)diagnostic_flush();
        if(lost==3)diagnostic_count(&diagnostic.raw_queued_count);
        if(lost==4)diagnostic_count(&diagnostic.done_count);
        put(&diagnostic_lock,0u);
        d=diagnostics();assert(d.reserved==1&&!d.timing_valid&&!d.request_ns&&!d.arm_ns&&!d.flush_ns);
        diagnostic_arm();diagnostic_flush();d=diagnostics();
        assert(!d.timing_valid&&!d.request_to_arm_ns&&!d.arm_to_flush_ns);
        diagnostic_request();diagnostic_arm();diagnostic_flush();d=diagnostics();
        assert(d.reserved==1&&d.timing_valid==31&&d.request_to_arm_ns==100&&d.arm_to_flush_ns==100);
    }
    reset();diagnostic_request();diagnostic_arm();diagnostic_flush();
    put(&diagnostic_lock,1u);write<unsigned char>(settings+0x670+0xc0,1);
    assert(!environment(iface));put(&diagnostic_lock,0u);d=diagnostics();
    assert(d.reserved==1&&d.reject_reason==IQ4_STANDBY_REJECT_INVALID96&&d.reject_field==IQ4_STANDBY_FIELD_NONE96&&d.timing_valid==31);
    assert(!environment(iface));d=diagnostics();assert(d.reject_reason==IQ4_STANDBY_REJECT_ES96);
    reset();puts("standby native delegation, LV history, short queue probes, prolonged waits, receipts, rearm and cancellation pass");
}
