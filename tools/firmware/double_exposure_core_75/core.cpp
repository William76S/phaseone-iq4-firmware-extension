#include "../double_exposure_74/internal.h"
#include "../double_exposure_mix_74/mix.h"
#include "../double_exposure_74/config.h"
#include "../capture_mode_coupling_79/policy.h"
#include "../power_diagnostics_116/activity.h"
#include <stdlib.h>
#include <string.h>

/* Fixed identity slots bound to the NEW ordinary observer. Catalog indices
 * alone are never admission tokens. No factory buffer survives a callback. */
/* One native 24MP RGB copy across ALL pairs (or two native 4K copies).
 * The second image is borrowed; blend in place in the first owned copy. */
enum { PAIRS=IQ4_DE_MAX_PAIRS157, PREVIEW_LIMIT=921600 };
static constexpr size_t FULL_LIMIT=IQ4_DOUBLE_MIX_MAX_BYTES_74;
enum { E_BUSY=1,E_CAPACITY=2,E_IDENTITY=3,E_PREVIEW=4,E_STORAGE=5,
       E_SOURCE=6,E_ALLOC=7,E_MIX=8,E_WRITE=9,E_UNKNOWN=10,E_CONFIG=11,
       E_KEEP_UNAVAILABLE=12,E_VIDEO=13,E_CONFIG_READ=14,E_UNCONFIRMED=15 };
static uint32_t guide_forced157,unconfirmed157;
struct Shot {
    uintptr_t node;uint32_t number,index,ready,submitted,worker,ended,ok,invalid;
    Iq4DeCapture74 capture;
};
struct Pair {
    uint64_t sequence;uint32_t epoch,used,closed,cancelled,save,keep[2],opacity;
    Shot shot[2];uint8_t *preview,*full;uint32_t pw,ph,ps,w,h;
    size_t full_bytes;uint32_t first_error,preview_error,full_ready,preview_lease,full_lease,composite,retention;
};
static struct State {
    uint32_t lock,abort,enabled,epoch,initialized,error;
    uint32_t opacity,save,keep[2];uint64_t next_sequence,display_sequence;
    size_t full_bytes;Pair pair[PAIRS];
} state={0,0,0,1,0,0,50,0,{1,1},0,0,0,{}};

