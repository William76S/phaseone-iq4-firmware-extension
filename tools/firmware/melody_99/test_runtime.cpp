#include "runtime.h"
#include "score.h"
#include <assert.h>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <mutex>
#include <stdio.h>
#include <thread>
#include <utility>
#include <vector>
using Pair=std::pair<uint32_t,uint32_t>;
static std::atomic<unsigned> refreshes{0},idle_waits{0};
static std::atomic<bool> fail_wait157{false};
static std::mutex event_mutex;
static std::condition_variable event_cv;
extern "C" void iq4_f4_thread_wake_02(uint32_t*p){
 std::lock_guard<std::mutex> lock(event_mutex);__atomic_fetch_add(p,1,__ATOMIC_RELEASE);event_cv.notify_all();
}
extern "C" int iq4_f4_thread_wait_idle_146(uint32_t*p,uint32_t mark){
 if(fail_wait157.exchange(false))return 0;
 std::unique_lock<std::mutex> lock(event_mutex);++idle_waits;
 event_cv.wait(lock,[=]{return __atomic_load_n(p,__ATOMIC_ACQUIRE)!=mark;});return 1;
}
extern "C" void iq4_melody_ui_post_refresh_99(void){++refreshes;}
struct Host {
    std::atomic<bool> ready{true},fail_launch{false},fail_join{false};
    std::atomic<bool> block_tone{false},entered{false},permit{false};
    std::atomic<bool> block_launch{false},launch_entered{false},launch_permit{false};
    std::atomic<unsigned> launches{0},joins{0},rests{0},calls{0},fail_at{0};
    std::atomic<bool> lose_backend_after_tone{false};
    std::thread thread;
    std::mutex mutex;
    std::condition_variable cv;
    std::vector<Pair> tones;
    std::atomic<unsigned> cancel_ready157{0};
    static int available(void*p){
        Host &h=*(Host*)p;
        const unsigned action=h.cancel_ready157.exchange(0);
        if(action==1)iq4_melody_stop_99();
        if(action==2)iq4_melody_interrupt_99();
        return h.ready.load();
    }
    static int tone(void*p,uint32_t pitch,uint32_t ms,uint32_t epoch){
        Host &h=*(Host*)p;
        if(h.block_tone) {
            std::unique_lock<std::mutex> lock(h.mutex);
            h.entered=true;h.cv.notify_all();
            h.cv.wait(lock,[&h]{return h.permit.load();});
        }
        // Native binding must make this recheck under its tone serialization
        // lock, after any in-flight warning/capture interruption.
        if(!iq4_melody_active_99(epoch))return 0;
        const unsigned call=++h.calls;
        if(h.fail_at&&call==h.fail_at)return 0;
        {std::lock_guard<std::mutex> lock(h.mutex);h.tones.emplace_back(pitch,ms);}
        if(h.lose_backend_after_tone)h.ready=false;
        std::this_thread::sleep_for(std::chrono::microseconds(100));return 1;
    }
    static int rest(void*p,uint32_t ms){
        Host &h=*(Host*)p;assert(ms&&ms<=20);++h.rests;
        std::this_thread::sleep_for(std::chrono::microseconds(100));return 1;
    }
    static int launch(void*p,void*(*entry)(void*),void*arg){
        Host &h=*(Host*)p;++h.launches;if(h.fail_launch)return 0;
        if(h.block_launch){
            std::unique_lock<std::mutex> lock(h.mutex);h.launch_entered=true;
            h.cv.wait(lock,[&h]{return h.launch_permit.load();});
        }
        assert(!h.thread.joinable());h.thread=std::thread([entry,arg]{entry(arg);});return 1;
    }
    static int join(void*p){Host &h=*(Host*)p;++h.joins;
        if(h.fail_join)return 0;if(h.thread.joinable())h.thread.join();return 1;}
    Iq4MelodyBackend99 binding(){return {this,available,tone,rest,launch,join};}
    void unblock(){permit=true;cv.notify_all();}
};
template<class F> static void wait(F fn) {
    const auto deadline=std::chrono::steady_clock::now()+std::chrono::seconds(3);
    while(!fn()){assert(std::chrono::steady_clock::now()<deadline);
        std::this_thread::sleep_for(std::chrono::microseconds(100));}
}
static std::vector<Pair> expected(uint32_t song) {
    const Iq4MelodyScore99 *s=iq4_melody_score_99(song);assert(s);
    std::vector<Pair> result;unsigned elapsed=0;
    for(unsigned i=0;i<s->count;++i){
        auto n=s->notes[i];elapsed+=n.milliseconds+(n.pitch&&i+1<s->count?20:0);
        for(unsigned remaining=n.milliseconds;n.pitch&&remaining;) {
            unsigned amount=remaining<20?remaining:20;result.emplace_back(n.pitch,amount);
            remaining-=amount;
        }
    }
    assert(elapsed<=30000);return result;
}
int main(){
    assert(iq4_melody_status_99()==IQ4_MELODY_UNAVAILABLE99);
    assert(!iq4_melody_start_99(0)&&!iq4_melody_available_99());
    assert(!iq4_melody_bind_99(nullptr));
    {
        Host h;auto b=h.binding();b.tone=nullptr;assert(!iq4_melody_bind_99(&b));
        b=h.binding();h.ready=false;assert(!iq4_melody_bind_99(&b));
        assert(!h.launches);
    }
    {
        Host h;auto b=h.binding();assert(iq4_melody_bind_99(&b));
        assert(iq4_melody_available_99()&&!h.launches); // No boot thread.
        assert(!iq4_melody_bind_99(&b)&&!iq4_melody_start_99(3));
        for(unsigned song=0;song<3;++song){
            {std::lock_guard<std::mutex> lock(h.mutex);h.tones.clear();}
            const unsigned previous_refreshes=refreshes;
            assert(iq4_melody_start_99(song));wait([]{return iq4_melody_status_99()==IQ4_MELODY_READY99;});
            wait([&]{return refreshes.load()>previous_refreshes;});
            assert(iq4_melody_song_99()==song);
            {std::lock_guard<std::mutex> lock(h.mutex);assert(h.tones==expected(song));}
            const unsigned count=h.calls;
            std::this_thread::sleep_for(std::chrono::milliseconds(3));
            const unsigned rests=h.rests,waits=idle_waits;
            std::this_thread::sleep_for(std::chrono::milliseconds(30));
            assert(h.calls==count&&h.rests==rests&&idle_waits==waits); // Finite excerpt, no automatic loop.
        }
        assert(h.launches==1);assert(iq4_melody_shutdown_99()&&h.joins==1);
        assert(!iq4_melody_available_99()&&!h.thread.joinable());
    }
    {
        Host h;auto b=h.binding();assert(iq4_melody_bind_99(&b));
        assert(iq4_melody_shutdown_99()&&!h.launches&&!h.joins);
    }
    {
        Host h;h.fail_launch=true;auto b=h.binding();assert(iq4_melody_bind_99(&b));
        assert(!iq4_melody_start_99(0)&&iq4_melody_status_99()==IQ4_MELODY_ERROR99);
        h.fail_launch=false;assert(iq4_melody_start_99(1));
        wait([]{return iq4_melody_status_99()==IQ4_MELODY_READY99;});
        assert(h.launches==2&&iq4_melody_shutdown_99());
    }
    for(unsigned action:{1u,2u}){
        Host h;auto b=h.binding();assert(iq4_melody_bind_99(&b));
        for(unsigned i=0;i<2;i++){
            h.cancel_ready157=action;
            assert(!iq4_melody_start_99(i));
            assert(!h.calls&&h.launches==1&&!h.cancel_ready157);
            assert(!iq4_melody_interruptible_157());
            assert(iq4_melody_status_99()==(action==1?IQ4_MELODY_STOPPED99:IQ4_MELODY_INTERRUPTED99));
        }
        assert(iq4_melody_shutdown_99()&&!h.calls&&h.joins==1);
    }
    for(unsigned interrupted=0;interrupted<2;++interrupted){
        Host h;h.block_tone=true;auto b=h.binding();assert(iq4_melody_bind_99(&b));
        assert(iq4_melody_start_99(0));wait([&]{return h.entered.load();});
        const auto t=std::chrono::steady_clock::now();
        if(interrupted)iq4_melody_interrupt_99();else iq4_melody_stop_99();
        assert(std::chrono::steady_clock::now()-t<std::chrono::milliseconds(20));
        const unsigned expected_status=interrupted?IQ4_MELODY_INTERRUPTED99:IQ4_MELODY_STOPPED99;
        assert(iq4_melody_status_99()==expected_status);
        h.unblock();std::this_thread::sleep_for(std::chrono::milliseconds(3));
        assert(!h.calls&&h.tones.empty()); // Late queued tone cannot override warning.
        assert(iq4_melody_status_99()==expected_status&&iq4_melody_shutdown_99());
    }
    {
        Host h;h.block_tone=true;auto b=h.binding();assert(iq4_melody_bind_99(&b));
        assert(iq4_melody_start_99(0));wait([&]{return h.entered.load();});
        assert(iq4_melody_start_99(2));h.block_tone=false;h.unblock();
        wait([]{return iq4_melody_status_99()==IQ4_MELODY_READY99;});
        std::lock_guard<std::mutex> lock(h.mutex);
        assert(h.tones==expected(2));assert(iq4_melody_shutdown_99());
    }
    for(unsigned vanished=0;vanished<2;++vanished){
        Host h;auto b=h.binding();assert(iq4_melody_bind_99(&b));
        if(vanished)h.lose_backend_after_tone=true;else h.fail_at=3;
        assert(iq4_melody_start_99(0));
        wait([&]{return iq4_melody_status_99()==(vanished?IQ4_MELODY_UNAVAILABLE99:IQ4_MELODY_ERROR99);});
        assert(h.calls==(vanished?1u:3u));assert(iq4_melody_shutdown_99());
    }
    {
        Host h;h.block_tone=true;auto b=h.binding();assert(iq4_melody_bind_99(&b));
        assert(iq4_melody_start_99(0));wait([&]{return h.entered.load();});
        std::atomic<bool> finished{false};std::thread stop([&]{assert(iq4_melody_shutdown_99());finished=true;});
        wait([&]{return h.joins.load()!=0;});assert(!finished&&!iq4_melody_start_99(1));
        h.unblock();stop.join();assert(finished&&!h.calls&&!h.thread.joinable());
    }
    {
        Host h;h.block_launch=true;auto b=h.binding();assert(iq4_melody_bind_99(&b));
        std::atomic<int> start_result{-1};std::atomic<bool> finished{false};
        std::thread start([&]{start_result=iq4_melody_start_99(0);});
        wait([&]{return h.launch_entered.load();});
        assert(iq4_melody_interruptible_157());
        const unsigned previous_rest=h.rests;
        std::thread stop([&]{assert(iq4_melody_shutdown_99());finished=true;});
        wait([&]{return h.rests.load()>previous_rest;});assert(!finished);
        h.launch_permit=true;h.cv.notify_all();start.join();stop.join();
        assert(start_result==0&&finished&&h.joins==1&&!h.calls&&!h.thread.joinable());
    }
    {
        Host h;auto b=h.binding();assert(iq4_melody_bind_99(&b));
        fail_wait157=true;assert(iq4_melody_start_99(0));iq4_melody_stop_99();
        wait([]{return iq4_melody_status_99()==IQ4_MELODY_ERROR99;});
        assert(!iq4_melody_available_99()&&!iq4_melody_start_99(0));
        assert(iq4_melody_shutdown_99()&&h.joins==1&&!h.thread.joinable());
        assert(iq4_melody_bind_99(&b)&&iq4_melody_available_99()&&iq4_melody_shutdown_99());
    }
    {
        Host h;auto b=h.binding();assert(iq4_melody_bind_99(&b));
        assert(iq4_melody_start_99(0));h.fail_join=true;
        assert(!iq4_melody_shutdown_99());assert(!iq4_melody_start_99(1));
        h.fail_join=false;assert(iq4_melody_shutdown_99()&&h.joins==2&&!h.thread.joinable());
    }
    puts("melody core: finite score, lazy worker, cancellation, priority and lifetime cases passed");
}
