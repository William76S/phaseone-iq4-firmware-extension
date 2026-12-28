#include "../halation_142/glow.h"
#include "router.h"
#include "../film_grain_143/grain.h"
#include "../cube_lut_133/lut.h"
#include "../cube_lut_133/test_support.h"
#include "render.h"
#include "share146.h"
#include "../power_diagnostics_116/activity.h"
#include "../perspective_90/resample.h"
#include <assert.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdexcept>
#include <thread>
#include <atomic>
#include <mutex>
alignas(16) static unsigned char node[0x100],raw[32],meta[0x80],payload[0x500],device[0x400],handler[0xa00],container[0x400],manager[0x100],group[0x1400],array[16],ifm[16];
static unsigned share_test146,share_copies146;static bool share_oom146;
static unsigned cancel_phase157;
static uint64_t current_epoch157;
extern "C" int iq4_new_raw_owner_current_157(uintptr_t,uint32_t,const Iq4NewRawOwner157*owner){
 return owner->epoch==current_epoch157;
}
static unsigned raw_calls,jpeg_calls,render_calls,free_calls,sleeps,render_mode,transform_calls;
static uint32_t render_width=16,render_height=12,encoded_width,encoded_height;
static uint8_t encoded_rgb[3*16*12];
static unsigned pixel_allocations,pixel_frees,pixels_live;
static size_t allocated_bytes157;
static int allocation_failure=-1,allocation_throw=-1;
static unsigned perspective_status;
static int32_t perspective_pitch;
static std::atomic<uint64_t> next_status_id{0};
static uint64_t current_status_id,last_begin_id,last_report_id;
static unsigned status_begins,status_reports;
static std::mutex status_mutex;
static bool transformed_pixels;
static bool ack=true,pinned=true,raw_ok=true,throw_render=false;static uint32_t render_result,stock_retry=2;
static uintptr_t u(void*p){return (uintptr_t)p;}
template<class T>void set(unsigned char*p,size_t o,T v){memcpy(p+o,&v,sizeof v);}
static Iq4NewRawPolicy55 policy{1,0,0,0,0,1,0,0,0,0};static Iq4PcCapture91 pc{};
static void admit(){iq4_tether_admit_97(u(node),u(raw),u(meta),u(payload),123,&policy,&pc,1700000000);}
static void admit_shared(uint64_t id){iq4_tether_admit_114(u(node),u(raw),u(meta),u(payload),123,&policy,&pc,1700000000,id);}
extern "C" int iq4_native_self_read_01(void*,uintptr_t p,void*out,size_t n){memcpy(out,(void*)p,n);return 1;}
extern "C" int tether97_router_pins(){return pinned;}
extern "C" void *tether97_pixels_alloc(size_t n){
 allocated_bytes157=n;
 const unsigned call=pixel_allocations++;
 if(allocation_throw==(int)call)throw std::runtime_error("pixels");
 if(allocation_failure==(int)call)return nullptr;
 assert(n&&n<=sizeof encoded_rgb);void*p=malloc(n);assert(p);++pixels_live;return p;
}
extern "C" void tether97_pixels_free(void*p){assert(p&&pixels_live);--pixels_live;++pixel_frees;free(p);}
// This contract port checks the router's ID/angle/error inputs. The production
// state machine is independently exercised by test_photo_status.c.
extern "C" uint64_t iq4_pc_photo_admit_114(){return ++next_status_id;}
extern "C" void iq4_pc_photo_begin_114(uint64_t id,float pitch,unsigned valid){
 std::lock_guard<std::mutex> guard(status_mutex);++status_begins;last_begin_id=id;
 if(!id||id>next_status_id.load()||id<=current_status_id)return;
 current_status_id=id;perspective_status=PC91_NONE;
 perspective_pitch=valid&&pitch>=-90&&pitch<=90?(int32_t)(pitch*10+(pitch<0?-0.5f:0.5f)):INT32_MIN;
}
static unsigned status_rank(unsigned value){
 if(value==PC91_NONE)return 0;if(value==PC91_WORKING)return 1;
 if(value==PC91_SAVED||value==PC92_LEVEL_SAVED||value==PC92_DISABLED||
    value==PC104_UNCORRECTED_SAVED)return 2;
 return 3;
}
extern "C" void iq4_pc_photo_report_114(uint64_t id,unsigned value){
 std::lock_guard<std::mutex> guard(status_mutex);++status_reports;last_report_id=id;
 if(!id||id!=current_status_id||value>PC104_UNCORRECTED_SAVED||
    status_rank(value)<=status_rank(perspective_status))return;
 perspective_status=value;
}