#ifdef IQ4_DE_CORE_HOST74
extern "C" unsigned iq4_de_test_video74(void);
extern "C" void *iq4_de_test_alloc74(size_t);
extern "C" void iq4_de_test_free74(void*);
extern "C" void iq4_de_test_yield74(void);
extern "C" int iq4_de_test_identity74(uintptr_t,uint32_t);
#define alloc74 iq4_de_test_alloc74
#define free74 iq4_de_test_free74
static unsigned video(){return iq4_de_test_video74();}
static void yield74(){iq4_de_test_yield74();}
static int identity(uintptr_t node,uint32_t number){return iq4_de_test_identity74(node,number);}
#else
extern "C" unsigned iq4_f4_mode_enabled_62(void);
extern "C" long iq4_f3_original_syscall_03(long,...);
extern "C" int iq4_de_capture_read_74(uintptr_t,void*,size_t);
#define alloc74 malloc
#define free74 free
static unsigned video(){return iq4_f4_mode_enabled_62();}
static void yield74(){(void)iq4_f3_original_syscall_03(124); /* A64 SYS_sched_yield */}
static int identity(uintptr_t node,uint32_t number){
    uintptr_t meta=0,payload=0;uint32_t n=0,r=0,black=0;uint8_t first=1;
    return node>=4096&&node<=UINTPTR_MAX-0x9000&&
        iq4_de_capture_read_74(node+0x90,&meta,8)==1&&meta>=4096&&meta<=UINTPTR_MAX-0x500&&
        iq4_de_capture_read_74(meta+0x40,&payload,8)==1&&payload>=4096&&payload<=UINTPTR_MAX-0x500&&
        iq4_de_capture_read_74(payload+0xb8,&n,4)==1&&n==number&&
        iq4_de_capture_read_74(payload+0x18,&r,4)==1&&r==0&&
        iq4_de_capture_read_74(payload+0x484,&black,4)==1&&black<=4&&
        iq4_de_capture_read_74(payload+0x490,&first,1)==1&&!first;
}
#endif
static int take(unsigned attempts=1){
    for(unsigned n=0;n<attempts;++n){uint32_t zero=0;
        if(__atomic_compare_exchange_n(&state.lock,&zero,1,0,__ATOMIC_ACQUIRE,__ATOMIC_RELAXED))return 1;
    }return 0;
}
static void release(){__atomic_store_n(&state.lock,0,__ATOMIC_RELEASE);}
static void free_pair(Pair &p){
    if(p.preview_lease||p.full_lease){p.cancelled=1;return;}
    free74(p.preview);free74(p.full);
    if(p.full_bytes<=state.full_bytes)state.full_bytes-=p.full_bytes;
    memset(&p,0,sizeof p);
}
static void release_full(Pair &p){
    if(p.full_lease)return;
    free74(p.full);p.full=nullptr;
    if(p.full_bytes<=state.full_bytes)state.full_bytes-=p.full_bytes;
    p.full_bytes=0;p.full_ready=0;
}
static void guide_only(Pair &p){
    p.save=0;p.keep[0]=p.keep[1]=1;
    release_full(p);
    if(p.closed&&!p.preview_lease&&!p.full_lease)free_pair(p);
}
static void normalize_output(){
    if(!state.save){
        bool saving=false;
        for(const auto &p:state.pair)if(p.used&&p.save){saving=true;break;}
        if(!saving)return;
    }
    uint32_t format=UINT32_MAX,presence=0,sd_mode=UINT32_MAX;
    /* A known effective RAW-only route disables publication immediately.
     * Unknown/no-card snapshots do not invent a storage format. This query
     * only observes storage state; config I/O stays in the settings action. */
    if(!__atomic_load_n(&guide_forced157,__ATOMIC_ACQUIRE)&&
       (iq4_stock_storage_effective_output_79(&format,&presence,&sd_mode)!=1||format!=0))return;
    state.save=0;state.keep[0]=state.keep[1]=1;
    if(state.error==E_STORAGE)state.error=0;
    for(auto &p:state.pair)if(p.used)guide_only(p);
}
static bool saving_eligible(){
    uint32_t format=UINT32_MAX,presence=0,sd_mode=UINT32_MAX;
    return iq4_stock_storage_effective_output_79(&format,&presence,&sd_mode)==1&&
        (format==1||format==2)&&iq4_de_storage_eligible_on_ui_74()==1;
}
static void cancel(uint32_t error){
    ++state.epoch;if(!state.epoch)++state.epoch;
    state.display_sequence=0;state.error=error;
    for(auto &p:state.pair)free_pair(p);
}
/* Only the UI writes durable settings, and it must take the lock (draining
 * any prior commit) before starting the next edit. The UI must not wait
 * on a worker after the file has already been saved. */
