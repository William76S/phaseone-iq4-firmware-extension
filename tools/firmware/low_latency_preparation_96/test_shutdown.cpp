/* Host shutdown protocol fixture: no firmware/device address is executed.
 * Native manager waits and accepted shutdown are explicit service doubles;
 * CM and interface Done callbacks run on real separate threads. */
#define IQ4_STANDBY_HOST96
#include "runtime.cpp"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <condition_variable>
#include <mutex>
#include <stdexcept>
#include <thread>
#include <vector>
#include <atomic>

/* This fixture does not enter capture plans; their performance-scope lifetime
 * is exercised by test_runtime.cpp. Keep the shutdown native ports isolated. */
extern "C" void iq4_dvfs_enter_117(){}
extern "C" void iq4_dvfs_leave_117(){}

namespace {
struct Block {uintptr_t address;size_t size;};
static std::vector<Block> blocks;
static void *manager,*signal_dto,*signal_vtable;
static constexpr uintptr_t setter_address=0x12340000;
static constexpr uintptr_t other_callback=0x12340100;
static uintptr_t failed_read,manager_event;
static unsigned wait_timeout,wait_calls,power_calls,hardware_calls,ack_calls,other_calls;
static unsigned resume_calls;
static unsigned last_request,last_ack;
static bool check_ack_order,power_returned,throw_callback;
static std::mutex callback_mutex;
static std::condition_variable callback_condition;
static bool callback_entered,callback_release;
static bool resume_entered,resume_release,throw_resume;

static void *allocate(size_t n){
    void *p=calloc(1,n);assert(p);blocks.push_back({(uintptr_t)p,n});return p;
}
static void memory(void *p,size_t offset,uintptr_t value){memcpy((char*)p+offset,&value,8);}
static void reset(){
    for(const auto &b:blocks)free((void*)b.address);
    blocks.clear();
    mode=halt=dispatch_state=touched=transaction=power_request=power_deferred=signal_deferred=0;
    epoch=1;requested_cm=requested_interface=body_cm=0;
    stop_record=scope_failure=0;diagnostic_lock=0;diagnostic={};
    diagnostic_dropped=diagnostic_lifecycle_loss=diagnostic_rejection_loss=0;
    diagnostic_timing_generation=diagnostic_rejection_generation=0;
    failed_read=manager_event=0;
    wait_timeout=wait_calls=power_calls=hardware_calls=ack_calls=other_calls=last_request=last_ack=resume_calls=0;
    check_ack_order=power_returned=throw_callback=callback_entered=callback_release=false;
    resume_entered=resume_release=throw_resume=false;
    manager=allocate(0x3ad00);signal_dto=allocate(0x100);signal_vtable=allocate(0x100);
    memory(manager,0,0xc07738);memory(manager,0x3ac28,(uintptr_t)signal_dto);
    memory(signal_dto,0,(uintptr_t)signal_vtable);memory(signal_vtable,0x48,setter_address);
}
static std::thread active_callback(bool *threw=nullptr){
    std::thread worker([threw]{
        try{iq4_standby_cm_event_96((void*)0x20000000,(void*)0x20001000,0x79cb08);}
        catch(const std::runtime_error&){assert(threw);*threw=true;}
    });
    std::unique_lock<std::mutex> lock(callback_mutex);
    callback_condition.wait(lock,[]{return callback_entered;});
    return worker;
}
static void finish_callback(std::thread &worker){
    {std::lock_guard<std::mutex> lock(callback_mutex);callback_release=true;}
    callback_condition.notify_all();worker.join();
}
static std::thread active_resume(bool *threw=nullptr){
    std::thread worker([threw]{
        try{iq4_standby_resume_lv_96((void*)0x20000000);}
        catch(const std::runtime_error&){assert(threw);*threw=true;}
    });
    std::unique_lock<std::mutex> lock(callback_mutex);
    callback_condition.wait(lock,[]{return resume_entered;});
    return worker;
}
static void finish_resume(std::thread &worker){
    {std::lock_guard<std::mutex> lock(callback_mutex);resume_release=true;}
    callback_condition.notify_all();worker.join();
}
static void accepted_defer(unsigned request,unsigned active_bits=1){
    assert(iq4_standby_power_request_96(request)==request);
    assert(iq4_standby_power_gate_96()==0);
    assert(get(&dispatch_state)==(active_bits|2u)&&get(&power_deferred)==1);
}
static void assert_stop(unsigned reason,unsigned detail=0){
    iq4_standby_diagnostics96 d{};assert(iq4_standby_diagnostics_96(&d)==1);
    assert(d.version==2&&d.size==sizeof d);
    assert(d.stop_reason==reason&&d.stop_detail==detail&&!d.stop_phase&&!d.stop_field);
}
}

