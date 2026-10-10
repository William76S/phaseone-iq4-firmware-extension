/* Original and fixed core, real threads; native/config ports are fixtures. */
#define IQ4_DE_CORE_HOST74
#ifndef DE_CORE_SOURCE
#define DE_CORE_SOURCE "core.cpp"
#endif
#include DE_CORE_SOURCE
#include <atomic>
#include <thread>
#include <cassert>
#include <cstdio>
static std::atomic<unsigned> visited{0},allow_exit{0},done{0},yields{0},allocated{0},freed{0};
extern "C" unsigned iq4_de_test_video74(){return 0;}
extern "C" void*iq4_de_test_alloc74(size_t n){void*p=malloc(n);if(p)++allocated;return p;}
extern "C" void iq4_de_test_free74(void*p){if(p)++freed;free(p);}
extern "C" void iq4_de_test_yield74(){++yields;std::this_thread::yield();}
extern "C" int iq4_de_test_identity74(uintptr_t,uint32_t){return 1;}
extern "C" int iq4_de_storage_eligible_on_ui_74(){return 1;}
extern "C" int iq4_stock_storage_effective_output_79(uint32_t*f,uint32_t*p,uint32_t*s){*f=2;*p=2;*s=1;return 1;}
extern "C" int iq4_de_retention_available_74(){return 0;}
extern "C" Iq4DeConfigResult74 iq4_de_config_load_74(Iq4DeConfig74*){return IQ4_DE_CONFIG_ABSENT74;}
extern "C" Iq4DeConfigResult74 iq4_de_config_save_74(const Iq4DeConfig74*){return IQ4_DE_CONFIG_OK74;}
static uint8_t pixels[192];
static void wait(std::atomic<unsigned>&a){for(unsigned k=0;k<10000000;++k){if(a.load())return;std::this_thread::yield();}assert(!"thread fixture timed out");}
static int visitor(void*,const uint8_t*p,uint32_t w,uint32_t h,uint32_t stride,uint32_t opacity){assert(p&&w==8&&h==8&&stride==24&&opacity==50);visited=1;wait(allow_exit);return 1;}
static Iq4DeCapture74 cap(uintptr_t n,unsigned k){Iq4DeCapture74 c={};c.node=n;c.ticket=k;c.index=k;c.format=2;c.jpeg_mask=2;c.generation=1;snprintf(c.base,sizeof c.base,"CF%06u",k);return c;}
int main(){unsigned groups=0;for(unsigned at_ready=0;at_ready<2;++at_ready){
 iq4_de_test_reset74();assert(iq4_de_setting_on_ui_74(IQ4_DE_SAVE74,1));assert(iq4_de_toggle_on_ui_74());
 iq4_de_capture_submit_native_74(0x1000,1);iq4_de_capture_policy_native_74(0x1000,1,1);iq4_de_preview_rgb_native_74(0x1000,pixels,8,8,24);iq4_de_capture_ready_native_74(0x1000,1);
 auto first=cap(0x1000,1);Iq4DeDerived74 out={};Iq4DeOutcome74 empty={};assert(iq4_de_capture_begin_worker_74(&first));assert(!iq4_de_capture_rgb_worker_74(&first,pixels,8,8,&out));iq4_de_capture_end_worker_74(&first,1,&empty);assert(state.full_bytes==sizeof pixels);
 if(at_ready){iq4_de_capture_submit_native_74(0x2000,2);iq4_de_capture_policy_native_74(0x2000,2,1);}
 visited=allow_exit=done=yields=0;
 std::thread ui([]{assert(iq4_de_preview_visit_on_ui_74(visitor,nullptr));});wait(visited);
 std::thread producer([&]{if(at_ready)iq4_de_capture_ready_native_74(0x2000,2);else iq4_de_capture_submit_native_74(0x2000,2);done=1;});
#ifdef DE_EXPECT_OLD
 wait(done);assert(!yields); // 74 drops the required producer while display owns the lock.
#else
 wait(yields);assert(!done); // 75 yields without claiming this is a camera/identity failure.
#endif
 allow_exit=1;ui.join();producer.join();
 if(!at_ready){iq4_de_capture_policy_native_74(0x2000,2,1);iq4_de_capture_ready_native_74(0x2000,2);}
 Iq4DeView74 v={};assert(iq4_de_view_74(&v));auto second=cap(0x2000,2);
#ifdef DE_EXPECT_OLD
 assert(v.error==1&&!iq4_de_capture_begin_worker_74(&second)&&!state.full_bytes);
#else
 assert(v.error==0&&iq4_de_capture_begin_worker_74(&second));assert(iq4_de_capture_rgb_worker_74(&second,pixels,8,8,&out)==1);Iq4DeOutcome74 good={1,1,1,0,2};iq4_de_capture_end_worker_74(&second,1,&good);assert(iq4_de_view_74(&v)&&!v.error&&!state.full_bytes);
#endif
 iq4_de_cancel_on_ui_74();assert(allocated==freed);++groups;
 }
#ifdef DE_EXPECT_OLD
 printf("PASS %u actual-thread old74 E_BUSY counterexamples; submit and ready dropped during active reference visitor\n",groups);
#else
 printf("PASS %u actual-thread repaired producer groups; composite completes; %u allocations=%u frees\n",groups,allocated.load(),freed.load());
#endif
}
