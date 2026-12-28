/* Host fixture: original addresses are service doubles, no device calls. */
#include "native_backend.h"
#include "runtime.h"
#include <assert.h>
#include <atomic>
#include <chrono>
#include <cstring>
#include <cstdio>
#include <thread>
#include <pthread.h>
#include <mutex>
#include <condition_variable>
using namespace std::chrono_literals;
alignas(8) static unsigned char buzzer[40],db[1024],igloo[168],wrapper[32],table[80],transport[24],spi[40],foreign[40];
alignas(16) static unsigned char buzzer_queue[0x1a8],registration[0x88];
static void *event_pointer,*observer_pointer;
static std::mutex queue_mutex,registry_mutex;
static std::condition_variable queue_cv;
static std::thread receiver_thread;
static bool receiver_quit,pending,hold_delivery;
static thread_local uintptr_t framework_thread;
static std::atomic<unsigned> delivered{0},drop_subscription{0},notify_throw{0},notified{0},wrong_receiver{0};
static const Iq4MelodyBackend99 *api;
static std::atomic<unsigned> generation{1},active{1},playing{0},warning_entered{0},calls{0},interrupted{0},quit{0};
static std::atomic<unsigned> hold_native_tone{0};
static unsigned ctors,dtor_base,nondelete,deletes,launches,joins,pins_ok=1,join_fail,throw_tone,stop_calls;
static pthread_t thread;
static uintptr_t last_fn;static uint32_t last_pitch,last_ms;
static void put(void *p,size_t at,uintptr_t v){memcpy((char*)p+at,&v,8);}
static void setup(){
    memset(buzzer,0,sizeof buzzer);memset(igloo,0,sizeof igloo);memset(wrapper,0,sizeof wrapper);
    memset(table,0,sizeof table);memset(transport,0,sizeof transport);memset(spi,0,sizeof spi);
    put(igloo,0x18,(uintptr_t)wrapper);put(igloo,0x20,(uintptr_t)transport);
    put(wrapper,0,0xc43948);put(wrapper,8,(uintptr_t)table);
    put(table,0,0x9f13d8);put(table,0x20,0xf589d8);uint32_t count=243;memcpy(table+0x28,&count,4);
    put(transport,0,0x9f1a80);put(transport,8,(uintptr_t)spi);put(spi,0,0xc40338);
    int32_t fd=3;uint32_t speed=25000000;memcpy(spi+0xc,&fd,4);put(spi,0x10,0x9f40a0);
    spi[0x18]=3;spi[0x19]=8;memcpy(spi+0x1c,&speed,4);
    quit=0;active=1;++generation;api=nullptr;
    memset(buzzer_queue,0,sizeof buzzer_queue);put(buzzer_queue,0,0xc23b98);
    const uintptr_t head=(uintptr_t)buzzer_queue+0x78;
    put(buzzer_queue,0x80,head);put(buzzer_queue,0x88,head);
}
extern "C" int iq4_native_self_read_01(void *,uintptr_t p,void *out,size_t n){
    if(p==0xf553d0&&n==4){uint32_t kind=1;memcpy(out,&kind,4);return 1;}
    if(p==0xf553a8&&n==8){uintptr_t engine=123456;memcpy(out,&engine,8);return 1;}
    struct Range{unsigned char *p;size_t n;};
    const Range ranges[]={{buzzer,sizeof buzzer},{igloo,sizeof igloo},{wrapper,sizeof wrapper},
        {table,sizeof table},{transport,sizeof transport},{spi,sizeof spi},{foreign,sizeof foreign},
        {buzzer_queue,sizeof buzzer_queue},{registration,sizeof registration},
        {(unsigned char*)event_pointer,0xb8},{(unsigned char*)observer_pointer,0x20}};
    for(auto r:ranges)if(p>=(uintptr_t)r.p&&p+n<=(uintptr_t)r.p+r.n){memcpy(out,(void*)p,n);return 1;}
    return 0;
}
extern "C" int iq4_melody_test_pins_99(){return pins_ok;}
extern "C" void iq4_melody_test_ctor_99(void *p,void *d,void *g){++ctors;put(p,0,0xdbdb50);put(p,8,(uintptr_t)buzzer_queue);put(p,0x18,(uintptr_t)d);put(p,0x20,(uintptr_t)g);}
extern "C" uintptr_t iq4_melody_test_current_99(){return framework_thread;}
extern "C" void iq4_melody_test_event_ctor_99(void *p,const char*){event_pointer=p;put(p,0,0xc237a0);}
extern "C" void iq4_melody_test_observer_ctor_99(void *p,const char*,void *q){observer_pointer=p;put(p,8,(uintptr_t)q);}
extern "C" void iq4_melody_test_subscribe_99(void *p,void *e,int on){
    std::lock_guard<std::mutex> lock(registry_mutex);
    const uintptr_t head=(uintptr_t)buzzer_queue+0x78,node=(uintptr_t)registration+0x68;
    if(on){
        if(drop_subscription)return;
        put(registration,0,0xc23c90);put(registration,8,(uintptr_t)e);
        put(registration,0x30,(uintptr_t)buzzer_queue);put(registration,0x40,(uintptr_t)p);
        put(registration,0x68,0xc23cb8);put(registration,0x70,head);put(registration,0x78,head);
        put(registration,0x80,(uintptr_t)registration);
        put(buzzer_queue,0x80,node);put(buzzer_queue,0x88,node);
    }else{put(buzzer_queue,0x80,head);put(buzzer_queue,0x88,head);}
}
extern "C" void iq4_melody_test_notify_99(void *p){
    assert(!framework_thread); // Generic caller is allowed to enqueue only.
    {std::lock_guard<std::mutex> lock(queue_mutex);assert(p==event_pointer);pending=true;}
    ++notified;queue_cv.notify_all();if(notify_throw)throw 1;
}
static unsigned fail_queue_once157;
extern "C" int iq4_f4_native_queue_lock_05(uintptr_t p){
    assert(p==0xf553c0);
    if(fail_queue_once157&&!--fail_queue_once157)return 0;
    registry_mutex.lock();return 1;
}
extern "C" int iq4_f4_native_mutex_unlock_02(uintptr_t p,int *rc){assert(p==0xf553c0);registry_mutex.unlock();*rc=0;return 1;}
static void receiver_loop(){
    framework_thread=(uintptr_t)buzzer_queue;
    for(;;){
        {std::unique_lock<std::mutex> lock(queue_mutex);queue_cv.wait(lock,[]{return receiver_quit||(pending&&!hold_delivery);});
            if(receiver_quit)return;pending=false;}
        uintptr_t vt=0;memcpy(&vt,observer_pointer,8);
        framework_thread=wrong_receiver?0:(uintptr_t)buzzer_queue;
        ((void(*)(void*,void*))((uintptr_t*)vt)[2])(observer_pointer,event_pointer);++delivered;
    }
}
extern "C" void iq4_melody_test_sleep_99(uint32_t ms){std::this_thread::sleep_for(std::chrono::milliseconds(ms));}
extern "C" void iq4_melody_test_call_99(uintptr_t f,void *p,uint32_t a,uint32_t b){
    last_fn=f;last_pitch=a;last_ms=b;
    if(f==0x8e5158){assert(!playing);++dtor_base;return;}
    if(f==0x8e5470){++nondelete;iq4_melody_buzzer_base_dtor_99(p);return;}
    if(f==0x409de0){++deletes;assert(a==40);put(p,0,0);return;}
    if(f!=0x8e54c8)return;
    if(a&&b<=20)assert(framework_thread==(uintptr_t)buzzer_queue);
    if(!a&&!b){++stop_calls;return;}
    assert(!playing.fetch_add(1));++calls;
    if(throw_tone){throw_tone=0;--playing;throw 1;}
    if(b==50)warning_entered=1;
    for(unsigned n=0;hold_native_tone;++n){assert(n<1000);std::this_thread::sleep_for(1ms);}
    std::this_thread::sleep_for(std::chrono::milliseconds(b));--playing;
}
extern "C" int iq4_f4_thread_create_02(uint64_t *out,void *(*entry)(void*),void *arg,int *rc){
    ++launches;*rc=pthread_create(&thread,nullptr,entry,arg);memcpy(out,&thread,8);return 1;
}
extern "C" int iq4_f4_thread_join_02(uint64_t id,void **out,int *rc){
    ++joins;if(join_fail){*rc=22;return 1;}pthread_t t;memcpy(&t,&id,8);*rc=pthread_join(t,out);return 1;
}
extern "C" int iq4_melody_bind_99(const Iq4MelodyBackend99 *b){api=b;return b&&b->ready(b->context);}
extern "C" int iq4_melody_shutdown_99(){active=0;quit=1;return !api||api->join(api->context);}
extern "C" int iq4_melody_active_99(uint32_t epoch){return active&&epoch==generation;}
extern "C" void iq4_melody_interrupt_99() noexcept {active=0;++generation;++interrupted;}
static void *worker(void *){while(!quit)std::this_thread::sleep_for(1ms);return nullptr;}
static void await(const std::atomic<unsigned> &v){for(unsigned n=0;!v;++n){assert(n<1000);std::this_thread::sleep_for(1ms);}}
static void replay_before_previous_receipt(bool stop_first){
    /* Hold a real native callback in its bounded tone service so the generic
     * scheduler deterministically starts the next generation before the old
     * callback receipt. Cancellation must not overwrite that occupied slot,
     * nor turn an accepted replacement song into an immediate error. */
    hold_native_tone=1;
    const uint32_t old=generation;
    const unsigned before_calls=calls,before_notified=notified;
    std::atomic<int> old_result{-1},new_result{-1};
    std::atomic<unsigned> begin_next{0},next_started{0};
    std::thread scheduler([&]{
        old_result=api->tone(api->context,440,20,old);
        await(begin_next);next_started=1;
        new_result=api->tone(api->context,880,20,generation);
    });
    await(playing);
    if(stop_first)active=0;
    ++generation;
    for(unsigned n=0;old_result==-1;++n){assert(n<1000);std::this_thread::sleep_for(1ms);}
    assert(old_result==0);
    active=1;begin_next=1;await(next_started);
    std::this_thread::sleep_for(10ms);
    assert(new_result==-1&&notified==before_notified+1&&calls==before_calls+1);
    hold_native_tone=0;scheduler.join();
    assert(new_result==1&&notified==before_notified+2&&calls==before_calls+2&&!playing);
}
int main(){
    receiver_thread=std::thread(receiver_loop);
    setup();iq4_melody_buzzer_ctor_99(buzzer,db,igloo);assert(api&&api->ready(api->context));assert(!launches);
    /* Class/map/transport mismatches reject music without native writes. */
    auto before=calls.load();put(spi,0,0);assert(!api->ready(api->context));assert(!api->tone(api->context,440,20,generation));assert(calls==before);put(spi,0,0xc40338);
    int32_t badfd=-1;memcpy(spi+0xc,&badfd,4);assert(!api->ready(api->context));badfd=3;memcpy(spi+0xc,&badfd,4);
    put(spi,0x10,0x123456);assert(!api->ready(api->context));put(spi,0x10,0x9f40a0);
    assert(api->launch(api->context,worker,nullptr)&&launches==1);
    assert(!api->launch(api->context,worker,nullptr)&&launches==1);
    /* Native warning interrupts a live chunk, waits for it, owns the tone
     * channel, and prevents queued old-generation chunks from writing. */
    uint32_t old=generation;
    std::atomic<int> music_result{-1};
    std::thread music([&]{music_result=api->tone(api->context,440,20,old);});await(playing);
    std::thread warn([&]{iq4_melody_warning_tone_99(buzzer,800,50,0x8e54c8);});await(warning_entered);
    assert(!api->ready(api->context));music.join();warn.join();assert(interrupted==1&&playing==0);
    assert(music_result==0||music_result==1);
    before=calls;assert(!api->tone(api->context,440,20,old));assert(calls==before);
    /* An exception in the native warning releases its lock and attempts the
     * proven native silence call; the original exception still propagates. */
    throw_tone=1;bool threw=false;try{iq4_melody_warning_tone_99(buzzer,880,50,0x8e54c8);}catch(...){threw=true;}
    assert(threw&&stop_calls==1&&api->ready(api->context));
    active=1;++generation;assert(api->tone(api->context,440,20,generation));
    throw_tone=1;assert(!api->tone(api->context,440,20,generation));assert(stop_calls==2);
    /* A generic-thread callback is rejected before the native hardware helper;
     * sound is executed only after the real receiver has its CThread token. */
    wrong_receiver=1;before=calls;assert(!api->tone(api->context,440,20,generation));
    assert(calls==before);wrong_receiver=0;
    replay_before_previous_receipt(false); // Playback -> immediate song switch.
    replay_before_previous_receipt(true);  // Stop -> immediate replay.
    /* The real consumer can be delayed. A timeout preserves its queued slot
     * so a new song cannot overwrite the old event's payload or generation. */
    {std::lock_guard<std::mutex> lock(queue_mutex);hold_delivery=true;}
    auto before_delivered=delivered.load(),before_notified=notified.load();before=calls;
    assert(!api->tone(api->context,440,20,generation));
    ++generation;assert(!api->tone(api->context,880,20,generation));
    assert(notified==before_notified+1&&calls==before);
    {std::lock_guard<std::mutex> lock(queue_mutex);hold_delivery=false;}queue_cv.notify_all();
    for(unsigned n=0;delivered==before_delivered;++n){assert(n<1000);std::this_thread::sleep_for(1ms);}
    assert(calls==before&&api->tone(api->context,880,20,generation));
    /* Notify may throw after successfully queuing. Its late callback still
     * has to acknowledge cancellation before the resident slot is reusable. */
    {std::lock_guard<std::mutex> lock(queue_mutex);hold_delivery=true;}
    notify_throw=1;before_delivered=delivered;before=calls;
    assert(!api->tone(api->context,440,20,generation));notify_throw=0;
    assert(!api->tone(api->context,880,20,generation));
    {std::lock_guard<std::mutex> lock(queue_mutex);hold_delivery=false;}queue_cv.notify_all();
    for(unsigned n=0;delivered==before_delivered;++n){assert(n<1000);std::this_thread::sleep_for(1ms);}
    assert(calls==before&&api->tone(api->context,880,20,generation));
    /* Unrecognized native virtual implementations retain their exact ABI. */
    iq4_melody_warning_tone_99(foreign,1000,15,0x123456);assert(last_fn==0x123456&&last_pitch==1000&&last_ms==15);
    /* Failed join must not run the native base destructor or free the object.
     * A later successful lifecycle retry releases both worker and object. */
    join_fail=1;iq4_melody_buzzer_nondelete_99(buzzer);iq4_melody_buzzer_delete_99(buzzer,40);
    assert(!nondelete&&!dtor_base&&!deletes&&!api->ready(api->context));
    before=calls;iq4_melody_warning_tone_99(buzzer,880,50,0x8e54c8);assert(calls==before);
    join_fail=0;fail_queue_once157=1;
    iq4_melody_buzzer_nondelete_99(buzzer);iq4_melody_buzzer_delete_99(buzzer,40);
    assert(!fail_queue_once157&&!nondelete&&!dtor_base&&!deletes);
    iq4_melody_buzzer_nondelete_99(buzzer);iq4_melody_buzzer_delete_99(buzzer,40);
    iq4_melody_buzzer_delete_99(buzzer,40); // consumed authorization
    assert(nondelete==1&&dtor_base==1&&deletes==1&&!api->ready(api->context));
    /* A late callback on the retired/freed address must never escape through
     * the unknown-object pass-through branch, even with an unknown method. */
    before=calls;auto old_fn=last_fn;unsigned old_stops=stop_calls;
    iq4_melody_warning_tone_99(buzzer,880,50,0x8e54c8);
    iq4_melody_warning_tone_99(buzzer,0,0,0x8e54c8);
    iq4_melody_warning_tone_99(buzzer,1000,15,0x123456);
    assert(calls==before&&last_fn==old_fn&&stop_calls==old_stops);
    /* Retirement also waits for a pre-existing native warning borrower, even
     * when no melody worker was ever launched. */
    setup();iq4_melody_buzzer_ctor_99(buzzer,db,igloo);warning_entered=0;
    std::thread last_warning([&]{iq4_melody_warning_tone_99(buzzer,800,50,0x8e54c8);});
    await(warning_entered);iq4_melody_buzzer_base_dtor_99(buzzer);last_warning.join();
    assert(dtor_base==2&&!playing&&!api->ready(api->context));
    /* Retirement waits for a cancelled queued callback instead of using
     * unsubscribe (which does not clear the native ready queue) as a fence. */
    setup();iq4_melody_buzzer_ctor_99(buzzer,db,igloo);assert(api&&api->ready(api->context));
    {std::lock_guard<std::mutex> lock(queue_mutex);hold_delivery=true;}
    before_notified=notified;before=calls;const unsigned before_dtor=dtor_base;
    std::thread queued_tone([&]{assert(!api->tone(api->context,440,20,generation));});
    for(unsigned n=0;notified==before_notified;++n){assert(n<1000);std::this_thread::sleep_for(1ms);}
    std::atomic<unsigned> retired{0};
    std::thread retire([&]{iq4_melody_buzzer_base_dtor_99(buzzer);retired=1;});
    std::this_thread::sleep_for(10ms);assert(!retired&&dtor_base==before_dtor);
    {std::lock_guard<std::mutex> lock(queue_mutex);hold_delivery=false;}queue_cv.notify_all();
    queued_tone.join();retire.join();assert(retired&&dtor_base==before_dtor+1&&calls==before);
    /* A rejected optional binding must not suppress the live native
     * owner's warning calls. Retirement still removes the observer. */
    setup();fail_queue_once157=3;old_stops=stop_calls;
    iq4_melody_buzzer_ctor_99(buzzer,db,igloo);assert(!fail_queue_once157);
    iq4_melody_warning_tone_99(buzzer,0,0,0x8e54c8);
    assert(stop_calls==old_stops+1);
    iq4_melody_buzzer_base_dtor_99(buzzer);
    iq4_melody_warning_tone_99(buzzer,0,0,0x8e54c8);assert(stop_calls==old_stops+1);
    /* A void native subscribe that did not register anything cannot enable
     * playback; the registration-list receipt is required for binding. */
    setup();drop_subscription=1;iq4_melody_buzzer_ctor_99(buzzer,db,igloo);assert(!api);
    drop_subscription=0;iq4_melody_buzzer_base_dtor_99(buzzer);
    setup();pins_ok=0;iq4_melody_buzzer_ctor_99(buzzer,db,igloo);assert(!api);
    iq4_melody_buzzer_base_dtor_99(buzzer);assert(dtor_base==6&&ctors==6);
    {std::lock_guard<std::mutex> lock(queue_mutex);receiver_quit=true;}queue_cv.notify_all();receiver_thread.join();
    puts("native melody backend: queued native-thread tone, immediate switch/replay receipt, lazy launch, identity, warning priority, stale chunk, native exception silence, join retention, retirement and pin mismatch pass");
}
