#include "cancel.h"
#include "../native_runtime_01/self_read.h"
#include <stddef.h>
#include <string.h>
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
   if((a>=0x8f7e10&&a<0x8f7e14)||(a>=0x8f8460&&a<0x8f8464)||(a>=0x8f7de4&&a<0x8f7de8))continue;
   if(b[j]!=p.bytes[o+j])return false;
  }
 }
 for(unsigned i=0;i<3;++i){
  const uintptr_t va=i==0?0x8f7e10:i==1?0x8f8460:0x8f7de4;
  const uintptr_t target=i==0?(uintptr_t)&iq4_delay_timer_arm_105:i==1?(uintptr_t)&iq4_delay_tick_wrapper_105:(uintptr_t)&iq4_delay_start_wrapper_105;
  const intptr_t delta=(intptr_t)target-(intptr_t)va;
  uint32_t word=0;
  if((delta&3)||delta<-(INT64_C(1)<<27)||delta>=(INT64_C(1)<<27)||!get(va,&word)||
   word!=((i==1?0x14000000u:0x94000000u)|((uint32_t)(delta/4)&0x03ffffffu)))return false;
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
   get(id.self+0x5e0,&remaining)&&remaining>=2000&&remaining<=30000&&!(remaining%1000)&&
   (configured=native<uint32_t(*)(uintptr_t)>(0x414b28)(id.settings+0x2800))==remaining){
   /* Publication precedes the native arm so a human edge cannot escape once
    * the first timer exists. Only this exact initial TechCam call owns it. */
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
 if(milliseconds<=1000&&(old_stage==Canceled||old_stage==DirectCommitted)){
  try{
   Identity id{};
   if(identity(self,&id)&&same(id)&&raw==id.settings+0x2800){
    store(&owner_interface,id.self);store(&remote_identity,id.remote);
    store(&configured_ms,milliseconds);
    const uint64_t generation=++next_generation;
    store(&ticket,(generation<<3)|DirectCommitted);
    /* The stock <=1000 branch immediately commits DbDoCapture, but neither
     * arms this timer nor writes the10ms sentinel. Retiring to Idle here
     * would let a queued old observer see0/1000 and commit a second capture.
     * Its tombstone stays until a genuine later delayed initial Start. */
   }
  }catch(...){/* Getter result and native capture branch remain unchanged. */}
 }
 return milliseconds;
}
extern "C" int iq4_delay_cancel_request_105(uintptr_t remote_capture){
 const uint64_t value=load(&ticket);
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
