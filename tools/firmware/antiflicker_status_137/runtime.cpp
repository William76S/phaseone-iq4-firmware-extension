#include "runtime.h"
#include "../native_runtime_01/self_read.h"
#include "../f4_native_menu_03/native_calls.h"
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include "pins.h"
extern "C" uint32_t iq4_extensions_installation_stage_02();
namespace {
struct Slot {
 uintptr_t bar,queue,camera,xf,events[6];void*label;unsigned previous;
 uint64_t instance;
 bool refreshing,pending;
};
static Slot slots[8];
static uint64_t next_instance157;
static uintptr_t primary[44],observer[5];
#ifdef IQ4_FLICKER_HOST137
extern "C" uintptr_t flicker137_target(uintptr_t);
#endif
template<class F>static F native(uintptr_t pc){
#ifdef IQ4_FLICKER_HOST137
 pc=flicker137_target(pc);
#endif
 return reinterpret_cast<F>(pc);
}
static bool read(uintptr_t p,void*out,size_t n){unsigned char other[64];
 return p>=4096&&n&&n<=sizeof other&&p<=UINTPTR_MAX-n&&
  iq4_native_self_read_01(nullptr,p,out,n)==1&&iq4_native_self_read_01(nullptr,p,other,n)==1&&!memcmp(out,other,n);
}
template<class T>static bool same(uintptr_t p,T expected){T got{};return read(p,&got,sizeof got)&&got==expected;}
template<class T>static void put(uintptr_t p,size_t off,T value){memcpy((void*)(p+off),&value,sizeof value);}
static bool pins(){static unsigned checked,allowed;
 if(!checked){checked=1;allowed=1;unsigned char bytes[64];
  for(const auto&p:flicker_pins137)for(size_t i=0;i<p.size;i+=sizeof bytes){size_t n=p.size-i<sizeof bytes?p.size-i:sizeof bytes;
   if(!read(p.va+i,bytes,n)||memcmp(bytes,p.bytes+i,n)){allowed=0;return false;}}}
 return allowed!=0;
}
static Slot*find(uintptr_t p){for(auto&s:slots)if(s.bar==p)return &s;return nullptr;}
static void forget(uintptr_t p){if(auto*s=find(p))*s={};}
static bool on_ui(const Slot&s){return s.queue&&native<uintptr_t(*)()>(0x710b0c)()==s.queue&&same<uintptr_t>(s.queue,0xb91f48)&&same<uintptr_t>(s.bar+0xa8,s.queue);}
struct Values {unsigned frequency,shutter,tech_es,camera_type,xf_enabled,xf_frequency;};
static bool values(const Slot&s,Values&v) {
 if(!same<uintptr_t>(s.camera+0x2560,0xbb2218)||!same<uintptr_t>(s.camera+0x828,0xbb3a78)||
    !same<uintptr_t>(s.camera+0x670,0x9f18e0)||!same<uintptr_t>(s.camera+0x748,0xbb3c18)||
    !same<uintptr_t>(s.xf,0xbd5758)||!same<uintptr_t>(s.xf+0x1bb0,0x9f18e0)||!same<uintptr_t>(s.xf+0x1c88,0x9f1c50))return false;
 v.frequency=native<unsigned(*)(uintptr_t)>(0x587390)(s.camera+0x2560);
 v.shutter=native<unsigned(*)(uintptr_t)>(0x453240)(s.camera+0x828);
 v.tech_es=native<unsigned(*)(uintptr_t)>(0x41497c)(s.camera+0x670);
 v.camera_type=native<unsigned(*)(uintptr_t)>(0x495448)(s.camera+0x748);
 v.xf_enabled=native<unsigned(*)(uintptr_t)>(0x41497c)(s.xf+0x1bb0);
 v.xf_frequency=native<unsigned(*)(uintptr_t)>(0x414b28)(s.xf+0x1c88);
 return v.shutter<=2&&v.tech_es<=1&&v.camera_type<=3&&v.xf_enabled<=1;
}
static unsigned selected_state(const Values&v) {
 const bool electronic=v.shutter==2||(v.camera_type==3&&v.tech_es==1);
 if(electronic)return v.frequency==50||v.frequency==60?0x100|v.frequency:0;
 if(v.camera_type==0&&v.xf_enabled==1&&(v.xf_frequency==50||v.xf_frequency==60))return 0x200|v.xf_frequency;
 return 0;
}
static void redraw157(Slot&s,uint64_t instance){
 unsigned state=0;
 try {Values first{},second{};if(values(s,first)&&values(s,second)&&!memcmp(&first,&second,sizeof first))state=selected_state(first);}
 catch(...){state=0;}
 if(s.instance!=instance||s.previous==state)return;
 // If the setter throws after changing the colour, even the old state
 // needs repainting on the next notification.
 s.previous=~0u;
 const unsigned hz=state&255;
 const unsigned char yellow[4]={255,255,255,0},blue[4]={255,0,174,239};
 memcpy((char*)s.label+0x8c,state&0x200?blue:yellow,4);
 native<void(*)(void*,const char*)>(0x457b10)(s.label,hz==50?"50Hz":hz==60?"60Hz":"");
 // The stock setter invalidates through the pinned +0xa8 vtable slot
 // even for a same-frequency change that affects only the colour.
 if(s.instance==instance)s.previous=state;
}
static void refresh(Slot&s){
 if(!s.label||!on_ui(s))return;
 if(s.refreshing){s.pending=true;return;}
 const uint64_t instance=s.instance;
 s.refreshing=true;
 // A synchronous property notification inside the setter may supersede
 // the outer colour. Re-read once after the setter, never recurse into it.
 for(unsigned pass=0;pass<2;++pass){
  s.pending=false;
  try{redraw157(s,instance);}
  catch(...){if(s.instance==instance)s.previous=~0u;}
  if(s.instance!=instance)return;
  if(!s.pending)break;
 }
 if(s.pending)s.previous=~0u;
 s.refreshing=false;
}
static void notify(void*p,void*event){
 const uintptr_t bar=(uintptr_t)p-0xa0;auto*s=find(bar);
 if(s)for(uintptr_t e:s->events)if(e==(uintptr_t)event){try{refresh(*s);}catch(...){}return;}
 native<void(*)(uintptr_t,void*)>(0x552ba8)(bar,event);
}
static void complete(void*p){forget((uintptr_t)p);native<void(*)(void*)>(0x55448c)(p);}
static void deleting(void*p){forget((uintptr_t)p);native<void(*)(void*)>(0x5544e0)(p);}
static void complete_observer(void*p){complete((void*)((uintptr_t)p-0xa0));}
static void delete_observer(void*p){deleting((void*)((uintptr_t)p-0xa0));}
static bool tables(){
 if(primary[2])return true;
 uintptr_t a[44],b[5];
 for(unsigned i=0;i<44;++i)if(!read(0xba8318+8*i,a+i,8))return false;
 for(unsigned i=0;i<5;++i)if(!read(0xba8478+8*i,b+i,8))return false;
 memcpy(primary,a,sizeof a);memcpy(observer,b,sizeof b);
 primary[2]=(uintptr_t)complete;primary[3]=(uintptr_t)deleting;
 observer[2]=(uintptr_t)complete_observer;observer[3]=(uintptr_t)delete_observer;observer[4]=(uintptr_t)notify;return true;
}
static void install(uintptr_t bar,uintptr_t left){
 if(iq4_extensions_installation_stage_02()!=100||find(bar)||!pins()||!same<uintptr_t>(bar,0xba8328)||
    !same<uintptr_t>(bar+0xa0,0xba8488)||!same<uintptr_t>(left,0xb8b5d8)||!same<uintptr_t>(left+8,bar))return;
 uintptr_t sd=0,layout=0,context=0,camera=0,xf=0,style=0,font=0,q=0;unsigned count=0,last=0;int height=0,width=0;
 if(!read(bar+0xe8,&sd,8)||!same<uintptr_t>(sd,0xb848f0)||!same<uintptr_t>(sd+8,left)||
    !read(bar+0x128,&layout,8)||!read(layout+0x30,&count,4)||!count||count>9||
    !read(layout+0xc+4*(count-1),&last,4)||last!=6||
    !read(bar+0x120,&context,8)||!read(context+0x20,&camera,8)||camera>UINTPTR_MAX-0x2640||
    !read(context+0x40,&xf,8)||xf>UINTPTR_MAX-0x1d68||!same<uintptr_t>(xf,0xbd5758)||
    !same<uintptr_t>(camera+0x2560,0xbb2218)||!read(bar+0xa8,&q,8)||
    !same<uintptr_t>(q,0xb91f48)||native<uintptr_t(*)()>(0x710b0c)()!=q||
    !read(bar+0x118,&style,8)||!read(style+0x10,&font,8)||font<4096||
    !read(bar+0x38,&width,4)||width!=800||!read(bar+0x3c,&height,4)||height<30||height>100||!tables())return;
 Slot*slot=nullptr;for(auto&s:slots)if(!s.bar){slot=&s;break;}if(!slot)return;
 *slot={bar,q,camera,xf,{camera+0x2568,camera+0x830,camera+0x678,camera+0x750,xf+0x1bb8,xf+0x1c90},nullptr,~0u,
        ++next_instance157,false,false};
 // Clone native destruction before allocating: the slot follows this bar's
 // actual lifetime and the stock observer unsubscribes every owned event.
 put(bar,0,(uintptr_t)&primary[2]);put(bar,0xa0,(uintptr_t)&observer[2]);
 void*label=nullptr;
 if(!iq4_f4_menu_new_03(0xa8,&label)||!label)return;
 native<void(*)(void*,int,int,void*,unsigned,unsigned)>(0x4ad164)(label,64,height,(void*)font,1,1);
 native<void(*)(void*,unsigned)>(0x457b58)(label,3);
 const unsigned char yellow[4]={255,255,255,0};memcpy((char*)label+0x8c,yellow,4);
 native<void(*)(uintptr_t,void*)>(0x4d09b4)(left,label);
 for(uintptr_t event:slot->events)native<void(*)(uintptr_t,uintptr_t)>(0x70fed8)(bar+0xa0,event);
 // A partially subscribed widget must stay blank. Otherwise an event
 // it missed can leave a stale shutter color at the same frequency.
 slot->label=label;
 refresh(*slot);
}
}
extern "C" void iq4_antiflicker_status_layout_137(void*bar,void*left,void*right){
 native<void(*)(void*,void*,void*)>(0x55227c)(bar,left,right);
 try{install((uintptr_t)bar,(uintptr_t)left);}catch(...){/* Optional UI must not fail the original screen constructor. */}
}
