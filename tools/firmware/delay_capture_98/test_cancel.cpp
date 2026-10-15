#include "cancel.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
namespace {
alignas(16) unsigned char interface_a[0x900],interface_b[0x900],settings[0x2a00],group[0x300],db[0xe0];
uintptr_t thread;
unsigned arms,stops,uint_sets,bool_sets;
int pins_ok=1,throw_arm,throw_stop,throw_notify,throw_get,cas_cut;
template<class T> void put(void *p,size_t o,T v){memcpy((char*)p+o,&v,sizeof v);}
template<class T> T val(uintptr_t p,size_t o){T v;memcpy(&v,(void*)(p+o),sizeof v);return v;}
bool inside(uintptr_t p,size_t n,void *base,size_t size){return p>=(uintptr_t)base&&p<=(uintptr_t)base+size&&n<=(uintptr_t)base+size-p;}
uintptr_t current(){return thread;}
uint32_t get(uintptr_t p){if(throw_get)throw 4;return val<uint32_t>(p,0xc0);}
void set_uint(uintptr_t p,uint32_t v){++uint_sets;put<uint32_t>((void*)p,0xc0,v);if(throw_notify)throw 2;}
void set_bool(uintptr_t p,bool v){++bool_sets;put<uint8_t>((void*)p,0xc0,v);}
void arm(uintptr_t p,uint32_t ms){++arms;assert(ms==1000);put<uint32_t>((void*)p,0xe8,1);if(throw_arm)throw 1;}
void stop(uintptr_t p){++stops;if(throw_stop)throw 3;put<uint32_t>((void*)p,0xe8,0);}
uintptr_t remote(){return (uintptr_t)group+0xe0;}
void setup(void *self=interface_a,uint32_t ms=30000){
 memset(self,0,0x900);memset(settings,0,sizeof settings);memset(group,0,sizeof group);memset(db,0,sizeof db);
 put<uintptr_t>(self,0,0xdc2400);put<uintptr_t>(self,0x608,(uintptr_t)settings);
 put<uintptr_t>(self,0x618,(uintptr_t)group);put<uintptr_t>(self,0x3a8,(uintptr_t)db);
 put<uintptr_t>(self,0x4f0,0xc24b40);put<uintptr_t>(group,0,0xbd5758);
 put<uintptr_t>(group,0xe0,0x9f18e0);put<uintptr_t>(db,0,0x9f18e0);
 put<uintptr_t>(settings,0x2800,0x9f1c50);put<uintptr_t>(settings,0x2810,0xbb1618);
 put<uintptr_t>(settings,0x28e0,0x9f1c50);put<uintptr_t>(settings,0x28f0,0xbb1638);
 put<uint32_t>(settings,0x28e0+0xc0,ms);put<uint32_t>(settings,0x2800+0xc0,ms);
 put<uint32_t>(self,0x5e0,ms);put<uint8_t>(group,0xe0+0xc0,1);thread=(uintptr_t)self;
}
void begin(void *self=interface_a){iq4_delay_timer_arm_105((char*)self+0x4f0,1000);}
void expire(void *self,uint32_t ms){put<uint32_t>(self,0x5e0,ms);put<uint32_t>(self,0x4f0+0xe8,0);}
}
extern "C" int iq4_native_self_read_01(void*,uintptr_t p,void *out,size_t n){
 if(!inside(p,n,interface_a,sizeof interface_a)&&!inside(p,n,interface_b,sizeof interface_b)&&
  !inside(p,n,settings,sizeof settings)&&!inside(p,n,group,sizeof group)&&!inside(p,n,db,sizeof db))return 0;
 memcpy(out,(void*)p,n);return 1;
}
extern "C" int delay105_host_pins(){return pins_ok;}
extern "C" uintptr_t delay105_host_target(uintptr_t p){
 switch(p){case 0x710b0c:return (uintptr_t)&current;case 0x414b28:return (uintptr_t)&get;
 case 0x4175a8:return (uintptr_t)&set_uint;case 0x4149b0:return (uintptr_t)&set_bool;
 case 0x715948:return (uintptr_t)&arm;case 0x715974:return (uintptr_t)&stop;default:assert(false);return 0;}
}
extern "C" void delay105_host_before_cancel_cas(){
 const int cut=cas_cut;cas_cut=0;
 if(cut==1)assert(iq4_delay_cancel_request_105(remote()));
 if(cut==2){assert(iq4_delay_cancel_request_105(remote()));expire(interface_a,30000);assert(iq4_delay_tick_gate_105(interface_a));}
 if(cut==3){expire(interface_a,1000);assert(!iq4_delay_tick_gate_105(interface_a));}
 if(cut==4)begin();
}
int main(){
 assert(!iq4_delay_cancel_request_105(remote()));assert(!iq4_delay_tick_gate_105(interface_a));
 // Full countdown runs untouched. Boundary commits once; subsequent user
 // presses cannot cancel exposure/RAW or emit synthetic Ready/Done changes.
 setup();begin();for(unsigned ms=30000;ms>=2000;ms-=1000){expire(interface_a,ms);assert(!iq4_delay_tick_gate_105(interface_a));}
 expire(interface_a,1000);assert(!iq4_delay_tick_gate_105(interface_a));assert(!iq4_delay_cancel_request_105(remote()));
 expire(interface_a,10);assert(!iq4_delay_tick_gate_105(interface_a));assert(stops==0&&uint_sets==0&&bool_sets==0);
 // Real finite timer cancellation consumes the expiry event, restores the
 // native countdown property and input Bool; captures no photograph.
 setup();begin();assert(!iq4_delay_cancel_request_105(remote()+8));assert(iq4_delay_cancel_request_105(remote()));
 assert(iq4_delay_cancel_request_105(remote()));expire(interface_a,17000);assert(iq4_delay_tick_gate_105(interface_a));
 assert(stops==1&&uint_sets==1&&bool_sets==1);assert(val<uint32_t>((uintptr_t)settings,0x28e0+0xc0)==30000);
 assert(!val<uint8_t>(remote(),0xc0));assert(val<uint32_t>((uintptr_t)interface_a,0x5e0)==17000);
 assert(!iq4_delay_cancel_request_105(remote()));assert(iq4_delay_tick_gate_105(interface_a));
 // A press wins just before final commitment; at remaining=1000 it still
 // cancels, while a press after the same gate (tested above) is refused.
 setup(interface_a,2000);begin();assert(iq4_delay_cancel_request_105(remote()));
 expire(interface_a,1000);assert(iq4_delay_tick_gate_105(interface_a));assert(stops==2);
 // The native service Stop cannot remove XI events. Even two previously
 // fired observations after cancellation remain consumed, never rearming.
 expire(interface_a,1000);assert(iq4_delay_tick_gate_105(interface_a));
 assert(iq4_delay_tick_gate_105(interface_a));assert(stops==2);
 // An old timer notification cannot advance a newly armed countdown. The
 // native new timer is still pending; only its own Ready=0 tick may advance.
 setup();begin();assert(iq4_delay_tick_gate_105(interface_a));assert(stops==2);
 put<uint32_t>(interface_a,0x4f0+0xe8,2);assert(iq4_delay_tick_gate_105(interface_a));
 expire(interface_a,30000);assert(!iq4_delay_tick_gate_105(interface_a));
 // Ready=0 means the fresh true deadline has expired. A delayed old observer
 // can consume this genuine expiry once; the retained native branch rearms
 // toReady1, so the matching new observer cannot decrement a second time.
 put<uint32_t>(interface_a,0x5e0,29000);arm((uintptr_t)interface_a+0x4f0,1000);
 assert(iq4_delay_tick_gate_105(interface_a));
 assert(val<uint32_t>((uintptr_t)interface_a,0x5e0)==29000);
 assert(iq4_delay_cancel_request_105(remote()));assert(iq4_delay_tick_gate_105(interface_a));assert(stops==3);
 // Canceled -> changeOff/1s -> true native initial getter: the stock direct
 // branch has no timer rearm or10ms sentinel. Every queued old observer must
 // stay consumed so a new immediate shot cannot produce a duplicate later.
 for(unsigned setting=0;setting<2;++setting){
  const unsigned immediate=setting*1000;
  setup(interface_a,8000);begin();expire(interface_a,8000);
  assert(iq4_delay_cancel_request_105(remote()));assert(iq4_delay_tick_gate_105(interface_a));
  put<uint32_t>(settings,0x2800+0xc0,immediate);
  assert(iq4_delay_capture_start_105(settings+0x2800,interface_a)==immediate);
  put<uint32_t>(interface_a,0x5e0,immediate); // Exact stock getter continuation.
  for(unsigned old=0;old<3;++old)assert(iq4_delay_tick_gate_105(interface_a));
  assert(!iq4_delay_cancel_request_105(remote())); // New direct shot is committed.
  assert(iq4_delay_capture_start_105(settings+0x2800,interface_a)==immediate);
  for(unsigned old=0;old<3;++old)assert(iq4_delay_tick_gate_105(interface_a));
  setup(interface_a,2000);begin();expire(interface_a,2000);
  assert(iq4_delay_cancel_request_105(remote()));assert(iq4_delay_tick_gate_105(interface_a));
  setup(interface_a,2000);begin();expire(interface_a,1000);
  assert(!iq4_delay_tick_gate_105(interface_a)); // Fresh long delay is usable.
  expire(interface_a,10);assert(!iq4_delay_tick_gate_105(interface_a));
 }
 // Deterministic interleavings between request-load and CAS: competing
 // input and completed cancellation consume the old press; committed/new
 // generation paths must never be canceled by an older input snapshot.
 for(int cut=1;cut<=4;++cut){
  setup();begin();cas_cut=cut;
  const int accepted=iq4_delay_cancel_request_105(remote());assert(accepted==(cut<=2));
  if(cut==1){expire(interface_a,30000);assert(iq4_delay_tick_gate_105(interface_a));}
  if(cut==4){expire(interface_a,30000);assert(iq4_delay_cancel_request_105(remote()));assert(iq4_delay_tick_gate_105(interface_a));}
 }
 // Original getter exceptions propagate; rejected/wrong source does not
 // reinterpret the canceled ticket or touch an exposure state.
 setup();begin();expire(interface_a,30000);assert(iq4_delay_cancel_request_105(remote()));assert(iq4_delay_tick_gate_105(interface_a));
 put<uint32_t>(settings,0x2800+0xc0,0);throw_get=1;
 try{(void)iq4_delay_capture_start_105(settings+0x2800,interface_a);assert(false);}catch(int v){assert(v==4);}throw_get=0;
 assert(iq4_delay_tick_gate_105(interface_a));
 // Another interface/invalid thread/type cannot acquire this owner ticket.
 setup(interface_b,8000);begin(interface_b);assert(!iq4_delay_tick_gate_105(interface_a));
 expire(interface_b,8000);assert(iq4_delay_cancel_request_105(remote()));assert(iq4_delay_tick_gate_105(interface_b));
 setup();pins_ok=0;begin();assert(!iq4_delay_cancel_request_105(remote()));pins_ok=1;
 setup();thread=0;begin();assert(!iq4_delay_cancel_request_105(remote()));
 setup();put<uintptr_t>(interface_a,0x4f0,0);begin();assert(!iq4_delay_cancel_request_105(remote()));
 // Native Start exceptions are preserved and retire only the extension's
 // ticket. Failure while stopping/notification cannot enter capture branch.
 setup();throw_arm=1;try{begin();assert(false);}catch(int v){assert(v==1);}throw_arm=0;
 assert(!iq4_delay_cancel_request_105(remote()));
 setup();begin();expire(interface_a,30000);assert(iq4_delay_cancel_request_105(remote()));throw_stop=1;
 assert(iq4_delay_tick_gate_105(interface_a));throw_stop=0;assert(!iq4_delay_cancel_request_105(remote()));
 assert(iq4_delay_tick_gate_105(interface_a));
 setup();begin();expire(interface_a,30000);assert(iq4_delay_cancel_request_105(remote()));throw_notify=1;
 assert(iq4_delay_tick_gate_105(interface_a));throw_notify=0;assert(!iq4_delay_cancel_request_105(remote()));
 assert(iq4_delay_tick_gate_105(interface_a));
 // Sequential cancel/restart exercises ticket replacement and normal final
 // commitment; neither a stale completed ticket nor error holds the next.
 setup(interface_a,8000);begin();expire(interface_a,8000);assert(!iq4_delay_tick_gate_105(interface_a));
 expire(interface_a,1000);assert(!iq4_delay_tick_gate_105(interface_a));assert(!iq4_delay_cancel_request_105(remote()));
 puts("delay_cancel105: native timer owner, finite cancellation, expiry boundary, old notification, error and restart PASS");
}
