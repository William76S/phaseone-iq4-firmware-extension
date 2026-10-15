#define IQ4_DELAY_ICON_HOST108
#include "shortcut_icon_108.cpp"
#include <assert.h>
#include <stdio.h>
#include <stdexcept>
#include <utility>
#include <initializer_list>

alignas(8) static unsigned char control_mem[0xd0],dto_mem[0x100],raw_mem[0x100],child_mem[0xa0],map_mem[16];
static unsigned constructors,refreshes,last_image;static bool pin_ok=true,hook_ok=true,throw_ctor;
static uintptr_t dto_override;static uint32_t milliseconds;
enum WbPatch {OriginalWb,ExactWb,ForeignWb,BInsteadOfBl,ChangedNeighbour};
static WbPatch wb_patch=ExactWb;
template<class T> static void store(void *p,size_t off,T v){memcpy((char*)p+off,&v,sizeof v);}
template<class T> static T at(const void *p,size_t off=0){T v;memcpy(&v,(const char*)p+off,sizeof v);return v;}
extern "C" uintptr_t delay108_hook(){return 0xa01000;}
extern "C" uintptr_t delay108_wb_hook(){return 0xa02000;}
extern "C" int delay108_read(uintptr_t p,void *out,size_t n){
 if(p==0x56414c&&n==4){uint32_t w=0x94000000|((uint32_t)((delay108_hook()-p)/4)&0x3ffffff);if(!hook_ok)w^=1;memcpy(out,&w,4);return 1;}
 for(const auto &pin:delay_shortcut_icon_pins108)if(p>=pin.va&&p+n>=p&&p+n<=pin.va+pin.size){
  memcpy(out,pin.bytes+p-pin.va,n);if(!pin_ok&&p==pin.va)((unsigned char*)out)[0]^=1;
  const uintptr_t site=0x4b81f4;
  if(p<=site&&p+n>=site+4&&wb_patch!=OriginalWb){
   const uintptr_t target=delay108_wb_hook()+(wb_patch==ForeignWb?4:0);
   uint32_t word=(wb_patch==BInsteadOfBl?0x14000000u:0x94000000u)|((uint32_t)((target-site)/4)&0x3ffffff);
   memcpy((char*)out+site-p,&word,4);
   if(wb_patch==ChangedNeighbour)((unsigned char*)out)[site-4-p]^=1;
  }
  return 1;
 }
 for(auto memory:{std::pair<uintptr_t,size_t>{(uintptr_t)control_mem,sizeof control_mem},{(uintptr_t)dto_mem,sizeof dto_mem},{(uintptr_t)raw_mem,sizeof raw_mem},{(uintptr_t)child_mem,sizeof child_mem},{(uintptr_t)map_mem,sizeof map_mem}})
  if(p>=memory.first&&p+n>=p&&p+n<=memory.first+memory.second){memcpy(out,(void*)p,n);return 1;}
 return 0;
}
static unsigned lookup(const Map *m,uint32_t key){
 for(unsigned i=0;i<m->count;++i)if(m->data[i].property==key)return m->data[i].image;return 0;
}
static void refresh(void *c){
 ++refreshes;assert(c==control_mem);const uintptr_t ptr=at<uintptr_t>(c,0xc0);
 const uint32_t vals[]={0,1000,2000,3000,4000,8000};uint32_t label=0x382;
 for(unsigned i=0;i<6;++i)if(milliseconds==vals[i])label=0x383+i;
 if(ptr==(uintptr_t)map_mem){for(unsigned i=0;i<21;++i)if(pairs[i].property==label){last_image=pairs[i].image;return;}last_image=0;}
 else last_image=lookup((const Map*)ptr,label);
}
static void ctor(void *c,int32_t w,int32_t h,void *font,void *images,void *dto,void *image_map){
 ++constructors;assert(c==control_mem&&w==90&&h==70&&font==(void*)0x11000&&images==(void*)0x12000&&dto==dto_mem&&image_map==map_mem);
 if(throw_ctor)throw std::runtime_error("original constructor");
 store(c,0,(uintptr_t)0xb86c20);store(c,0x80,(uintptr_t)0xb86dd8);store(c,0xa0,(uintptr_t)0xb86e40);
 store(c,0xb8,dto_override?dto_override:(uintptr_t)dto);store(c,0xc0,(uintptr_t)image_map);store(c,0xc8,(uintptr_t)child_mem);
 store(child_mem,0,(uintptr_t)0xb848f0);store(child_mem,8,(uintptr_t)c);refresh(c);
}
extern "C" uintptr_t delay108_target(uintptr_t p){if(p==0x4b80cc)return (uintptr_t)ctor;if(p==0x4b8440)return (uintptr_t)refresh;assert(false);return 0;}
static void reset(uint32_t ms){
 memset(control_mem,0,sizeof control_mem);memset(dto_mem,0,sizeof dto_mem);memset(raw_mem,0,sizeof raw_mem);memset(child_mem,0,sizeof child_mem);memset(map_mem,0,sizeof map_mem);
 store(dto_mem,0,(uintptr_t)0xbb9f40);store(dto_mem,8,(uintptr_t)raw_mem);store(dto_mem,0x10,(uintptr_t)0xf526f0);store(dto_mem,0x18,(uint32_t)6);store(dto_mem,0x1c,(uint32_t)0x382);
 store(map_mem,0,(uintptr_t)0xbabdd0);store(map_mem,8,(uint32_t)21);store(raw_mem,0xc0,ms);
 constructors=refreshes=last_image=0;pin_ok=hook_ok=true;throw_ctor=false;dto_override=0;milliseconds=ms;wb_patch=ExactWb;
}
static void invoke(){iq4_delay_shortcut_icon_ctor_108(control_mem,90,70,(void*)0x11000,(void*)0x12000,dto_mem,map_mem);}
int main(){
 for(uint32_t seconds=0;seconds<=30;++seconds){reset(seconds*1000);invoke();assert(constructors==1&&refreshes==2&&last_image==(seconds?0x55d:0x55e));assert(at<uint32_t>(raw_mem,0xc0)==seconds*1000&&at<uintptr_t>(control_mem,0xb8)==(uintptr_t)dto_mem);}
 for(unsigned i=0;i<21;++i)assert(lookup(&map,pairs[i].property)==pairs[i].image);
 reset(20000);wb_patch=OriginalWb;invoke();assert(refreshes==2&&last_image==0x55d);
 for(WbPatch wrong:{ForeignWb,BInsteadOfBl,ChangedNeighbour}){
  reset(20000);wb_patch=wrong;invoke();assert(refreshes==1&&last_image==0&&at<uintptr_t>(control_mem,0xc0)==(uintptr_t)map_mem);
 }
 reset(20000);pin_ok=false;invoke();assert(refreshes==1&&last_image==0&&at<uintptr_t>(control_mem,0xc0)==(uintptr_t)map_mem);
 reset(20000);hook_ok=false;invoke();assert(refreshes==1&&last_image==0);
 reset(20000);dto_override=(uintptr_t)dto_mem+8;invoke();assert(refreshes==1&&last_image==0);
 reset(20000);store(dto_mem,0x1c,(uint32_t)0x381);invoke();assert(refreshes==1&&last_image==0);
 reset(20000);store(map_mem,8,(uint32_t)20);invoke();assert(refreshes==1&&last_image==0);
 reset(20000);store(dto_mem,0x18,(uint32_t)7);invoke();assert(refreshes==1&&last_image==0);
 reset(20000);throw_ctor=true;bool threw=false;try{invoke();}catch(const std::runtime_error&){threw=true;}assert(threw&&constructors==1&&!refreshes);
 puts("delay shortcut icon: 0..30s keep Off/On icons, metadata/maps/binding/pins/exception/RAW untouched PASS");
}