struct ConfigUpdate157 {
    Iq4DeConfig74 value;
    uint32_t epoch,key;
};
static ConfigUpdate157 deferred_settings;
static uint32_t settings_pending;
static void apply_settings(const ConfigUpdate157 &u){
    state.opacity=u.value.opacity;
    state.save=u.value.flags&1;
    state.keep[0]=(u.value.flags>>1)&1;
    state.keep[1]=(u.value.flags>>2)&1;
    if(state.epoch==u.epoch){
        if(state.error==E_CONFIG||state.error==E_CONFIG_READ||state.error==E_STORAGE||
           state.error==E_KEEP_UNAVAILABLE)state.error=0;
        /* Keep the guide adjustable through first-frame copying. Once
         * the second shot is ready, later edits belong to the next pair,
         * even if the previous pair is still waiting for its worker. */
        if(u.key==IQ4_DE_OPACITY74)for(auto &p:state.pair)
            if(p.used&&!p.cancelled&&!p.closed&&p.epoch==u.epoch&&!p.composite&&(!p.full_lease||!p.full_ready))
                p.opacity=state.opacity;
    }
    normalize_output();
}
static void pending_changes(){
    if(__atomic_exchange_n(&state.abort,0,__ATOMIC_ACQ_REL)){
        // The UI requested a real disable (e.g. leaving Live View) while
        // the worker owned the lock. Match the uncontended cancellation.
        state.enabled=0;cancel(0);
    }
    if(__atomic_load_n(&settings_pending,__ATOMIC_ACQUIRE)){
        const ConfigUpdate157 update=deferred_settings;
        __atomic_store_n(&settings_pending,0u,__ATOMIC_RELEASE);
        apply_settings(update);
    }
}
static int worker_take(){
    /* An ordinary capture event must survive a concurrent reference draw.
     * UI visitors hold only this lock and never wait for a producer/native
     * mutex. Yield while that bounded draw completes; dropping the event
     * would cancel the whole two-shot identity chain as E_BUSY. */
    while(!take(256))yield74();
    pending_changes();return 1;
}
static void finish_take(){
    /* Completion cannot be dropped: its owned buffer may still be lent to the
     * synchronous native encoder. No core lock holder waits for this worker,
     * and the UI visitor calls no native/core callback. Give UI time to finish
     * its bounded draw; then retire or publish the protected owner exactly once. */
    while(!take(256))yield74();pending_changes();
}
static void derived_base74(const char source[33],char out[9]){
    size_t n=0;while(n<32&&source[n])++n;
    bool numeric=n>=6;
    if(numeric)for(size_t i=n-6;i<n;++i)if(source[i]<'0'||source[i]>'9')numeric=false;
    if(n==8&&source[0]=='D'&&source[1]=='E')numeric=false;
    out[0]='D';out[1]='E';out[8]=0;
    /* The original photo number survives reboot. Boot-local ticket/pair
     * counters do not. The real publisher still refuses every collision. */
    if(numeric){memcpy(out+2,source+n-6,6);return;}
    uint32_t code=2166136261u;
    for(size_t i=0;i<n;++i){code^=(uint8_t)source[i];code*=16777619u;}
    static const char hex[]="0123456789ABCDEF";
    for(unsigned i=0;i<6;++i)out[7-i]=hex[(code>>(4*i))&15];
    if(n==8&&!memcmp(out,source,8))out[7]=hex[(code+1)&15];
}
/* A successful call returns holding the core lock. The UI owns configuration
 * I/O. Do not block a submitting capture or a reference draw on that I/O. */
