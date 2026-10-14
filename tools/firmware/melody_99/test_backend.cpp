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
using namespace std::chrono_literals;
alignas(8) static unsigned char buzzer[40],db[1024],igloo[168],wrapper[32],table[80],transport[24],spi[40],foreign[40];
static const Iq4MelodyBackend99 *api;
static std::atomic<unsigned> generation{1},active{1},playing{0},warning_entered{0},calls{0},interrupted{0},quit{0};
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
}
extern "C" int iq4_native_self_read_01(void *,uintptr_t p,void *out,size_t n){
    struct Range{unsigned char *p;size_t n;};
    const Range ranges[]={{buzzer,sizeof buzzer},{igloo,sizeof igloo},{wrapper,sizeof wrapper},
        {table,sizeof table},{transport,sizeof transport},{spi,sizeof spi},{foreign,sizeof foreign}};
    for(auto r:ranges)if(p>=(uintptr_t)r.p&&p+n<=(uintptr_t)r.p+r.n){memcpy(out,(void*)p,n);return 1;}
    return 0;
}
extern "C" int iq4_melody_test_pins_99(){return pins_ok;}
extern "C" void iq4_melody_test_ctor_99(void *p,void *d,void *g){++ctors;put(p,0,0xdbdb50);put(p,0x18,(uintptr_t)d);put(p,0x20,(uintptr_t)g);}
extern "C" void iq4_melody_test_sleep_99(uint32_t ms){std::this_thread::sleep_for(std::chrono::milliseconds(ms));}
extern "C" void iq4_melody_test_call_99(uintptr_t f,void *p,uint32_t a,uint32_t b){
    last_fn=f;last_pitch=a;last_ms=b;
    if(f==0x8e5158){assert(!playing);++dtor_base;return;}
    if(f==0x8e5470){++nondelete;iq4_melody_buzzer_base_dtor_99(p);return;}
    if(f==0x409de0){++deletes;assert(a==40);put(p,0,0);return;}
    if(f!=0x8e54c8)return;
    if(!a&&!b){++stop_calls;return;}
    assert(!playing.fetch_add(1));++calls;
    if(throw_tone){throw_tone=0;--playing;throw 1;}
    if(b==50)warning_entered=1;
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
int main(){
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
    std::thread music([&]{assert(api->tone(api->context,440,20,old));});await(playing);
    std::thread warn([&]{iq4_melody_warning_tone_99(buzzer,800,50,0x8e54c8);});await(warning_entered);
    assert(!api->ready(api->context));music.join();warn.join();assert(interrupted==1&&playing==0);
    before=calls;assert(!api->tone(api->context,440,20,old));assert(calls==before);
    /* An exception in the native warning releases its lock and attempts the
     * proven native silence call; the original exception still propagates. */
    throw_tone=1;bool threw=false;try{iq4_melody_warning_tone_99(buzzer,880,50,0x8e54c8);}catch(...){threw=true;}
    assert(threw&&stop_calls==1&&api->ready(api->context));
    active=1;++generation;assert(api->tone(api->context,440,20,generation));
    throw_tone=1;assert(!api->tone(api->context,440,20,generation));assert(stop_calls==2);
    /* Unrecognized native virtual implementations retain their exact ABI. */
    iq4_melody_warning_tone_99(foreign,1000,15,0x123456);assert(last_fn==0x123456&&last_pitch==1000&&last_ms==15);
    /* Failed join must not run the native base destructor or free the object.
     * A later successful lifecycle retry releases both worker and object. */
    join_fail=1;iq4_melody_buzzer_nondelete_99(buzzer);iq4_melody_buzzer_delete_99(buzzer,40);
    assert(!nondelete&&!dtor_base&&!deletes&&!api->ready(api->context));
    before=calls;iq4_melody_warning_tone_99(buzzer,880,50,0x8e54c8);assert(calls==before);
    join_fail=0;iq4_melody_buzzer_nondelete_99(buzzer);iq4_melody_buzzer_delete_99(buzzer,40);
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
    setup();pins_ok=0;iq4_melody_buzzer_ctor_99(buzzer,db,igloo);assert(!api);
    iq4_melody_buzzer_base_dtor_99(buzzer);assert(dtor_base==3&&ctors==3);
    puts("native melody backend: lazy launch, identity, warning priority, stale chunk, native exception silence, join retention, retirement and pin mismatch pass");
}