alignas(16) static unsigned char handlerB[0xa00];
static unsigned dest157, raw157[2], jpg157[2];
static uintptr_t fs157(unsigned dest){return u(dest?handlerB:handler)+0x6c0;}
static unsigned offer_at157,offer_step157,offer_fault157;
static void offer157(unsigned at,unsigned step){
 if(at!=offer_at157||step!=offer_step157)return;
 Iq4NewRawPolicy55 frozen=policy;frozen.jpeg_mask=2;frozen.raw_mask=2;
 Iq4NewRawSnapshot114 snap{pc,1700000000,last_begin_id};
 if(offer_fault157==1)++snap.status_id;
 uint8_t encoded[]={255,216,255,217};
 iq4_tether_jpeg_offer_146(u(node),&frozen,&snap,encoded,4,16,12,PC91_SAVED);
 memset(encoded,0,sizeof encoded);
 if(offer_fault157==3)set(payload,0xb8,124u);
}
extern "C" uintptr_t tether97_router_call(uintptr_t f,uintptr_t a,uintptr_t b,uintptr_t fs,uintptr_t,uintptr_t,uintptr_t,uintptr_t){
 if(f==0x8dcf98){assert(!pixels_live);offer157(4,1);assert(a==u(device)&&b==u(node));assert(fs==fs157(dest157));++raw157[dest157];++raw_calls;
  if(cancel_phase157==2)iq4_tether_invalidate_97(u(node));
  return raw_ok;}
 if(f==0x8dbbac){assert(a==u(manager)&&b==0);return stock_retry;}
 if(f==0x710a38){assert(a==500);++sleeps;offer157(2,sleeps);return 0;}
 assert(false);return 0;
}
extern "C" uint32_t iq4_tether_jpeg_render_97(uintptr_t a,uintptr_t b,uint32_t index,uint32_t mode,uint32_t quality,Iq4TetherJpeg97*out,Iq4TetherTransform97 transform,void*ctx){
 assert(a==u(ifm)&&b==u(node)&&index==7&&quality==100);++render_calls;render_mode=mode;
 if(cancel_phase157==1)iq4_tether_invalidate_97(u(node));
 if(throw_render)throw std::runtime_error("render");
 if(render_result){offer157(1,render_calls);return render_result;}
 if(share_test146&&render_calls==1){
  Iq4NewRawPolicy55 frozen=policy;Iq4NewRawSnapshot114 snap{pc,1700000000,last_begin_id};uintptr_t offered_node=u(node);
  if(share_test146==2)++snap.status_id;if(share_test146==3)offered_node+=16;
  if(share_test146==4)++frozen.grain;if(share_test146==5)++frozen.glow;
  if(share_test146==6)++frozen.size;if(share_test146==7)++frozen.crop;
  if(share_test146==8)++snap.capture_seconds;if(share_test146==9)snap.perspective.pitch+=1;
  if(share_test146==10)++snap.perspective.rotation;if(share_test146==11)++frozen.lut;
  assert(!frozen.jpeg_mask&&!frozen.raw_mask); // Real enqueue policy, before card receipt routes.
  if(share_test146==13){frozen.jpeg_mask=2;frozen.raw_mask=2;}
  if(share_test146==14){frozen.jpeg_mask=6;frozen.raw_mask=4;}
  uint8_t encoded[]={255,216,255,217};
  iq4_tether_jpeg_offer_146(offered_node,&frozen,&snap,encoded,4,16,12,PC91_SAVED);
  memset(encoded,0,sizeof encoded); // Copy must outlive card buffer reuse.
  return IQ4_TETHER_RENDER_BUSY97;
 }
 unsigned char rgb[3*16*12],before[sizeof rgb];for(unsigned i=0;i<sizeof rgb;++i)rgb[i]=(unsigned char)i;
 memcpy(before,rgb,sizeof rgb);Iq4TetherPixels97 changed{};++transform_calls;
 int transformed=0;
 try{transformed=transform(ctx,rgb,render_width,render_height,&changed);}
 catch(...){return IQ4_TETHER_RENDER_FAILED97;} // Same fence as the actual render worker.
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
extern "C" int iq4_tether_jpeg_copy_146(const uint8_t*in,uint32_t n,uint32_t w,uint32_t h,Iq4TetherJpeg97*out){
 ++share_copies146;if(share_oom146)return 0;assert(!out->data&&n==4&&in[0]==255&&in[3]==217);
 out->data=(uint8_t*)malloc(100);assert(out->data);memcpy(out->data,in,n);out->capacity=100;out->bytes=n;out->width=w;out->height=h;encoded_width=w;encoded_height=h;return 1;
}
extern "C" void iq4_tether_jpeg_free_97(Iq4TetherJpeg97*p){if(p->data){++free_calls;free(p->data);}*p={};}
extern "C" uint32_t iq4_jpeg_metadata_add_97(uint8_t*,uint32_t n,uint32_t cap,uint32_t seconds,uint32_t w,uint32_t h){assert(!pixels_live);offer157(3,1);assert(n==4&&cap==100&&seconds==1700000000&&w==encoded_width&&h==encoded_height);return n;}
extern "C" int iq4_tether_send_jpeg_97(uintptr_t fs,const char*name,const void*data,uint32_t bytes){assert(!pixels_live);offer157(5,1);assert(fs==fs157(dest157)&&strcmp(name,"P0000123.JPG")==0&&bytes==4);assert(data&&!memcmp(data,"\xff\xd8\xff\xd9",4));++jpg157[dest157];++jpeg_calls;return ack;}
static int store(){return iq4_tether_store_97(u(device),u(node),fs157(dest157),0,0,0,"P%07u.IIQ");}
static void reset(){assert(!pixels_live);share_test146=share_copies146=0;share_oom146=false;pixel_allocations=pixel_frees=0;allocation_failure=allocation_throw=-1;encoded_width=encoded_height=0;memset(encoded_rgb,0,sizeof encoded_rgb);iq4_tether_invalidate_97(u(node));raw_calls=jpeg_calls=render_calls=free_calls=sleeps=transform_calls=0;policy={1,0,0,0,0,1,0,0,0,0};pc={};render_width=16;render_height=12;ack=pinned=raw_ok=true;throw_render=false;render_result=0;stock_retry=2;perspective_status=~0u;perspective_pitch=INT32_MIN;current_status_id=last_begin_id=last_report_id=0;status_begins=status_reports=0;transformed_pixels=false;set(payload,0xb8,123u);set(device,0x1d0,u(node));set(node,0x70,0u);}
int main(){
 set(node,0x88,u(raw));set(node,0x90,u(meta));set(meta,0x40,u(payload));set(node,0xd8,7u);set(node,0x38,14204u);set(node,0x3c,10652u);set(node,0x70,0u);
 set(device,0,(uintptr_t)0xdbb8f0);set(device,0x1a8,u(group));set(handler,0,(uintptr_t)0xda37c0);set(handler,0x6c0,(uintptr_t)0xda3988);set(handler,0x710,u(container));set(container,0x328,u(ifm));
 set(manager,8,1u);set(manager,0x10,u(array));set(manager,0x48,u(node));set(array,0,u(group));

 memcpy(handlerB,handler,sizeof handlerB);
 set(device,0x2f0,fs157(0));set(device,0x2f8,fs157(1));
 unsigned total157=0,duplicate157=0;
 for(unsigned fmt:{1u,2u})for(unsigned size:{0u,2u})for(unsigned start:{0u,1u})
 for(unsigned late:{0u,1u,2u})for(unsigned issue:{0u,1u,2u,3u}){
  reset();memset(raw157,0,sizeof raw157);memset(jpg157,0,sizeof jpg157);
  dest157=start;const auto alt=1-start;
  policy.format=fmt;policy.size=size;admit_shared(iq4_pc_photo_admit_114());
  // A: original IIQ ACKs, JPEG fails. Same serial and device throughout.
  ack=false;
  assert(!store()&&raw157[start]==unsigned(fmt==2)&&jpg157[start]==1);
  assert(iq4_tether_retry_status_97(u(manager),0)==0);
  // B: either no switch (control), render failure, JPEG rejection after
  // successful IIQ, or IIQ rejection before JPEG.
  if(issue){
   dest157=alt;render_result=issue==1?IQ4_TETHER_RENDER_MEMORY97:0;
   raw_ok=issue!=3;
   assert(!store());
   assert(raw157[alt]==unsigned(fmt==2&&issue>=2));
   assert(jpg157[alt]==unsigned(issue>=2&&(fmt==1||issue==2)));
   assert(iq4_tether_retry_status_97(u(manager),0)==0);
  }
  // A: retry either own render or consume card copy on final BUSY / sleep.
  dest157=start;ack=raw_ok=true;
  offer_at157=late;offer_step157=render_calls+120;offer_fault157=0;
  if(late==2)offer_step157=sleeps+120;
  render_result=late?IQ4_TETHER_RENDER_BUSY97:0;
  assert(store()&&jpg157[start]==2&&iq4_tether_status_97()==IQ4_TETHER_ACK97);
  const unsigned dupe=raw157[start]-unsigned(fmt==2);
  assert(dupe==0);
  duplicate157+=dupe;++total157;
  assert(share_copies146==unsigned(late!=0));
  assert(store()&&jpg157[start]==2);
  Iq4PowerTether116 obs{};assert(iq4_power_tether_observe_116(&obs)&&!obs.pending&&!obs.failed&&!obs.worker);
  // A fresh capture on this node must not inherit earlier ACKs.
  offer_at157=offer_step157=0;render_result=0;
  unsigned before=raw157[start];admit();assert(store()&&jpg157[start]==3&&raw157[start]==before+unsigned(fmt==2));
 }
 printf("two-target trials=%u duplicate_RAW=%u\n",total157,duplicate157);dest157=0;
 for(unsigned format:{1u,2u}){
  reset();policy.format=format;admit();cancel_phase157=1;
  assert(!store()&&!raw_calls&&!jpeg_calls&&free_calls==1);
  cancel_phase157=0;
 }
 reset();policy.format=2;admit();cancel_phase157=2;
 assert(!store()&&raw_calls==1&&!jpeg_calls&&free_calls==1);cancel_phase157=0;
 reset();
 auto observe=[](uint64_t generation){
  return iq4_tether_admit_owned_157(u(node),u(raw),u(meta),u(payload),123,&policy,&pc,
   1700000000,iq4_pc_photo_admit_114(),generation);
 };
 current_epoch157=1;const auto old_serial157=observe(1);
 current_epoch157=2;const auto fresh=observe(2);
 assert(old_serial157&&fresh>old_serial157&&!observe(1));iq4_tether_cancel_157(u(node),old_serial157);
 assert(store()&&jpeg_calls==1&&!raw_calls);
 /* Delivery can race either the BUSY response or the wait which follows it. */
 for(unsigned format:{1u,2u})for(unsigned size:{0u,2u})for(unsigned at:{1u,2u})
  for(unsigned step=1;step<=120;++step){
   reset();policy.format=format;policy.size=size;
   offer_at157=at;offer_step157=step;offer_fault157=0;
   admit_shared(iq4_pc_photo_admit_114());render_result=IQ4_TETHER_RENDER_BUSY97;
   assert(store()==1&&jpeg_calls==1&&raw_calls==unsigned(format==2));
   assert(iq4_tether_status_97()==IQ4_TETHER_ACK97&&iq4_tether_retry_status_97(u(manager),0)==2);
   assert(share_copies146==1&&free_calls==1&&!transform_calls&&render_calls==step);
   assert(sleeps==step-unsigned(at==1));
  }
 for(unsigned step:{1u,120u})for(unsigned at:{1u,2u})for(unsigned fault:{1u,2u,3u,4u,5u}){
  reset();policy.format=2;offer_at157=at;offer_step157=step;offer_fault157=fault;
  share_oom146=fault==2;ack=fault!=4;
  admit_shared(iq4_pc_photo_admit_114());
  render_result=fault==5?IQ4_TETHER_RENDER_SOURCE97:IQ4_TETHER_RENDER_BUSY97;
  assert(!store()&&raw_calls==unsigned(fault==4)&&jpeg_calls==unsigned(fault==4));
  assert(free_calls==unsigned(fault>=3&&(fault!=5||(step==1&&at==1))));
  if(fault==5)assert(!sleeps&&render_calls==1);
  if(fault==1||fault==2)assert(sleeps==120&&render_calls==120);
 }
 for(unsigned result:{IQ4_TETHER_RENDER_MEMORY97,IQ4_TETHER_RENDER_CACHE_RESOURCE157}){
  reset();policy.format=2;offer_at157=offer_step157=1;offer_fault157=0;
  admit_shared(iq4_pc_photo_admit_114());render_result=result;
  const bool ok=result==IQ4_TETHER_RENDER_MEMORY97;
  assert(store()==ok&&raw_calls==ok&&jpeg_calls==ok);
  assert(share_copies146==1&&free_calls==1&&!sleeps);
 }
 // Offers during EXIF insertion or host transfer have no remaining
 // consumer. They must not allocate a second JPEG.
 for(unsigned at:{3u,4u,5u}){
  reset();policy.format=2;offer_at157=at;offer_step157=1;offer_fault157=0;
  admit_shared(iq4_pc_photo_admit_114());
  assert(store()==1&&raw_calls==1&&jpeg_calls==1&&!share_copies146&&free_calls==1);
 }
 offer_at157=offer_step157=offer_fault157=0;
 puts("PASS 960 shared-copy arrival timings and 20 identity, allocation, ACK and source controls");
 for(unsigned format:{1u,2u})for(unsigned kind=1;kind<=14;++kind){
  reset();share_test146=kind;share_oom146=kind==12;policy.format=format;
  assert(!policy.jpeg_mask&&!policy.raw_mask); // policy_snapshot113 admission contract.
  const bool reused=kind==1||kind==13||kind==14;
  const uint64_t id=iq4_pc_photo_admit_114();admit_shared(id);
  assert(store()==1&&raw_calls==(format==2?1u:0u)&&jpeg_calls==1&&free_calls==1);
  assert(render_calls==(reused?1u:2u)&&transform_calls==(reused?0u:1u));
  assert(share_copies146==((reused||kind==12)?1u:0u));
  Iq4NewRawSnapshot114 snap{pc,1700000000,id};const uint8_t data[]={255,216,255,217};unsigned copies=share_copies146;
  iq4_tether_jpeg_offer_146(u(node),&policy,&snap,data,4,16,12,PC91_SAVED);
  assert(share_copies146==copies); // No idle cache once request ends.
 }
 for(unsigned format:{1u,2u})for(unsigned effects:{0u,1u}){
  reset();policy.format=format;policy.grain=(uint64_t(143)<<32)|2;policy.glow=effects?0x55:0;
  const auto frozen=policy;admit();policy.grain=(uint64_t(144)<<32)|3;policy.glow=0x56;
  unsigned char expected[sizeof encoded_rgb];for(unsigned i=0;i<sizeof expected;++i)expected[i]=(uint8_t)i;
  if(effects)assert(iq4_glow_rgb_142(frozen.glow,expected,sizeof expected,48,expected,sizeof expected,48,16,12,3,nullptr)==1);
  assert(iq4_grain_rgb_143(frozen.grain,expected,sizeof expected,48,expected,sizeof expected,48,16,12,nullptr)==1);
  assert(store()==1&&jpeg_calls==1&&raw_calls==(format==2?1u:0u)&&!memcmp(expected,encoded_rgb,sizeof expected));
 }
 reset();policy.glow=0x55;admit();policy.glow=0x56;
 {unsigned char expected[sizeof encoded_rgb];for(unsigned i=0;i<sizeof expected;++i)expected[i]=(unsigned char)i;
  assert(iq4_glow_rgb_142(0x55,expected,sizeof expected,48,expected,sizeof expected,48,16,12,3,nullptr)==1);
  assert(store()==1&&jpeg_calls==1&&transformed_pixels&&!memcmp(expected,encoded_rgb,sizeof expected));}
 reset();unsigned lut_error=0;auto*lut=iq4_cube_parse_133(lut_invert133,sizeof lut_invert133-1,&lut_error);assert(lut&&!lut_error&&iq4_lut_install_133(lut));
 policy.lut=iq4_lut_capture_133();admit();iq4_lut_release_133(policy.lut);
 lut=iq4_cube_parse_133(lut_identity133,sizeof lut_identity133-1,&lut_error);assert(lut&&iq4_lut_install_133(lut));iq4_lut_set_mode_133(0);
 assert(store()==1&&jpeg_calls==1&&transformed_pixels);
 for(size_t i=0;i<sizeof encoded_rgb;++i)assert(encoded_rgb[i]==255-(uint8_t)i);
 reset();const uint64_t before_native=next_status_id.load();
 assert(store()==1&&raw_calls==1&&!render_calls); // unclassified/BlackRef native
 assert(!status_begins&&!status_reports&&next_status_id.load()==before_native);
 reset();iq4_tether_admit_97(u(node),u(raw),u(meta),u(payload),123,nullptr,&pc,0);
 assert(!store()&&!raw_calls&&!jpeg_calls&&!render_calls&&iq4_tether_retry_status_97(u(manager),0)==0);
 reset();policy.size=3;admit();assert(!store()&&!raw_calls&&!jpeg_calls);
 reset();policy.format=0;const uint64_t before_raw=next_status_id.load();
 admit();assert(store()==1&&raw_calls==1&&!jpeg_calls);
 assert(!status_begins&&!status_reports&&next_status_id.load()==before_raw);
 reset();admit();policy.format=0;assert(store()==1&&!raw_calls&&jpeg_calls==1&&render_mode==0&&free_calls==1);assert(iq4_tether_status_97()==IQ4_TETHER_ACK97);
 assert(store()==1&&jpeg_calls==1&&render_calls==1); // same transfer already ACKed
 reset();policy.size=2;admit();assert(store()==1&&render_mode==2&&!raw_calls);
 reset();policy.format=2;admit();ack=false;assert(!store()&&raw_calls==1&&jpeg_calls==1&&free_calls==1);assert(iq4_tether_retry_status_97(u(manager),0)==0);
 Iq4PowerTether116 power_sample116{};
 assert(iq4_power_tether_observe_116(&power_sample116)&&power_sample116.pending==1&&power_sample116.failed==1&&!power_sample116.worker);
 stock_retry=1;assert(iq4_tether_retry_status_97(u(manager),0)==1);stock_retry=2;
 ack=true;assert(store()==1&&raw_calls==1&&jpeg_calls==2);assert(iq4_tether_retry_status_97(u(manager),0)==2);
 assert(iq4_power_tether_observe_116(&power_sample116)&&!power_sample116.pending&&!power_sample116.failed);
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
 assert(!store()&&jpeg_calls==1&&!transformed_pixels&&perspective_status==PC91_SAVE_FAILED);
 ack=true;assert(store()==1&&jpeg_calls==2&&perspective_status==PC91_SAVE_FAILED); // Same photo retains its first failure.
 // Metadata, source, lens and nonfinite values still fail; plain fallback
 // must not disguise a corrupt identity or failed correction allocation.
 for(unsigned error:{PC91_METADATA,PC91_SOURCE,PC91_LENS,PC91_MEMORY,PC91_CANCELLED}){
  reset();pc.enabled=1;pc.pitch=40;pc.focal=105;pc.error=error;pc.rotation=INT32_MIN;admit();
  assert(!store()&&transform_calls==1&&!jpeg_calls&&!raw_calls&&!transformed_pixels&&perspective_status==error);
 }
 for(float angle:{-91.f,-90.f,90.f,91.f}){
  reset();pc.enabled=1;pc.pitch=angle;pc.focal=105;pc.error=PC91_RANGE;pc.rotation=INT32_MIN;admit();
  const bool valid=angle>=-90&&angle<=90;
  assert(store()==int(valid)&&jpeg_calls==unsigned(valid)&&!raw_calls);
  assert(perspective_status==(valid?PC104_UNCORRECTED_SAVED:PC91_METADATA));
 }
 reset();pc.enabled=1;pc.pitch=__builtin_nanf("");pc.focal=105;pc.error=PC91_RANGE;pc.rotation=INT32_MIN;admit();
 assert(!store()&&!jpeg_calls&&!raw_calls&&!transformed_pixels&&perspective_status==PC91_METADATA&&perspective_pitch==INT32_MIN);
 for(unsigned error:{IQ4_TETHER_RENDER_SOURCE97,IQ4_TETHER_RENDER_CONTRACT97,
                     IQ4_TETHER_RENDER_MEMORY97,IQ4_TETHER_RENDER_ENCODE97,IQ4_TETHER_RENDER_FAILED97}){
  reset();pc.enabled=1;pc.pitch=8;pc.focal=105;admit();render_result=error;
  const unsigned expected=error==IQ4_TETHER_RENDER_MEMORY97?PC91_MEMORY:
    (error==IQ4_TETHER_RENDER_SOURCE97||error==IQ4_TETHER_RENDER_CONTRACT97)?PC91_SOURCE:PC91_SAVE_FAILED;
  assert(!store()&&!jpeg_calls&&!raw_calls&&perspective_status==expected&&perspective_pitch==80);
 }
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
  assert(pixel_allocations==1&&allocated_bytes157==12*12*3&&pixel_frees==1&&!pixels_live);
  assert(perspective_status==(pitch==8.f?PC91_SAVED:pitch==0.f?PC92_LEVEL_SAVED:PC104_UNCORRECTED_SAVED));
 }
 // Allocation failure/exception never produces an uncropped success or RAW
 // fallback. Exercise both the projected and plain crop allocations.
 for(float pitch:{8.f,0.f})for(bool throwing:{false,true}){
  reset();policy.crop=4;policy.format=2;pc.enabled=1;pc.pitch=pitch;pc.focal=105;admit();
  if(throwing)allocation_throw=0;else allocation_failure=0;
  assert(!store()&&!jpeg_calls&&!raw_calls&&!pixels_live&&!pixel_frees&&perspective_status==PC91_MEMORY);
  allocation_failure=allocation_throw=-1;policy.crop=0;
  assert(store()==1&&raw_calls==1&&jpeg_calls==1&&encoded_width==12&&encoded_height==12&&!pixels_live);
 }
 // ACK retry retains the crop and avoids sending the full RAW twice.
 reset();policy.crop=2;policy.format=2;admit();ack=false;
 assert(!store()&&raw_calls==1&&jpeg_calls==1&&encoded_width==16&&encoded_height==9&&!pixels_live);
 policy.crop=4;ack=true;assert(store()==1&&raw_calls==1&&jpeg_calls==2&&encoded_height==9&&!pixels_live);
 reset();admit();iq4_tether_invalidate_97(u(node));assert(store()==1&&raw_calls==1&&!render_calls);
 // Regression: no-card IQP used to update only the low status word and leave
 // a previous card photograph's angle visible, even after an ACK failure.
 reset();uint64_t previous=iq4_pc_photo_admit_114();
 iq4_pc_photo_begin_114(previous,2.5f,1);iq4_pc_photo_report_114(previous,PC91_SAVED);
 pc.enabled=1;pc.pitch=8.f;pc.focal=105;admit();
 assert(store()==1&&perspective_pitch==80&&perspective_status==PC91_SAVED&&last_begin_id==last_report_id);
 pc.pitch=12.f;admit();ack=false;
 assert(!store()&&perspective_pitch==120&&perspective_status==PC91_SAVE_FAILED);
 // A disabled or unverifiable next photograph explicitly clears old angle.
 pc.enabled=0;admit();ack=true;
 assert(store()==1&&perspective_pitch==INT32_MIN&&perspective_status==PC92_DISABLED);
 pc.enabled=1;pc.error=PC91_METADATA;admit();
 assert(!store()&&perspective_pitch==INT32_MIN&&perspective_status==PC91_METADATA);
 // A receipt-provided ID is reused verbatim: no additional admission, and
 // one destination's first failure cannot be erased by the other finishing.
 reset();pc.enabled=1;pc.pitch=8.f;pc.focal=105;
 uint64_t shared=iq4_pc_photo_admit_114();const uint64_t count_before_shared=next_status_id.load();
 admit_shared(shared);assert(next_status_id.load()==count_before_shared&&!status_begins);
 iq4_pc_photo_begin_114(shared,8.f,1);iq4_pc_photo_report_114(shared,PC91_SAVED); // card
 ack=false;assert(!store()&&last_begin_id==shared&&last_report_id==shared&&perspective_status==PC91_SAVE_FAILED);
 ack=true;assert(store()==1&&last_report_id==shared&&perspective_status==PC91_SAVE_FAILED&&perspective_pitch==80);
 // Late old IQP work can finish normally but never replace a newer card UI.
 reset();pc.enabled=1;pc.pitch=8.f;pc.focal=105;
 const uint64_t old=iq4_pc_photo_admit_114();admit_shared(old);
 const uint64_t newer=iq4_pc_photo_admit_114();
 iq4_pc_photo_begin_114(newer,12.f,1);iq4_pc_photo_report_114(newer,PC92_LEVEL_SAVED);
 assert(store()==1&&last_begin_id==old&&last_report_id==old);
 assert(current_status_id==newer&&perspective_pitch==120&&perspective_status==PC92_LEVEL_SAVED);
 reset();std::atomic<bool> stop{false};
 alignas(16) unsigned char other_node[0x100]{};
 std::thread producer([&]{const Iq4NewRawPolicy55 other{1,0,0,0,0,1,0,0,0,0};const Iq4PcCapture91 disabled{};
  while(!stop.load()){
   iq4_tether_admit_97(u(other_node),u(raw),u(meta),u(payload),123,&other,&disabled,1700000000);
   iq4_tether_invalidate_97(u(other_node));
  }
 });
 for(unsigned i=0;i<2000;++i){iq4_tether_invalidate_97(u(node));admit();assert(store()==1);}
 stop.store(true);producer.join();assert(raw_calls==0&&jpeg_calls==2000);
 puts("tether router: policy/phase ACK/no-card/busy/failure/identity/perspective, late pixel-angle freeze, independent crop after perspective, snapshot/dimensions/portrait/OOM/retry cleanup, shared photo status ID/current angle/failure/old completion OK");
}
