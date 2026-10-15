#include "shortcut_icon_108.h"
#include "shortcut_icon_pins_108.h"
#include "../native_runtime_01/self_read.h"
#include "../manual_white_balance_84/ui.h"
#include "../melody_99/shared_pins.h"
#include <stddef.h>
#include <stdint.h>
#include <string.h>

namespace {
struct Pair {uint32_t property,image;};
struct Map {const Pair *data;uint32_t count,reserved;};
/* Copy the complete pinned native map, retaining every existing lookup. The
 * Delay DTO's ordinary property ID is its fallback when a custom second value
 * has no enum index; native Off continues to use 383/55e, every On uses 55d. */
static const Pair pairs[]={
 {0x6c,0x2a4},{0x6d,0x29e},{0x6e,0x2aa},{0x6f,0x2ab},{0x70,0x2a9},
 {0x71,0x29e},{0x72,0x2a5},{0x73,0x2a6},{0x74,0x2a7},{0x241,0x537},
 {0x2fe,0x520},{0x2ff,0x51f},{0x300,0x51c},{0x301,0x51e},{0x302,0x51d},
 {0x383,0x55e},{0x384,0x55d},{0x385,0x55d},{0x386,0x55d},{0x387,0x55d},
 {0x388,0x55d},{0x382,0x55d}
};
static const Map map={pairs,22,0};
#ifdef IQ4_DELAY_ICON_HOST108
extern "C" int delay108_read(uintptr_t,void*,size_t);
extern "C" uintptr_t delay108_target(uintptr_t);
extern "C" uintptr_t delay108_hook(void);
extern "C" uintptr_t delay108_wb_hook(void);
static int read(uintptr_t p,void *out,size_t n){return delay108_read(p,out,n);}
template<class T> static T native(uintptr_t p){return (T)delay108_target(p);}
static uintptr_t hook(){return delay108_hook();}
static uintptr_t wb_hook(){return delay108_wb_hook();}
#else
static int read(uintptr_t p,void *out,size_t n){return iq4_native_self_read_01(nullptr,p,out,n);}
template<class T> static T native(uintptr_t p){return (T)p;}
static uintptr_t hook(){return (uintptr_t)&iq4_delay_shortcut_icon_ctor_108;}
static uintptr_t wb_hook(){return (uintptr_t)&iq4_manual_wb_icon_init_84;}
#endif
static bool rd(uintptr_t p,void *out,size_t n){
 unsigned char second[64];return p>=4096&&n&&n<=sizeof second&&n<=UINTPTR_MAX-p&&
 read(p,out,n)==1&&read(p,second,n)==1&&!memcmp(out,second,n);
}
template<class T> static bool value(uintptr_t p,T *out){return rd(p,out,sizeof *out);}
static bool pointer(uintptr_t p){return p>=4096&&!(p&7);}
static bool word(uintptr_t p,uintptr_t expected){uintptr_t v;return value(p,&v)&&v==expected;}
static bool pins(){
 /* Preserve the complete original enum constructor window. Manual WB's
  * pre-existing icon init replaces this one BL and falls through to stock
  * for Delay Capture; only this exact linked symbol may replace that word. */
 const Iq4UiPinHook99 permitted={0x4b81f4,wb_hook(),0x94000093};
 unsigned char b[64];for(const auto &p:delay_shortcut_icon_pins108)
  for(size_t o=0;o<p.size;o+=sizeof b){size_t n=p.size-o;if(n>sizeof b)n=sizeof b;
   if(!rd(p.va+o,b,n)||(memcmp(b,p.bytes+o,n)&&
      !iq4_ui_pin_targets_99(p.va+o,b,p.bytes+o,n,&permitted,1)))return false;}
 uint32_t instruction;const uintptr_t site=0x56414c,target=hook();
 if(!value(site,&instruction)||(instruction&0xfc000000)!=0x94000000u)return false;
 int64_t d=instruction&0x03ffffff;if(d&0x02000000)d-=0x04000000;
 return (int64_t)site+d*4==(int64_t)target;
}
}
extern "C" void iq4_delay_shortcut_icon_ctor_108(void *control,int32_t width,int32_t height,
 void *image_collection,void *ui_client,void *dto,void *image_map){
 /* Preserve construction, allocation, binding, notifications and exceptions.
  * The native image refresh may initially select image 0 for a custom delay;
  * install the private immutable map and refresh before this ctor returns. */
 native<void(*)(void*,int32_t,int32_t,void*,void*,void*,void*)>(0x4b80cc)
  (control,width,height,image_collection,ui_client,dto,image_map);
 const uintptr_t c=(uintptr_t)control,d=(uintptr_t)dto,m=(uintptr_t)image_map;
 uintptr_t raw,child;uint32_t count,id;
 if(!pointer(c)||!pointer(d)||!pointer(m)||!pins()||
    !word(c,0xb86c20)||!word(c+0x80,0xb86dd8)||!word(c+0xa0,0xb86e40)||
    !word(c+0xb8,d)||!word(c+0xc0,m)||!value(c+0xc8,&child)||!pointer(child)||
    !word(child,0xb848f0)||!word(child+8,c)||!word(d,0xbb9f40)||
    !value(d+8,&raw)||!pointer(raw)||!word(d+0x10,0xf526f0)||
    !value(d+0x18,&count)||count!=6||!value(d+0x1c,&id)||id!=0x382||
    !word(m,0xbabdd0)||!value(m+8,&count)||count!=21)return;
 const uintptr_t replacement=(uintptr_t)&map;
 memcpy((void*)(c+0xc0),&replacement,sizeof replacement);
 native<void(*)(void*)>(0x4b8440)(control);
}
