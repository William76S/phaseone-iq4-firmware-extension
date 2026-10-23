#include "cancel.h"
#include "../native_runtime_01/self_read.h"
#include <stddef.h>
#include <string.h>
#include "../melody_99/shared_pins.h"
#include "threshold_pin_121.h"
#include "../capture_mode_coupling_79/policy.h"
#if !defined(IQ4_DELAY_CANCEL_HOST105) && (!defined(__aarch64__) || !defined(__linux__))
#error "Delay cancellation requires exact AArch64 Linux or explicit host ports."
#endif
namespace {
/* These are an extension-owned ticket and input handoff only. They never
 * substitute for sensor readiness, capture Active, Done or RAW ownership. */
enum Phase {Idle,Waiting,Requested,Committed,Stopping,Canceled,DirectCommitted};
static uint64_t ticket;
static uint64_t next_generation;
static unsigned stage(uint64_t value){return (unsigned)(value&7u);}
static uint64_t with_stage(uint64_t value,unsigned phase){return (value&~UINT64_C(7))|phase;}
static uintptr_t owner_interface,remote_identity;
static uint32_t configured_ms;
static uintptr_t fa_abort_identity;
static uint64_t fa_abort_notified;
#ifdef IQ4_DELAY_CANCEL_HOST105
extern "C" uintptr_t delay105_host_target(uintptr_t);
extern "C" int delay105_host_pins(void);
extern "C" void delay105_host_before_cancel_cas(void);
#endif
template<class T> static T load(const T *p){return __atomic_load_n(p,__ATOMIC_ACQUIRE);}
template<class T> static void store(T *p,T v){__atomic_store_n(p,v,__ATOMIC_RELEASE);}
template<class F> static F native(uintptr_t p){
#ifdef IQ4_DELAY_CANCEL_HOST105
 p=delay105_host_target(p);
#endif
 return reinterpret_cast<F>(p);
}
static bool read(uintptr_t p,void *out,size_t n){
 unsigned char copy[64];
 return p>=4096&&n<=sizeof copy&&p<=UINTPTR_MAX-n&&
  iq4_native_self_read_01(nullptr,p,out,n)==1&&
  iq4_native_self_read_01(nullptr,p,copy,n)==1&&!memcmp(out,copy,n);
}
template<class T> static bool get(uintptr_t p,T *value){return read(p,value,sizeof *value);}
template<class T> static bool equal(uintptr_t p,T wanted){T v{};return get(p,&v)&&v==wanted;}
static bool pins(){
#ifdef IQ4_DELAY_CANCEL_HOST105
 return delay105_host_pins()==1;
#else
 #include "cancel_pins.h"
 unsigned char b[64];
 for(const auto &p:delay105_pins)for(size_t o=0;o<p.size;o+=sizeof b){
  size_t n=p.size-o;if(n>sizeof b)n=sizeof b;
  if(!read(p.va+o,b,n))return false;
  for(size_t j=0;j<n;++j){
   const uintptr_t a=p.va+o+j;
   if((a>=0x8f7e10&&a<0x8f7e14)||(a>=0x8f8460&&a<0x8f8464)||(a>=0x8f7de4&&a<0x8f7de8)||(a>=0x8f7dfc&&a<0x8f7e00)||(a>=0x8f7d88&&a<0x8f7d8c))continue;
   if(b[j]!=p.bytes[o+j])return false;
  }
 }
 for(unsigned i=0;i<5;++i){
  const uintptr_t va=i==0?0x8f7e10:i==1?0x8f8460:i==2?0x8f7de4:i==3?0x8f7dfc:0x8f7d88;
  const uintptr_t target=i==0?(uintptr_t)&iq4_delay_timer_arm_105:i==1?(uintptr_t)&iq4_delay_tick_wrapper_105:i==2?(uintptr_t)&iq4_delay_start_wrapper_105:i==3?(uintptr_t)&iq4_delay_threshold_wrapper_121:(uintptr_t)&iq4_capture_remote_value_123;
  const intptr_t delta=(intptr_t)target-(intptr_t)va;
  uint32_t word=0;
  if((delta&3)||delta<-(INT64_C(1)<<27)||delta>=(INT64_C(1)<<27)||!get(va,&word)||
   word!=((i==1||i==3?0x14000000u:0x94000000u)|((uint32_t)(delta/4)&0x03ffffffu)))return false;
 }
 return true;
#endif
}
struct Identity {uintptr_t self,timer,settings,remote;};
static bool identity(uintptr_t self,Identity *out){
 uintptr_t settings=0,group=0,db=0;
 if(!pins()||!equal<uintptr_t>(self,0xdc2400)||
  native<uintptr_t(*)()>(0x710b0c)()!=self||
  !get(self+0x608,&settings)||!get(self+0x618,&group)||!get(self+0x3a8,&db)||
  settings>UINTPTR_MAX-0x29c0||group>UINTPTR_MAX-0x1b8||
  !equal<uintptr_t>(group,0xbd5758)||!equal<uintptr_t>(group+0xe0,0x9f18e0)||
  !equal<uintptr_t>(db,0x9f18e0)||!equal<uintptr_t>(self+0x4f0,0xc24b40)||
  !equal<uintptr_t>(settings+0x2800,0x9f1c50)||
  !equal<uintptr_t>(settings+0x2810,0xbb1618)||
  !equal<uintptr_t>(settings+0x28e0,0x9f1c50)||
  !equal<uintptr_t>(settings+0x28f0,0xbb1638))return false;
 *out={self,self+0x4f0,settings,group+0xe0};return true;
}
static bool same(const Identity &id){
 return load(&owner_interface)==id.self&&load(&remote_identity)==id.remote;
}
static uintptr_t first_fa_abort(const Identity &id){
 uintptr_t progress=0;
 if(id.settings>UINTPTR_MAX-0x3970||!get(id.self+0x3e0,&progress)||progress<0x1000+0xe0)return 0;
 const uintptr_t group=progress-0xe0;
 if(group>UINTPTR_MAX-0x520||!equal<uintptr_t>(group,0xbf8660)||
  !equal<uintptr_t>(progress,0x9f18e0)||!equal<uintptr_t>(progress+0x10,0xbf8400)||
  !equal<uintptr_t>(group+0x440,0x9f18e0)||!equal<uintptr_t>(group+0x448,0x9f1988)||
  !equal<uintptr_t>(group+0x450,0xbf8468)||
  !equal<uintptr_t>(id.settings+0x36d8,0xbb1d38)||
  !equal<uintptr_t>(id.settings+0x36e0,0xbb1de0)||
  !equal<uintptr_t>(id.settings+0x36e8,0xbb17d0)||
  !equal<uintptr_t>(id.settings+0x3890,0x9f1c50)||
  !equal<uintptr_t>(id.settings+0x38a0,0xbb1810)||
  !native<bool(*)(uintptr_t)>(0x41497c)(progress)||
  native<uint32_t(*)(uintptr_t)>(0x584d54)(id.settings+0x36d8)!=1||
  native<uint32_t(*)(uintptr_t)>(0x414b28)(id.settings+0x3890)!=0)return 0;
 return group+0x440;
}
static bool fa_pins(){
#ifdef IQ4_DELAY_CANCEL_HOST105
 return delay105_host_pins()==1;
#else
 #include "fa_cancel_pins_107.h"
 unsigned char b[64];
 const Iq4UiPinHook99 hooks[]={
  {0x534d3c,(uintptr_t)&iq4_delay_fa_control_107,0x97fb7f1d},
  {0x534d6c,(uintptr_t)&iq4_delay_fa_control_107,0x97fb7f11},
  {0x5351f8,(uintptr_t)&iq4_delay_fa_control_107,0x97fb7dee},
  // The FA contract also covers the shared native delay Start/arm calls.
  // They must match these exact adapters, not the unpatched stock words.
  {0x8f7de4,(uintptr_t)&iq4_delay_start_wrapper_105,0x97ec7351},
  {0x8f7e10,(uintptr_t)&iq4_delay_timer_arm_105,0x97f876ce}};
 for(const auto &p:fa107_pins)for(size_t o=0;o<p.size;o+=sizeof b){
  size_t n=p.size-o;if(n>sizeof b)n=sizeof b;
  if(!read(p.va+o,b,n)||!iq4_delay_shared_pin_121(p.va+o,b,p.bytes+o,n,hooks,5,
       (uintptr_t)&iq4_delay_threshold_wrapper_121))return false;
 }
 return true;
#endif
}
static void notify_fa_abort(const Identity &id,uint64_t value){
 const uintptr_t abort=load(&fa_abort_identity);
 const uint64_t generation=value&~UINT64_C(7);
 if(!abort||!generation)return;
 try{
  if(!fa_pins()||first_fa_abort(id)!=abort||
   (load(&ticket)&~UINT64_C(7))!=generation||load(&owner_interface)!=id.self)return;
  uint64_t previous=load(&fa_abort_notified);
  for(;;){
   if((previous&~UINT64_C(7))==generation&&(stage(previous)==1||stage(previous)==2))return;
   const bool retry=(previous&~UINT64_C(7))==generation&&stage(previous)==3;
   const uint64_t sending=generation|1u;
   if(__atomic_compare_exchange_n(&fa_abort_notified,&previous,sending,false,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE)){
    try{
     // A setter can write true before notification throws. Retrying that
     // setter may suppress unchanged-value notifications; publish the same
     // original event on retry only when its true payload is still verified.
     // Duplicate partial delivery is harmless to the original serialized FA
     // phase-2/3 handler, never an assertion that restoration completed.
     if(retry&&native<bool(*)(uintptr_t)>(0x41497c)(abort))
      native<void(*)(uintptr_t)>(0x70f2f8)(abort+8);
     else native<void(*)(uintptr_t,bool)>(0x4149b0)(abort,true);
     uint64_t expected=sending;
     (void)__atomic_compare_exchange_n(&fa_abort_notified,&expected,generation|2u,false,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE);
    }catch(...){
     uint64_t expected=sending;
     (void)__atomic_compare_exchange_n(&fa_abort_notified,&expected,generation|3u,false,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE);
    }
    return;
   }
  }
 }catch(...){/* Native FA restoration remains asynchronous/unconfirmed. */}
}
/* Cancellation is serialized with the original expiry branch. Timer Ready
 * and queue removal belong to the native Stop operation. The dequeued event
 * is consumed once, and no timer rearm nor DbDoCapture write is performed. */
static int stop(const Identity &id,uint64_t value){
 const uint64_t stopping=with_stage(value,Stopping);
 store(&ticket,stopping);
 try{
  native<void(*)(uintptr_t)>(0x715974)(id.timer);
  native<void(*)(uintptr_t,uint32_t)>(0x4175a8)(id.settings+0x28e0,load(&configured_ms));
  native<void(*)(uintptr_t,bool)>(0x4149b0)(id.remote,false);
 }catch(...){
  /* This event has already been dequeued and cancellation won admission.
   * Do not fall back into the expiry branch on a notification/stop failure:
   * that would take the very exposure the user just canceled. No further
   * rearm or Ready/Active/Done/RAW mutation is needed. Keep the canceled
   * tombstone even when Stop or a display notification failed. */
 }
 // FA has already entered its sequence before issuing RemoteCapture. Its
 // native Stop cannot retire the unstarted first frame; after cancellation
 // wins, request the original Abort notification and let the FA owner restore
 // its saved ES/shutter settings. Never synthesize sequence/RAW completion.
 notify_fa_abort(id,value);
 uint64_t expected=stopping;
 (void)__atomic_compare_exchange_n(&ticket,&expected,with_stage(stopping,Canceled),false,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE);
 return 1;
}
}
extern "C" void iq4_delay_timer_arm_105(void *timer,uint32_t milliseconds){
 const uintptr_t p=(uintptr_t)timer;
 bool admitted=false;
 try{
  Identity id{};uint32_t remaining=0,configured=0;
  if(p>=0x1000+0x4f0&&milliseconds==1000&&identity(p-0x4f0,&id)&&
   get(id.self+0x5e0,&remaining)&&remaining>=1000&&remaining<=30000&&!(remaining%1000)&&
   (configured=native<uint32_t(*)(uintptr_t)>(0x414b28)(id.settings+0x2800))==remaining){
   /* Publication precedes the native arm so a human edge cannot escape once
    * the first timer exists. Only this exact initial TechCam call owns it. */
   uintptr_t fa_abort=0;
   try{if(fa_pins())fa_abort=first_fa_abort(id);}catch(...){}
   store(&fa_abort_identity,fa_abort);
   store(&owner_interface,id.self);store(&remote_identity,id.remote);
   store(&configured_ms,configured);
   const uint64_t generation=++next_generation;
   store(&ticket,(generation<<3)|Waiting);admitted=true;
  }
  native<void(*)(uintptr_t,uint32_t)>(0x715948)(p,milliseconds);
 }catch(...){
  if(admitted){uint64_t value=load(&ticket);store(&ticket,with_stage(value,Canceled));}
  throw; // Keep original native error/unwind policy.
 }
}
extern "C" uint32_t iq4_delay_capture_start_105(void *raw_delay,void *interface_object){
 const uintptr_t raw=(uintptr_t)raw_delay,self=(uintptr_t)interface_object;
 /* Keep the original UInt getter's result and exception behavior. This call
  * is reached only by a true RemoteCapture on CameraType3 in the exact stock
  * branch. Human intent alone must never retire a canceled generation. */
 const uint32_t milliseconds=native<uint32_t(*)(uintptr_t)>(0x414b28)(raw);
 const unsigned old_stage=stage(load(&ticket));
 if(milliseconds<1000&&(old_stage==Canceled||old_stage==DirectCommitted)){
  try{
   Identity id{};
   if(identity(self,&id)&&same(id)&&raw==id.settings+0x2800){
    store(&owner_interface,id.self);store(&remote_identity,id.remote);
    store(&configured_ms,milliseconds);
    const uint64_t generation=++next_generation;
    store(&ticket,(generation<<3)|DirectCommitted);
    /* The patched <1000 branch immediately commits DbDoCapture, but neither
     * arms this timer nor writes the10ms sentinel. Retiring to Idle here
     * would let a queued old observer see0/1000 and commit a second capture.
     * Its tombstone stays until a genuine later delayed initial Start. */
   }
  }catch(...){/* Getter result and native capture branch remain unchanged. */}
 }
 return milliseconds;
}
static int request_cancel_exact(uintptr_t remote_capture,uint64_t value){
 if(!remote_capture||stage(value)==Idle||load(&remote_identity)!=remote_capture||load(&ticket)!=value)return 0;
 if(stage(value)==Requested||stage(value)==Stopping)return 1;
 if(stage(value)!=Waiting)return 0; // Canceled/direct/new intent may start a fresh shot.
#ifdef IQ4_DELAY_CANCEL_HOST105
 delay105_host_before_cancel_cas();
#endif
 uint64_t expected=value;
 if(__atomic_compare_exchange_n(&ticket,&expected,with_stage(value,Requested),false,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE))return 1;
 /* Another input may have won the same cancellation, and the timer owner
  * may even have stopped it before this CAS. Consume this original intent
  * only for that same generation; never cancel Committed or a new Start. */
 return (expected&~UINT64_C(7))==(value&~UINT64_C(7))&&
  (stage(expected)==Requested||stage(expected)==Stopping||stage(expected)==Canceled)?1:0;
}
extern "C" int iq4_delay_cancel_request_105(uintptr_t remote_capture){
 return request_cancel_exact(remote_capture,load(&ticket));
}
extern "C" int iq4_delay_tick_gate_105(void *interface_object){
 const uintptr_t self=(uintptr_t)interface_object;
 const uint64_t value=load(&ticket);
 if(stage(value)==Idle||load(&owner_interface)!=self)return 0;
 try{
  Identity id{};
  if(!identity(self,&id)||!same(id)||load(&ticket)!=value)return 0;
  /* Stop removes native timer service lists, never an already queued XI
   * observer. Retain this canceled generation as a tombstone until a real
   * new initial Start replaces it; every late tick is consumed. */
  if(stage(value)==Canceled||stage(value)==DirectCommitted)return 1;
  uint32_t remaining=0,ready=~0u;
  if(!get(self+0x5e0,&remaining)||!get(id.timer+0xe8,&ready)||ready>2)return 0;
  if(stage(value)==Requested||stage(value)==Stopping)return stop(id,value);
  /* Native expiry sets Ready=0 before notification. An already queued old
   * observer may arrive after a fresh initial Start: it cannot advance the
   * new countdown while its timer is still queued/awaiting publication. */
  if(ready)return 1;
  if(stage(value)==Waiting){
   if(remaining>1000)return 0;
   if(remaining==0||remaining==10){store(&ticket,with_stage(value,Idle));return 0;}
   uint64_t expected=value;
   if(!__atomic_compare_exchange_n(&ticket,&expected,with_stage(value,Committed),false,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE)){
    if(expected==with_stage(value,Requested))return stop(id,expected);
   }
  }else if(stage(value)==Committed&&remaining==10){store(&ticket,with_stage(value,Idle));}
 }catch(...){
  /* This mid-function wrapper must not unwind across the stock event frame.
   * Unknown failures leave original processing intact; only a won cancel
   * consumes an event through stop(), which has its own finite retirement. */
  return 0;
 }
 return 0;
}

