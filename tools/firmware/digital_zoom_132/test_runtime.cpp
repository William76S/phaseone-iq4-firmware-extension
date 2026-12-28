#define IQ4_DIGITAL_ZOOM_HOST132
#include "runtime.cpp"
#include <cassert>
#include <cstdio>
#include <vector>
#include <stdexcept>

static std::vector<unsigned char> l(0x1500),m(0x200),q(0x300),a(0x300),e(0x4800);
static uint64_t offset,limit;
static unsigned video,scale_calls,pan_calls,offset_calls,refresh_calls;
static bool valid_pins=true,valid_thread=true,throw_pan=false;
static unsigned limit_failures157,drop_scale_after_pan157;
static unsigned width_failures157;
static bool drop_rollback157;
template<class T>static void put(std::vector<unsigned char>&v,size_t off,T x){memcpy(v.data()+off,&x,sizeof x);}
extern "C" int iq4_native_self_read_01(void*,uintptr_t p,void*out,size_t n){
 if(width_failures157&&p==uintptr_t(e.data())+0x4764&&(n==4||n==8)){--width_failures157;return 0;}
 if(limit_failures157&&p==uintptr_t(l.data())+0x120&&n==8){--limit_failures157;return 0;}
 if(drop_scale_after_pan157&&drop_scale_after_pan157==pan_calls&&p==uintptr_t(l.data())+0x190&&n==4){
  drop_scale_after_pan157=0;return 0;
 }
 if(drop_rollback157&&!drop_scale_after_pan157&&p==uintptr_t(l.data())+0xb0&&n==8){
  drop_rollback157=false;return 0;
 }
 for(auto*v:{&l,&m,&q,&a,&e})if(p>=uintptr_t(v->data())&&n<=v->size()&&p-uintptr_t(v->data())<=v->size()-n){memcpy(out,(void*)p,n);return 1;}
 return 0;
}
extern "C" unsigned iq4_f4_mode_enabled_62(){return video;}
extern "C" void*iq4_f4_current_lv_on_ui_62(){return l.data();}
extern "C" void iq4_f4_ui_refresh_on_ui_62(){++refresh_calls;}
extern "C" int iq4_zoom_test_pins132(){return valid_pins;}
static uintptr_t current(){return valid_thread?uintptr_t(q.data()):0;}
static uintptr_t config(uintptr_t p){assert(p==uintptr_t(a.data()));return uintptr_t(e.data())+0x4760;}
static Rect bounds(uintptr_t p){assert(p==uintptr_t(l.data()));return {0xb73b98,0,0,800,480};}
static void destruct(Rect*p){assert(p->vt==0xb73b98);}
static void scale(uintptr_t p,float v){assert(p==uintptr_t(l.data()));++scale_calls;put(l,0x190,v);}
static uint64_t clipped(uint64_t p){int32_t x=(int32_t)p,y=(int32_t)(p>>32),mx=(int32_t)limit,my=(int32_t)(limit>>32);if(x< -mx)x= -mx;if(x>0)x=0;if(y< -my)y= -my;if(y>0)y=0;return pack(x,y);}
static void translate(uintptr_t p,uint64_t v){assert(p==uintptr_t(l.data())+0x110);++offset_calls;offset=clipped(v);}
static void bounds_limit(uintptr_t p,uint64_t v){assert(p==uintptr_t(l.data())+0x110);limit=v;put(l,0x120,v);offset=clipped(offset);}
static void pan(uintptr_t p,uint64_t v){assert(p==uintptr_t(l.data()));++pan_calls;assert(v==offset);if(throw_pan){throw_pan=false;throw std::runtime_error("native test failure");}}
static uint64_t translation(uintptr_t p){assert(p==uintptr_t(l.data())+0x110);return offset;}
extern "C" uintptr_t iq4_zoom_test_target132(uintptr_t pc){
 switch(pc){case 0x710b0c:return uintptr_t(current);case 0x6b614c:return uintptr_t(config);
 case 0x4ab9d8:return uintptr_t(bounds);case 0x457ca4:return uintptr_t(destruct);
 case 0x520814:return uintptr_t(scale);case 0x4c4a10:return uintptr_t(translate);
 case 0x4c4b84:return uintptr_t(bounds_limit);case 0x51e3d4:return uintptr_t(pan);case 0x4c4ab4:return uintptr_t(translation);default:assert(false);return 0;}
}
static void init(){
 for(auto*v:{&l,&m,&q,&a,&e})memset(v->data(),0,v->size());
 selected=busy=fault=video=scale_calls=pan_calls=offset_calls=refresh_calls=0;
 valid_pins=valid_thread=true;throw_pan=false;offset=limit=0;
 put(l,0,uintptr_t(0xb9a9d8));put(l,0xb0,uintptr_t(m.data()));put(l,0x108,uintptr_t(a.data()));
 put(l,0x100,int32_t(0));put(l,0x104,uint8_t(1));put(l,0xd69,uint8_t(1));put(l,0x190,22.f);put(l,0x194,22.f);
 put(m,0,uintptr_t(0xb8f358));put(m,8,uintptr_t(q.data()));put(q,0,uintptr_t(0xb91f48));
 put(a,0,uintptr_t(0xc07da8));put(a,8,uintptr_t(e.data()));put(a,0xb0,int32_t(0));put(a,0xb8,uintptr_t(0xb9a4e0));
 put(e,0x4764,int32_t(14204));put(e,0x4768,int32_t(10652));
}
int main(){
 init();auto engine_before=e;
 for(unsigned mode=1;mode<IQ4_ZOOM_COUNT132;++mode){
  Iq4ZoomRect132 r;assert(iq4_digital_zoom_frame_132(mode,14204,10652,&r));
  assert(!(r.x&1)&&!(r.y&1)&&r.x*2+r.w==14204&&r.y*2+r.h==10652);
  assert(iq4_digital_zoom_set_on_ui_132(mode));assert(iq4_digital_zoom_active_132()==mode);
  float z;memcpy(&z,l.data()+0x190,4);assert(z==iq4_digital_zoom_fit_132(&r,800,480));
  const int32_t fx=(int32_t)((float)14204/z),fy=(int32_t)((float)10652/z);
  assert((int32_t)limit==(fx>800?fx-800:0)&&(int32_t)(limit>>32)==(fy>480?fy-480:0));
  const float cx=(r.x+r.w*.5f)/z+(int32_t)offset+(fx<800?(800-fx)/2:0);
  const float cy=(r.y+r.h*.5f)/z+(int32_t)(offset>>32)+(fy<480?(480-fy)/2:0);
  assert(cx>399&&cx<401&&cy>239&&cy<241);
  assert(e==engine_before); // Extension never edits the native sensor/config object.
  bounds_limit(uintptr_t(l.data())+0x110,0); // Stock fit/reset can clear limits later.
  iq4_digital_zoom_scale_132(l.data(),22);memcpy(&z,l.data()+0x190,4);assert(z<22);
  iq4_digital_zoom_initial_offset_132(l.data()+0x110,0);uint64_t centered=offset;
  bounds_limit(uintptr_t(l.data())+0x110,0);assert(!offset);
  iq4_digital_zoom_pan_132(l.data(),0);assert(offset==centered);
  iq4_digital_zoom_pan_132(l.data(),pack(900000,-900000));assert(offset==centered);
  iq4_digital_zoom_scale_132(l.data(),1);iq4_digital_zoom_pan_132(l.data(),pack(900000,-900000));
  assert((int32_t)offset==-r.x&&(int32_t)(offset>>32)==480-r.y-r.h);
  video=1;assert(!iq4_digital_zoom_active_132()&&!iq4_digital_zoom_set_on_ui_132(0));
  iq4_digital_zoom_scale_132(l.data(),22);assert(same<float>(uintptr_t(l.data())+0x190,22.f));
  iq4_digital_zoom_initial_offset_132(l.data()+0x110,0);assert(!offset);
  video=0;
  unsigned scales_before=scale_calls,translations_before=offset_calls;
  limit_failures157=1;float applied=0;
  assert(iq4_digital_zoom_restore_fit_157(l.data(),22,&applied)&&applied==z&&offset==centered);
  assert(!limit_failures157&&scale_calls==scales_before+1&&offset_calls==translations_before+1);
  video=1;assert(iq4_digital_zoom_restore_fit_157(l.data(),22,&applied)&&!offset&&applied==22);
  video=0;limit_failures157=2;
  assert(!iq4_digital_zoom_restore_fit_157(l.data(),22,&applied)&&!limit_failures157);
  assert(!iq4_digital_zoom_active_132()&&iq4_digital_zoom_set_on_ui_132(mode)&&offset==centered);
 }
 assert(iq4_digital_zoom_set_on_ui_132(0)&&!offset&&!limit&&same<float>(uintptr_t(l.data())+0x190,22.f));
 /* A stock magnified view may have a pan even when extension zoom is Off. */
 bounds_limit(uintptr_t(l.data())+0x110,pack(1200,800));
 translate(uintptr_t(l.data())+0x110,pack(-600,-400));assert(offset);
 video=1;float native_fit=0;
 assert(iq4_digital_zoom_restore_fit_157(l.data(),22,&native_fit)&&native_fit==22&&!offset);
 const unsigned already_centered=offset_calls;
 assert(iq4_digital_zoom_restore_fit_157(l.data(),22,&native_fit)&&offset_calls==already_centered);
 video=0;bounds_limit(uintptr_t(l.data())+0x110,0);
 const unsigned before=scale_calls;valid_thread=false;assert(!iq4_digital_zoom_set_on_ui_132(1)&&scale_calls==before);valid_thread=true;
 valid_pins=false;assert(!iq4_digital_zoom_set_on_ui_132(1)&&scale_calls==before);valid_pins=true;
 put(l,0x188,uintptr_t(0x1000));assert(!iq4_digital_zoom_set_on_ui_132(1));put(l,0x188,uintptr_t(0));
 put(l,0x1c0,uint8_t(1));assert(!iq4_digital_zoom_set_on_ui_132(1));put(l,0x1c0,uint8_t(0));
 throw_pan=true;assert(!iq4_digital_zoom_set_on_ui_132(1));assert(!selected&&!fault&&!offset&&same<float>(uintptr_t(l.data())+0x190,22.f));
 put(l,0x104,uint8_t(0));assert(iq4_digital_zoom_set_on_ui_132(3));put(l,0x104,uint8_t(1));
 Iq4ZoomRect132 crop{};assert(iq4_digital_zoom_frame_132(3,14204,10652,&crop));
 const float fit=iq4_digital_zoom_fit_132(&crop,800,480);
 for(unsigned failures:{0u,1u,2u}){
  width_failures157=failures;const unsigned calls=scale_calls;
  iq4_digital_zoom_scale_132(l.data(),22);iq4_digital_zoom_initial_offset_132(l.data()+0x110,0);
  assert(scale_calls==calls+1&&!width_failures157);
  if(failures==2){
   assert(!iq4_digital_zoom_active_132()&&!offset&&same<float>(uintptr_t(l.data())+0x190,22.f));
   assert(iq4_digital_zoom_set_on_ui_132(3));
  }
  assert(same<float>(uintptr_t(l.data())+0x190,fit)&&iq4_digital_zoom_active_132()==3);
  const float x=(crop.x+.5f*crop.w)/fit+(int32_t)offset;
  const float y=(crop.y+.5f*crop.h)/fit+(int32_t)(offset>>32);
  assert(x>399&&x<401&&y>239&&y<241);
 }
 for(unsigned failures:{1u,2u}){
  const uint64_t centered=offset;const auto calls=scale_calls;width_failures157=failures;
  iq4_digital_zoom_initial_offset_132(l.data()+0x110,0);
  assert(!width_failures157&&scale_calls==calls);
  if(failures==2){
   assert(!iq4_digital_zoom_active_132()&&!offset);
   assert(iq4_digital_zoom_set_on_ui_132(3));
  }
  assert(offset==centered&&iq4_digital_zoom_active_132()==3);
 }
 const uint64_t prior_offset=offset,prior_limit=limit;float prior_scale=0;memcpy(&prior_scale,l.data()+0x190,4);
 throw_pan=true;assert(!iq4_digital_zoom_set_on_ui_132(2));
 assert(selected==3&&!fault&&offset==prior_offset&&limit==prior_limit&&same<float>(uintptr_t(l.data())+0x190,prior_scale));
 drop_scale_after_pan157=pan_calls+1;drop_rollback157=true;
 assert(!iq4_digital_zoom_set_on_ui_132(2)&&fault&&!iq4_digital_zoom_active_132());
 drop_scale_after_pan157=pan_calls+1;
 assert(!iq4_digital_zoom_set_on_ui_132(1)&&fault&&selected==3&&!iq4_digital_zoom_active_132());
 assert(iq4_digital_zoom_set_on_ui_132(3)&&!fault&&offset==prior_offset&&limit==prior_limit);
 assert(!iq4_digital_zoom_set_on_ui_132(4)&&e==engine_before);
 puts("PASS digital zoom: physical formats, native fit/pan, Off independence, video bypass, ownership/refusal and rollback; host native ports only");
}
