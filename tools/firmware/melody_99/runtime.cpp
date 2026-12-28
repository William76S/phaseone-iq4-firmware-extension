#include "runtime.h"
#include "score.h"
#include "../f4_native_source_02/thread_calls.h"
/* Worker-safe notifier: posts a native UI event when a page is subscribed,
 * otherwise no-op. It never follows a UI/control object from this worker. */
extern "C" void iq4_melody_ui_post_refresh_99(void);
namespace {
/* No dynamic initialization, heap allocation or native object ABI in
 * this core. The binding supplies one lazy joinable thread and retains context
 * until shutdown has returned a successful join receipt. */
static Iq4MelodyBackend99 backend;
static uint32_t bound, closing, worker_state, worker_exited, control;
static uint32_t next_epoch, wake_generation;
// A start borrows the backend while launch and the ready check run without
// the control lock. Its epoch can be canceled before it reaches the worker.
static uint32_t starting157;
static constexpr uint64_t Preparing157=UINT64_C(1)<<16;
static constexpr uint64_t StatusMask157=Preparing157|UINT64_C(255);
/* Status, song and command epoch share one atomic word. Interruption therefore
 * cannot leave a newer request Playing after cancelling an older command, and
 * requires no control lock on capture/warning/shutdown event callbacks. */
static uint64_t state=IQ4_MELODY_UNAVAILABLE99;
static const uint32_t chunk_ms=20, gap_ms=20, max_score_ms=30000;
static uint32_t read32(const uint32_t *p) {
    return __atomic_load_n(p,__ATOMIC_ACQUIRE);
}
static void write32(uint32_t *p,uint32_t v) {
    __atomic_store_n(p,v,__ATOMIC_RELEASE);
}
static uint64_t read_state() {
    return __atomic_load_n(&state,__ATOMIC_ACQUIRE);
}
static uint64_t read_command() {
    const uint64_t v=read_state();
    return (uint32_t)(v&0xffu)==IQ4_MELODY_PLAYING99?v:0;
}
static void write_state(uint64_t v) {
    __atomic_store_n(&state,v,__ATOMIC_RELEASE);
    iq4_f4_thread_wake_02(&wake_generation);
}
static bool swap_state(uint64_t *expected,uint64_t desired) {
    const bool changed=__atomic_compare_exchange_n(&state,expected,desired,false,
                                       __ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE);
    if(changed)iq4_f4_thread_wake_02(&wake_generation);
    return changed;
}
struct Lock {
    Lock() { while(__atomic_exchange_n(&control,1u,__ATOMIC_ACQUIRE)){} }
    ~Lock() { __atomic_store_n(&control,0u,__ATOMIC_RELEASE); }
};
static bool valid_score(const Iq4MelodyScore99 *s) {
    if(!s || !s->notes || !s->count || s->count>128)return false;
    uint32_t elapsed=0;
    for(uint32_t n=0;n<s->count;++n) {
        const Iq4MelodyNote99 &note=s->notes[n];
        if(!note.milliseconds || note.milliseconds>2000 ||
           (note.pitch && (note.pitch<100 || note.pitch>4000)))return false;
        elapsed+=note.milliseconds+(note.pitch&&n+1<s->count?gap_ms:0);
        if(elapsed>max_score_ms)return false;
    }
    return true;
}
static bool active(uint64_t wanted) {
    return wanted && read32(&bound) && !read32(&closing) &&
           read_command()==wanted;
}
static void finish(uint64_t wanted,uint32_t result) {
    if(!read32(&closing))swap_state(&wanted,(wanted&~(uint64_t)0xffu)|result);
}
static bool pause(uint32_t duration,uint64_t wanted) {
    for(uint32_t remaining=duration;remaining;) {
        if(!active(wanted))return false;
        const uint32_t step=remaining<chunk_ms?remaining:chunk_ms;
        if(!backend.rest(backend.context,step)) {
            finish(wanted,IQ4_MELODY_ERROR99);return false;
        }
        remaining-=step;
    }
    return active(wanted);
}
static void play(uint64_t wanted) {
    const uint32_t song=(uint32_t)((wanted>>8)&0xffu);
    const uint32_t epoch=(uint32_t)(wanted>>32);
    const Iq4MelodyScore99 *score=iq4_melody_score_99(song);
    if(!valid_score(score)){finish(wanted,IQ4_MELODY_ERROR99);return;}
    for(uint32_t n=0;n<score->count;++n) {
        const Iq4MelodyNote99 &note=score->notes[n];
        if(!note.pitch) {
            if(!pause(note.milliseconds,wanted))return;
            continue;
        }
        for(uint32_t remaining=note.milliseconds;remaining;) {
            if(!active(wanted))return;
            if(!backend.ready(backend.context)) {
                finish(wanted,IQ4_MELODY_UNAVAILABLE99);return;
            }
            const uint32_t step=remaining<chunk_ms?remaining:chunk_ms;
            /* The backend rechecks epoch while holding the same tone lock as
             * the original warning sequence, closing the late-chunk race. */
            if(!backend.tone(backend.context,note.pitch,step,epoch)) {
                if(active(wanted))finish(wanted,IQ4_MELODY_ERROR99);
                return;
            }
            remaining-=step;
        }
        if(n+1<score->count&&!pause(gap_ms,wanted))return;
    }
    finish(wanted,IQ4_MELODY_READY99);
}
static void *worker(void *) {
    // A cancellation can arrive after lazy creation but before this entry is
    // scheduled. Its terminal status still needs one UI event.
    uint64_t last_notified=~(uint64_t)0;
    while(!read32(&closing)) {
        const uint32_t mark=read32(&wake_generation);
        const uint64_t wanted=read_command();
        if(wanted)play(wanted);
        const uint64_t now=read_state();
        if(now!=last_notified) {
            last_notified=now;
            if(!read32(&closing)&&!(now&Preparing157)&&(now&0xffu)!=IQ4_MELODY_PLAYING99)
                iq4_melody_ui_post_refresh_99();
        }
        /* Notify the final state before sleeping. Start/stop/closing advance
         * the same generation; a racing command cannot be lost at the wait. */
        if(!read_command()&&!read32(&closing)&&
           !iq4_f4_thread_wait_idle_146(&wake_generation,mark)) {
            {
                Lock lock;
                if(!read32(&closing)) {
                    write32(&worker_exited,1);
                    const uint64_t old=read_state();
                    write_state((old&~StatusMask157)|IQ4_MELODY_ERROR99);
                }
            }
            if(!read32(&closing))iq4_melody_ui_post_refresh_99();
            break;
        }
    }
    write32(&worker_exited,1);
    return 0;
}
static void cancel(uint32_t reason) {
    uint64_t old=read_state();
    while(((old&0xffu)==IQ4_MELODY_PLAYING99||(old&Preparing157))&&
          !swap_state(&old,(old&~StatusMask157)|reason)){}
}
}
extern "C" int iq4_melody_bind_99(const Iq4MelodyBackend99 *b) {
    if(!b||!b->context||!b->ready||!b->tone||!b->rest||!b->launch||!b->join)
        return 0;
    if(!b->ready(b->context))return 0;
    Lock lock;
    if(read32(&bound)||read32(&worker_state))return 0;
    backend=*b;
    write32(&closing,0);write32(&worker_exited,0);
    write_state((read_state()&0xff00u)|IQ4_MELODY_READY99);write32(&bound,1);
    return 1;
}
extern "C" int iq4_melody_start_99(uint32_t song) {
    if(!valid_score(iq4_melody_score_99(song)))return 0;
    bool launch=false;uint64_t pending=0;
    {
        Lock lock;
        if(!read32(&bound)||read32(&closing)||read32(&worker_exited))return 0;
        if(read32(&worker_state)==1||read32(&starting157))return 0;
        write32(&starting157,1);
        if(++next_epoch==0)++next_epoch;
        pending=((uint64_t)next_epoch<<32)|((uint64_t)song<<8)|Preparing157|IQ4_MELODY_READY99;
        write_state(pending);
        if(!read32(&worker_state)) {write32(&worker_state,1);launch=true;}
    }
    struct StartLease157 { ~StartLease157(){write32(&starting157,0);} } lease;
    const uint64_t command=pending&~StatusMask157;
    if(launch) {
        const int created=backend.launch(backend.context,worker,0);
        Lock lock;
        write32(&worker_state,created?2u:0u);
        if(!created) {
            swap_state(&pending,command|IQ4_MELODY_ERROR99);return 0;
        }
    }
    if(read_state()!=pending)return 0;
    if(!backend.ready(backend.context)) {
        Lock lock;
        if(!read32(&closing))swap_state(&pending,command|IQ4_MELODY_UNAVAILABLE99);
        return 0;
    }
    Lock lock;
    if(!read32(&bound)||read32(&closing)||read32(&worker_exited))return 0;
    return swap_state(&pending,command|IQ4_MELODY_PLAYING99);
}
extern "C" void iq4_melody_stop_99(void) noexcept {cancel(IQ4_MELODY_STOPPED99);}
extern "C" void iq4_melody_interrupt_99(void) noexcept {cancel(IQ4_MELODY_INTERRUPTED99);}
extern "C" uint32_t iq4_melody_status_99(void) {return (uint32_t)(read_state()&0xffu);}
extern "C" int iq4_melody_interruptible_157(void) {
    const uint64_t state=read_state();
    return (state&Preparing157)||(state&0xffu)==IQ4_MELODY_PLAYING99;
}
extern "C" uint32_t iq4_melody_song_99(void) {return (uint32_t)((read_state()>>8)&0xffu);}
extern "C" int iq4_melody_active_99(uint32_t epoch) {
    const uint64_t wanted=read_command();
    return epoch && (uint32_t)(wanted>>32)==epoch && active(wanted);
}
extern "C" int iq4_melody_available_99(void) {
    return read32(&bound)&&!read32(&closing)&&!read32(&worker_exited)&&backend.ready(backend.context);
}
extern "C" int iq4_melody_shutdown_99(void) {
    {
        Lock lock;
        if(!read32(&bound))return 1;
        write32(&closing,1);
        write_state((read_state()&~StatusMask157)|IQ4_MELODY_STOPPED99);
    }
    /* Lifecycle callers may wait for a concurrent lazy creation to publish its
     * handle. Menu Start/Stop never join or sleep. The backend remains intact
     * on any failure, so the caller cannot destroy a still-borrowed context. */
    while(read32(&worker_state)==1||read32(&starting157))
        if(!backend.rest(backend.context,chunk_ms))return 0;
    if(read32(&worker_state)==2 && !backend.join(backend.context))return 0;
    Lock lock;
    write32(&worker_state,0);write32(&worker_exited,0);write32(&bound,0);
    write_state((read_state()&~(uint64_t)0xffu)|IQ4_MELODY_UNAVAILABLE99);
    return 1;
}
