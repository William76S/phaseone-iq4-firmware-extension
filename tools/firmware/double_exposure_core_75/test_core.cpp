#define IQ4_DE_CORE_HOST74
#include "core.cpp"
#include <assert.h>
#include <stdio.h>
#include <atomic>
#include <thread>
#include <chrono>

static unsigned video_mode,eligible=1,allocation_fail,config_fail,identical=1;
static unsigned effective_known=1,effective_format=2,config_present,config_flags=6,config_writes;
static std::atomic<size_t> live_bytes{0};
struct Allocation {size_t bytes;};
extern "C" unsigned iq4_de_test_video74(){return video_mode;}
extern "C" int iq4_de_storage_eligible_on_ui_74(){return eligible;}
extern "C" int iq4_stock_storage_effective_output_79(uint32_t*f,uint32_t*p,uint32_t*s){
    if(!effective_known)return 0;*f=effective_format;*p=2;*s=1;return 1;
}
extern "C" int iq4_de_test_identity74(uintptr_t,uint32_t){return identical;}
extern "C" void iq4_de_test_yield74(){std::this_thread::yield();}
extern "C" void *iq4_de_test_alloc74(size_t n){
    if(allocation_fail)return nullptr;auto*h=(Allocation*)malloc(n+sizeof(Allocation));
    assert(h);h->bytes=n;live_bytes.fetch_add(n);return h+1;
}
extern "C" void iq4_de_test_free74(void*p){if(!p)return;auto*h=(Allocation*)p-1;
    live_bytes.fetch_sub(h->bytes);free(h);}
extern "C" Iq4DeConfigResult74 iq4_de_config_load_74(Iq4DeConfig74*c){*c={config_flags,50,1};return config_present?IQ4_DE_CONFIG_OK74:IQ4_DE_CONFIG_ABSENT74;}
extern "C" Iq4DeConfigResult74 iq4_de_config_save_74(const Iq4DeConfig74*){++config_writes;return config_fail?IQ4_DE_CONFIG_IO74:IQ4_DE_CONFIG_OK74;}
static unsigned groups;
static void reset(){iq4_de_test_reset74();assert(live_bytes==0&&iq4_de_test_full_bytes74()==0);
    video_mode=0;eligible=1;allocation_fail=config_fail=0;identical=1;
    effective_known=1;effective_format=2;config_present=0;config_flags=6;config_writes=0;++groups;}
