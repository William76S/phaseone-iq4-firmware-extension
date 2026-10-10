#include "native.h"
#include "../double_exposure_74/core.h"
#include "native_pins.h"
#include <cstring>
namespace {
struct Image {uint32_t format,width,height,stride;uintptr_t pixels;};
static_assert(sizeof(Image)==24&&sizeof(Iq4DeCall74)==96,"exact native layouts");
static bool ptr(uintptr_t p){return p>=4096&&!(p&7)&&p<=UINTPTR_MAX-0x9000;}
static bool rd(uintptr_t p,void*out,size_t n){return p>=4096&&n&&n<=256&&p<=UINTPTR_MAX-n&&iq4_de_capture_read_74(p,out,n)==1;}
template<class T>bool get(uintptr_t p,T&out){return rd(p,&out,sizeof out);}
static bool pins(){
 unsigned char b[256];
 for(const auto&p:DeNativePins74)for(size_t off=0;off<p.bytes;off+=sizeof b){
  size_t n=p.bytes-off;if(n>sizeof b)n=sizeof b;
  if(!rd(p.va+off,b,n)||std::memcmp(b,p.data+off,n))return false;
 }
#ifndef IQ4_DE_NATIVE_TEST74
 const uintptr_t sites[]={0x7b9014,0x492998};
 const uintptr_t targets[]={(uintptr_t)iq4_de_preview_wrapper_74,(uintptr_t)iq4_de_ready_wrapper_74};
 for(unsigned i=0;i<2;++i){uint32_t w;int64_t delta=(int64_t)targets[i]-(int64_t)sites[i];
  if((delta&3)||delta<-(INT64_C(1)<<27)||delta>=(INT64_C(1)<<27)||!get(sites[i],w)||
   w!=(0x94000000u|((uint32_t)(delta>>2)&0x3ffffffu)))return false;
 }
#endif
 return true;
}
static bool ordinary_metadata(uintptr_t node,uintptr_t&payload){
 uintptr_t meta;uint32_t black;uint8_t first;
 return ptr(node)&&get(node+0x90,meta)&&ptr(meta)&&get(meta+0x40,payload)&&ptr(payload)&&
  get(payload+0x484,black)&&black<=4&&get(payload+0x490,first)&&!first;
}
}
extern "C" void iq4_de_preview_after_native_74(const Iq4DeCall74*c){
 /* Runs synchronously AFTER the original RGB conversion, while its original
  * PreviewBuffer lease and source CIB are alive. No pointer is retained here. */
 try{
  if(!c||c->return_pc!=0x7b9018||!ptr(c->caller_sp)||(c->caller_sp&15)||
     c->caller_fp!=c->caller_sp+0x10||!pins())return;
  const uintptr_t sp=c->caller_sp;uintptr_t node,lease_node,preview,meta,stack_meta,worker,v,backing;
  uint32_t kind,rotation,capacity,refs;Image im;
  if(!get(sp+0x5f0,node)||!get(sp+0x530,lease_node)||node!=lease_node||
    !get(sp+0x538,preview)||!ptr(preview)||!get(node+0xa0,v)||v!=preview||
    !get(preview,v)||v!=0xdb5668||!get(preview+0x48,v)||v!=0xdb56a0||
    !get(preview+0x10,v)||v!=node||!get(preview+0x18,refs)||!refs||refs>1024||
    !ordinary_metadata(node,meta)||!get(sp+0x5e8,stack_meta)||stack_meta!=meta||
    !get(meta+0x4b4,kind)||kind!=2||!get(meta+0x18,rotation)||rotation!=0||
    !get(sp+0x118,worker)||!ptr(worker)||c->args[0]!=worker||
    !get(preview+0x38,capacity)||capacity!=921600||!get(preview+0x40,backing)||!ptr(backing)||
    !get(preview+0x20,im)||im.format||im.pixels!=backing||im.pixels!=c->args[2]||
    im.width<8||im.height<8||im.width>1280||im.height>1280||im.stride!=im.width*3u||
    im.width!=(uint32_t)c->args[3]||im.height!=(uint32_t)c->args[4]||
    (uint64_t)im.stride*im.height>capacity||backing>UINTPTR_MAX-capacity||
    !c->args[1]||(uint32_t)c->args[5]<im.width*4u)return;
  /* The original pixel producer cannot race its own next statement. Recheck
   * owner/lease before the bounded synchronous copy in the independent core. */
  if(!get(node+0xa0,v)||v!=preview||!get(preview+0x10,v)||v!=node||
     !get(sp+0x538,v)||v!=preview)return;
  iq4_de_preview_rgb_native_74(node,(const void*)backing,im.width,im.height,im.stride);
 }catch(...){/* An extension observation must never unwind through stock work. */}
}
extern "C" void iq4_de_ready_after_native_74(const Iq4DeCall74*c){
 /* AFTER the exact original callback, inside the native catalog mutex and
  * before the current-index event, release and StoreQueue forwarding. */
 try{
  if(!c||c->return_pc!=0x49299c||!ptr(c->caller_sp)||(c->caller_sp&15)||
     c->caller_fp!=c->caller_sp||!pins())return;
  uintptr_t node,cat,v,observer,vt,table,begin,end,record,payload,actual;
  uint32_t index,own_index,count,capacity;uint8_t ready;
  const uintptr_t sp=c->caller_sp;
  if(!get(sp+0x58,node)||node!=c->args[1]||!ordinary_metadata(node,payload)||
    !get(node+0x24,ready)||ready!=1||!get(node+0xd8,own_index)||
    !get(sp+0x74,index)||index!=own_index||index==UINT32_MAX||
    !get(sp+0x28,cat)||!ptr(cat)||!get(cat,v)||v!=0xb7ece0||
    !get(cat+0x778,observer)||observer!=c->args[0]||!ptr(observer)||
    !get(observer,vt)||!ptr(vt)||!get(vt+0x48,v)||v!=c->args[2]||
    !get(cat+0x1a8,capacity)||!capacity||capacity>1000000||
    !get(cat+0x1b8,count)||count>capacity||index>=count||
    !get(cat+0x1b0,table)||!ptr(table)||!get(table,begin)||!ptr(begin)||
    !get(table+8,end)||end<begin||(end-begin)%40||index>=(end-begin)/40||
    begin>UINTPTR_MAX-((uint64_t)index+1)*40)return;
  record=begin+(uint64_t)index*40;
  if(!get(record+0x20,actual)||actual!=node||!get(node+0xd8,own_index)||own_index!=index)return;
  iq4_de_capture_ready_native_74(node,index);
 }catch(...){}
}