static std::atomic<bool> park_first_enable{false},ui_in_pins{false},ui_resume{false};
extern "C" int standby96_host_pins(){
    if (park_first_enable.exchange(false)) {
        ui_in_pins=true;
        while(!ui_resume.load())std::this_thread::yield();
    }
    return 1;
}
extern "C" uint64_t iq4_standby_trace_clock_99(void){return 100;}
extern "C" void iq4_standby_trace_arm_99(unsigned){assert(!"shutdown must not arm");}
extern "C" int iq4_native_self_read_01(void *,uintptr_t p,void *out,size_t n){
    if(p==failed_read)return 0;
    for(const auto &b:blocks)if(p>=b.address&&p+n>=p&&p+n<=b.address+b.size){
        memcpy(out,(void*)p,n);return 1;
    }
    return 0;
}
extern "C" uintptr_t standby96_host_call(uintptr_t f,uintptr_t a,uintptr_t b,uintptr_t,uintptr_t,uintptr_t){
    switch(f){
    case 0x79cb08:{
        std::unique_lock<std::mutex> lock(callback_mutex);
        callback_entered=true;callback_condition.notify_all();
        callback_condition.wait(lock,[]{return callback_release;});
        if(throw_callback)throw std::runtime_error("native callback unwind");
        return 0;
    }
    case 0x79d830:{
        assert(a==0x20000000);
        std::unique_lock<std::mutex> lock(callback_mutex);
        ++resume_calls;resume_entered=true;callback_condition.notify_all();
        callback_condition.wait(lock,[]{return resume_release;});
        if(throw_resume)throw std::runtime_error("native interface resume unwind");
        return 0;
    }
    case 0x71384c:{
        assert(a==(uintptr_t)manager);++wait_calls;wait_timeout=(unsigned)b;
        const uintptr_t result=manager_event;manager_event=0;return result;
    }
    case 0x6b5028:
        assert(a==(uintptr_t)manager);++power_calls;power_returned=false;
        last_request=iq4_standby_power_request_96((unsigned)b);
        /* Native unsaved/override checks precede the tested accepted gate.
         * This fixture models a retry whose native checks accept shutdown. */
        if(iq4_standby_power_gate_96())++hardware_calls;
        power_returned=true;return 0;
    case setter_address:
        assert(a==(uintptr_t)signal_dto);
        if(check_ack_order)assert(power_returned&&get(&dispatch_state)==2&&!get(&power_deferred));
        ++ack_calls;last_ack=(unsigned)b;return 0;
    case other_callback:++other_calls;return 0;
    default:assert(!"unexpected native target");return 0;
    }
}

