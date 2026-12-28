/* The physical button and core hooks are exercised together. Only native
 * control painting, configuration and capture memory are host fixtures. */
#define IQ4_DE_CORE_HOST74
#include "../double_exposure_core_75/core.cpp"
#include <atomic>
#include <thread>
#include <cstdio>
#define IQ4_DE_QUICK_HOST74
#include "de_quick.cpp"
#include <cassert>
#include <cstdlib>
static bool checked;
static unsigned repaints;
static Quick q{};
extern "C" uintptr_t quick_test_word(uintptr_t){return 0;}
extern "C" bool quick_test_pins(){return true;}
extern "C" void *quick_test_new(size_t n){return calloc(1,n);}
extern "C" void quick_test_delete(void*p){free(p);}
extern "C" void quick_test_button_ctor(void*,int32_t,int32_t,bool){}
extern "C" void quick_test_button_dtor(void*){}
extern "C" Rect quick_test_background(void*,void*,const Rect*d,const Rect*){return *d;}
extern "C" void quick_test_icon_ctor(void*,int32_t,int32_t,void*,uint32_t,bool,const Color*,const Color*){}
extern "C" void quick_test_attach(void*,void*,int32_t,int32_t,uint32_t,int32_t){}
extern "C" void quick_test_stack_append(void*,void*){}
extern "C" void quick_test_detach(void*){}
extern "C" void quick_test_native_delete(void*p){free(p);}
extern "C" void quick_test_bind(void*,void*,uint64_t,unsigned){}
extern "C" void quick_test_visible(void*p,bool v){assert(p==q.check);checked=v;}
extern "C" void quick_test_invalidate(void*){++repaints;}
extern "C" void quick_test_fill(void*,const Rect*,const Rect*,const Color*){}
extern "C" void quick_test_popup_ctor(void*,void*,void*,uint32_t,bool){}
extern "C" void quick_test_popup_set(void*,void*){}
extern "C" void quick_test_popup_show(void*){}
extern "C" void quick_test_popup_close(void*){}
extern "C" void quick_test_popup_dtor(void*){}
extern "C" void iq4_capacity_ui_refresh_70(){}
extern "C" void iq4_de_settings_refresh_on_ui_74(){}
extern "C" void *iq4_de_settings_root_on_ui_74(){return nullptr;}
static bool tap(){
    q.check=&checked;q.observer={observer_table,&q};
    unsigned event=1;unsigned before=repaints;
    notification(&q.observer,q.button,&event,own_tag);
    assert(repaints>before);
    return checked;
}
static bool redraw(){
    Rect rect{0xb73b98,0,0,150,100};
    draw(&q,nullptr,&rect,&rect);
    return checked;
}
static std::atomic<unsigned> visited{0},allow_exit{0},yields{0},allocated{0},freed{0};
extern "C" unsigned iq4_de_test_video74(){return 0;}
extern "C" void*iq4_de_test_alloc74(size_t n){void*p=malloc(n);if(p)++allocated;return p;}
extern "C" void iq4_de_test_free74(void*p){if(p)++freed;free(p);}
extern "C" void iq4_de_test_yield74(){++yields;std::this_thread::yield();}
static std::atomic<bool> pause_identity;
static void wait(std::atomic<unsigned>&);
extern "C" int iq4_de_test_identity74(uintptr_t,uint32_t){
 if(pause_identity){visited=1;wait(allow_exit);}
 return 1;
}
extern "C" int iq4_de_storage_eligible_on_ui_74(){return 1;}
extern "C" int iq4_stock_storage_effective_output_79(uint32_t*f,uint32_t*p,uint32_t*s){*f=2;*p=2;*s=1;return 1;}
extern "C" int iq4_de_retention_available_74(){return 0;}
extern "C" Iq4DeConfigResult74 iq4_de_config_load_74(Iq4DeConfig74*){return IQ4_DE_CONFIG_ABSENT74;}
extern "C" Iq4DeConfigResult74 iq4_de_config_save_74(const Iq4DeConfig74*){return IQ4_DE_CONFIG_OK74;}
static uint8_t pixels[192];
static void wait(std::atomic<unsigned>&a){for(unsigned k=0;k<10000000;++k){if(a.load())return;std::this_thread::yield();}assert(!"thread fixture timed out");}
static Iq4DeCapture74 cap(uintptr_t n,unsigned k){Iq4DeCapture74 c={};c.node=n;c.ticket=k;c.index=k;c.format=2;c.jpeg_mask=2;c.generation=1;snprintf(c.base,sizeof c.base,"CF%06u",k);return c;}

int main(){
 for(bool close:{false,true}){
  iq4_de_test_reset74();q={};checked=false;
  assert(iq4_de_setting_on_ui_74(IQ4_DE_SAVE74,1)&&tap()&&redraw());
  iq4_de_capture_submit_native_74(0x1000,1);
  iq4_de_capture_policy_native_74(0x1000,1,1);
  iq4_de_preview_rgb_native_74(0x1000,pixels,8,8,24);
  iq4_de_capture_ready_native_74(0x1000,1);
  auto shot=cap(0x1000,1);
  visited=allow_exit=0;pause_identity=true;
  std::thread worker([&]{assert(iq4_de_capture_begin_worker_74(&shot));});
  wait(visited);
  assert(redraw());
  if(close)assert(!tap());
  assert(redraw()==!close);
  pause_identity=false;allow_exit=1;worker.join();
  Iq4DeView74 view{};assert(iq4_de_view_74(&view));
  assert(view.enabled==!close&&view.overlay==!close&&redraw()==!close);
  iq4_de_cancel_on_ui_74();
  Iq4DeOutcome74 outcome{};iq4_de_capture_end_worker_74(&shot,1,&outcome);
  assert(allocated==freed);
 }
 puts("PASS active DE button during worker ownership: redraw keeps state, tap cancels");
}
