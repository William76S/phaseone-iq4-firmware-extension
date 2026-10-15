#include "router.h"
#include "render.h"
#include "../perspective_90/resample.h"
#include <assert.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdexcept>
#include <thread>
#include <atomic>
alignas(16) static unsigned char node[0x100],raw[32],meta[0x80],payload[0x500],device[0x400],handler[0xa00],container[0x400],manager[0x100],group[0x1400],array[16],ifm[16];
static unsigned raw_calls,jpeg_calls,render_calls,free_calls,sleeps,render_mode,transform_calls;
static uint32_t render_width=16,render_height=12,encoded_width,encoded_height;
static uint8_t encoded_rgb[3*16*12];
static unsigned pixel_allocations,pixel_frees,pixels_live;
static int allocation_failure=-1,allocation_throw=-1;
static unsigned perspective_status;
static bool transformed_pixels;
static bool ack=true,pinned=true,raw_ok=true,throw_render=false;static uint32_t render_result,stock_retry=2;
static uintptr_t u(void*p){return (uintptr_t)p;}
template<class T>void set(unsigned char*p,size_t o,T v){memcpy(p+o,&v,sizeof v);}
static Iq4NewRawPolicy55 policy{1,0,0,0,0,1,0};static Iq4PcCapture91 pc{};
static void admit(){iq4_tether_admit_97(u(node),u(raw),u(meta),u(payload),123,&policy,&pc,1700000000);}
extern "C" int iq4_native_self_read_01(void*,uintptr_t p,void*out,size_t n){memcpy(out,(void*)p,n);return 1;}
extern "C" int tether97_router_pins(){return pinned;}
extern "C" void *tether97_pixels_alloc(size_t n){
 const unsigned call=pixel_allocations++;
 if(allocation_throw==(int)call)throw std::runtime_error("pixels");
 if(allocation_failure==(int)call)return nullptr;
 assert(n&&n<=sizeof encoded_rgb);void*p=malloc(n);assert(p);++pixels_live;return p;
}
extern "C" void tether97_pixels_free(void*p){assert(p&&pixels_live);--pixels_live;++pixel_frees;free(p);}
extern "C" void iq4_pc_photo_report_91(unsigned value){perspective_status=value;}
extern "C" uintptr_t tether97_router_call(uintptr_t f,uintptr_t a,uintptr_t b,uintptr_t,uintptr_t,uintptr_t,uintptr_t,uintptr_t){
 if(f==0x8dcf98){assert(a==u(device)&&b==u(node));++raw_calls;return raw_ok;}
 if(f==0x8dbbac){assert(a==u(manager)&&b==0);return stock_retry;}
 if(f==0x710a38){assert(a==500);++sleeps;return 0;}
 assert(false);return 0;
}
extern "C" uint32_t iq4_tether_jpeg_render_97(uintptr_t a,uintptr_t b,uint32_t index,uint32_t mode,uint32_t quality,Iq4TetherJpeg97*out,Iq4TetherTransform97 transform,void*ctx){
 assert(a==u(ifm)&&b==u(node)&&index==7&&quality==100);++render_calls;render_mode=mode;
 if(throw_render)throw std::runtime_error("render");if(render_result)return render_result;
 unsigned char rgb[3*16*12],before[sizeof rgb];for(unsigned i=0;i<sizeof rgb;++i)rgb[i]=(unsigned char)i;
 memcpy(before,rgb,sizeof rgb);Iq4TetherPixels97 changed{};++transform_calls;
 const int transformed=transform(ctx,rgb,render_width,render_height,&changed);
 transformed_pixels=changed.data&&changed.data!=rgb;
 assert(!memcmp(rgb,before,sizeof rgb)); // Ordinary native RGB is never rewritten.
 if(!transformed)return IQ4_TETHER_RENDER_TRANSFORM97;
 assert(changed.data&&changed.width&&changed.height&&changed.width<=render_width&&changed.height<=render_height);
 const size_t bytes=(size_t)changed.width*changed.height*3;
 assert(changed.stride==changed.width*3&&changed.capacity>=bytes&&bytes<=sizeof encoded_rgb);
 encoded_width=changed.width;encoded_height=changed.height;memcpy(encoded_rgb,changed.data,bytes);
 out->data=(uint8_t*)malloc(100);out->capacity=100;out->bytes=4;out->width=encoded_width;out->height=encoded_height;
 memcpy(out->data,"\xff\xd8\xff\xd9",4);return 0;
}
extern "C" void iq4_tether_jpeg_free_97(Iq4TetherJpeg97*p){if(p->data){++free_calls;free(p->data);}*p={};}
extern "C" uint32_t iq4_jpeg_metadata_add_97(uint8_t*,uint32_t n,uint32_t cap,uint32_t seconds,uint32_t w,uint32_t h){assert(n==4&&cap==100&&seconds==1700000000&&w==encoded_width&&h==encoded_height);return n;}
extern "C" int iq4_tether_send_jpeg_97(uintptr_t fs,const char*name,const void*,uint32_t bytes){assert(fs==u(handler)+0x6c0&&strcmp(name,"P0000123.JPG")==0&&bytes==4);++jpeg_calls;return ack;}
static int store(){return iq4_tether_store_97(u(device),u(node),u(handler)+0x6c0,0,0,0,"P%07u.IIQ");}
static void reset(){assert(!pixels_live);pixel_allocations=pixel_frees=0;allocation_failure=allocation_throw=-1;encoded_width=encoded_height=0;memset(encoded_rgb,0,sizeof encoded_rgb);iq4_tether_invalidate_97(u(node));raw_calls=jpeg_calls=render_calls=free_calls=sleeps=transform_calls=0;policy={1,0,0,0,0,1,0};pc={};render_width=16;render_height=12;ack=pinned=raw_ok=true;throw_render=false;render_result=0;stock_retry=2;perspective_status=~0u;transformed_pixels=false;set(payload,0xb8,123u);set(device,0x1d0,u(node));set(node,0x70,0u);}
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
 for(int32_t angle:{90,270,180,-90})for(float pitch:{8.f,0.f}){
  reset();pc.enabled=1;pc.pitch=pitch;pc.focal=105;pc.rotation=angle==-90?270:angle;
  set(node,0x70,angle);if(pc.rotation==90||pc.rotation==270){render_width=12;render_height=16;}
  admit();pc.enabled=0;pc.pitch=-30;pc.focal=23;pc.rotation=0; // Late UI changes cannot rewrite admitted pose.
  assert(store()==1&&transform_calls==1&&jpeg_calls==1&&free_calls==1&&!raw_calls);
 }
 for(int32_t original:{90,270,180}){
  reset();pc.enabled=1;pc.pitch=8;pc.focal=105;pc.rotation=original;set(node,0x70,original);
  if(original!=180){render_width=12;render_height=16;}
  admit();set(node,0x70,int32_t(original==90?270:90));
  assert(!store()&&transform_calls==1&&!jpeg_calls&&!raw_calls&&!free_calls);
 }
 reset();pc.enabled=1;pc.pitch=8;pc.focal=105;pc.rotation=90;set(node,0x70,int32_t(45));admit();
 assert(!store()&&transform_calls==1&&!jpeg_calls&&!raw_calls);
 // Admission precedes original catalog geometry/rotation publication. The
 // old pooled field is neither a legal-orientation gate nor the frozen angle.
 for(int32_t old:{0,90,270,12345})for(int32_t ready:{0,90,270,-90}){
  reset();pc.enabled=1;pc.pitch=8;pc.focal=105;pc.rotation=INT32_MIN;
  set(node,0x70,old);admit();
  set(node,0x70,ready);if(ready==90||ready==270||ready==-90){render_width=12;render_height=16;}
  pc.pitch=-30;pc.rotation=0; // A changed UI fixture cannot change capture pose.
  assert(store()==1&&jpeg_calls==1&&transformed_pixels&&perspective_status==PC91_SAVED);
 }
 // No late angle is invented. A genuinely unsupported ready-node angle is
 // rejected before borrowing RGB; the same admitted source can be retried.
 reset();pc.enabled=1;pc.pitch=8;pc.focal=105;pc.rotation=INT32_MIN;admit();set(node,0x70,int32_t(45));
 assert(!store()&&!transform_calls&&!jpeg_calls&&!raw_calls);
 set(node,0x70,int32_t(90));render_width=12;render_height=16;assert(store()==1&&jpeg_calls==1);
 // The first ready worker freezes the angle once, including when transfer
 // fails. A retry with a different ready angle is a source refusal.
 reset();policy.format=2;pc.enabled=1;pc.pitch=8;pc.focal=105;pc.rotation=INT32_MIN;admit();
 set(node,0x70,int32_t(90));render_width=12;render_height=16;ack=false;
 assert(!store()&&raw_calls==1&&jpeg_calls==1&&free_calls==1);
 ack=true;set(node,0x70,int32_t(270));assert(!store()&&raw_calls==1&&jpeg_calls==1);
 set(node,0x70,int32_t(90));assert(store()==1&&raw_calls==1&&jpeg_calls==2);
 // Safe tilt-range rejection retains a real uncorrected JPEG. Success is
 // reported only after the real ACK, not after generating bytes.
 for(float tilt:{-40.f,40.f})for(int32_t ready:{0,90,270}){
  reset();pc.enabled=1;pc.pitch=tilt;pc.focal=105;pc.error=PC91_RANGE;pc.rotation=INT32_MIN;
  admit();set(node,0x70,ready);if(ready){render_width=12;render_height=16;}
  assert(store()==1&&jpeg_calls==1&&!transformed_pixels&&perspective_status==PC104_UNCORRECTED_SAVED);
 }
 reset();pc.enabled=1;pc.pitch=40;pc.focal=105;pc.rotation=INT32_MIN;admit();ack=false;
 assert(!store()&&jpeg_calls==1&&!transformed_pixels&&perspective_status==~0u);
 ack=true;assert(store()==1&&jpeg_calls==2&&perspective_status==PC104_UNCORRECTED_SAVED);
 // Metadata, source, lens and nonfinite values still fail; plain fallback
 // must not disguise a corrupt identity or failed correction allocation.
 for(unsigned error:{PC91_METADATA,PC91_SOURCE,PC91_LENS,PC91_MEMORY,PC91_CANCELLED}){
  reset();pc.enabled=1;pc.pitch=40;pc.focal=105;pc.error=error;pc.rotation=INT32_MIN;admit();
  assert(!store()&&transform_calls==1&&!jpeg_calls&&!raw_calls&&!transformed_pixels);
 }
 reset();pc.enabled=1;pc.pitch=__builtin_nanf("");pc.focal=105;pc.error=PC91_RANGE;pc.rotation=INT32_MIN;admit();
 assert(!store()&&!jpeg_calls&&!raw_calls&&!transformed_pixels);
 // Independent crop consumes upright source pixels and freezes at admission.
 // Expected dimensions/offsets are explicit fixtures, not the crop helper.
 const unsigned landscape_w[]={16,16,16,16,12,15,14,16,16};
 const unsigned landscape_h[]={12,5,9,10,12,12,12,6,5};
 const unsigned landscape_x[]={0,0,0,0,2,0,1,0,0};
 const unsigned landscape_y[]={0,3,1,1,0,0,0,3,3};
 for(unsigned mode=0;mode<=8;++mode)for(bool portrait:{false,true})
 for(unsigned size:{0u,2u})for(unsigned format:{1u,2u}){
  reset();policy.crop=mode;policy.size=size;policy.format=format;
  if(portrait){render_width=12;render_height=16;set(node,0x70,90u);}
  admit();policy.crop=mode?0:8; // Menu changes cannot rewrite the pending shot.
  assert(store()==1&&jpeg_calls==1&&raw_calls==(format==2)&&render_mode==size);
  const unsigned ew=portrait?landscape_h[mode]:landscape_w[mode];
  const unsigned eh=portrait?landscape_w[mode]:landscape_h[mode];
  const unsigned ex=portrait?landscape_y[mode]:landscape_x[mode];
  const unsigned ey=portrait?landscape_x[mode]:landscape_y[mode];
  assert(encoded_width==ew&&encoded_height==eh&&transformed_pixels==(mode!=0));
  for(unsigned y=0;y<eh;++y)for(unsigned x=0;x<ew;++x)for(unsigned c=0;c<3;++c)
   assert(encoded_rgb[(y*ew+x)*3+c]==(uint8_t)(((y+ey)*render_width+x+ex)*3+c));
  assert(pixel_allocations==(mode!=0)&&pixel_frees==pixel_allocations&&!pixels_live);
 }
 reset();policy.crop=9;admit();assert(!store()&&!render_calls&&!jpeg_calls&&!raw_calls);
 // Crop follows full-frame perspective, including level/range fallback. The
 // expected full result is cropped by explicit row copies at the test edge.
 for(float pitch:{8.f,0.f,40.f})for(int32_t angle:{0,90,270,180}){
  reset();policy.crop=4;pc.enabled=1;pc.pitch=pitch;pc.focal=105;pc.rotation=angle;
  if(angle==90||angle==270){render_width=12;render_height=16;}
  set(node,0x70,angle);admit();
  uint8_t source[3*16*12],corrected[sizeof source];
  for(unsigned i=0;i<sizeof source;++i)source[i]=(uint8_t)i;
  const uint8_t*full=source;
  if(pitch==8.f){Pc90Plan plan{};assert(pc90_plan_oriented(angle,pitch,105.f,53.4f,40.f,&plan));
   assert(pc91_resample(source,corrected,render_width,render_height,&plan,[]{return 1;}));full=corrected;}
  assert(store()==1&&encoded_width==12&&encoded_height==12&&transformed_pixels);
  const unsigned ex=render_width==16?2:0,ey=render_height==16?2:0;
  for(unsigned y=0;y<12;++y)assert(!memcmp(encoded_rgb+y*36,full+((y+ey)*render_width+ex)*3,36));
  assert(pixel_allocations==(pitch==8.f?2u:1u)&&pixel_frees==pixel_allocations&&!pixels_live);
  assert(perspective_status==(pitch==8.f?PC91_SAVED:pitch==0.f?PC92_LEVEL_SAVED:PC104_UNCORRECTED_SAVED));
 }
 // Allocation failure/exception never produces an uncropped success or RAW
 // fallback, including failure after perspective already owns a full buffer.
 for(unsigned failing=0;failing<2;++failing)for(bool throwing:{false,true}){
  reset();policy.crop=4;policy.format=2;pc.enabled=1;pc.pitch=8;pc.focal=105;admit();
  if(throwing)allocation_throw=(int)failing;else allocation_failure=(int)failing;
  assert(!store()&&!jpeg_calls&&!raw_calls&&!pixels_live&&pixel_frees==failing);
  allocation_failure=allocation_throw=-1;policy.crop=0;
  assert(store()==1&&raw_calls==1&&jpeg_calls==1&&encoded_width==12&&encoded_height==12&&!pixels_live);
 }
 // ACK retry retains the crop and avoids sending the full RAW twice.
 reset();policy.crop=2;policy.format=2;admit();ack=false;
 assert(!store()&&raw_calls==1&&jpeg_calls==1&&encoded_width==16&&encoded_height==9&&!pixels_live);
 policy.crop=4;ack=true;assert(store()==1&&raw_calls==1&&jpeg_calls==2&&encoded_height==9&&!pixels_live);
 reset();admit();iq4_tether_invalidate_97(u(node));assert(store()==1&&raw_calls==1&&!render_calls);
 reset();std::atomic<bool> stop{false};
 alignas(16) unsigned char other_node[0x100]{};
 std::thread producer([&]{const Iq4NewRawPolicy55 other{1,0,0,0,0,1,0};const Iq4PcCapture91 disabled{};
  while(!stop.load()){
   iq4_tether_admit_97(u(other_node),u(raw),u(meta),u(payload),123,&other,&disabled,1700000000);
   iq4_tether_invalidate_97(u(other_node));
  }
 });
 for(unsigned i=0;i<2000;++i){iq4_tether_invalidate_97(u(node));admit();assert(store()==1);}
 stop.store(true);producer.join();assert(raw_calls==0&&jpeg_calls==2000);
 puts("tether router: policy/phase ACK/no-card/busy/failure/identity/perspective, late pixel-angle freeze, independent crop after perspective, snapshot/dimensions/portrait/OOM/retry cleanup OK");
}