int main(){
    // Pause selection inside the startup check while power-off competes.
    for(unsigned trial=0;trial<6;++trial){
        reset();
        if(trial==3){iq4_standby_set_mode_96(1);iq4_standby_set_mode_96(0);}
        unsigned accepted=0;
        if(trial==1){
            assert(iq4_standby_power_request_96(1)==1);
            accepted=iq4_standby_power_gate_96();
        }
        ui_in_pins=false;ui_resume=false;park_first_enable=trial>=2;
        std::thread selector([]{iq4_standby_set_mode_96(1);});
        if(trial>=2){
            while(!ui_in_pins.load())std::this_thread::yield();
            if(trial==4)iq4_standby_emergency_96();
            else{
                assert(iq4_standby_power_request_96(1)==1);
                if(trial!=5)accepted=iq4_standby_power_gate_96();
            }
            ui_resume=true;
        }
        selector.join();
        const unsigned expected=trial==0||trial==5;
        assert(iq4_standby_mode_96()==expected);
        iq4_standby_set_mode_96(1);
        assert(iq4_standby_mode_96()==expected);
        assert(get(&halt)==unsigned(trial==3||trial==4));
        assert(accepted==unsigned(trial==1||trial==2||trial==3));
    }
    /* Never-enabled Original preserves native request/timeout/ack behavior,
     * including accepted power while an ordinary callback is active. */
    reset();auto original_worker=active_callback();
    assert(get(&dispatch_state)==1);
    assert(iq4_standby_power_request_96(3)==3&&iq4_standby_power_gate_96()==1);
    assert(get(&dispatch_state)==1&&!get(&power_deferred)&&!get(&halt));
    assert_stop(IQ4_STANDBY_STOP_NONE96);
    assert(!iq4_standby_manager_wait_96(manager,4321)&&wait_timeout==4321&&!power_calls);
    iq4_standby_signal_ack_96(signal_dto,0,setter_address);assert(ack_calls==1&&last_ack==0);
    finish_callback(original_worker);assert(get(&dispatch_state)==0);

    reset();auto original_resume=active_resume();assert(get(&dispatch_state)==4);
    assert(iq4_standby_power_request_96(1)==1&&iq4_standby_power_gate_96()==1);
    assert(get(&dispatch_state)==4&&!get(&power_deferred)&&!get(&halt));
    finish_resume(original_resume);assert(get(&dispatch_state)==0&&resume_calls==1);

    /* A capture predating first enable remains visible to shutdown. Native
     * events continue to dispatch while cleanup is outstanding. */
    reset();auto active=active_callback();iq4_standby_set_mode_96(1);
    accepted_defer(3);check_ack_order=true;
    assert_stop(IQ4_STANDBY_STOP_POWER96,3);
    iq4_standby_signal_ack_96(signal_dto,0,setter_address);
    assert(get(&signal_deferred)&&!ack_calls&&!hardware_calls);
    manager_event=0x12345678;
    assert(iq4_standby_manager_wait_96(manager,0)==(void*)0x12345678&&wait_timeout==100);
    assert(!iq4_standby_manager_wait_96(manager,0)&&!power_calls&&!ack_calls);
    /* The native progress dialog's request 2 must not change signal request 3. */
    assert(iq4_standby_power_request_96(2)==3&&get(&power_request)==3);
    assert(iq4_standby_power_request_96(0)==0&&get(&power_request)==3);
    assert(iq4_standby_power_request_96(99)==99&&get(&power_request)==3);
    assert_stop(IQ4_STANDBY_STOP_POWER96,3);
    finish_callback(active);assert(get(&dispatch_state)==2);
    iq4_standby_cm_event_96((void*)0x20000000,nullptr,0x79cb08); // Closed: no re-entry.
    iq4_standby_cm_event_96(nullptr,nullptr,other_callback);assert(other_calls==1);
    assert(!iq4_standby_manager_wait_96(manager,0));
    assert(power_calls==1&&hardware_calls==1&&last_request==3&&ack_calls==1);
    assert(!get(&power_deferred)&&!get(&signal_deferred));
    assert_stop(IQ4_STANDBY_STOP_POWER96,3);
    assert(!iq4_standby_manager_wait_96(manager,71)&&wait_timeout==71&&power_calls==1);

    /* Failed checked reads cannot acknowledge signal exit or call NULL. Ack
     * keeps a finite retry after the real shutdown itself has returned. */
    reset();iq4_standby_set_mode_96(1);auto read_worker=active_callback();accepted_defer(3);
    iq4_standby_signal_ack_96(signal_dto,0,setter_address);check_ack_order=true;
    finish_callback(read_worker);failed_read=(uintptr_t)signal_vtable+0x48;
    assert(!iq4_standby_manager_wait_96(manager,0));
    assert(power_calls==1&&hardware_calls==1&&!get(&power_deferred)&&get(&signal_deferred)&&!ack_calls);
    failed_read=0;assert(!iq4_standby_manager_wait_96(manager,0)&&wait_timeout==100);
    assert(power_calls==1&&ack_calls==1&&!get(&signal_deferred));
    put(&signal_deferred,1u);iq4_standby_signal_ack_96(signal_dto,0,setter_address);
    assert(ack_calls==2&&!get(&signal_deferred));

    /* Cleanup exceptions retain closure but release ACTIVE. Thermal stop
     * never waits for that callback: native thermal continuation stays free. */
    reset();iq4_standby_set_mode_96(1);throw_callback=true;bool threw=false;
    auto exception_worker=active_callback(&threw);accepted_defer(1);
    const unsigned calls=wait_calls;
    iq4_standby_emergency_96();assert(get(&halt)&&!iq4_standby_mode_96()&&wait_calls==calls&&!power_calls);
    assert_stop(IQ4_STANDBY_STOP_POWER96,1); // Thermal cleanup cannot replace the first accepted request.
    finish_callback(exception_worker);assert(threw&&get(&dispatch_state)==2);
    assert(!iq4_standby_manager_wait_96(manager,0)&&power_calls==1&&last_request==1);
    iq4_standby_set_mode_96(1);assert(!iq4_standby_mode_96());
    assert_stop(IQ4_STANDBY_STOP_POWER96,1); // A refused re-enable retains the cause.

    reset();iq4_standby_set_mode_96(1);iq4_standby_emergency_96();
    assert_stop(IQ4_STANDBY_STOP_THERMAL96);
    iq4_standby_power_request_96(1);assert_stop(IQ4_STANDBY_STOP_THERMAL96);

    /* Interface work that began before enabling is tracked too. A closed
     * gate cannot start a second native resume; retry waits for its release. */
    reset();auto interface_worker=active_resume();iq4_standby_set_mode_96(1);
    accepted_defer(1,4);assert(!iq4_standby_manager_wait_96(manager,0)&&!power_calls);
    iq4_standby_resume_lv_96((void*)0x20000000);assert(resume_calls==1);
    finish_resume(interface_worker);assert(get(&dispatch_state)==2);
    assert(!iq4_standby_manager_wait_96(manager,0)&&power_calls==1&&hardware_calls==1);

    /* Both native owners may be active together, in either entry order.
     * Neither entry is dropped; closing waits for the last callback. */
    for(unsigned first=0;first<2;++first){
        reset();iq4_standby_set_mode_96(1);
        std::thread cm_worker,done_worker;
        if(first){cm_worker=active_callback();done_worker=active_resume();}
        else{done_worker=active_resume();cm_worker=active_callback();}
        assert(get(&dispatch_state)==5&&resume_calls==1);
        accepted_defer(3,5);
        iq4_standby_signal_ack_96(signal_dto,0,setter_address);check_ack_order=true;
        assert(!iq4_standby_manager_wait_96(manager,0)&&!power_calls&&!ack_calls);
        if(first){finish_resume(done_worker);assert(get(&dispatch_state)==3);}
        else{finish_callback(cm_worker);assert(get(&dispatch_state)==6);}
        assert(!iq4_standby_manager_wait_96(manager,0)&&!power_calls&&!ack_calls);
        if(first)finish_callback(cm_worker);else finish_resume(done_worker);
        assert(get(&dispatch_state)==2);
        assert(!iq4_standby_manager_wait_96(manager,0));
        assert(power_calls==1&&hardware_calls==1&&last_request==3&&ack_calls==1);
    }

    /* An exception releases only its own owner bit. CM cleanup still fences
     * shutdown when interface native resume unwinds concurrently. */
    reset();iq4_standby_set_mode_96(1);throw_resume=true;bool resume_threw=false;
    auto cm_during_throw=active_callback();auto throwing_resume=active_resume(&resume_threw);
    accepted_defer(2,5);finish_resume(throwing_resume);
    assert(resume_threw&&get(&dispatch_state)==3);
    assert(!iq4_standby_manager_wait_96(manager,0)&&!power_calls);
    finish_callback(cm_during_throw);assert(get(&dispatch_state)==2);
    assert(!iq4_standby_manager_wait_96(manager,0)&&power_calls==1&&last_request==2);

    reset();iq4_standby_set_mode_96(1);throw_resume=true;resume_threw=false;
    auto only_throwing_resume=active_resume(&resume_threw);accepted_defer(1,4);
    finish_resume(only_throwing_resume);assert(resume_threw&&get(&dispatch_state)==2);
    assert(!iq4_standby_manager_wait_96(manager,0)&&power_calls==1&&hardware_calls==1);

    // UI polling during real overlapping CM/interface callbacks and close
    // does not join either native owner or affect shutdown admission.
    reset();iq4_standby_set_mode_96(1);
    auto observed_cm=active_callback();auto observed_interface=active_resume();
    std::atomic<bool> finish_polling{false};std::atomic<unsigned> snapshots{0};
    std::thread poller([&]{
        while(!finish_polling.load()){
            iq4_standby_diagnostics96 d{};assert(iq4_standby_diagnostics_96(&d)==1);
            assert(d.version==2&&d.size==sizeof d&&d.mode<=1&&d.phase==0);
            assert(!d.request_count&&!d.arm_count&&!d.flush_count&&!d.raw_queued_count&&!d.done_count);
            ++snapshots;
        }
    });
    while(!snapshots.load()){}
    accepted_defer(2,5);finish_callback(observed_cm);
    assert(get(&dispatch_state)==6&&!iq4_standby_manager_wait_96(manager,0)&&!power_calls);
    finish_resume(observed_interface);
    assert(!iq4_standby_manager_wait_96(manager,0)&&power_calls==1&&hardware_calls==1);
    finish_polling=true;poller.join();
    iq4_standby_diagnostics96 final_snapshot{};assert(iq4_standby_diagnostics_96(&final_snapshot)==1);
    assert(final_snapshot.halt==1&&final_snapshot.mode==0&&get(&dispatch_state)==2);
    assert_stop(IQ4_STANDBY_STOP_POWER96,2);

    reset();
    puts("standby shutdown CM/interface overlap, startup race, unwind, nonblocking defer, signal ack/read failure, Original and thermal cases pass");
}
