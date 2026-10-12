#include "router.h"
#include "render.h"
#include <assert.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdexcept>
#include <thread>
#include <atomic>
alignas(16) static unsigned char node[0x100],raw[32],meta[0x80],payload[0x500],device[0x400],handler[0xa00],container[0x400],manager[0x100],group[0x1400],array[16],ifm[16];
static unsigned raw_calls,jpeg_calls,render_calls,free_calls,sleeps,render_mode,transform_calls;
static bool ack=true,pinned=true,raw_ok=true,throw_render=false;static uint32_t render_result,stock_retry=2;
static uintptr_t u(void*p){return (uintptr_t)p;}
template<class T>void set(unsigned char*p,size_t o,T v){memcpy(p+o,&v,sizeof v);}
static Iq4NewRawPolicy55 policy{1,0,0,0,0,1};static Iq4PcCapture91 pc{};
static void admit(){iq4_tether_admit_97(u(node),u(raw),u(meta),u(payload),123,&policy,&pc,1700000000);}
extern "C" int iq4_native_self_read_01(void*,uintptr_t p,void*out,size_t n){memcpy(out,(void*)p,n);return 1;}
extern "C" int tether97_router_pins(){return pinned;}
extern "C" uintptr_t tether97_router_call(uintptr_t f,uintptr_t a,uintptr_t b,uintptr_t,uintptr_t,uintptr_t,uintptr_t,uintptr_t){
 if(f==0x8dcf98){assert(a==u(device)&&b==u(node));++raw_calls;return raw_ok;}
 if(f==0x8dbbac){assert(a==u(manager)&&b==0);return stock_retry;}
 if(f==0x710a38){assert(a==500);++sleeps;return 0;}
 assert(false);return 0;
}
extern "C" uint32_t iq4_tether_jpeg_render_97(uintptr_t a,uintptr_t b,uint32_t index,uint32_t mode,uint32_t quality,Iq4TetherJpeg97*out,Iq4TetherTransform97 transform,void*ctx){
 assert(a==u(ifm)&&b==u(node)&&index==7&&quality==100);++render_calls;render_mode=mode;
 if(throw_render)throw std::runtime_error("render");if(render_result)return render_result;
 unsigned char rgb[3*16*12]{};const uint8_t*changed=nullptr;++transform_calls;
 if(!transform(ctx,rgb,16,12,&changed))return IQ4_TETHER_RENDER_TRANSFORM97;
 assert(changed);out->data=(uint8_t*)malloc(100);out->capacity=100;out->bytes=4;out->width=16;out->height=12;
 memcpy(out->data,"\xff\xd8\xff\xd9",4);return 0;
}
extern "C" void iq4_tether_jpeg_free_97(Iq4TetherJpeg97*p){if(p->data){++free_calls;free(p->data);}*p={};}
extern "C" uint32_t iq4_jpeg_metadata_add_97(uint8_t*,uint32_t n,uint32_t cap,uint32_t seconds,uint32_t w,uint32_t h){assert(n==4&&cap==100&&seconds==1700000000&&w==16&&h==12);return n;}
extern "C" int iq4_tether_send_jpeg_97(uintptr_t fs,const char*name,const void*,uint32_t bytes){assert(fs==u(handler)+0x6c0&&strcmp(name,"P0000123.JPG")==0&&bytes==4);++jpeg_calls;return ack;}
static int store(){return iq4_tether_store_97(u(device),u(node),u(handler)+0x6c0,0,0,0,"P%07u.IIQ");}
static void reset(){iq4_tether_invalidate_97(u(node));raw_calls=jpeg_calls=render_calls=free_calls=sleeps=transform_calls=0;policy={1,0,0,0,0,1};pc={};ack=pinned=raw_ok=true;throw_render=false;render_result=0;stock_retry=2;set(payload,0xb8,123u);set(device,0x1d0,u(node));}
int main(){
 set(node,0x88,u(raw));set(node,0x90,u(meta));set(meta,0x40,u(payload));set(node,0xd8,7u);set(node,0x38,14204u);set(node,0x3c,10652u);set(node,0x70,0u);
 set(device,0,(uintptr_t)0xdbb8f0);set(device,0x1a8,u(group));set(handler,0,(uintptr_t)0xda37c0);set(handler,0x6c0,(uintptr_t)0xda3988);set(handler,0x710,u(container));set(container,0x328,u(ifm));
 set(manager,8,1u);set(manager,0x10,u(array));set(manager,0x48,u(node));set(array,0,u(group));
 reset();assert(store()==1&&raw_calls==1&&!render_calls); // unclassified/BlackRef native
 reset();iq4_tether_admit_97(u(node),u(raw),u(meta),u(payload),123,nullptr,&pc,0);
 assert(!store()&&!raw_calls&&!jpeg_calls&&!render_calls&&iq4_tether_retry_status_97(u(manager),0)==0);
 reset();policy.size=3;admit();assert(!store()&&!raw_calls&&!jpeg_calls);
 reset();policy.format=0;admit();assert(store()==1&&raw_calls==1&&!jpeg_calls);
 reset();admit();policy.format=0;assert(store()==1&&!raw_calls&&jpeg_calls==1&&render_mode==0&&free_calls==1);assert(iq4_tether_status_97()==IQ4_TETHER_ACK97);
 assert(store()==1&&jpeg_calls==1&&render_calls==1); // same transfer already ACKed
 reset();policy.size=2;admit();assert(store()==1&&render_mode==2&&!raw_calls);
 reset();policy.format=2;admit();ack=false;assert(!store()&&raw_calls==1&&jpeg_calls==1&&free_calls==1);assert(iq4_tether_retry_status_97(u(manager),0)==0);
 stock_retry=1;assert(iq4_tether_retry_status_97(u(manager),0)==1);stock_retry=2;
 ack=true;assert(store()==1&&raw_calls==1&&jpeg_calls==2);assert(iq4_tether_retry_status_97(u(manager),0)==2);
 reset();admit();render_result=IQ4_TETHER_RENDER_BUSY97;assert(!store()&&render_calls==120&&sleeps==120&&!raw_calls&&!jpeg_calls);assert(iq4_tether_retry_status_97(u(manager),0)==0);
 reset();admit();pinned=false;assert(!store()&&!raw_calls&&!render_calls&&iq4_tether_retry_status_97(u(manager),0)==0);
 reset();admit();throw_render=true;assert(!store()&&!raw_calls&&!jpeg_calls);
 reset();policy.format=2;admit();raw_ok=false;assert(!store()&&raw_calls==1&&!jpeg_calls&&free_calls==1);
 reset();admit();set(payload,0xb8,124u);assert(!store()&&!raw_calls&&!render_calls); // no stale image use
 reset();pc.enabled=1;pc.error=PC91_METADATA;admit();assert(!store()&&transform_calls==1&&!jpeg_calls);
 reset();pc.enabled=1;pc.pitch=8;pc.focal=105;admit();assert(store()==1&&transform_calls==1&&jpeg_calls==1);
 reset();admit();iq4_tether_invalidate_97(u(node));assert(store()==1&&raw_calls==1&&!render_calls);
 reset();std::atomic<bool> stop{false};
 alignas(16) unsigned char other_node[0x100]{};
 std::thread producer([&]{const Iq4NewRawPolicy55 other{1,0,0,0,0,1};const Iq4PcCapture91 disabled{};
  while(!stop.load()){
   iq4_tether_admit_97(u(other_node),u(raw),u(meta),u(payload),123,&other,&disabled,1700000000);
   iq4_tether_invalidate_97(u(other_node));
  }
 });
 for(unsigned i=0;i<2000;++i){iq4_tether_invalidate_97(u(node));admit();assert(store()==1);}
 stop.store(true);producer.join();assert(raw_calls==0&&jpeg_calls==2000);
 puts("tether router: policy/phase ACK/no-card/busy/failure/identity/perspective OK");
}