extern "C" int iq4_delay_countdown_107(uintptr_t remote_capture,uint32_t *remaining_ms){
 if(!remaining_ms||!remote_capture)return 0;
 const uint64_t value=load(&ticket);
 const unsigned phase=stage(value);
 if((phase!=Waiting&&phase!=Requested&&phase!=Stopping)||
  load(&remote_identity)!=remote_capture)return 0;
 const uintptr_t self=load(&owner_interface);
 uint32_t remaining=0;
 uintptr_t group=0;
 /* UI may sample this snapshot: no current-thread requirement, TLS call,
  * native getter, notification or object write occurs here. */
 if(!equal<uintptr_t>(self,0xdc2400)||!get(self+0x618,&group)||
  !equal<uintptr_t>(group,0xbd5758)||group>UINTPTR_MAX-0xe0||
  remote_capture!=group+0xe0||!equal<uintptr_t>(remote_capture,0x9f18e0)||
  !get(self+0x5e0,&remaining)||remaining<1000||remaining>30000||remaining%1000||
  load(&ticket)!=value||load(&remote_identity)!=remote_capture||load(&owner_interface)!=self)return 0;
 *remaining_ms=remaining;return 1;
}

extern "C" void iq4_delay_fa_control_107(void *property,bool value){
 const uintptr_t p=(uintptr_t)property;
 bool consumed=false;
 try{
  const uint64_t old=load(&ticket);
  const uintptr_t abort=load(&fa_abort_identity),self=load(&owner_interface),remote=load(&remote_identity);
  if(value&&abort>=0x1000+0x440&&self&&remote&&
   (p==abort||p==abort-0x440+0x368)&&fa_pins()&&
   equal<uintptr_t>(p,0x9f18e0)&&
   equal<uintptr_t>(p+0x10,p==abort?0xbf8468:0xbf8450)&&
   load(&ticket)==old&&load(&fa_abort_identity)==abort&&
   (stage(old)==Waiting||stage(old)==Requested||stage(old)==Stopping))
    consumed=request_cancel_exact(remote,old)==1;
  if(consumed){
   Identity id{};id.self=self;id.remote=remote;
   if(get(self+0x608,&id.settings))notify_fa_abort(id,old);
   // Keep the native Close/Abort notification timely even if the screen or
   // shutdown stops delivering the next one-second XI observer. That owner
   // still owns Timer.Stop and swallowing any late canceled expiry.
  }
 }catch(...){/* Unknown bindings retain the original action. */}
 if(!consumed)native<void(*)(uintptr_t,bool)>(0x4149b0)(p,value);
}