static Iq4DeView74 view(){Iq4DeView74 v={};assert(iq4_de_view_74(&v)==1);return v;}
static void enabled(bool save=false){assert(iq4_de_toggle_on_ui_74()==1);if(save)assert(iq4_de_setting_on_ui_74(IQ4_DE_SAVE74,1)==1);}
static Iq4DeCapture74 capture(uintptr_t node,uint32_t index,uint64_t ticket){
    Iq4DeCapture74 c={};c.node=node;c.index=index;c.ticket=ticket;c.format=2;c.jpeg_mask=2;c.generation=1;
    snprintf(c.base,sizeof c.base,"IQ4%05u",index);return c;
}
static const uint8_t preview[6*3]={1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18};
static int visits;
static int visitor(void*,const uint8_t*p,uint32_t w,uint32_t h,uint32_t stride,uint32_t opacity){
    ++visits;assert(w==3&&h==2&&stride==9&&opacity<=100);assert(!memcmp(p,preview,sizeof preview));return 1;
}
static void first(uintptr_t node,uint32_t number,uint32_t index){
    iq4_de_capture_submit_native_74(node,number);iq4_de_capture_policy_native_74(node,number,1);
    iq4_de_preview_rgb_native_74(node,preview,3,2,9);iq4_de_capture_ready_native_74(node,index);
}
static void reference_only(){
    reset();enabled();allocation_fail=1;first(0x10000,0,0);
    assert(view().error==E_ALLOC&&!view().overlay&&!live_bytes);
    reset();enabled();first(0x10000,0,0);assert(view().phase==IQ4_DE_REFERENCE74&&view().overlay);
    visits=0;assert(iq4_de_preview_visit_on_ui_74(visitor,nullptr)==1&&visits==1);
    iq4_de_capture_submit_native_74(0x10100,1);assert(view().overlay);
    iq4_de_capture_ready_native_74(0x10100,1);assert(view().enabled&&!view().overlay&&view().phase==IQ4_DE_FIRST74);
    first(0x10200,2,2);assert(view().first_index==2&&view().overlay);
    iq4_de_capture_submit_native_74(0x10300,3);iq4_de_capture_ready_native_74(0x10300,3);
    assert(!view().overlay&&view().enabled&&live_bytes==0);
}
static void complete_pair(uint32_t pair_number,int fail_kind=0){
    const uintptr_t n1=0x20000+pair_number*0x200,n2=n1+0x100;
    const uint32_t i1=pair_number*2,i2=i1+1;
    first(n1,i1,i1);auto c1=capture(n1,i1,1000+i1);assert(iq4_de_capture_begin_worker_74(&c1)==1);
    uint8_t a[18]={},b[18];memset(b,255,sizeof b);Iq4DeDerived74 extra={};
    assert(iq4_de_capture_rgb_worker_74(&c1,a,3,2,&extra)==0);assert(extra.rgb==nullptr);
    assert(iq4_de_test_full_bytes74()==18);Iq4DeOutcome74 one={};iq4_de_capture_end_worker_74(&c1,1,&one);
    iq4_de_capture_submit_native_74(n2,i2);iq4_de_capture_policy_native_74(n2,i2,1);
    iq4_de_capture_ready_native_74(n2,i2);assert(!view().overlay);
    auto c2=capture(n2,i2,1000+i2);assert(iq4_de_capture_begin_worker_74(&c2)==1);
    assert(iq4_de_capture_rgb_worker_74(&c2,b,3,2,&extra)==1);
    assert(extra.rgb!=a&&extra.rgb!=b&&extra.bytes==18&&extra.width==3&&extra.height==2);
    for(size_t j=0;j<18;++j)assert(extra.rgb[j]==188&&a[j]==0&&b[j]==255);
    assert(extra.base[0]=='D'&&extra.base[1]=='E'&&extra.base[8]==0);
    Iq4DeOutcome74 two={1,1,1,0,2};if(fail_kind==1)two.published=0;if(fail_kind==2)two.unknown=1;
    iq4_de_capture_end_worker_74(&c2,1,&two);assert(iq4_de_test_full_bytes74()==0&&live_bytes==0);
    assert(view().enabled&&!view().overlay);
}
static std::atomic<bool> entered{false},leave{false};
static int blocking_visitor(void*,const uint8_t*,uint32_t,uint32_t,uint32_t,uint32_t){
    entered.store(true);while(!leave.load())std::this_thread::yield();return 1;
}
static void contention_end(){
    reset();enabled(true);first(0x40000,1,1);auto c=capture(0x40000,1,11);
    assert(iq4_de_capture_begin_worker_74(&c)==1);uint8_t rgb[18]={};Iq4DeDerived74 d={};
    assert(iq4_de_capture_rgb_worker_74(&c,rgb,3,2,&d)==0);
    entered=false;leave=false;
    std::thread ui([]{assert(iq4_de_preview_visit_on_ui_74(blocking_visitor,nullptr)==1);});
    while(!entered.load())std::this_thread::yield();std::atomic<bool> done{false};
    std::thread worker([&]{Iq4DeOutcome74 o={};iq4_de_capture_end_worker_74(&c,1,&o);done=true;});
    std::this_thread::sleep_for(std::chrono::milliseconds(15));assert(!done.load());leave=true;
    ui.join();worker.join();assert(done.load());iq4_de_cancel_on_ui_74();assert(live_bytes==0);
}
static void names_survive_reboot(){
    reset();char guarded[11];memset(guarded,0x5a,sizeof guarded);
    char source[33]="CF000002";derived_base74(source,guarded+1);
    assert(!strcmp(guarded+1,"DE000002")&&guarded[0]==0x5a&&guarded[10]==0x5a);
    char old[9];memcpy(old,guarded+1,9);
    iq4_de_test_reset74();memcpy(source,"CF000004",9);derived_base74(source,guarded+1);
    assert(!strcmp(guarded+1,"DE000004")&&strcmp(old,guarded+1));
    memcpy(source,"DE000004",9);derived_base74(source,guarded+1);assert(strcmp(source,guarded+1));
    memset(source,'A',32);source[32]=0;derived_base74(source,guarded+1);
    char other[9];derived_base74(source,other);assert(!memcmp(other,guarded+1,9));
    for(unsigned i=2;i<8;++i)assert((other[i]>='0'&&other[i]<='9')||(other[i]>='A'&&other[i]<='F'));
    assert(guarded[0]==0x5a&&guarded[10]==0x5a&&other[8]==0);
}
static void raw_only_output(){
    // A remembered Save1 cannot block reference mode on a known RAW-only route.
    reset();effective_format=0;eligible=0;config_present=1;config_flags=7;
    assert(iq4_de_toggle_on_ui_74());assert(view().enabled&&!view().save);
    assert(!iq4_de_setting_on_ui_74(IQ4_DE_SAVE74,1)&&!view().save&&!config_writes);
    iq4_de_capture_submit_native_74(0x60000,1);iq4_de_capture_policy_native_74(0x60000,1,0);
    iq4_de_preview_rgb_native_74(0x60000,preview,3,2,9);iq4_de_capture_ready_native_74(0x60000,1);
    assert(view().overlay&&view().phase==IQ4_DE_REFERENCE74);
    iq4_de_capture_invalidated_native_74(0x60000);assert(view().overlay);
    auto c=capture(0x60000,1,1);assert(!iq4_de_capture_begin_worker_74(&c));
    assert(!iq4_de_test_full_bytes74());
    // The second ordinary shot may reuse the first native node allocation.
    iq4_de_capture_submit_native_74(0x60000,2);iq4_de_capture_policy_native_74(0x60000,2,0);
    iq4_de_capture_ready_native_74(0x60000,2);assert(view().enabled&&!view().overlay&&live_bytes==0);
    effective_format=2;eligible=1;assert(!view().save); // Both does not restore Save1.

    // A new classified shot also proves node reuse when detach notification
    // was not delivered. A ready guide survives; incomplete identity does not.
    reset();effective_format=0;eligible=0;enabled();first(0x60000,1,1);
    iq4_de_capture_submit_native_74(0x60000,2);assert(view().overlay);
    iq4_de_capture_policy_native_74(0x60000,2,0);iq4_de_capture_ready_native_74(0x60000,2);
    assert(view().enabled&&!view().overlay&&live_bytes==0);
    reset();effective_format=0;eligible=0;enabled();iq4_de_capture_submit_native_74(0x60000,1);
    iq4_de_capture_invalidated_native_74(0x60000);assert(view().error==E_IDENTITY&&!view().overlay);

    // Changing the effective route downgrades a waiting pair, preserving its guide.
    reset();enabled(true);first(0x61000,1,1);c=capture(0x61000,1,1);
    assert(iq4_de_capture_begin_worker_74(&c));uint8_t rgb[18]={};Iq4DeDerived74 d={};Iq4DeOutcome74 o={};
    assert(!iq4_de_capture_rgb_worker_74(&c,rgb,3,2,&d));iq4_de_capture_end_worker_74(&c,1,&o);
    assert(iq4_de_test_full_bytes74()==18);unsigned writes=config_writes;
    effective_format=0;eligible=0;assert(!view().save&&view().overlay&&!iq4_de_test_full_bytes74());
    assert(config_writes==writes&&view().keep_first&&view().keep_second);
    iq4_de_capture_submit_native_74(0x61100,2);iq4_de_capture_policy_native_74(0x61100,2,0);
    iq4_de_capture_ready_native_74(0x61100,2);assert(view().enabled&&!view().overlay&&live_bytes==0);

    // A finished JPEG worker no longer owns the first frame. After switching
    // to IIQ, the second frame may arrive in that same native node.
    for(bool invalidate:{false,true}){
        reset();enabled(true);first(0x61000,1,1);c=capture(0x61000,1,1);
        assert(iq4_de_capture_begin_worker_74(&c));
        assert(!iq4_de_capture_rgb_worker_74(&c,rgb,3,2,&d));
        iq4_de_capture_end_worker_74(&c,1,&o);
        effective_format=0;eligible=0;assert(!view().save&&view().overlay);
        if(invalidate)iq4_de_capture_invalidated_native_74(0x61000);
        iq4_de_capture_submit_native_74(0x61000,2);
        iq4_de_capture_policy_native_74(0x61000,2,0);
        iq4_de_capture_ready_native_74(0x61000,2);
        assert(view().enabled&&!view().overlay&&!view().error&&live_bytes==0);
    }
    // An unavailable snapshot preserves known settings, but cannot authorize Save.
    reset();enabled(true);effective_known=0;eligible=unsigned(-1);
    assert(view().save&&!iq4_de_setting_on_ui_74(IQ4_DE_SAVE74,1));
    iq4_de_cancel_on_ui_74();assert(!iq4_de_toggle_on_ui_74());
    reset();effective_known=0;eligible=1;enabled();
    assert(!iq4_de_setting_on_ui_74(IQ4_DE_SAVE74,1)&&!view().save);
}
int main(){
    reset();enabled();first(0x10000,1,1);
    Iq4PowerDe116 power_sample116{};assert(iq4_power_de_observe_116(&power_sample116));
    assert(power_sample116.pairs==1&&!power_sample116.workers&&!power_sample116.full_leases);
    // A diagnostic sample must not apply the UI view's video cancellation.
    video_mode=1;assert(iq4_power_de_observe_116(&power_sample116)&&power_sample116.enabled);
    assert(state.enabled&&state.pair[0].used);video_mode=0;
    // Sampling a contended lock is one attempt, preserving output and state.
    assert(take());const Iq4PowerDe116 old_sample116=power_sample116;
    assert(!iq4_power_de_observe_116(&power_sample116)&&!memcmp(&old_sample116,&power_sample116,sizeof power_sample116));release();
    reset();
    names_survive_reboot();
    raw_only_output();
    reference_only();reset();enabled(true);for(unsigned n=0;n<20;++n)complete_pair(n);
    reset();enabled(true);complete_pair(0,1);complete_pair(1);complete_pair(2,2);complete_pair(3);
    reset();eligible=0;assert(!iq4_de_setting_on_ui_74(IQ4_DE_SAVE74,1));assert(!view().save);
    reset();enabled(true);assert(!iq4_de_setting_on_ui_74(IQ4_DE_KEEP_FIRST74,0)&&view().keep_first);
    assert(!iq4_de_setting_on_ui_74(IQ4_DE_KEEP_SECOND74,0)&&view().keep_second);
    reset();enabled();config_fail=1;assert(!iq4_de_setting_on_ui_74(IQ4_DE_OPACITY74,75));assert(view().opacity==50);
    reset();enabled();first(0x10000,1,1);assert(iq4_de_setting_on_ui_74(IQ4_DE_OPACITY74,75));assert(view().opacity==75);
    video_mode=1;assert(!view().enabled&&live_bytes==0);
    reset();enabled();iq4_de_capture_submit_native_74(0x10000,1);iq4_de_capture_ready_native_74(0x10100,8);
    assert(!view().overlay);iq4_de_capture_invalidated_native_74(0x10000);assert(live_bytes==0);
    reset();enabled();first(0x10000,1,1);iq4_de_capture_submit_native_74(0x10100,2);
    iq4_de_capture_submit_native_74(0x10100,3);iq4_de_preview_rgb_native_74(0x10100,preview,3,2,9);
    iq4_de_capture_ready_native_74(0x10100,3);assert(view().overlay&&view().first_index==3);
    reset();enabled(true);first(0x10000,1,1);auto c=capture(0x10000,1,99);identical=0;
    assert(!iq4_de_capture_begin_worker_74(&c));iq4_de_cancel_on_ui_74();assert(live_bytes==0);
    reset();enabled(true);first(0x10000,1,1);c=capture(0x10000,1,99);assert(iq4_de_capture_begin_worker_74(&c));
    uint8_t rgb[18]={};Iq4DeDerived74 d={};assert(!iq4_de_capture_rgb_worker_74(&c,rgb,3,2,&d));
    Iq4DeOutcome74 o={};iq4_de_capture_end_worker_74(&c,1,&o);
    iq4_de_capture_submit_native_74(0x10100,2);iq4_de_capture_policy_native_74(0x10100,2,0);
    iq4_de_capture_ready_native_74(0x10100,2);assert(live_bytes==0&&iq4_de_test_full_bytes74()==0);
    reset();enabled(true);first(0x10000,1,1);c=capture(0x10000,1,99);assert(iq4_de_capture_begin_worker_74(&c));
    allocation_fail=1;assert(!iq4_de_capture_rgb_worker_74(&c,rgb,3,2,&d));
    iq4_de_capture_end_worker_74(&c,1,&o);assert(live_bytes==0&&iq4_de_test_full_bytes74()==0);
    reset();enabled(true);first(0x10000,1,1);c=capture(0x10000,1,99);assert(iq4_de_capture_begin_worker_74(&c));
    iq4_de_capture_rgb_worker_74(&c,rgb,3,2,&d);iq4_de_capture_end_worker_74(&c,1,&o);
    iq4_de_capture_submit_native_74(0x10100,2);iq4_de_capture_ready_native_74(0x10100,2);
    c=capture(0x10100,2,100);assert(iq4_de_capture_begin_worker_74(&c));assert(iq4_de_capture_rgb_worker_74(&c,rgb,3,2,&d));
    iq4_de_cancel_on_ui_74();assert(live_bytes==18);o={1,1,1,0,2};iq4_de_capture_end_worker_74(&c,1,&o);assert(live_bytes==0);
    contention_end();reset();printf("PASS %u state groups; 24 clean composite pairs; actual thread completion contention; bounded identity/memory/cancellation/config/mode gates\n",groups);
}
