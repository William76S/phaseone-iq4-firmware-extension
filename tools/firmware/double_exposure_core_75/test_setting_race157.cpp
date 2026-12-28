#define IQ4_DE_CORE_HOST74
#include "core.cpp"
#include <atomic>
#include <unistd.h>
#include <thread>
#include <cstdio>
#include <cassert>
#include <chrono>
static std::atomic<int> pauseAt{},entered{},resumeWorker{},startWorker{};
static void waitFlag(std::atomic<int>& flag) {
    auto until=std::chrono::steady_clock::now()+std::chrono::seconds(5);
    while(!flag) {assert(std::chrono::steady_clock::now()<until); std::this_thread::yield();}
}
static void barrier(int n) {
    if(pauseAt==n) {entered=1;waitFlag(resumeWorker);pauseAt=0;}
}
extern "C" {
const char *iq4_de_config_test_root=".";
int iq4_de_config_test_ubifs=1;
int iq4_de_config_test_fault(unsigned op) {
    if(op==6 && pauseAt==2 && !startWorker) {startWorker=1; waitFlag(entered);}
    return 0;
}
unsigned iq4_de_test_video74(){return 0;}
void* iq4_de_test_alloc74(size_t n){barrier(1);return malloc(n);}
void iq4_de_test_free74(void*p){free(p);}
void iq4_de_test_yield74(){if(pauseAt==2)resumeWorker=1;std::this_thread::yield();}
int iq4_de_test_identity74(uintptr_t node,uint32_t){barrier(2);return node>=4096;}
int iq4_de_storage_eligible_on_ui_74(){return 1;}
int iq4_stock_storage_effective_output_79(uint32_t*f,uint32_t*p,uint32_t*s){*f=2;*p=2;*s=1;return 1;}
}
static void init(){
    iq4_de_test_reset74();
    Iq4DeConfig74 cfg={7,50,1}; assert(iq4_de_config_save_74(&cfg)==IQ4_DE_CONFIG_OK74);
    assert(iq4_de_toggle_on_ui_74());entered=0;resumeWorker=0;startWorker=0;
}
static uint8_t white[192],black[192];
static Iq4DeCapture74 submit(unsigned n){
    uintptr_t node=0x1000*n;
    iq4_de_capture_submit_native_74(node,n);iq4_de_capture_policy_native_74(node,n,1);
    iq4_de_preview_rgb_native_74(node,white,8,8,24);iq4_de_capture_ready_native_74(node,n);
    Iq4DeCapture74 c={};c.node=node;c.ticket=n;c.index=n;c.format=2;c.jpeg_mask=2;c.generation=1;
    snprintf(c.base,sizeof(c.base),"IMG%06u",n);return c;
}
static int visitor(void*,const uint8_t*,uint32_t,uint32_t,uint32_t,uint32_t opacity){return opacity;}
static void opacityTest(bool overlap) {
    init();auto c1=submit(1);assert(iq4_de_capture_begin_worker_74(&c1));
    Iq4DeDerived74 d{};Iq4DeOutcome74 o{};
    if(overlap) pauseAt=1;
    std::thread w([&]{assert(!iq4_de_capture_rgb_worker_74(&c1,white,8,8,&d));iq4_de_capture_end_worker_74(&c1,1,&o);});
    if(overlap)waitFlag(entered);else w.join();
    assert(iq4_de_setting_on_ui_74(IQ4_DE_OPACITY74,100));
    if(overlap){resumeWorker=1;w.join();}
    Iq4DeConfig74 cfg{};assert(iq4_de_config_load_74(&cfg)==IQ4_DE_CONFIG_OK74);
    int overlay=iq4_de_preview_visit_on_ui_74(visitor,nullptr);
    auto c2=submit(2);
    if(overlap){
        // The first pair no longer owns the guide. A new adjustment can
        // affect the next image but must not reach this queued composite.
        assert(iq4_de_setting_on_ui_74(IQ4_DE_OPACITY74,25));
        Iq4DeConfig74 next{};assert(!iq4_de_config_load_74(&next)&&next.opacity==25);
    }
    assert(iq4_de_capture_begin_worker_74(&c2));
    assert(iq4_de_capture_rgb_worker_74(&c2,black,8,8,&d));
    assert(cfg.opacity==100&&overlay==100&&d.rgb[0]==255);
    printf("opacity during_copy=%d disk=%u overlay=%d composite_byte=%d\n",overlap,cfg.opacity,overlay,d.rgb[0]);
    Iq4DeOutcome74 done={1,1,1,0,2};iq4_de_capture_end_worker_74(&c2,1,&done);assert(!iq4_de_test_full_bytes74());
}
static void saveTest(bool overlap) {
    init();auto c=submit(1);
    if(overlap)pauseAt=2;else startWorker=1;
    std::thread w([&]{waitFlag(startWorker);assert(iq4_de_capture_begin_worker_74(&c));});
    if(!overlap)w.join();
    int accepted=iq4_de_setting_on_ui_74(IQ4_DE_SAVE74,0);
    if(overlap){resumeWorker=1;w.join();}
    Iq4DeDerived74 d{};assert(!iq4_de_capture_rgb_worker_74(&c,white,8,8,&d));
    Iq4DeOutcome74 o{};iq4_de_capture_end_worker_74(&c,1,&o);
    assert(iq4_de_toggle_on_ui_74()&&iq4_de_toggle_on_ui_74());
    Iq4DeView74 v{};assert(iq4_de_view_74(&v));Iq4DeConfig74 cfg{};assert(iq4_de_config_load_74(&cfg)==IQ4_DE_CONFIG_OK74);
    auto c2=submit(2);int next=iq4_de_capture_begin_worker_74(&c2);
    if(next)iq4_de_capture_end_worker_74(&c2,0,&o);
    iq4_de_test_reset74();assert(iq4_de_toggle_on_ui_74());Iq4DeView74 reboot{};assert(iq4_de_view_74(&reboot));
    assert(accepted==1&&!(cfg.flags&1)&&!v.save&&!next&&!reboot.save);
    printf("save_off during_worker=%d accepted=%d disk_save=%u reenabled_save=%u next_pair_began=%d reboot_save=%u\n",overlap,accepted,cfg.flags&1,v.save,next,reboot.save);
}
int main(){
    char root[]="/tmp/iq4-de-race-XXXXXX";
    assert(mkdtemp(root)&&!chdir(root));
    memset(white,255,sizeof(white));
    opacityTest(false);opacityTest(true);
    saveTest(false);saveTest(true);
    iq4_de_test_reset74();
    assert(!unlink("iq4-double-exposure.cfg")&&!unlink("iq4-double-exposure.cfg.bak"));
    assert(!chdir("/")&&!rmdir(root));
}
