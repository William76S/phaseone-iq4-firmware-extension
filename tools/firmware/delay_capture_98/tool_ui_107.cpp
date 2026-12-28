#include "tool_ui_107.h"
#include "../native_runtime_01/self_read.h"
#include <stddef.h>
#include <string.h>
#if !defined(IQ4_DELAY_TOOLS_HOST107) && (!defined(__aarch64__) || !defined(__linux__))
#error "Tool delay UI requires exact AArch64 Linux or explicit host ports."
#endif
extern "C" int iq4_delay_countdown_107(uintptr_t,uint32_t *);
namespace {
struct Tool {uintptr_t control,child,manager,dialog,root,remote,group,thread,ttc;unsigned kind;};
static Tool tools[2];
#ifdef IQ4_DELAY_TOOLS_HOST107
extern "C" uintptr_t delay_tools107_host_target(uintptr_t);
extern "C" int delay_tools107_host_pins(void);
#endif
template<class F>static F native(uintptr_t p){
#ifdef IQ4_DELAY_TOOLS_HOST107
 p=delay_tools107_host_target(p);
#endif
 return reinterpret_cast<F>(p);
}
static bool pointer(uintptr_t p){return p>=4096&&!(p&7)&&p<=UINTPTR_MAX-0x6000;}
static bool read(uintptr_t p,void *out,size_t n){
 unsigned char again[64];
 return p>=4096&&n&&n<=sizeof again&&p<=UINTPTR_MAX-n&&
  iq4_native_self_read_01(nullptr,p,out,n)==1&&
  iq4_native_self_read_01(nullptr,p,again,n)==1&&!memcmp(out,again,n);
}
template<class T>static bool get(uintptr_t p,T *value){return read(p,value,sizeof *value);}
template<class T>static bool equal(uintptr_t p,T wanted){T value{};return get(p,&value)&&value==wanted;}
static bool word(uintptr_t p,uintptr_t wanted){return equal<uintptr_t>(p,wanted);}
// Read adjacent identity fields together. Each block is still checked twice.
static bool pair_matches(uintptr_t p,uintptr_t a,uintptr_t b){
 uintptr_t v[2];return read(p,v,sizeof v)&&v[0]==a&&v[1]==b;
}
static bool triple_matches(uintptr_t p,uintptr_t a,uintptr_t b,uintptr_t c){
 uintptr_t v[3];return read(p,v,sizeof v)&&v[0]==a&&v[1]==b&&v[2]==c;
}
static bool boolean(uintptr_t p,uintptr_t name){return pointer(p)&&triple_matches(p,0x9f18e0,0x9f1988,name);}
static bool pins(){
#ifdef IQ4_DELAY_TOOLS_HOST107
 return delay_tools107_host_pins()==1;
#else
 #include "tool_ui_pins_107.h"
 /* Code windows are immutable after the exact version-bound link. These
  * windows deliberately exclude the registered branch replacement words. */
 static unsigned state;
 unsigned old=__atomic_load_n(&state,__ATOMIC_ACQUIRE);
 if(old)return old==1;
 unsigned char bytes[64];unsigned result=1;
 for(const auto &p:delay_tool_pins107)for(size_t at=0;at<p.size;at+=sizeof bytes){
  size_t n=p.size-at;if(n>sizeof bytes)n=sizeof bytes;
  if(!read(p.va+at,bytes,n)||memcmp(bytes,p.bytes+at,n)){result=2;break;}
 }
 __atomic_store_n(&state,result,__ATOMIC_RELEASE);return result==1;
#endif
}
static bool identity(const Tool &t,bool current){
 if(!t.kind||!pins()||!pointer(t.control)||!pointer(t.child)||!pointer(t.manager)||
  !pointer(t.dialog)||!pointer(t.root)||!pointer(t.thread)||
  native<uintptr_t(*)()>(0x710b0c)()!=t.thread||
  !pair_matches(t.manager,0xb8f358,t.thread)||
  !word(t.control+0x88,t.thread)||!word(t.dialog,t.kind==1?0xba1d98:0xba2608)||
  !word(t.dialog+0xb0,t.manager)||!word(t.control,0xbadbb0)||
  !word(t.control+0x80,0xbadd10)||!word(t.control+0x98,t.child)||
  !pair_matches(t.child,0xba6ef8,t.control)||
  native<uintptr_t(*)(uintptr_t)>(0x4e1a2c)(t.manager)!=t.root||
  (current&&native<bool(*)(uintptr_t)>(0x4e159c)(t.dialog)!=true))return false;
 uintptr_t xf=0;
 if(!get(t.root+0x40,&xf)||!word(xf,0xbd5758)||t.remote!=xf+0xe0||
  !boolean(t.remote,0xbd4d58)||!pointer(t.ttc)||!triple_matches(t.ttc,0x9f1c50,0x9f1cf8,0xbb1638))return false;
 if(t.kind==1){
  return word(t.root+0x238,t.group)&&word(t.group,0xbf8660)&&
   word(t.dialog+0x400,t.control)&&word(t.control+0x270,t.group+0x290)&&
   word(t.child+0x90,t.group+0x290)&&boolean(t.group+0x290,0xbf8438)&&
   boolean(t.group+0x368,0xbf8450)&&boolean(t.group+0x440,0xbf8468);
 }
 return t.kind==2&&word(t.dialog+0x3c0,t.control)&&
  word(t.control+0x270,t.remote)&&word(t.child+0x90,t.remote);
}
static bool may_have_countdown(const Tool &t){
 uint32_t ignored=0;
 /* This is only a negative fast path. The snapshot rejects an absent or
  * committed ticket using extension-owned atomics before reading native
  * objects. A positive result does not authorize drawing: remaining() still
  * checks both complete identities and obtains a fresh ticket snapshot.
  * A newly appearing ticket is redrawn by the original timer notification. */
 return t.kind&&t.remote&&iq4_delay_countdown_107(t.remote,&ignored)==1;
}
static bool remaining(const Tool &t,uint32_t *ms){
 uint32_t result=0;
 // A visible tool may be drawn below a native transient/modal. GetCurrent
 // means input focus, not visibility. Reaching this widget's native draw
 // supplies paint authority; input dispatch retains the strict focus gate.
 if(!identity(t,false)||iq4_delay_countdown_107(t.remote,&result)!=1||
  result<1000||result>30000||result%1000||!identity(t,false))return false;
 *ms=result;return true;
}
static int draw_text(const Tool &t,uintptr_t canvas,uintptr_t box,uintptr_t font,uintptr_t label=0){
 uint32_t ms=0;int width=0,height=0;unsigned char foreground[4],background[4];char text[32];
 if(!pointer(canvas)||!pointer(box)||!pointer(font)||!remaining(t,&ms)||
  !get(box+0x10,&width)||!get(box+0x14,&height)||width<1||width>800||height<1||height>480||
  !read(label?label+0x8c:0x3ea8a90,foreground,sizeof foreground)||
  !read(label?label+0x90:0x3ea8b08,background,sizeof background))return 0;
 if(native<int(*)(char *,size_t,const char *,unsigned)>(0x409f30)
    (text,sizeof text,(const char *)0xbadaa0,ms/1000)<0)return 0;
 /* Original TextCanvas centered drawing, using the caller's already-resolved
  * font/box. No property, UI binding, timer or RAW manager is written. */
 native<void(*)(uintptr_t,uintptr_t,uintptr_t,void *,void *,unsigned,unsigned,const char *)>(0x47b1cc)
  (canvas,box,font,foreground,background,1,1,text);
 return 1;
}
}
extern "C" void iq4_delay_tool_register_107(void *control,void *manager,void *dialog,unsigned kind){
 try{
  if(kind<1||kind>2||!pins())return;
  Tool t{};t.control=(uintptr_t)control;t.manager=(uintptr_t)manager;t.dialog=(uintptr_t)dialog;t.kind=kind;
  if(!pointer(t.control)||!pointer(t.manager)||!pointer(t.dialog)||
   !word(t.manager,0xb8f358)||!word(t.dialog,kind==1?0xba1d98:0xba2608)||
   !word(t.dialog+0xb0,t.manager)||!word(t.control,0xbadbb0)||
   !get(t.control+0x98,&t.child)||!pointer(t.child)||!word(t.child,0xba6ef8))return;
  if(!get(t.manager+8,&t.thread)||!pointer(t.thread)||
   !word(t.control+0x88,t.thread)||native<uintptr_t(*)()>(0x710b0c)()!=t.thread)return;
  t.root=native<uintptr_t(*)(uintptr_t)>(0x4e1a2c)(t.manager);
  uintptr_t xf=0,settings=0;
  if(!pointer(t.root)||!get(t.root+0x40,&xf)||!pointer(xf)||!word(xf,0xbd5758))return;
  t.remote=xf+0xe0;
  if(kind==1&&!get(t.root+0x238,&t.group))return;
  if(!get(t.root+0x20,&settings)||!pointer(settings))return;
  t.ttc=settings+0x28e0;
  if(!word(t.ttc,0x9f1c50)||!word(t.ttc+8,0x9f1cf8)||!word(t.ttc+0x10,0xbb1638))return;
  const uintptr_t event=native<uintptr_t(*)(uintptr_t)>(0x4173b0)(t.ttc);
  if(event!=t.ttc+8)return;
  native<void(*)(uintptr_t,uintptr_t)>(0x70fed8)(t.control+0x80,event);
  /* Constructor call sites publish the owner field immediately after this
   * wrapper returns; drawing/input checks that reciprocal field later. */
  tools[kind-1]=t;
 }catch(...){/* Optional presentation must not break native construction. */}
}
extern "C" void iq4_delay_tool_event_107(void *control,void *event){
 try{
  for(const auto &t:tools)if(t.control==(uintptr_t)control&&t.ttc+8==(uintptr_t)event&&identity(t,false)){
   // The first FA delay keeps Start visible while its native progress value
   // is zero. Dirty the actual shutter, not only the hidden progress label.
   native<void(*)(uintptr_t,unsigned)>(0x4ac06c)(t.child,0);
   if(t.kind==1){uintptr_t label=0;if(get(t.dialog+0x3f0,&label)&&word(label,0xb846f0))
    native<void(*)(uintptr_t,unsigned)>(0x4ac06c)(label,0);
   }
   /* Invalidate the complete current dialog as well, including restoration
    * of the original text after a canceled/committed ticket stops overlay. */
   native<void(*)(uintptr_t,unsigned)>(0x4ac06c)(t.dialog,0);
   return;
  }
 }catch(...){/* No exception may escape the injected event-tail bridge. */}
}
extern "C" void iq4_delay_tool_timer_destroy_107(void *timer){
 const uintptr_t p=(uintptr_t)timer;
 for(auto &t:tools)if(t.control&&t.control+0xa8==p)t={};
 native<void(*)(void *)>(0x7158c4)(timer); // Keep native destructor/unwind.
}
extern "C" int iq4_delay_tool_input_107(uintptr_t property,uintptr_t button,uintptr_t *remote,uintptr_t *abort){
 if(!remote||!abort)return 0;
 try{
  for(const auto &t:tools){
   if(!t.kind)continue;
   const uintptr_t start=t.kind==1?t.group+0x290:t.remote;
   const bool match=button?(button==t.child&&property==start):
    (t.kind==1&&(property==t.group+0x368||property==t.group+0x440));
   /* Unrelated input needs no native graph reads. A matching stored address
    * still requires the original thread, focus and reciprocal identities. */
   if(match&&identity(t,true)){*remote=t.remote;*abort=t.kind==1?t.group+0x440:0;return 1;}
  }
 }catch(...){}
 return 0;
}
extern "C" int iq4_delay_tool_frame_action_107(uintptr_t dialog,uintptr_t *remote,uintptr_t *abort){
 if(!remote||!abort)return 0;
 try{const auto &t=tools[0];if(t.dialog==dialog&&identity(t,true)){*remote=t.remote;*abort=t.group+0x440;return 1;}}catch(...){}
 return 0;
}
extern "C" int iq4_delay_tool_draw_107(void *button,void *canvas,void *box,void *font){
 try{for(const auto &t:tools)if(t.child==(uintptr_t)button&&may_have_countdown(t))
  return draw_text(t,(uintptr_t)canvas,(uintptr_t)box,(uintptr_t)font);}catch(...){}
 return 0;
}
extern "C" int iq4_delay_tool_label_107(void *label,void *canvas,void *box,void *font){
 try{
  const auto &t=tools[0];uintptr_t expected=0,panel=0;
  if(t.kind==1&&may_have_countdown(t)&&word((uintptr_t)label,0xb846f0)&&get(t.dialog+0x3f0,&expected)&&
   expected==(uintptr_t)label&&get(t.dialog+0x3e8,&panel)&&pointer(panel)&&
   equal<unsigned char>(panel+0x6f,1))return draw_text(t,(uintptr_t)canvas,(uintptr_t)box,(uintptr_t)font,(uintptr_t)label);
 }catch(...){}
 return 0;
}
