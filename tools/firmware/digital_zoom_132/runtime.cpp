#include "zoom.h"
#include "../native_runtime_01/self_read.h"
#include "../f4_quick_control_62/ui.h"
#include <stddef.h>
#include <string.h>

namespace {
struct Rect {uintptr_t vt;int32_t x,y,w,h;};
static_assert(sizeof(Rect)==24,"native Rectangle return ABI");
struct View {uintptr_t lv,access,config;int32_t width,height;Rect bounds;Iq4ZoomRect132 crop;float fit;};
static unsigned selected,busy,fault;
#ifdef IQ4_DIGITAL_ZOOM_HOST132
extern "C" uintptr_t iq4_zoom_test_target132(uintptr_t);
extern "C" int iq4_zoom_test_pins132(void);
#endif
template<class F>static F native(uintptr_t pc){
#ifdef IQ4_DIGITAL_ZOOM_HOST132
 pc=iq4_zoom_test_target132(pc);
#endif
 return reinterpret_cast<F>(pc);
}
static bool read(uintptr_t p,void*out,size_t n){
 unsigned char again[32];return p>=4096&&n&&n<=sizeof again&&p<=UINTPTR_MAX-n&&
  iq4_native_self_read_01(nullptr,p,out,n)==1&&iq4_native_self_read_01(nullptr,p,again,n)==1&&!memcmp(out,again,n);
}
template<class T>static bool same(uintptr_t p,T value){T got{};return read(p,&got,sizeof got)&&got==value;}
static bool pins(){
#ifdef IQ4_DIGITAL_ZOOM_HOST132
 return iq4_zoom_test_pins132()==1;
#else
#include "pins.h"
 static unsigned checked;
 if(checked)return checked==1;
 unsigned char data[32];
 for(const auto&p:ZoomPins132)for(size_t off=0;off<p.bytes;off+=sizeof data){
  const size_t n=p.bytes-off<sizeof data?p.bytes-off:sizeof data;
  if(!read(p.va+off,data,n)||memcmp(data,p.data+off,n)){checked=2;return false;}
 }
 checked=1;return true;
#endif
}
static uint64_t pack(int32_t x,int32_t y){return uint32_t(x)|(uint64_t(uint32_t(y))<<32);}
static bool view(uintptr_t lv,unsigned mode,View*out){
 uintptr_t manager=0,queue=0,access=0,config=0,name=0;int32_t client=-1;
 uintptr_t owner[2]{};int32_t size[2]{};
 if(!lv||!pins()||!same<uintptr_t>(lv,0xb9a9d8)||!read(lv+0xb0,&manager,8)||
    !same<uintptr_t>(manager,0xb8f358))return false;
 queue=native<uintptr_t(*)()>(0x710b0c)();
 if(!same<uintptr_t>(queue,0xb91f48)||!same<uintptr_t>(manager+8,queue)||
    !read(lv+0x108,&access,8)||!read(access,owner,sizeof owner)||owner[0]!=0xc07da8||
    !read(lv+0x100,&client,4)||client<0||client>=5||
    !same<int32_t>(access+0xb0,client)||!read(access+0xb8+8*client,&name,8)||name!=0xb9a4e0)return false;
 config=native<uintptr_t(*)(uintptr_t)>(0x6b614c)(access);
 if(config!=owner[1]+0x4760||!read(config+4,size,sizeof size))return false;
 View v{};v.lv=lv;v.access=access;v.config=config;
 v.width=size[0];v.height=size[1];
 if(!iq4_digital_zoom_frame_132(mode,v.width,v.height,&v.crop))return false;
 v.bounds=native<Rect(*)(uintptr_t)>(0x4ab9d8)(lv);
 const bool valid=v.bounds.vt==0xb73b98&&v.bounds.w>0&&v.bounds.h>0&&v.bounds.w<=800&&v.bounds.h<=480;
 native<void(*)(Rect*)>(0x457ca4)(&v.bounds);
 if(!valid)return false;
 v.fit=iq4_digital_zoom_fit_132(&v.crop,v.bounds.w,v.bounds.h);
 if(!__builtin_isfinite(v.fit)||v.fit<0.25f||v.fit>100)return false;
 *out=v;return true;
}
static uint64_t limited_pan(const View&v,uint64_t p,float scale){
 const int32_t x=iq4_digital_zoom_axis_132((int32_t)p,v.width,v.crop.x,v.crop.w,v.bounds.w,scale);
 const int32_t y=iq4_digital_zoom_axis_132((int32_t)(p>>32),v.height,v.crop.y,v.crop.h,v.bounds.h,scale);
 return pack(x,y);
}
static void scale_original(uintptr_t lv,float s){native<void(*)(uintptr_t,float)>(0x520814)(lv,s);}
static void offset_original(uintptr_t offset,uint64_t p){native<void(*)(uintptr_t,uint64_t)>(0x4c4a10)(offset,p);}
static void pan_original(uintptr_t lv,uint64_t p){native<void(*)(uintptr_t,uint64_t)>(0x51e3d4)(lv,p);}
static void limits_original(uintptr_t lv,uint64_t limit){
 /* Stock 51f098/51f8a8 update this range BEFORE setting a new offset.
  * Stock 4c4ce8 clamps every offset into [-limit,0]; stale Native range 0
  * silently discards the negative translation needed to center a crop. */
 native<void(*)(uintptr_t,uint64_t)>(0x4c4b84)(lv+0x110,limit);
 /* On a transient read failure repeat only the readback. Never submit a
  * second native scale, limit or resolution request to obtain confirmation. */
 if(!same<uint64_t>(lv+0x120,limit)&&!same<uint64_t>(lv+0x120,limit))throw 150;
}
static void sync_limits(const View&v,float scale){
 if(!__builtin_isfinite(scale)||scale<0.25f||scale>100)throw 150;
 int32_t x=(int32_t)((float)v.width/scale)-v.bounds.w;
 int32_t y=(int32_t)((float)v.height/scale)-v.bounds.h;
 if(x<0)x=0;if(y<0)y=0;limits_original(v.lv,pack(x,y));
}
static void set_offset(const View&v,uint64_t p,float scale){
 sync_limits(v,scale);offset_original(v.lv+0x110,p);
 if(native<uint64_t(*)(uintptr_t)>(0x4c4ab4)(v.lv+0x110)!=p)throw 150;
}

}

