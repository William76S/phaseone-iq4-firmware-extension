#include "../f4_resolution_66/resolution.h"
#include "../f4_quick_control_62/ui.h"
#include "../native_runtime_01/self_read.h"
#include "../digital_zoom_132/zoom.h"
extern "C" {
#include "../f4_native_stop_06/liveness.h"
}
#include "../f4_resolution_66/pins.h"
#include <string.h>
extern "C" { __attribute__((visibility("hidden"))) unsigned iq4_f4_resolution_high_66; }
static int rd(uintptr_t p,void*out,size_t n){return p>=4096&&p<=UINTPTR_MAX-n&&iq4_native_self_read_01(0,p,out,n)==1;}
static int pins(void){unsigned char b[64];for(const auto&p:iq4_f4_resolution_pins_65){for(size_t i=0;i<p.length;i+=sizeof b){size_t n=p.length-i;if(n>sizeof b)n=sizeof b;if(!rd(p.va+i,b,n)||memcmp(b,p.bytes+i,n))return 0;}}return 1;}
struct Owner{uintptr_t lv,access,engine;int32_t client;};
static int owner(void*source,Owner*out){
 if(!iq4_f4_source_is_ui_02(source)||iq4_f4_source_native_owned_on_ui_06(source)!=1)return 0;
 Owner x={};uintptr_t vt=0,name=0;int32_t active=-1;uint8_t running=0;
 x.lv=(uintptr_t)iq4_f4_current_lv_on_ui_62();
 if(!rd(x.lv,&vt,8)||vt!=0xb9a9d8||!rd(x.lv+0x104,&running,1)||running!=1||!rd(x.lv+0x108,&x.access,8)||!rd(x.access,&vt,8)||vt!=0xc07da8||
    !rd(x.access+8,&x.engine,8)||!rd(x.lv+0x100,&x.client,4)||x.client<0||x.client>=5||!rd(x.access+0xb0,&active,4)||active!=x.client||
    !rd(x.access+0xb8+8*(unsigned)x.client,&name,8)||name!=0xb9a4e0)return 0;
 *out=x;return 1;
}
static int same(const Owner&a,const Owner&b){return a.lv==b.lv&&a.access==b.access&&a.engine==b.engine&&a.client==b.client;}
extern "C" unsigned iq4_f4_resolution_requested_66(void){return __atomic_load_n(&iq4_f4_resolution_high_66,__ATOMIC_ACQUIRE);}
extern "C" void iq4_f4_resolution_forget_on_ui_66(void){__atomic_store_n(&iq4_f4_resolution_high_66,0,__ATOMIC_RELEASE);}
extern "C" int iq4_f4_resolution_request_on_ui_66(void*source,unsigned high){
 if(!source||high>1)return IQ4_F4_SRC_REJECTED;
 if(!iq4_f4_source_is_ui_02(source))return IQ4_F4_SRC_REJECTED;
 int fence=iq4_f4_source_fence_02(source);
 if(fence==IQ4_F4_SRC_PENDING)return IQ4_F4_SRC_PENDING;
 struct Restore157 {
  bool needed;
  ~Restore157(){if(needed)iq4_digital_zoom_suspend_157();}
 } restore{!high};
 if(fence!=IQ4_F4_SRC_OK)return IQ4_F4_SRC_HOLD;
 Owner o,again;if(!owner(source,&o)||!pins())return IQ4_F4_SRC_REJECTED;
 uintptr_t config=0;uint64_t old_size=0;uint32_t width=0,height=0,baseline=0;bool changed=false;
 alignas(8) unsigned char rect[24]={};bool constructed=false;
 try {
  config=((uintptr_t(*)(uintptr_t))0x6b614c)(o.access);
  if(config!=o.engine+0x4760)return IQ4_F4_SRC_REJECTED;
  auto sample=[&](){
   return rd(config+4,&width,4)&&rd(config+8,&height,4)&&
          rd(config+0x58,&old_size,8)&&rd(o.lv+0x194,&baseline,4);
  };
  // Retry only read-only input collection with the same owner. Do not
  // re-enter the native configuration, resume or fit operations.
  if(!sample()&&(!owner(source,&again)||!same(o,again)||!sample()))return IQ4_F4_SRC_REJECTED;
  if(!width||!height||width>65535||height>65535||baseline<0x3e800000u||baseline>0x42c80000u||
     !owner(source,&again)||!same(o,again))return IQ4_F4_SRC_REJECTED;
  /* Exact native unzoom recipe: original Rectangle full sensor ROI, native
   * pending Size, owner-gated SetConfig(bool1), original Resume. */
  ((void(*)(void*,int32_t,int32_t,int32_t,int32_t))0x457cf0)(rect,0,0,(int32_t)width,(int32_t)height);constructed=true;
  uint64_t desired=((uint64_t)(high?768:480)<<32)|(high?1024u:640u);
  if(!owner(source,&again)||!same(o,again)){((void(*)(void*))0x457ca4)(rect);return IQ4_F4_SRC_REJECTED;}
  memcpy((void*)(config+0x58),&desired,8);changed=true;
  if(!((bool(*)(uintptr_t,int32_t,void*,uint32_t,bool))0x6b639c)(o.access,o.client,rect,high?1024u:640u,true)){
   ((void(*)(void*))0x457ca4)(rect);constructed=false;
   if(!owner(source,&again)||!same(o,again))return IQ4_F4_SRC_HOLD;
   memcpy((void*)(config+0x58),&old_size,8);return IQ4_F4_SRC_REJECTED;
  }
  ((void(*)(void*))0x457ca4)(rect);constructed=false;
  if(!owner(source,&again)||!same(o,again)||!((bool(*)(uintptr_t,int32_t))0x6b6698)(o.access,o.client))return IQ4_F4_SRC_HOLD;
  /* Reset original zoom display/current fit via its native setter. The
   * baseline remains factory640x480-derived, as in the proven65 display. */
  float scale;memcpy(&scale,&baseline,4);
  float expected_scale;
  if(!iq4_digital_zoom_restore_fit_157((void*)o.lv,scale,&expected_scale))return IQ4_F4_SRC_HOLD;
  uint32_t expected_bits;memcpy(&expected_bits,&expected_scale,4);
  uint64_t observed=0;uint32_t actual_scale=0;
  if(!owner(source,&again)||!same(o,again)||!rd(config+0x58,&observed,8)||observed!=desired||!rd(o.lv+0x190,&actual_scale,4)||actual_scale!=expected_bits)return IQ4_F4_SRC_HOLD;
  restore.needed=false;
  __atomic_store_n(&iq4_f4_resolution_high_66,high,__ATOMIC_RELEASE);return IQ4_F4_SRC_OK;
 }catch(...){
  /* Unknown native execution never retries or pretends to restore state. */
  (void)constructed;return changed?IQ4_F4_SRC_HOLD:IQ4_F4_SRC_REJECTED;
 }
}
