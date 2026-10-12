/* Native service protocol fixture: memory and OS waits are host-owned. */
#define IQ4_STANDBY_HOST96
#include "runtime.cpp"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <vector>
#include <stdexcept>

struct Memory {uintptr_t p;size_t n;};
static std::vector<Memory> memory;
struct Response {unsigned timeout;uintptr_t result;bool off;bool reenable=false;};
static std::vector<Response> queue_replies,snapshot_replies;
static size_t queue_index,snapshot_index;
static uintptr_t iface,cm,settings,production,lv,db,tool,sequence,dual,flush_observer,virtual_observer;
static uintptr_t current_thread;
static unsigned camera_type,remote_starts,plan_calls,body_calls,body_result,arm_calls,bool_writes,resume_calls;
static bool good_pins,run_capture,queue_photo,throw_plan,off_after_arm;
static bool periodic_queue;
static unsigned queue_clock,producer_next,producer_events;
static uintptr_t make(size_t n) {void *p=calloc(1,n);assert(p);memory.push_back({(uintptr_t)p,n});return (uintptr_t)p;}
template<class T>static void write(uintptr_t p,T value){memcpy((void*)p,&value,sizeof value);}
static void bool_object(uintptr_t p,bool value){write<uintptr_t>(p,0x9f18e0);write<unsigned char>(p+0xc0,value);}
extern "C" int iq4_native_self_read_01(void*,uintptr_t p,void *out,size_t n) {
    for(const auto &b:memory)if(p>=b.p&&p+n>=p&&p+n<=b.p+b.n){memcpy(out,(void*)p,n);return 1;}
    return 0;
}
extern "C" int standby96_host_pins(){return good_pins;}
static uintptr_t reply(std::vector<Response>& replies,size_t& index,unsigned timeout){
    assert(index<replies.size());const Response r=replies[index++];assert(r.timeout==timeout);
    if(r.off)iq4_standby_set_mode_96(0);
    if(r.reenable){iq4_standby_set_mode_96(1);assert(mode==0);}
    return r.result;
}
extern "C" uintptr_t standby96_host_call(uintptr_t f,uintptr_t a,uintptr_t b,uintptr_t c,uintptr_t d,uintptr_t e) {
    switch(f){
    case 0x41497c:assert(word(a)==0x9f18e0);return byte(a+0xc0);
    case 0x4149b0:assert(word(a)==0x9f18e0&&b<=1);++bool_writes;write<unsigned char>(a+0xc0,b);if(a==lv+0xe0&&b)++remote_starts;return 0;
    case 0x495448:assert(a==settings+0x748);return camera_type;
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
        assert(a==cm);++plan_calls;if(throw_plan)throw std::runtime_error("native plan");
        if(run_capture){
            const unsigned result=iq4_standby_capture_body_96((void*)cm,1);assert(result==body_result);
            if(queue_photo)iq4_standby_raw_queued_96(cm,42);
        }
        return 0;
    case 0x799b78:
        assert(a==cm);++body_calls;
        if(run_capture){
            assert(b==1);
            void *ready=iq4_standby_snapshot_wait_96((void*)cm,0,(void*)virtual_observer,(void*)(cm+0xb48),1,(void*)(cm+0x2278),0);
            if(ready){
                assert(ready==(void*)virtual_observer);
                iq4_standby_arm_96((void*)word(cm+0x20a8),0,1000,0,1);
                iq4_standby_snapshot_wait_96((void*)cm,2000,(void*)flush_observer,(void*)(cm+0xb48),1,(void*)(cm+0x2278),1);
            }
        }
        return body_result;
    default:assert(!"unexpected native function");return 0;
    }
}
static void reset(){
    for(const auto &m:memory)free((void*)m.p);memory.clear();queue_replies.clear();snapshot_replies.clear();
    queue_index=snapshot_index=0;mode=halt=dispatch_state=touched=transaction=0;epoch=1;
    requested_cm=requested_interface=body_cm=0;requested_epoch=queued_epoch=done_epoch=body_epoch=body_waited=body_canceled=0;
    checked=power_request=power_deferred=signal_deferred=0;
    camera_type=3;remote_starts=plan_calls=body_calls=body_result=arm_calls=bool_writes=resume_calls=0;
    good_pins=true;run_capture=queue_photo=throw_plan=off_after_arm=false;
    periodic_queue=false;queue_clock=producer_events=0;producer_next=100;
    iface=make(0x900);cm=make(0x8200);settings=make(0x3900);production=make(0x1600);
    current_thread=cm;
    lv=make(0x1900);db=make(0xc00);tool=make(0xd0);sequence=make(0xf00);dual=make(0x200);
    flush_observer=make(0x40);virtual_observer=make(0x40);
    write<uintptr_t>(iface,0xdc2400);write<uintptr_t>(cm,0xd73008);write<uintptr_t>(lv,0xbd5758);
    write<uintptr_t>(iface+0x670,cm);write<uintptr_t>(iface+0x608,settings);write<uintptr_t>(iface+0x600,production);
    write<uintptr_t>(iface+0x618,lv);write<uintptr_t>(iface+0x648,sequence);write<uintptr_t>(iface+0x398,settings+0x748);
    write<uintptr_t>(iface+0x3a8,db);write<uintptr_t>(iface+0x388,tool);write<uintptr_t>(iface+0x3e0,dual+0xe0);
    write<uintptr_t>(iface+0x728,make(0x40));write<uintptr_t>(iface+0x790,make(0x40));
    write<uintptr_t>(cm+0x80f0,settings);write<uintptr_t>(cm+0x80f8,production);write<uintptr_t>(cm+0x20a8,make(0x100));
    for(uintptr_t p:{settings+0x670,production+0xe0,tool,lv+0x11c0,lv+0x1520,lv+0x15f8,lv+0x16d0,
                    cm+0x488,cm+0x560,cm+0x710,cm+0x8c0,cm+0xb48,cm+0xa70,db+0xa30,db,lv+0xe0,dual+0xe0,dual+8})bool_object(p,false);
    bool_object(cm+0x7e8,true);write<uint32_t>(settings+0x28c0,0);
    write<uint32_t>(cm+0x2718,1);write<uint32_t>(cm+0x271c,9);write<unsigned char>(cm+0x270c,1);
    write<uintptr_t>(flush_observer,0xc23c90);write<uintptr_t>(flush_observer+8,cm+0x12c8);write<uintptr_t>(flush_observer+0x30,cm);
    write<uintptr_t>(virtual_observer,0xc23c90);write<uintptr_t>(virtual_observer+8,cm+0x1b10);write<uintptr_t>(virtual_observer+0x30,cm);
    assert(environment(iface)&&idle(iface)&&ordinary_plan(cm));
}
static void enable_and_request(){
    iq4_standby_set_mode_96(1);assert(iq4_standby_mode_96()==1);
    const uintptr_t event=0x10001234;
    queue_replies={{1,0,false},{500,event,false}};queue_index=0;
    assert(iq4_standby_interface_wait_96((void*)iface,0)==(void*)event);
    assert(transaction==1&&remote_starts==1&&requested_cm==cm);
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
    assert(body_waited==1&&!body_canceled); // Native result1 must preserve Black Ref.
    completed_idle();
}
int main(){
    reset();good_pins=false;iq4_standby_set_mode_96(1);assert(mode==0);
    queue_replies={{700,0x12345678,false}};assert(iq4_standby_interface_wait_96((void*)iface,700)==(void*)0x12345678);
    reset();iq4_standby_set_mode_96(2);assert(mode==0);iq4_standby_set_mode_96(1);unsigned generation=epoch;
    iq4_standby_set_mode_96(1);assert(epoch==generation);iq4_standby_set_mode_96(0);assert(mode==0&&epoch!=generation);
    reset();snapshot_replies={{2000,flush_observer,false}};
    assert(iq4_standby_snapshot_wait_96((void*)cm,2000,(void*)flush_observer,(void*)(cm+0xb48),1,(void*)(cm+0x2278),1)==(void*)flush_observer);
    assert(snapshot_index==1&&!body_waited); // Unowned external branch unchanged.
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
    queue_replies={{1,0x20001000,false},{1,0,false},{500,0x20002000,false}};queue_index=0;
    assert(iq4_standby_interface_wait_96((void*)iface,0)==(void*)0x20001000&&remote_starts==1);
    assert(iq4_standby_interface_wait_96((void*)iface,0)==(void*)0x20002000&&remote_starts==2&&transaction==1);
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
    }
    reset();enable_and_request();run_capture=true;
    /* Switch Original just after native arm; an already queued physical
     * sync is consumed once, with 1ms, and native exposure can finish. */
    off_after_arm=true;snapshot_replies={{100,virtual_observer,false},{1,flush_observer,false}};
    iq4_standby_capture_plan_96((void*)cm);
    assert(mode==0&&snapshot_index==2&&arm_calls==1&&body_waited==1&&!body_canceled&&body_cm==0);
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
        assert(mode==1&&!transaction&&!remote_starts);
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
    reset();puts("standby native delegation, LV history, short queue probes, prolonged waits, receipts, rearm and cancellation pass");
}