extern "C" unsigned iq4_digital_zoom_mode_132(){return __atomic_load_n(&selected,__ATOMIC_ACQUIRE);}
extern "C" void iq4_digital_zoom_suspend_157(){
 if(iq4_digital_zoom_active_132())__atomic_store_n(&fault,1u,__ATOMIC_RELEASE);
}
extern "C" unsigned iq4_digital_zoom_active_132(){
 return !__atomic_load_n(&fault,__ATOMIC_ACQUIRE)&&!iq4_f4_mode_enabled_62()?iq4_digital_zoom_mode_132():0;
}
extern "C" float iq4_digital_zoom_limit_scale_132(void*p,float requested){
 const unsigned mode=iq4_digital_zoom_active_132();
 if(!mode||!__builtin_isfinite(requested)||requested<0.25f)return requested;
 try{
  View v;
  if(view((uintptr_t)p,mode,&v)||view((uintptr_t)p,mode,&v))
   return requested>v.fit?v.fit:requested;
 }catch(...){}
 // Stock scale passes through unchanged. The paired offset and draw
 // callbacks must not apply crop geometry to an unverified scale.
 if(p&&mode==iq4_digital_zoom_mode_132())__atomic_store_n(&fault,1u,__ATOMIC_RELEASE);
 return requested;
}
extern "C" void iq4_digital_zoom_scale_132(void*p,float requested){
 const uintptr_t lv=(uintptr_t)p;const float actual=iq4_digital_zoom_limit_scale_132(p,requested);
 scale_original(lv,actual);
 const unsigned mode=iq4_digital_zoom_active_132();
 if(mode)try{
  View v;
  if(!view(lv,mode,&v)&&!view(lv,mode,&v))throw 157;
  if(requested>=v.fit)set_offset(v,limited_pan(v,0,actual),actual);
  else sync_limits(v,actual);
 }catch(...){
  if(mode==iq4_digital_zoom_mode_132())__atomic_store_n(&fault,1u,__ATOMIC_RELEASE);
 }
}
extern "C" int iq4_digital_zoom_restore_fit_157(void*p,float requested,float*applied){
 if(!p||!applied||p!=iq4_f4_current_lv_on_ui_62()||!__builtin_isfinite(requested)||
    requested<0.25f||requested>100)return 0;
 const uintptr_t lv=(uintptr_t)p;
 const unsigned mode=iq4_digital_zoom_active_132();
 try{
  View v{};float actual=requested;
  if(mode){
   if(!view(lv,mode,&v))throw 157;
   if(actual>v.fit)actual=v.fit;
  }
  scale_original(lv,actual);
  if(p!=iq4_f4_current_lv_on_ui_62()||mode!=iq4_digital_zoom_active_132())throw 157;
  if(mode){
   set_offset(v,limited_pan(v,0,actual),actual);
  }else if(iq4_f4_mode_enabled_62()){
   /* Both the stock loupe and an extension format crop can leave a
    * negative offset. Full-frame video uses the factory center. */
   if(!pins())return 0;
   const auto get=native<uint64_t(*)(uintptr_t)>(0x4c4ab4);
   if(get(lv+0x110)!=0){
    offset_original(lv+0x110,0);
    if(get(lv+0x110)!=0)return 0;
   }
  }
  if(!same<float>(lv+0x190,actual))throw 157;
  *applied=actual;return 1;
 }catch(...){
  if(mode&&mode==iq4_digital_zoom_mode_132())__atomic_store_n(&fault,1u,__ATOMIC_RELEASE);
  return 0;
 }
}
extern "C" void iq4_digital_zoom_pan_132(void*p,uint64_t requested){
 const uintptr_t lv=(uintptr_t)p;uint64_t actual=requested;
 if(iq4_digital_zoom_active_132())try{
  View v;float scale=0;
  if(view(lv,iq4_digital_zoom_active_132(),&v)&&read(lv+0x190,&scale,4)){
   actual=limited_pan(v,requested,scale);
   sync_limits(v,scale);
   /* Preserve an already-correct native animation target during pan. Only
    * fit/mode changes intentionally stop animation via set_offset. */
   if(native<uint64_t(*)(uintptr_t)>(0x4c4ab4)(lv+0x110)!=actual)
    offset_original(lv+0x110,actual);
  }
 }catch(...){}
 pan_original(lv,actual);
}
extern "C" void iq4_digital_zoom_initial_offset_132(void*p,uint64_t requested){
 const uintptr_t object=(uintptr_t)p;uint64_t actual=requested;
 const unsigned mode=object>=0x110?iq4_digital_zoom_active_132():0;
 bool centered=false;
 if(mode)try{
  View v;const uintptr_t lv=object-0x110;
  if(view(lv,mode,&v)||view(lv,mode,&v)){
   sync_limits(v,v.fit);actual=limited_pan(v,requested,v.fit);centered=true;
  }
 }catch(...){}
 offset_original(object,actual);
 if(mode){
  try{centered=centered&&native<uint64_t(*)(uintptr_t)>(0x4c4ab4)(object)==actual;}
  catch(...){centered=false;}
  if(!centered&&mode==iq4_digital_zoom_mode_132())__atomic_store_n(&fault,1u,__ATOMIC_RELEASE);
 }
}
extern "C" int iq4_digital_zoom_set_on_ui_132(unsigned mode){
 if(mode>=IQ4_ZOOM_COUNT132||iq4_f4_mode_enabled_62()||__atomic_exchange_n(&busy,1u,__ATOMIC_ACQUIRE))return 0;
 struct Release{~Release(){__atomic_store_n(&busy,0u,__ATOMIC_RELEASE);}} release;
 const unsigned old=iq4_digital_zoom_mode_132(),old_fault=__atomic_load_n(&fault,__ATOMIC_ACQUIRE);
 const uintptr_t lv=(uintptr_t)iq4_f4_current_lv_on_ui_62();
 uint8_t running=0;
 if(!lv||(read(lv+0x104,&running,1)&&!running)){
  __atomic_store_n(&fault,0u,__ATOMIC_RELEASE);__atomic_store_n(&selected,mode,__ATOMIC_RELEASE);return 1;
 }
 View v;float old_scale=0,normal=0;uint64_t old_offset=0,old_limits=0;bool changed=false;
 try{
  if(!read(lv+0x120,&old_limits,8)||running!=1||!same<uint8_t>(lv+0xd69,1)||!same<uint8_t>(lv+0x1c0,0)||
     !same<uintptr_t>(lv+0x188,0)||!view(lv,mode,&v)||!read(lv+0x190,&old_scale,4)||
     !read(lv+0x194,&normal,4)||!__builtin_isfinite(normal)||normal<0.25f||normal>100)return 0;
  old_offset=native<uint64_t(*)(uintptr_t)>(0x4c4ab4)(lv+0x110);
  changed=true;
  __atomic_store_n(&fault,0u,__ATOMIC_RELEASE);__atomic_store_n(&selected,mode,__ATOMIC_RELEASE);
  const float wanted=mode?v.fit:normal;
  scale_original(lv,wanted);
  const uint64_t offset=mode?limited_pan(v,0,wanted):0;
  if(mode)set_offset(v,offset,wanted);else{limits_original(lv,0);offset_original(lv+0x110,0);}
  pan_original(lv,offset);
  if(!same<float>(lv+0x190,wanted))throw 132;
  iq4_f4_ui_refresh_on_ui_62();return 1;
 }catch(...){
  if(!changed)return 0;
  __atomic_store_n(&fault,old_fault,__ATOMIC_RELEASE);
  __atomic_store_n(&selected,old,__ATOMIC_RELEASE);
  try{if(view(lv,old,&v)){
   scale_original(lv,old_scale);limits_original(lv,old_limits);offset_original(lv+0x110,old_offset);pan_original(lv,old_offset);
   if(same<float>(lv+0x190,old_scale))return 0;
  }}catch(...){}
  __atomic_store_n(&fault,1u,__ATOMIC_RELEASE);return 0;
 }
}
