#include "router.h"
#include "../cube_lut_133/lut.h"
#include "../halation_142/glow.h"
#include "../film_grain_143/grain.h"
#include "render.h"
#include "share146.h"
#include "transport.h"
#include "../jpeg_metadata_97/metadata.h"
#include "../native_runtime_01/self_read.h"
#include "../perspective_90/resample.h"
#include "../jpeg_crop_112/crop.h"
#include "../power_diagnostics_116/activity.h"
#if !defined(IQ4_TETHER_ROUTER_HOST97) || defined(IQ4_DVFS_TEST117)
#include "../power_policy_117/runtime.h"
#endif
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

namespace {
struct Destination157 {uintptr_t fs;uint32_t raw_ack,jpeg_ack;};
struct Shot {
 uintptr_t node,raw,meta,payload,device;
 Destination157 current,other;
 uint64_t serial,status_id;
 uint32_t number,seconds,failed;
 Iq4NewRawPolicy55 policy;Iq4PcCapture91 perspective;
};
// Hash-pinned stock singleton allocates exactly64 distinct0xe0 ImageNodes.
//128 identity slots cannot exhaust even before lifecycle invalidation.
static Shot shots[128];
static uint64_t sequence;
static uint32_t lock,worker,status;
/* Only bounded POD snapshot/receipt operations run under this lock. No render,
 * transport, sleep, external callback or native manager lock is acquired here.
 * Admission and a real ACK cannot be forgotten by a failed try-lock. */
static bool enter(){
 for(;;){unsigned z=0;if(__atomic_compare_exchange_n(&lock,&z,1u,false,__ATOMIC_ACQUIRE,__ATOMIC_RELAXED))return true;
#if defined(__aarch64__)
  __asm__ volatile("yield" ::: "memory");
#endif
 }
}
static void leave(){__atomic_store_n(&lock,0u,__ATOMIC_RELEASE);}
static void report(unsigned v){__atomic_store_n(&status,v,__ATOMIC_RELEASE);}
static bool read(uintptr_t p,void*out,size_t n){
 unsigned char other[64];return p>=4096&&n<=sizeof other&&p<=UINTPTR_MAX-n&&
  iq4_native_self_read_01(nullptr,p,out,n)==1&&
  iq4_native_self_read_01(nullptr,p,other,n)==1&&!memcmp(out,other,n);
}
template<class T> static bool scalar(uintptr_t p,T&v){return read(p,&v,sizeof v);}
#ifdef IQ4_TETHER_ROUTER_HOST97
extern "C" uintptr_t tether97_router_call(uintptr_t,uintptr_t,uintptr_t,uintptr_t,uintptr_t,uintptr_t,uintptr_t,uintptr_t);
extern "C" int tether97_router_pins(void);
extern "C" void *tether97_pixels_alloc(size_t);
extern "C" void tether97_pixels_free(void*);
static void *allocate_pixels(size_t n){return tether97_pixels_alloc(n);}
static void free_pixels(void*p){if(p)tether97_pixels_free(p);}
static bool pins(){return tether97_router_pins()==1;}
static uintptr_t call(uintptr_t f,uintptr_t a=0,uintptr_t b=0,uintptr_t c=0,uintptr_t d=0,uintptr_t e=0,uintptr_t g=0,uintptr_t h=0){return tether97_router_call(f,a,b,c,d,e,g,h);}
#else
#include "router_pins.h"
static void *allocate_pixels(size_t n){return malloc(n);}
static void free_pixels(void*p){free(p);}
#include "../perspective_90/capture_ready_pins104.h"
static bool pins(){
 static uint32_t checked=0;if(__atomic_load_n(&checked,__ATOMIC_ACQUIRE))return true;
 unsigned char b[64];for(const auto&p:tether_router_pins97)for(size_t i=0;i<p.size;i+=sizeof b){
  const size_t n=p.size-i<sizeof b?p.size-i:sizeof b;
  if(iq4_native_self_read_01(nullptr,p.va+i,b,n)!=1||memcmp(b,p.bytes+i,n))return false;
 }
 for(const auto&p:Pc104ReadyPins){
  if(p.bytes>sizeof b||iq4_native_self_read_01(nullptr,p.va,b,p.bytes)!=1||
     memcmp(b,p.data,p.bytes))return false;
 }
 const uintptr_t site[]={0x8de4b8,0x8dbfa8};
 const uintptr_t target[]={(uintptr_t)iq4_tether_store_97,(uintptr_t)iq4_tether_retry_status_97};
 for(unsigned i=0;i<2;++i){uint32_t op=0;const int64_t d=(int64_t)target[i]-site[i];
  if((d&3)||d<-(INT64_C(1)<<27)||d>=(INT64_C(1)<<27)||!scalar(site[i],op)||op!=(0x94000000u|((uint32_t)(d>>2)&0x3ffffff)))return false;
 }
 __atomic_store_n(&checked,1u,__ATOMIC_RELEASE);return true;
}
static uintptr_t call(uintptr_t f,uintptr_t a=0,uintptr_t b=0,uintptr_t c=0,uintptr_t d=0,uintptr_t e=0,uintptr_t g=0,uintptr_t h=0){return ((uintptr_t(*)(uintptr_t,uintptr_t,uintptr_t,uintptr_t,uintptr_t,uintptr_t,uintptr_t))f)(a,b,c,d,e,g,h);}
#endif
static bool live(const Shot&s){
 uintptr_t raw=0,meta=0,payload=0;uint32_t number=0;unsigned char black=1;
 return s.node&&scalar(s.node+0x88,raw)&&raw==s.raw&&scalar(s.node+0x90,meta)&&meta==s.meta&&
  scalar(meta+0x40,payload)&&payload==s.payload&&scalar(payload+0xb8,number)&&number==s.number&&
  scalar(payload+0x490,black)&&!black;
}
static Shot* find(uintptr_t node){for(auto&s:shots)if(s.node==node)return &s;return nullptr;}
static bool transfer_current157(const Shot&s){
 if(!live(s)||!enter())return false;
 const auto*p=find(s.node);
 const bool current=p&&p->serial==s.serial&&p->device==s.device&&p->current.fs==s.current.fs;
 leave();return current;
}
static bool update(Shot&s,unsigned phase,bool failure){
 if(!enter())return false;auto*p=find(s.node);bool ok=p&&p->serial==s.serial;
 if(ok&&phase)ok=p->device==s.device&&p->current.fs==s.current.fs;
 if(ok){if(phase==1)p->current.raw_ack=1;if(phase==2)p->current.jpeg_ack=1;p->failed=failure;s=*p;}leave();return ok;
}
static bool ifm_for(uintptr_t fs,uintptr_t&ifm){
 uintptr_t vt=0,container=0;
 return fs>=4096+0x6c0&&scalar(fs,vt)&&vt==0xda3988&&scalar(fs-0x6c0,vt)&&vt==0xda37c0&&
  scalar(fs-0x6c0+0x710,container)&&container&&scalar(container+0x328,ifm)&&ifm>=4096;
}
struct PixelTransform {
 Shot shot;uint8_t*owned=nullptr;unsigned success_status=PC91_SAVED,failure_status=PC91_SAVE_FAILED;
 Iq4GlowPixels142 glow{};
 Iq4GrainPixels143 grain{};
 ~PixelTransform(){free_pixels(owned);}
 static int reject(PixelTransform&t,unsigned why){t.failure_status=why;return 0;}
 static int guard(){return 1;} // private synchronous pixels; source fenced by render97
 static int finish(PixelTransform&t,Iq4TetherPixels97*out){
  if(!t.glow.prepare(t.shot.policy.glow,out->data,out->width,out->height,guard,t.owned))return 0;
  if(!t.grain.prepare(t.shot.policy.grain,t.glow.pixels,out->width,out->height,guard,t.glow.owned?t.glow.owned:t.owned))return 0;
  out->data=t.grain.pixels;return 1;
 }
 static int perspective(PixelTransform&t,const uint8_t*rgb,uint32_t w,uint32_t h,const Iq4JpegCrop112 &cut){
  const auto&p=t.shot.perspective;
  if(!p.enabled)return 1;
  /* A range refusal describes an uncorrectable pose, not damaged RGB. Keep
   * the admitted photograph and report an uncorrected success only after
   * its real JPEG ACK. Unknown identity/source/memory stays a failure. */
  if(!live(t.shot))return reject(t,PC91_SOURCE);
  if(p.error&&p.error!=PC91_RANGE)return reject(t,p.error);
  uint32_t sw=0,sh=0;int32_t rotation=-1,canonical=-1;
  if(!scalar(t.shot.node+0x38,sw)||!scalar(t.shot.node+0x3c,sh)||!scalar(t.shot.node+0x70,rotation)||
     sw!=14204||sh!=10652||!pc90_rotation_101(rotation,&canonical)||canonical!=p.rotation)return reject(t,PC91_SOURCE);
  if(!iq4_pc_valid_pitch157(p.pitch))return reject(t,PC91_METADATA);
  if(p.focal<20||p.focal>250)return reject(t,PC91_LENS);
  if(w<2||h<2||w>5660||h>5660||(uint64_t)w*h>24026700)return reject(t,PC91_SOURCE);
  if(p.error==PC91_RANGE||p.pitch<-35||p.pitch>35){
   t.success_status=PC104_UNCORRECTED_SAVED;return 1;
  }
  if(p.pitch==0){t.success_status=PC92_LEVEL_SAVED;return 1;}
  Pc90Plan plan;if(!pc90_plan_oriented(p.rotation,p.pitch,(float)p.focal,53.4f,40.f,&plan)){
   t.success_status=PC104_UNCORRECTED_SAVED;return 1;
  }
  t.failure_status=PC91_MEMORY;
  t.owned=(uint8_t*)allocate_pixels(cut.bytes);if(!t.owned)return 0;
  t.failure_status=PC91_CANCELLED;
  if(!pc91_resample_crop157(rgb,t.owned,w,h,&plan,guard,cut))return 0;
  t.failure_status=PC91_SAVE_FAILED;return 1;
 }
 static int run(void*ctx,const uint8_t*rgb,uint32_t w,uint32_t h,Iq4TetherPixels97*out){
  auto&t=*(PixelTransform*)ctx;const uint8_t*pixels=rgb;
  size_t source_bytes=0;
  Iq4JpegCrop112 cut{};
  if(!out||t.owned||!iq4_jpeg_crop_bytes_112(w,h,&source_bytes)||
     !iq4_jpeg_crop_plan_112(w,h,t.shot.policy.crop,&cut))return reject(t,PC91_SOURCE);
  if(!perspective(t,rgb,w,h,cut))return 0;
  // A projected destination is already cropped. Level and out-of-range
  // captures still use the frozen crop of the original upright RGB.
  if(t.owned)pixels=t.owned;
  else if(t.shot.policy.crop){
   t.failure_status=PC91_MEMORY;
   t.owned=(uint8_t*)allocate_pixels(cut.bytes);if(!t.owned)return 0;
   Iq4JpegCrop112 actual{};
   if(!iq4_jpeg_crop_rgb24_112(rgb,source_bytes,w,h,t.shot.policy.crop,
                              t.owned,cut.bytes,&actual))return reject(t,PC91_SOURCE);
   t.failure_status=PC91_SAVE_FAILED;pixels=t.owned;
  }
  if(t.shot.policy.lut){
   if(!t.owned){t.owned=(uint8_t*)allocate_pixels(cut.bytes);if(!t.owned)return 0;}
   if(!iq4_lut_rgb_133(t.shot.policy.lut,pixels,t.owned,cut.width,cut.height,guard))return 0;
   pixels=t.owned;
  }
  *out={pixels,cut.width,cut.height,cut.width*3,cut.bytes};return finish(t,out);
 }
};
struct Worker {bool owns;Worker(){unsigned z=0;owns=__atomic_compare_exchange_n(&worker,&z,1u,false,__ATOMIC_ACQUIRE,__ATOMIC_RELAXED);}~Worker(){if(owns)__atomic_store_n(&worker,0u,__ATOMIC_RELEASE);}};
struct Jpeg {Iq4TetherJpeg97 value{};~Jpeg(){iq4_tether_jpeg_free_97(&value);}};
}
#include "share146.inc"
extern "C" uint32_t iq4_tether_status_97(){return __atomic_load_n(&status,__ATOMIC_ACQUIRE);}
extern "C" int iq4_power_tether_observe_116(Iq4PowerTether116 *out){
 if(!out)return 0;
 unsigned zero=0;
 if(!__atomic_compare_exchange_n(&lock,&zero,1u,false,__ATOMIC_ACQUIRE,__ATOMIC_RELAXED))return 0;
 Iq4PowerTether116 v{};
 v.worker=__atomic_load_n(&worker,__ATOMIC_ACQUIRE);
 v.status=__atomic_load_n(&status,__ATOMIC_ACQUIRE);
 for(const auto &s:shots){
  if(!s.node||s.policy.format==0)continue;
  if(!s.device){++v.unassigned;continue;}
  if(!s.current.jpeg_ack||(s.policy.format==2&&!s.current.raw_ack))++v.pending;
  if(s.failed)++v.failed;
 }
 leave();*out=v;return 1;
}
extern "C" void iq4_tether_admit_97(uintptr_t node,uintptr_t raw,uintptr_t meta,uintptr_t payload,uint32_t number,const Iq4NewRawPolicy55*p,const Iq4PcCapture91*pc,uint32_t seconds){
 const uint64_t status_id=node&&raw&&meta&&payload&&pc&&(!p||p->format!=0)?iq4_pc_photo_admit_114():0;
 iq4_tether_admit_114(node,raw,meta,payload,number,p,pc,seconds,status_id);
}
extern "C" void iq4_tether_admit_114(uintptr_t node,uintptr_t raw,uintptr_t meta,uintptr_t payload,uint32_t number,const Iq4NewRawPolicy55*p,const Iq4PcCapture91*pc,uint32_t seconds,uint64_t status_id){
 (void)iq4_tether_admit_owned_157(node,raw,meta,payload,number,p,pc,seconds,status_id,0);
}
extern "C" uint64_t iq4_tether_admit_owned_157(uintptr_t node,uintptr_t raw,uintptr_t meta,uintptr_t payload,uint32_t number,const Iq4NewRawPolicy55*p,const Iq4PcCapture91*pc,uint32_t seconds,uint64_t status_id,uint64_t epoch){
 if(!node||!raw||!meta||!payload||!pc||!enter())return 0;
 Iq4NewRawOwner157 owner{};owner.epoch=epoch;
 if(epoch&&iq4_new_raw_owner_current_157(node,0,&owner)!=1){leave();return 0;}
 Shot*slot=find(node);if(!slot)for(auto&s:shots)if(!s.node){slot=&s;break;}
 uint64_t previous=0,created=0;
 if(slot&&sequence!=UINT64_MAX){previous=slot->policy.lut;*slot={};slot->node=node;slot->raw=raw;slot->meta=meta;slot->payload=payload;
  slot->number=number;slot->seconds=seconds;slot->status_id=status_id;
  if(p&&p->format<=2&&(p->size==0||p->size==2)&&p->crop<=IQ4_JPEG_CROP_MODE_17_6_112&&iq4_lut_retain_133(p->lut))slot->policy=*p;
  else slot->policy.format=3; // ordinary capture with unavailable policy: hold, never RAW fallback
  slot->perspective=*pc;slot->serial=created=++sequence;
 }leave();iq4_lut_release_133(previous);return created;
}
extern "C" void iq4_tether_cancel_157(uintptr_t node,uint64_t serial){
 if(!node||!serial||!enter())return;
 uint64_t previous=0;auto*p=find(node);
 if(p&&p->serial==serial){previous=p->policy.lut;*p={};}
 leave();iq4_lut_release_133(previous);
}
extern "C" void iq4_tether_invalidate_97(uintptr_t node){
 uint64_t previous=0;if(!enter())return;for(auto&s:shots)if(s.node==node){previous=s.policy.lut;s={};}leave();iq4_lut_release_133(previous);
}
extern "C" int iq4_tether_store_97(uintptr_t device,uintptr_t node,uintptr_t fs,uintptr_t constants,uintptr_t identity,uintptr_t firmware,const char*pattern){
 Shot shot{};bool found=false;Iq4LutLease133 lut;
 if(enter()){if(auto*p=find(node)){p->device=device;shot=*p;found=true;if(iq4_lut_retain_133(shot.policy.lut))lut.key=shot.policy.lut;else shot.policy.format=3;}leave();}
 // Black reference, calibration and any unclassified capture stay native.
 if(!found||shot.policy.format==0)return (int)call(0x8dcf98,device,node,fs,constants,identity,firmware,(uintptr_t)pattern);
#if !defined(IQ4_TETHER_ROUTER_HOST97) || defined(IQ4_DVFS_TEST117)
 /* Rendering, pixel transforms, encoding and transfer all belong to this
  * synchronous worker. A timed-out private consumer retains its own lease. */
 Iq4DvfsWork117 performance;
#endif
 Worker own;if(!own.owns){report(IQ4_TETHER_BUSY97);return 0;}
 bool pc_started=false;
 auto fail=[&](unsigned why=PC91_SAVE_FAILED){
  if(pc_started)iq4_pc_photo_report_114(shot.status_id,shot.perspective.enabled?why:PC92_DISABLED);
  update(shot,0,true);report(IQ4_TETHER_FAILED97);return 0;
 };
 try{
  if(shot.policy.format>2)return fail();
  /* State belongs to the photograph, not this card/IQP worker. The status
   * API ignores old IDs and merges concurrent reports for the shared ID. */
  iq4_pc_photo_begin_114(shot.status_id,shot.perspective.pitch,
   shot.perspective.enabled&&shot.perspective.error!=PC91_METADATA&&pc90_finite(shot.perspective.pitch));
  pc_started=true;
  iq4_pc_photo_report_114(shot.status_id,shot.perspective.enabled?PC91_WORKING:PC92_DISABLED);
  uintptr_t vt=0,held=0,ifm=0;uint32_t index=~0u;
  if(!pins()||!scalar(device,vt)||vt!=0xdbb8f0||!scalar(device+0x1d0,held)||held!=node||
    !live(shot)||!ifm_for(fs,ifm)||!scalar(node+0xd8,index)||index==~0u)return fail(PC91_SOURCE);
  if(!enter())return fail();auto*p=find(node);
  if(!p||p->serial!=shot.serial){leave();return fail();}
  /* The original ready-node storage handoff follows catalog geometry/angle
   * publication and mutex release (Pc104ReadyPins). Capture admission saw
   * a pooled node before those fields were filled. Freeze its pixel angle
   * here once; retries never replace it with a newer UI/rotation value. */
  if(p->perspective.enabled&&p->perspective.rotation==INT32_MIN){
   int32_t angle=0,canonical=0;
   if(!scalar(node+0x70,angle)||!pc90_rotation_101(angle,&canonical)){
    leave();return fail(PC91_SOURCE);
   }
   p->perspective.rotation=canonical;
  }
  /* The stock worker selects either of two filesystems (+2f0/+2f8).
   * Changing availability must not discard the other target's IIQ ACK.
   * A new capture clears both receipts at admission. */
  if(p->current.fs!=fs){
   if(p->other.fs&&p->other.fs!=fs){leave();return fail(PC91_SOURCE);}
   const Destination157 old=p->current;
   p->current=p->other.fs==fs?p->other:Destination157{fs,0,0};
   p->other=old;
  }
  p->device=device;p->failed=0;shot=*p;leave();
  if(shot.current.jpeg_ack){
   if(shot.policy.format==2&&!shot.current.raw_ack)return fail();
   report(IQ4_TETHER_ACK97);return 1;
  }
  Jpeg jpeg;unsigned saved_status;
  {
   // The synchronous encoder returns a separately owned JPEG. Release its
   // RGB scratch and retire the card offer before EXIF or any host wait.
   PixelTransform transform{shot};uint32_t result=IQ4_TETHER_RENDER_BUSY97;
   SharedRequest146 shared(shot);
   report(IQ4_TETHER_RENDERING97);
   // Native card JPEG/replay may temporarily own IFM render. Bounded wait is on
   // the IQP storage worker, never UI or RAW capture/manager locks.
   for(unsigned attempt=0;attempt<120;++attempt){
    if(!transfer_current157(shot))return fail();
    if(shared.take(&jpeg.value,&transform.success_status)){result=IQ4_TETHER_RENDER_OK97;break;}
    result=iq4_tether_jpeg_render_97(ifm,node,index,shot.policy.size,100,&jpeg.value,PixelTransform::run,&transform);
    if(result!=IQ4_TETHER_RENDER_BUSY97)break;
    /* A matching card render may finish while we try to acquire the
     * encoder. Take that copy before sleeping, including on the last try. */
    if(shared.take(&jpeg.value,&transform.success_status)){result=IQ4_TETHER_RENDER_OK97;break;}
    call(0x710a38,500);
   }
   if((result==IQ4_TETHER_RENDER_BUSY97||result==IQ4_TETHER_RENDER_MEMORY97)&&shared.take(&jpeg.value,&transform.success_status))
    result=IQ4_TETHER_RENDER_OK97;
   if(result!=IQ4_TETHER_RENDER_OK97)return fail((result==IQ4_TETHER_RENDER_MEMORY97||result==IQ4_TETHER_RENDER_CACHE_RESOURCE157)?PC91_MEMORY:
    (result==IQ4_TETHER_RENDER_SOURCE97||result==IQ4_TETHER_RENDER_CONTRACT97)?PC91_SOURCE:transform.failure_status);
   if(!jpeg.value.data||!jpeg.value.bytes||!transfer_current157(shot))return fail(PC91_SOURCE);
   saved_status=transform.success_status;
  }
  jpeg.value.bytes=iq4_jpeg_metadata_add_97(jpeg.value.data,jpeg.value.bytes,jpeg.value.capacity,shot.seconds,jpeg.value.width,jpeg.value.height);
  if(shot.policy.format==2&&!shot.current.raw_ack){
   if(!transfer_current157(shot))return fail(PC91_SOURCE);
   report(IQ4_TETHER_RAW97);
   if(call(0x8dcf98,device,node,fs,constants,identity,firmware,(uintptr_t)pattern)!=1||!update(shot,1,false))return fail();
  }
  if(!transfer_current157(shot))return fail(PC91_SOURCE);
  char name[32];int n=snprintf(name,sizeof name,"P%07u.JPG",shot.number);
  if(n<0||(unsigned)n>=sizeof name)return fail();
  report(IQ4_TETHER_JPEG97);
  if(iq4_tether_send_jpeg_97(fs,name,jpeg.value.data,jpeg.value.bytes)!=1||!update(shot,2,false))return fail();
  iq4_pc_photo_report_114(shot.status_id,shot.perspective.enabled?saved_status:PC92_DISABLED);
  report(IQ4_TETHER_ACK97);return 1;
 }catch(...){return fail();}
}
extern "C" uint32_t iq4_tether_retry_status_97(uintptr_t manager,uint32_t index){
 const uint32_t original=(uint32_t)call(0x8dbbac,manager,index);
 if(original!=2)return original;
 // Only suppress the immediate spin for this exact failed IQP photograph.
 // Pending/unsaved ownership stays native. No fake success, forced disconnect,
 // RAW deletion or claim that a RAM-only failed transfer survived power loss.
 uintptr_t array=0,group=0,node=0;uint32_t count=0;
 if(!scalar(manager+8,count)||index>=count||!scalar(manager+0x10,array)||
    !scalar(array+index*8,group)||!group)return original;
 // 8DCC90 / 8DCDA4: each storage worker carries its native group at +1a8.
 // 8DC028: manager+48 is the exact node being retried.
 if(!scalar(manager+0x48,node))return original;
 bool stop=false;if(enter()){if(auto*p=find(node)){
  uintptr_t owned_group=0,held_node=0,vt=0;
  stop=p->failed&&p->device&&scalar(p->device,vt)&&vt==0xdbb8f0&&
   scalar(p->device+0x1a8,owned_group)&&owned_group==group&&
   scalar(p->device+0x1d0,held_node)&&held_node==node;
 }leave();}
 return stop?0u:original;
}
