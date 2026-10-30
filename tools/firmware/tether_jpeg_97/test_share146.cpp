/* Real handoff state machine with a deliberately blocked allocation/copy
 * port. No camera, native memory or transfer success is simulated as real. */
#include "share146.h"
#include "render.h"
#include <cassert>
#include <cstring>
#include <cstdlib>
#include <atomic>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <cstdio>
struct Shot{uintptr_t node;uint64_t status_id;uint32_t seconds;Iq4NewRawPolicy55 policy;Iq4PcCapture91 perspective;};
static std::mutex mutex146;
static std::condition_variable cv146;
static bool block146,entered146,permit146,oom146;
static std::atomic<unsigned> allocations146{0},frees146{0};
extern "C" int iq4_tether_jpeg_copy_146(const uint8_t*p,uint32_t n,uint32_t w,uint32_t h,Iq4TetherJpeg97*out){
 {std::unique_lock<std::mutex> lock(mutex146);if(block146){entered146=true;cv146.notify_all();cv146.wait(lock,[]{return permit146;});}}
 if(oom146)return 0;assert(!out->data&&p&&n==4);out->data=(uint8_t*)malloc(n);assert(out->data);memcpy(out->data,p,n);out->bytes=out->capacity=n;out->width=w;out->height=h;++allocations146;return 1;
}
extern "C" void iq4_tether_jpeg_free_97(Iq4TetherJpeg97*p){if(p->data){free(p->data);++frees146;}*p={};}
#include "share146.inc"
static const uint8_t jpeg146[]={255,216,255,217};
static Shot shot146(uint64_t id){Shot s{};s.node=0x123400;s.status_id=id;s.seconds=1700000000;s.policy={2,2,4,0,0,7,3,0x55,1234,UINT64_C(0x567800000002)};s.perspective={1,105,0,8.5f,90};return s;}
static void offer146(const Shot&s,unsigned success=PC91_SAVED){Iq4NewRawSnapshot114 p{s.perspective,s.seconds,s.status_id};iq4_tether_jpeg_offer_146(s.node,&s.policy,&p,jpeg146,4,5660,4245,success);}
int main(){
 Shot a=shot146(1),b=shot146(2);offer146(a);assert(!allocations146);
 {
  SharedRequest146 request(a);unsigned status=0;Iq4TetherJpeg97 out{};offer146(a);offer146(a);
  assert(allocations146==1&&request.take(&out,&status)&&status==PC91_SAVED&&!memcmp(out.data,jpeg146,4));
  offer146(a);assert(allocations146==1);iq4_tether_jpeg_free_97(&out);assert(!request.take(&out,&status));
 }
 {
  SharedRequest146 request(a);for(unsigned i=0;i<16;++i){Shot wrong=a;
   switch(i){case 0:++wrong.node;break;case 1:++wrong.status_id;break;case 2:++wrong.seconds;break;
    case 3:++wrong.policy.format;break;case 4:++wrong.policy.size;break;case 5:++wrong.policy.sd_mode;break;
    case 6:++wrong.perspective.enabled;break;case 7:++wrong.perspective.error;break;case 8:++wrong.policy.generation;break;
    case 9:++wrong.policy.crop;break;case 10:++wrong.policy.glow;break;case 11:++wrong.policy.lut;break;
    case 12:++wrong.policy.grain;break;case 13:++wrong.perspective.focal;break;
    case 14:wrong.perspective.pitch=-wrong.perspective.pitch;break;case 15:++wrong.perspective.rotation;break;}
   offer146(wrong);assert(allocations146==1);
  }
  offer146(a,PC91_MEMORY);assert(allocations146==1);oom146=true;offer146(a);oom146=false;assert(allocations146==1);
 }
 // Real admissions have no physical route masks yet. The card receipt can
 // later resolve them, or clear them again on a pre-render busy retry.
 for(unsigned initial:{0u,2u,4u,6u})for(unsigned routed:{0u,2u,4u,6u}){
  Shot waiting=a,card=a;waiting.policy.jpeg_mask=initial;waiting.policy.raw_mask=initial;
  card.policy.jpeg_mask=routed;card.policy.raw_mask=routed;
  const unsigned before=allocations146;
  SharedRequest146 request(waiting);Iq4TetherJpeg97 out{};unsigned status=0;
  assert(request.epoch);offer146(card);assert(request.take(&out,&status)&&status==PC91_SAVED);
  assert(allocations146==before+1);iq4_tether_jpeg_free_97(&out);
 }
 for(unsigned invalid=0;invalid<7;++invalid){
  Shot bad=a;
  switch(invalid){case 0:bad.policy.format=0;break;case 1:bad.policy.size=1;break;
   case 2:bad.policy.crop=9;break;case 3:bad.policy.sd_mode=6;break;
   case 4:bad.policy.generation=0;break;case 5:bad.status_id=0;break;case 6:bad.node=0;break;}
  const unsigned before=allocations146;
  {SharedRequest146 rejected(bad);assert(!rejected.epoch);offer146(bad);}
  {SharedRequest146 request(a);offer146(bad);Iq4TetherJpeg97 out{};unsigned status=0;assert(!request.take(&out,&status));}
  assert(allocations146==before);
 }
 // JPEG Only is eligible, but a different frozen output intent is not an
 // identical policy even though neither physical mask is required.
 {Shot only=a;only.policy.format=1;const unsigned before=allocations146;
  SharedRequest146 request(only);offer146(a);assert(allocations146==before);
  offer146(only);Iq4TetherJpeg97 out{};unsigned status=0;assert(request.take(&out,&status));iq4_tether_jpeg_free_97(&out);}
 // Old copy finishes after its request ended and a different photo started.
 block146=true;entered146=permit146=false;
 auto*old=new SharedRequest146(a);std::thread late([&]{offer146(a);});
 {std::unique_lock<std::mutex> lock(mutex146);cv146.wait(lock,[]{return entered146;});}
 delete old;
 {
  SharedRequest146 next(b);
  {std::lock_guard<std::mutex> lock(mutex146);permit146=true;cv146.notify_all();}
  late.join();block146=false;Iq4TetherJpeg97 out{};unsigned status=0;assert(!next.take(&out,&status)&&allocations146==frees146);
  offer146(b,PC104_UNCORRECTED_SAVED);assert(next.take(&out,&status)&&status==PC104_UNCORRECTED_SAVED);iq4_tether_jpeg_free_97(&out);
 }
 // Unconsumed offer is reclaimed when the synchronous IQP job fails/exits.
 {SharedRequest146 request(a);offer146(a);assert(allocations146==frees146+1);}
 assert(allocations146==frees146&&!share146.epoch&&!share146.jpeg.data);
 // Multiple offers can race outside the lock; exactly one becomes owned.
 {SharedRequest146 request(a);std::thread first([&]{offer146(a);});std::thread second([&]{offer146(a);});first.join();second.join();assert(allocations146==frees146+1);}
 assert(allocations146==frees146);
 puts("PASS JPEG sharing: zero-mask admission, route-only changes, exact immutable photo/render-policy/pose, IIQ/invalid rejection, no idle cache, OOM fallback, duplicate offer, late old generation, racing copy, single consume and failure cleanup");
}