static bool take_initialized(){
    if(!take())return false;
    pending_changes();
    if(state.initialized){normalize_output();return true;}
    const uint32_t epoch=state.epoch;
    release();
    Iq4DeConfig74 c={6,50,1};int r=iq4_de_config_load_74(&c);
    if(!take())return false;
    pending_changes();
    if(state.epoch!=epoch){release();return false;}
    if(state.initialized){normalize_output();return true;}
    if(r!=IQ4_DE_CONFIG_OK74&&r!=IQ4_DE_CONFIG_ABSENT74){
        state.error=E_CONFIG_READ;release();return false;
    }
    if(r==IQ4_DE_CONFIG_OK74){state.save=c.flags&1;state.keep[0]=(c.flags>>1)&1;
        state.keep[1]=(c.flags>>2)&1;state.opacity=c.opacity;
        /* Older settings cannot silently authorize unavailable retirement. */
        if(!iq4_de_retention_available_74())state.keep[0]=state.keep[1]=1;
    }
    state.initialized=1;
    if(state.error==E_CONFIG_READ)state.error=0;
    normalize_output();return true;
}
static Pair *find_node(uintptr_t node,unsigned *role){
    for(auto &p:state.pair)if(p.used&&!p.cancelled&&p.epoch==state.epoch)
        for(unsigned n=0;n<2;++n)if(p.shot[n].submitted&&p.shot[n].node==node){*role=n;return &p;}
    return nullptr;
}
static bool detach_guide(Pair &p,unsigned role){
    const Shot &first=p.shot[0];
    if(role||p.save||p.closed||!p.preview||!first.ready||(first.worker&&!first.ended))return false;
    /* The ready guide is our owned RGB copy. Native RAW-only buffer recycling
     * cannot authorize a JPEG ticket, and no native pointer is needed to draw
     * or close this guide on the next ordinary capture. */
    p.shot[0].node=0;p.shot[0].invalid=1;return true;
}
static Pair *find_capture(const Iq4DeCapture74 *c,unsigned *role){
    if(!c||!c->node||!c->ticket||c->format<1||c->format>2||!c->jpeg_mask||c->jpeg_mask>3||
       !memchr(c->base,0,sizeof c->base)||!c->base[0])return nullptr;
    for(auto &p:state.pair){
        if(p.used)for(unsigned n=0;n<2;++n){const Shot &s=p.shot[n];
            if(s.worker&&s.capture.node==c->node&&s.capture.index==c->index&&
               s.capture.ticket==c->ticket&&s.capture.generation==c->generation&&
               s.capture.format==c->format&&s.capture.jpeg_mask==c->jpeg_mask&&
               !memcmp(s.capture.base,c->base,sizeof c->base)){*role=n;return &p;}
        }
    }
    return nullptr;
}
static Pair *reference(){
    for(auto &p:state.pair){
        if(p.used&&!p.cancelled&&!p.closed&&p.epoch==state.epoch&&
           p.sequence==state.display_sequence&&p.shot[0].ready)return &p;
    }
    return nullptr;
}
static int view_locked157(Iq4DeView74 *out,uint32_t*pending,bool settings){
    if(!out||!take())return 0;pending_changes();normalize_output();
    if(state.enabled&&video()){state.enabled=0;cancel(E_VIDEO);}
    if(pending){
        *pending=0;
        for(const auto&p:state.pair){
            // Closing the reference page does not retract an image
            // already handed to the encoder. Count that output once.
            const bool scheduled=!p.cancelled&&p.epoch==state.epoch&&p.save;
            if(p.used&&!p.shot[1].ended&&(scheduled||(p.composite&&p.full_lease)))++*pending;
        }
    }
    *out={state.enabled,state.opacity,state.save,state.keep[0],state.keep[1],
          state.enabled?IQ4_DE_FIRST74:IQ4_DE_OFF74,state.error,0,0,0};
    if(settings&&!state.initialized)out->error=E_CONFIG_READ;
    else if(settings&&__atomic_load_n(&unconfirmed157,__ATOMIC_ACQUIRE))out->error=E_UNCONFIRMED;
    if(state.enabled){Pair *p=reference();
        if(p){out->phase=IQ4_DE_REFERENCE74;out->overlay=p->preview?1u:0u;
            out->first_index=p->shot[0].index;out->second_index=p->shot[1].index;}
        else for(auto &v:state.pair)if(v.used&&!v.cancelled&&v.save&&v.shot[1].ready&&!v.shot[1].ended)
            out->phase=IQ4_DE_SECOND74;
    }
    release();return 1;
}
extern "C" int iq4_de_capacity_view_157(Iq4DeView74 *out,uint32_t*pending){return view_locked157(out,pending,false);}
extern "C" int iq4_de_view_74(Iq4DeView74 *out){return view_locked157(out,nullptr,false);}
extern "C" int iq4_de_settings_view_157(Iq4DeView74 *out){return view_locked157(out,nullptr,true);}
extern "C" int iq4_power_de_observe_116(Iq4PowerDe116 *out){
    if(!out||!take())return 0;
    /* Pure POD inspection: unlike the UI view, no pending_changes,
     * normalize_output, video coupling, identity check or memory disposal. */
    Iq4PowerDe116 v{};v.enabled=state.enabled;v.error=state.error;
    for(const auto &p:state.pair)if(p.used){
        ++v.pairs;v.full_leases+=p.full_lease;v.preview_leases+=p.preview_lease;
        for(const auto &s:p.shot)if(s.worker&&!s.ended)++v.workers;
        if(!p.cancelled&&p.save&&p.shot[1].ready&&!p.shot[1].ended)++v.pending_second;
    }
    release();*out=v;return 1;
}
extern "C" int iq4_de_prepare_settings_on_ui_157(){
    if(!take_initialized())return 0;
    release();return 1;
}
extern "C" void iq4_de_iiq_selected_on_ui_157(){
    // The UI serializes edits. Observers never access configuration files.
    __atomic_store_n(&guide_forced157,1u,__ATOMIC_RELEASE);
    if(take()){pending_changes();normalize_output();release();}
    Iq4DeConfig74 c={6,50,1};
    auto r=iq4_de_config_load_74(&c);
    if(r==IQ4_DE_CONFIG_OK74&&((c.flags&1)||__atomic_load_n(&unconfirmed157,__ATOMIC_ACQUIRE))){
        c.flags=6; // Keep both originals and retain the saved opacity.
        r=iq4_de_config_save_74(&c);
    }
    const bool failed=r!=IQ4_DE_CONFIG_OK74&&r!=IQ4_DE_CONFIG_ABSENT74;
    __atomic_store_n(&unconfirmed157,failed?1u:0u,__ATOMIC_RELEASE);
}
extern "C" int iq4_de_toggle_on_ui_74(){
    if(!take_initialized())return 0;
    if(!state.enabled&&video()){state.error=E_VIDEO;release();return 0;}
    if(state.enabled){state.enabled=0;cancel(0);release();return 1;}
    if(state.save&&!saving_eligible()){state.error=E_STORAGE;release();return 0;}
    cancel(0);state.enabled=1;release();return 1;
}
extern "C" void iq4_de_cancel_on_ui_74(){
    if(!take()){__atomic_store_n(&state.abort,1,__ATOMIC_RELEASE);return;}
    state.enabled=0;cancel(0);release();
}
extern "C" int iq4_de_setting_on_ui_74(uint32_t key,uint32_t value){
    if(!take_initialized())return 0;
    uint32_t opacity=state.opacity,save=state.save,k0=state.keep[0],k1=state.keep[1];
    if(key==IQ4_DE_OPACITY74&&value<=100)opacity=value;
    else if(key==IQ4_DE_SAVE74&&value<=1){
        if(value&&!saving_eligible()){state.error=E_STORAGE;release();return 0;}save=value;
    }else if((key==IQ4_DE_KEEP_FIRST74||key==IQ4_DE_KEEP_SECOND74)&&value<=1){
        if(!value&&(!save||!iq4_de_retention_available_74())){state.error=E_KEEP_UNAVAILABLE;release();return 0;}
        if(key==IQ4_DE_KEEP_FIRST74)k0=value;else k1=value;
    }else{release();return 0;}
    /* Changes apply to the next pair; the active pair's save/retention is frozen
     * at its first ordinary submission. Opacity remains live for the guide. */
    Iq4DeConfig74 c={save|(k0<<1)|(k1<<2),opacity,1};
    uint32_t epoch=state.epoch;release();
    const auto result=iq4_de_config_save_74(&c);
    if(result!=IQ4_DE_CONFIG_OK74){
        if(result==IQ4_DE_CONFIG_UNCERTAIN157)__atomic_store_n(&unconfirmed157,1u,__ATOMIC_RELEASE);
        if(take()){state.error=E_CONFIG;release();}return 0;
    }
    __atomic_store_n(&unconfirmed157,0u,__ATOMIC_RELEASE);
    if(key==IQ4_DE_SAVE74&&value)__atomic_store_n(&guide_forced157,0u,__ATOMIC_RELEASE);
    const ConfigUpdate157 update={c,epoch,key};
    if(!take(4096)){
        deferred_settings=update;
        __atomic_store_n(&settings_pending,1u,__ATOMIC_RELEASE);
        return 1;
    }
    pending_changes();apply_settings(update);
    const bool accepted=key!=IQ4_DE_SAVE74||!value||state.save==1;
    release();return accepted?1:0;
}
extern "C" void iq4_de_capture_submit_native_74(uintptr_t node,uint32_t number){
    if(!node||!worker_take())return;
    normalize_output();
    if(!state.enabled){release();return;}
    if(video()){state.enabled=0;cancel(E_VIDEO);release();return;}
    unsigned role=0;if(Pair*old=find_node(node,&role)){
        if(old->shot[role].number==number&&!old->shot[role].invalid){release();return;}
        if(!detach_guide(*old,role))cancel(E_IDENTITY);
        role=0;
    }
    Pair *p=nullptr;
    for(auto &v:state.pair)if(v.used&&!v.cancelled&&v.epoch==state.epoch&&
        v.shot[0].submitted&&!v.shot[1].submitted){p=&v;role=1;break;}
    if(!p){for(auto &v:state.pair)if(!v.used){p=&v;break;}
        if(!p){cancel(E_CAPACITY);release();return;}
        *p={};p->used=1;p->epoch=state.epoch;p->sequence=++state.next_sequence;
        p->save=state.save;p->keep[0]=state.keep[0];p->keep[1]=state.keep[1];p->opacity=state.opacity;
    }
    p->shot[role].node=node;p->shot[role].number=number;p->shot[role].submitted=1;
    release();
}
extern "C" void iq4_de_capture_policy_native_74(uintptr_t node,uint32_t number,unsigned expected){
    if(!node)return;finish_take();unsigned role;Pair*p=find_node(node,&role);
    if(p&&p->shot[role].number==number&&p->save&&expected!=1){
        state.error=E_STORAGE;guide_only(*p);
    }release();
}
extern "C" void iq4_de_capture_invalidated_native_74(uintptr_t node){
    if(!node||!worker_take())return;unsigned role;Pair*p=find_node(node,&role);
    /* Native receipt cleanup can retire a worker's node after successful JPEG
     * publication. Our copy and matching positive ticket remain independent. */
    if(p){p->shot[role].invalid=1;
        if(!p->shot[role].worker&&!detach_guide(*p,role)){cancel(E_IDENTITY);}}
    release();
}
extern "C" void iq4_de_preview_rgb_native_74(uintptr_t node,const void *rgb,
                                           uint32_t w,uint32_t h,uint32_t stride){
    if(!rgb||!w||!h||w>640||h>640||stride!=w*3||uint64_t(stride)*h>PREVIEW_LIMIT||!worker_take())return;
    unsigned role;Pair*p=find_node(node,&role);
    if(!p||role||p->closed||p->preview||p->preview_lease){release();return;}
    const uint32_t bytes=stride*h;p->preview_lease=1;const uint32_t epoch=p->epoch;release();
    uint8_t *owned=(uint8_t*)alloc74(bytes);if(owned)memcpy(owned,rgb,bytes);
    finish_take();
    p->preview_lease=0;
    if(p->cancelled||p->closed||epoch!=state.epoch){free74(owned);if(p->cancelled||!p->save)free_pair(*p);release();return;}
    if(owned){p->preview=owned;p->pw=w;p->ph=h;p->ps=stride;p->preview_error=0;}
    else state.error=p->preview_error=E_ALLOC;
    release();
}
extern "C" void iq4_de_capture_ready_native_74(uintptr_t node,uint32_t index){
    if(!node||!worker_take())return;unsigned role;Pair*p=find_node(node,&role);
    if(!p||p->shot[role].ready){release();return;}
    p->shot[role].index=index;p->shot[role].ready=1;
    if(!role){if(!p->closed&&p->sequence>=state.display_sequence)state.display_sequence=p->sequence;
        if(!p->preview)state.error=p->preview_error?p->preview_error:uint32_t(E_PREVIEW);
    }else{p->closed=1;if(state.display_sequence<=p->sequence)state.display_sequence=0;
        free74(p->preview);p->preview=nullptr;
        if(!p->save)free_pair(*p);
    }
    release();
}
extern "C" void iq4_de_capture_failed_157(uintptr_t node,uint32_t index,uint32_t number){
    if(!node||!worker_take())return;
    unsigned role=0;Pair*p=find_node(node,&role);
    if(p&&p->save){
        const auto&s=p->shot[role];
        if(s.ready&&!s.worker&&!s.invalid&&s.index==index&&s.number==number){
            state.error=E_SOURCE;free_pair(*p);
        }
    }
    release();
}
extern "C" int iq4_de_capture_begin_worker_74(const Iq4DeCapture74*c){
    if(!c||!worker_take())return 0;normalize_output();unsigned role;Pair*p=find_node(c->node,&role);
    if(!p||!p->save||!p->shot[role].ready||p->shot[role].index!=c->index||p->shot[role].worker||p->shot[role].invalid||
       !c->ticket||c->format<1||c->format>2||!c->jpeg_mask||c->jpeg_mask>3||
       !c->generation||!c->base[0]||!memchr(c->base,0,sizeof c->base)||
       !identity(c->node,p->shot[role].number)){
        release();return 0;
    }
    if(role&&(!p->shot[0].ended||!p->shot[0].ok||!p->full_ready)){
        state.error=E_SOURCE;free_pair(*p);release();return 0;
    }
    p->shot[role].worker=1;p->shot[role].capture=*c;release();return 1;
}
extern "C" int iq4_de_capture_rgb_worker_74(const Iq4DeCapture74*c,const void *rgb,
                                           uint32_t w,uint32_t h,Iq4DeDerived74*out){
    if(out)*out={};if(!out||!rgb||!w||!h||w>IQ4_DOUBLE_MIX_MAX_EDGE_74||
       h>IQ4_DOUBLE_MIX_MAX_EDGE_74||uint64_t(w)*h*3>FULL_LIMIT||!worker_take())return 0;
    unsigned role;Pair*p=find_capture(c,&role);
    if(!p||!p->save||p->cancelled||p->epoch!=state.epoch||p->shot[role].ended||p->full_lease){release();return 0;}
    const size_t bytes=size_t(w)*h*3;
    if(!role){
        if(p->full||state.full_bytes>FULL_LIMIT-bytes){state.error=p->first_error=E_CAPACITY;release();return 0;}
        p->full_lease=1;p->full_bytes=bytes;state.full_bytes+=bytes;
        const uint32_t epoch=p->epoch;release();
        uint8_t *owned=(uint8_t*)alloc74(bytes);if(owned)memcpy(owned,rgb,bytes);
        finish_take();p->full_lease=0;
        if(p->cancelled||epoch!=state.epoch){free74(owned);free_pair(*p);release();return 0;}
        if(!p->save){free74(owned);release_full(*p);if(p->closed)free_pair(*p);release();return 0;}
        if(owned){p->full=owned;p->w=w;p->h=h;p->full_ready=1;}
        else{state.error=p->first_error=E_ALLOC;state.full_bytes-=p->full_bytes;p->full_bytes=0;}
        release();return 0;
    }
    if(!p->full_ready||w!=p->w||h!=p->h||bytes!=p->full_bytes){state.error=E_SOURCE;release();return 0;}
    /* Never hold the guide/UI lock during full-resolution computation or
     * encoding. Cancellation marks this owned allocation until end_worker. */
    p->full_lease=1;uint8_t*first=p->full;uint32_t opacity=p->opacity,epoch=p->epoch;
    release();
    Iq4DoubleRgb24Input74 a={first,bytes,size_t(w)*3,w,h},b={(const uint8_t*)rgb,bytes,size_t(w)*3,w,h};
    Iq4DoubleRgb24Output74 d={first,bytes,size_t(w)*3,w,h};
    const int mixed=iq4_double_mix_rgb24_74(&a,&b,&d,opacity);
    finish_take();
    if(!mixed||!p->save||p->cancelled||epoch!=state.epoch){p->full_lease=0;
        if(!mixed&&!p->cancelled&&epoch==state.epoch)state.error=E_MIX;
        free_pair(*p);release();return 0;}
    out->rgb=first;out->bytes=bytes;out->width=w;out->height=h;out->stride=w*3;
    derived_base74(c->base,out->base);
    p->composite=1;release();return 1;
}
extern "C" void iq4_de_capture_end_worker_74(const Iq4DeCapture74*c,int original_ok,
                                           const Iq4DeOutcome74*o){
    if(!c)return;finish_take();unsigned role;Pair*p=find_capture(c,&role);
    if(!p){release();return;}p->shot[role].ended=1;p->shot[role].ok=original_ok==1;
    if(p->cancelled||p->epoch!=state.epoch){
        // An old composite may still be lent to the encoder after the UI
        // starts a new pair. Its return must not change the new pair's status.
        if(role)p->full_lease=0;
        free_pair(*p);release();return;
    }
    if(!role){if(!p->save){release_full(*p);if(p->closed)free_pair(*p);}
        else if(original_ok!=1||!p->full_ready){
            // A successful ordinary JPEG can still lack its separate copy
            // for the pair. Report this pair's actual allocation failure.
            state.error=original_ok==1&&p->first_error?p->first_error:uint32_t(E_SOURCE);
            free_pair(*p);
        }}
    else{
        p->full_lease=0;
        const bool complete=original_ok==1&&o&&o->requested==1&&o->encoded==1&&o->published==1&&
            !o->unknown&&o->published_mask==c->jpeg_mask&&p->save&&p->composite&&!p->cancelled&&p->epoch==state.epoch;
        if(complete){state.error=0;p->retention=(!p->keep[0]||!p->keep[1]);
            if(!p->retention)free_pair(*p);
        }else{if(p->save)state.error=o&&o->unknown?E_UNKNOWN:E_WRITE;free_pair(*p);}
    }
    release();
}
extern "C" int iq4_de_preview_visit_on_ui_74(
    int(*visit)(void*,const uint8_t*,uint32_t,uint32_t,uint32_t,uint32_t),void *context){
    if(!visit||!take())return 0;pending_changes();normalize_output();Pair*p=state.enabled?reference():nullptr;int result=0;
    if(state.enabled&&video()){state.enabled=0;cancel(E_VIDEO);p=nullptr;}
    if(p&&p->preview&&state.opacity)
        result=visit(context,p->preview,p->pw,p->ph,p->ps,state.opacity);
    release();return result;
}
#ifdef IQ4_DE_CORE_HOST74
extern "C" void iq4_de_test_reset74(){if(take()){
    state.enabled=0;cancel(0);state.initialized=0;state.save=0;state.opacity=50;state.keep[0]=state.keep[1]=1;
    __atomic_store_n(&guide_forced157,0u,__ATOMIC_RELEASE);
    __atomic_store_n(&unconfirmed157,0u,__ATOMIC_RELEASE);
    release();
}}
extern "C" size_t iq4_de_test_full_bytes74(){return state.full_bytes;}
#endif
