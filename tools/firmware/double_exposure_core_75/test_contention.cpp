/* Independent real-core thread interleavings. Device/config ports are explicit
 * fixtures; the mix wrapper only pauses, then invokes the real mix object. */
#define IQ4_DE_CORE_HOST74
#include "core.cpp"
#include <atomic>
#include <thread>
#include <cassert>
#include <cstdio>
static std::atomic<unsigned> pause_kind{0},entered{0},proceed{0},yield_count{0},finished{0},allocated{0},freed{0};
static std::atomic<unsigned> identity_fail{0};
static std::atomic<uint32_t> last_identity_number{UINT32_MAX};
static void barrier(unsigned kind){if(pause_kind.load()==kind){entered.store(1);while(!proceed.load())std::this_thread::yield();pause_kind.store(0);}}
extern "C" unsigned iq4_de_test_video74(){return 0;}
extern "C" void*iq4_de_test_alloc74(size_t n){void*p=malloc(n);if(p)allocated.fetch_add(1);barrier(1);return p;}
extern "C" void iq4_de_test_free74(void*p){if(p)freed.fetch_add(1);free(p);}
extern "C" void iq4_de_test_yield74(){yield_count.fetch_add(1);std::this_thread::yield();}
extern "C" int iq4_de_test_identity74(uintptr_t node,uint32_t number){last_identity_number=number;return node>=4096&&!identity_fail;}
extern "C" int iq4_de_storage_eligible_on_ui_74(){return 1;}
static uint32_t effective_format=2;
extern "C" int iq4_stock_storage_effective_output_79(uint32_t*f,uint32_t*p,uint32_t*s){*f=effective_format;*p=2;*s=1;return 1;}
extern "C" int iq4_de_retention_available_74(){return 0;}
extern "C" int iq4_de_retire_pair_on_ui_74(const Iq4DeCapture74*,const Iq4DeCapture74*,unsigned,unsigned){return 0;}
extern "C" Iq4DeConfigResult74 iq4_de_config_load_74(Iq4DeConfig74*){return IQ4_DE_CONFIG_ABSENT74;}
extern "C" Iq4DeConfigResult74 iq4_de_config_save_74(const Iq4DeConfig74*){return IQ4_DE_CONFIG_OK74;}
extern "C" int iq4_de_review_real_mix_74(const Iq4DoubleRgb24Input74*,const Iq4DoubleRgb24Input74*,const Iq4DoubleRgb24Output74*,uint32_t);
extern "C" int iq4_double_mix_rgb24_74(const Iq4DoubleRgb24Input74*a,const Iq4DoubleRgb24Input74*b,const Iq4DoubleRgb24Output74*d,uint32_t p){barrier(2);return iq4_de_review_real_mix_74(a,b,d,p);}
static uint8_t pixels[192];
static void arm(unsigned kind){entered=0;proceed=0;finished=0;pause_kind=kind;}
static void wait_for(std::atomic<unsigned>&v){for(unsigned n=0;n<10000000;++n){if(v.load())return;std::this_thread::yield();}assert(!"interleaving fixture timed out");}
static void wait_yield(unsigned before){for(unsigned n=0;n<10000000;++n){if(yield_count.load()>before)return;std::this_thread::yield();}assert(!"completion did not yield under contention");}
static void reset(bool save){iq4_de_cancel_on_ui_74();iq4_de_test_reset74();assert(allocated==freed);identity_fail=0;effective_format=2;if(save)assert(iq4_de_setting_on_ui_74(IQ4_DE_SAVE74,1));assert(iq4_de_toggle_on_ui_74());}
static void submit(uintptr_t node,uint32_t number,uint32_t index){iq4_de_capture_submit_native_74(node,number);iq4_de_capture_policy_native_74(node,number,1);iq4_de_preview_rgb_native_74(node,pixels,8,8,24);iq4_de_capture_ready_native_74(node,index);}
static Iq4DeCapture74 ticket(uintptr_t n,uint32_t index,uint64_t serial){Iq4DeCapture74 c={};c.node=n;c.ticket=serial;c.index=index;c.format=2;c.jpeg_mask=2;c.generation=1;strcpy(c.base,"IMG0001");return c;}
static Iq4DeCapture74 first(){submit(0x1000,1,1);auto c=ticket(0x1000,1,1);assert(iq4_de_capture_begin_worker_74(&c));Iq4DeDerived74 out={};assert(!iq4_de_capture_rgb_worker_74(&c,pixels,8,8,&out));Iq4DeOutcome74 o={};iq4_de_capture_end_worker_74(&c,1,&o);assert(iq4_de_test_full_bytes74()==sizeof pixels);return c;}
int main(){unsigned groups=0;
 // LV exit during a worker critical section must also disable the next pair.
 reset(true);assert(take());
 std::thread exit_lv([]{iq4_de_cancel_on_ui_74();});exit_lv.join();release();
 submit(0x1000,1,1);Iq4DeView74 disabled{};
 assert(iq4_de_view_74(&disabled)&&!disabled.enabled&&!disabled.overlay&&!disabled.error);
 assert(allocated==freed);groups++;
 // A terminal second-photo failure before RGB returns the first copy even
 // when Save was turned off for the next pair. A stale number cannot do so.
 reset(true);first();assert(iq4_de_setting_on_ui_74(IQ4_DE_SAVE74,0));
 uint32_t frozen=0;Iq4DeView74 budget{};
 assert(iq4_de_capacity_view_157(&budget,&frozen)&&!budget.save&&frozen==1);
 submit(0x2000,2,2);iq4_de_capture_failed_157(0x2000,2,999);
 assert(iq4_de_test_full_bytes74()==sizeof pixels);
 iq4_de_capture_failed_157(0x2000,2,2);
 assert(!iq4_de_test_full_bytes74()&&allocated==freed);
 assert(iq4_de_capacity_view_157(&budget,&frozen)&&!frozen);
 assert(iq4_de_setting_on_ui_74(IQ4_DE_SAVE74,1));first();
 assert(iq4_de_test_full_bytes74()==sizeof pixels);groups++;
 // Finish preview copy after UI lock contention, rather than dropping its lease.
 reset(false);iq4_de_capture_submit_native_74(0x1000,1);arm(1);
 std::thread preview([]{iq4_de_preview_rgb_native_74(0x1000,pixels,8,8,24);finished=1;});wait_for(entered);assert(take());unsigned y=yield_count.load();proceed=1;wait_yield(y);assert(!finished);release();preview.join();
 iq4_de_capture_ready_native_74(0x1000,1);Iq4DeView74 view={};assert(iq4_de_view_74(&view)&&view.overlay);groups++;
 // Preview copy sees second completion first: no revived closed-pair cache.
 reset(false);iq4_de_capture_submit_native_74(0x1000,1);arm(1);
 std::thread late_preview([]{iq4_de_preview_rgb_native_74(0x1000,pixels,8,8,24);});wait_for(entered);
 iq4_de_capture_ready_native_74(0x1000,1);iq4_de_capture_submit_native_74(0x2000,2);iq4_de_capture_ready_native_74(0x2000,2);proceed=1;late_preview.join();
 assert(iq4_de_view_74(&view)&&!view.overlay);for(const auto&p:state.pair)assert(!p.used);assert(allocated==freed);groups++;
 // Full-image copy completion retains/retires the exact allocation after waiting.
 reset(true);submit(0x1000,1,1);auto c1=ticket(0x1000,1,1);assert(iq4_de_capture_begin_worker_74(&c1));arm(1);
 std::thread full([&]{Iq4DeDerived74 d={};assert(!iq4_de_capture_rgb_worker_74(&c1,pixels,8,8,&d));finished=1;});wait_for(entered);assert(take());y=yield_count.load();proceed=1;wait_yield(y);assert(!finished);release();full.join();
 Iq4DeOutcome74 empty={};iq4_de_capture_end_worker_74(&c1,1,&empty);assert(iq4_de_test_full_bytes74()==sizeof pixels);groups++;
 // In-place mix completion plus worker end both wait through UI contention.
 submit(0x2000,2,2);auto c2=ticket(0x2000,2,2);assert(iq4_de_capture_begin_worker_74(&c2));Iq4DeDerived74 output={};arm(2);
 std::thread mixed([&]{assert(iq4_de_capture_rgb_worker_74(&c2,pixels,8,8,&output));finished=1;});wait_for(entered);assert(take());y=yield_count.load();proceed=1;wait_yield(y);assert(!finished);release();mixed.join();assert(output.rgb&&output.bytes==sizeof pixels);groups++;
 Iq4DeOutcome74 good={1,1,1,0,2};assert(take());finished=0;y=yield_count.load();std::thread end([&]{iq4_de_capture_end_worker_74(&c2,1,&good);finished=1;});wait_yield(y);assert(!finished);release();end.join();assert(!iq4_de_test_full_bytes74()&&allocated==freed);groups++;
 // Cancel during native encoder ownership: no early free, later end reclaims.
 reset(true);first();submit(0x2000,2,2);c2=ticket(0x2000,2,2);assert(iq4_de_capture_begin_worker_74(&c2));assert(iq4_de_capture_rgb_worker_74(&c2,pixels,8,8,&output));
 unsigned f=freed.load();iq4_de_cancel_on_ui_74();assert(freed==f);
 assert(iq4_de_capacity_view_157(&budget,&frozen)&&!budget.enabled&&frozen==1);
 volatile uint8_t still_live=output.rgb[0];(void)still_live;
 iq4_de_capture_end_worker_74(&c2,1,&good);
 assert(iq4_de_capacity_view_157(&budget,&frozen)&&!frozen);
 assert(!iq4_de_test_full_bytes74()&&allocated==freed);groups++;
 // Capture number zero is a value, and reused second-node address starts role0.
 reset(true);submit(0x1000,0,1);unsigned role=9;assert(find_node(0x1000,&role)&&role==0);
 c1=ticket(0x1000,1,1);assert(iq4_de_capture_begin_worker_74(&c1)&&last_identity_number==0);iq4_de_capture_end_worker_74(&c1,0,&empty);groups++;
 reset(true);iq4_de_capture_submit_native_74(0x1000,1);iq4_de_capture_submit_native_74(0x2000,2);iq4_de_capture_submit_native_74(0x2000,3);role=9;Pair*p=find_node(0x2000,&role);assert(p&&role==0&&p->shot[0].number==3);groups++;
 // An invalidated ready-but-unbound node cannot acquire a new JPEG ticket.
 reset(true);submit(0x1000,1,1);iq4_de_capture_invalidated_native_74(0x1000);c1=ticket(0x1000,1,1);assert(!iq4_de_capture_begin_worker_74(&c1));groups++;
 // First JPEG exists but the second ordinary shot has no JPEG receipt: retain
 // the preview until ready, then release the closed pair and full copy.
 reset(true);first();assert(iq4_de_view_74(&view)&&view.overlay);
 iq4_de_capture_submit_native_74(0x2000,2);iq4_de_capture_policy_native_74(0x2000,2,0);
 assert(!iq4_de_test_full_bytes74()&&iq4_de_view_74(&view)&&view.overlay);
 iq4_de_capture_ready_native_74(0x2000,2);for(const auto&p0:state.pair)assert(!p0.used);
 assert(iq4_de_view_74(&view)&&view.enabled&&!view.overlay&&allocated==freed);groups++;
 // Neither shot has a JPEG job. Preview/reference still appears on the first,
 // disappears on the second, and a third capture starts a fresh role0 pair.
 reset(true);iq4_de_capture_submit_native_74(0x1000,1);iq4_de_capture_policy_native_74(0x1000,1,0);
 iq4_de_preview_rgb_native_74(0x1000,pixels,8,8,24);iq4_de_capture_ready_native_74(0x1000,1);
 assert(iq4_de_view_74(&view)&&view.overlay);
 iq4_de_capture_submit_native_74(0x2000,2);iq4_de_capture_policy_native_74(0x2000,2,0);iq4_de_capture_ready_native_74(0x2000,2);
 for(const auto&p0:state.pair)assert(!p0.used);assert(allocated==freed);
 iq4_de_capture_submit_native_74(0x3000,3);role=9;p=find_node(0x3000,&role);assert(p&&role==0&&p->save);groups++;
 // A stale or mismatched policy notification must not disable this pair.
 reset(true);iq4_de_capture_submit_native_74(0x1000,1);iq4_de_capture_policy_native_74(0x1000,9,0);iq4_de_capture_policy_native_74(0x2000,1,0);
 role=9;p=find_node(0x1000,&role);assert(p&&p->save);groups++;
 // Core forwards the expected capture number to native identity validation;
 // failure must not attach a worker ticket or start borrowing pixel data.
 reset(true);submit(0x1000,19,1);identity_fail=1;c1=ticket(0x1000,1,1);
 assert(!iq4_de_capture_begin_worker_74(&c1)&&last_identity_number==19);
 role=9;p=find_node(0x1000,&role);assert(p&&!p->shot[0].worker);groups++;
 // A duplicate delivery during a copy must not allocate a second preview.
 reset(false);iq4_de_capture_submit_native_74(0x1000,1);arm(1);
 std::thread copying([]{iq4_de_preview_rgb_native_74(0x1000,pixels,8,8,24);});
 wait_for(entered);pause_kind=0;
 const auto before_duplicate=allocated.load();
 iq4_de_preview_rgb_native_74(0x1000,pixels,8,8,24);
 assert(allocated==before_duplicate);
 proceed=1;copying.join();iq4_de_capture_ready_native_74(0x1000,1);
 iq4_de_cancel_on_ui_74();assert(allocated==freed);++groups;
 // Cancellation while the preview allocation is outside the lock frees only
 // after that thread has completed its copy and returned the owner.
 reset(false);iq4_de_capture_submit_native_74(0x1000,1);arm(1);
 std::thread preview_cancel([]{iq4_de_preview_rgb_native_74(0x1000,pixels,8,8,24);});wait_for(entered);f=freed.load();
 iq4_de_cancel_on_ui_74();assert(freed==f);proceed=1;preview_cancel.join();assert(allocated==freed);groups++;
 // Cancellation during full copy leaves no reserved byte budget or stale pair.
 reset(true);submit(0x1000,1,1);c1=ticket(0x1000,1,1);assert(iq4_de_capture_begin_worker_74(&c1));arm(1);
 std::thread full_cancel([&]{Iq4DeDerived74 d={};assert(!iq4_de_capture_rgb_worker_74(&c1,pixels,8,8,&d));});wait_for(entered);f=freed.load();
 iq4_de_cancel_on_ui_74();assert(freed==f);proceed=1;full_cancel.join();iq4_de_capture_end_worker_74(&c1,1,&empty);
 assert(!iq4_de_test_full_bytes74()&&allocated==freed);groups++;
 // Cancellation during real in-place mixing prevents publication. The source
 // allocation remains live until the actual mix returns from its paused scope.
 reset(true);first();submit(0x2000,2,2);c2=ticket(0x2000,2,2);assert(iq4_de_capture_begin_worker_74(&c2));arm(2);
 std::thread mix_cancel([&]{Iq4DeDerived74 d={};assert(!iq4_de_capture_rgb_worker_74(&c2,pixels,8,8,&d)&&!d.rgb);});wait_for(entered);f=freed.load();
 iq4_de_cancel_on_ui_74();assert(freed==f);proceed=1;mix_cancel.join();iq4_de_capture_end_worker_74(&c2,1,&empty);
 assert(!iq4_de_test_full_bytes74()&&allocated==freed);groups++;
 // RAW-only takes effect while the first full copy owns its allocation. Keep
 // the preview and borrowed memory until that actual copy returns.
 reset(true);submit(0x1000,1,1);c1=ticket(0x1000,1,1);assert(iq4_de_capture_begin_worker_74(&c1));arm(1);
 std::thread raw_copy([&]{Iq4DeDerived74 d={};assert(!iq4_de_capture_rgb_worker_74(&c1,pixels,8,8,&d)&&!d.rgb);});wait_for(entered);
 f=freed.load();effective_format=0;assert(iq4_de_view_74(&view)&&!view.save&&view.overlay&&freed==f);
 assert(iq4_de_test_full_bytes74()==sizeof pixels);proceed=1;raw_copy.join();
 iq4_de_capture_end_worker_74(&c1,1,&empty);
 assert(!iq4_de_test_full_bytes74()&&iq4_de_view_74(&view)&&view.overlay&&!view.error);
 iq4_de_capture_submit_native_74(0x2000,2);iq4_de_capture_policy_native_74(0x2000,2,0);iq4_de_capture_ready_native_74(0x2000,2);
 assert(allocated==freed);groups++;
 // A format change during real mixing withdraws the output after the mix
 // returns. The source buffer stays live throughout the computation.
 reset(true);first();submit(0x2000,2,2);c2=ticket(0x2000,2,2);assert(iq4_de_capture_begin_worker_74(&c2));arm(2);
 std::thread raw_mix([&]{Iq4DeDerived74 d={};assert(!iq4_de_capture_rgb_worker_74(&c2,pixels,8,8,&d)&&!d.rgb);});wait_for(entered);
 f=freed.load();effective_format=0;assert(iq4_de_view_74(&view)&&!view.save&&freed==f);proceed=1;raw_mix.join();
 iq4_de_capture_end_worker_74(&c2,1,&empty);assert(!iq4_de_test_full_bytes74()&&allocated==freed);groups++;
 // Native encoding may already own a returned composite pointer. Dynamic
 // Save off cannot free it before the owning worker's completion callback.
 reset(true);first();submit(0x2000,2,2);c2=ticket(0x2000,2,2);assert(iq4_de_capture_begin_worker_74(&c2));assert(iq4_de_capture_rgb_worker_74(&c2,pixels,8,8,&output));
 f=freed.load();effective_format=0;assert(iq4_de_view_74(&view)&&!view.save&&freed==f);
 still_live=output.rgb[0];(void)still_live;iq4_de_capture_end_worker_74(&c2,1,&good);
 assert(!iq4_de_test_full_bytes74()&&allocated==freed);groups++;
 for(bool mixing:{true,false}){
  reset(true);first();submit(0x2000,2,2);c2=ticket(0x2000,2,2);
  assert(iq4_de_capture_begin_worker_74(&c2));Iq4DeDerived74 old{};
  std::thread mix;
  if(mixing){
   arm(2);mix=std::thread([&]{assert(!iq4_de_capture_rgb_worker_74(&c2,pixels,8,8,&old));});
   wait_for(entered);
  }else assert(iq4_de_capture_rgb_worker_74(&c2,pixels,8,8,&old)&&old.rgb);
  assert(iq4_de_toggle_on_ui_74()&&iq4_de_toggle_on_ui_74());
  submit(0x3000,3,3);
  if(mixing){proceed=1;mix.join();}
  iq4_de_capture_end_worker_74(&c2,1,mixing?&empty:&good);
  assert(iq4_de_view_74(&view)&&view.enabled&&view.overlay&&view.first_index==3&&
         view.phase==IQ4_DE_REFERENCE74&&!view.error&&!iq4_de_test_full_bytes74());
  iq4_de_cancel_on_ui_74();assert(allocated==freed);groups++;
 }
 iq4_de_cancel_on_ui_74();assert(allocated==freed);
 printf("{\"groups\":%u,\"allocations\":%u,\"frees\":%u,\"completion_yields\":%u,\"actual_threads\":true,\"device_ports_mocked\":true}\n",groups,allocated.load(),freed.load(),yield_count.load());
}
