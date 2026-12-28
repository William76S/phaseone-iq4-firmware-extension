#include "cancel.h"
#include <initializer_list>
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
namespace {
alignas(16) unsigned char interface_a[0x900],interface_b[0x900],settings[0x4000],group[0x300],db[0xe0],fa_group[0x600];
uintptr_t thread;
unsigned arms,stops,uint_sets,bool_sets;
int pins_ok=1,throw_arm,throw_stop,throw_notify,throw_get,cas_cut,throw_fa_bool;
unsigned fa_event_notifies;
template<class T> void put(void *p,size_t o,T v){memcpy((char*)p+o,&v,sizeof v);}
template<class T> T val(uintptr_t p,size_t o){T v;memcpy(&v,(void*)(p+o),sizeof v);return v;}
bool inside(uintptr_t p,size_t n,void *base,size_t size){return p>=(uintptr_t)base&&p<=(uintptr_t)base+size&&n<=(uintptr_t)base+size-p;}
uintptr_t current(){return thread;}
bool get_bool(uintptr_t p){return val<uint8_t>(p,0xc0)!=0;}
uint32_t get(uintptr_t p){if(throw_get)throw 4;return val<uint32_t>(p,0xc0);}
void set_uint(uintptr_t p,uint32_t v){
 ++uint_sets;put<uint32_t>((void*)p,0xc0,v);
 uint32_t ms=0;assert(!iq4_delay_countdown_107((uintptr_t)group+0xe0,&ms));
 if(throw_notify)throw 2;
}
void set_bool(uintptr_t p,bool v){++bool_sets;put<uint8_t>((void*)p,0xc0,v);if(p==(uintptr_t)fa_group+0x440&&throw_fa_bool)throw 9;}
void notify_event(uintptr_t p){assert(p==(uintptr_t)fa_group+0x448);++fa_event_notifies;}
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
void fa_first(unsigned count=0){
 memset(fa_group,0,sizeof fa_group);put<uintptr_t>(fa_group,0,0xbf8660);
 put<uintptr_t>(interface_a,0x3e0,(uintptr_t)fa_group+0xe0);
 const size_t fa_offsets[]={0xe0,0x290,0x368,0x440};
 for(size_t o:fa_offsets){put<uintptr_t>(fa_group,o,0x9f18e0);put<uintptr_t>(fa_group,o+8,0x9f1988);put<uint32_t>(fa_group,o+0xc4,1);}
 put<uintptr_t>(fa_group,0xf0,0xbf8400);put<uintptr_t>(fa_group,0x2a0,0xbf8438);
 put<uintptr_t>(fa_group,0x378,0xbf8450);put<uintptr_t>(fa_group,0x450,0xbf8468);
 put<uint8_t>(fa_group,0x1a0,1);
 put<uintptr_t>(settings,0x36d8,0xbb1d38);put<uintptr_t>(settings,0x36e0,0xbb1de0);
 put<uintptr_t>(settings,0x36e8,0xbb17d0);put<uint32_t>(settings,0x3798,1);
 put<uintptr_t>(settings,0x3890,0x9f1c50);put<uintptr_t>(settings,0x38a0,0xbb1810);
 put<uint32_t>(settings,0x3950,count);
}
void begin(void *self=interface_a){iq4_delay_timer_arm_105((char*)self+0x4f0,1000);}
void expire(void *self,uint32_t ms){put<uint32_t>(self,0x5e0,ms);put<uint32_t>(self,0x4f0+0xe8,0);}
}
static bool fail_counter157;
static unsigned ready_reads157;
static uintptr_t failing_field157;
static unsigned failures157;
static unsigned counter_cut157;
extern "C" int iq4_native_self_read_01(void*,uintptr_t p,void *out,size_t n){
 if(counter_cut157&&p==(uintptr_t)interface_a+0x5e0){
  if(counter_cut157==3){
   counter_cut157=0;uint32_t different=3000;
   assert(n==sizeof different);memcpy(out,&different,n);return 1;
  }
  if(!--counter_cut157)return 0;
 }
 if(p==failing_field157&&failures157){--failures157;return 0;}
 if(fail_counter157&&p==(uintptr_t)interface_a+0x5e0){fail_counter157=false;return 0;}
 if(ready_reads157&&p==(uintptr_t)interface_a+0x4f0+0xe8&&!--ready_reads157)
  put<uint32_t>(interface_a,0x4f0+0xe8,2);
 if(!inside(p,n,interface_a,sizeof interface_a)&&!inside(p,n,interface_b,sizeof interface_b)&&
  !inside(p,n,settings,sizeof settings)&&!inside(p,n,group,sizeof group)&&!inside(p,n,db,sizeof db)&&!inside(p,n,fa_group,sizeof fa_group))return 0;
 memcpy(out,(void*)p,n);return 1;
}
static unsigned cancel_in_tick157;
extern "C" int delay105_host_pins(){
 const auto cut=cancel_in_tick157;cancel_in_tick157=0;
 if(cut==1)assert(iq4_delay_cancel_request_105(remote())==1);
 if(cut==2)iq4_delay_fa_control_107(fa_group+0x368,true);
 return pins_ok;
}
extern "C" uintptr_t delay105_host_target(uintptr_t p){
 switch(p){case 0x710b0c:return (uintptr_t)&current;case 0x414b28:return (uintptr_t)&get;
 case 0x584d54:return (uintptr_t)&get;case 0x41497c:return (uintptr_t)&get_bool;
 case 0x4175a8:return (uintptr_t)&set_uint;case 0x4149b0:return (uintptr_t)&set_bool;
 case 0x70f2f8:return (uintptr_t)&notify_event;
 case 0x715948:return (uintptr_t)&arm;case 0x715974:return (uintptr_t)&stop;default:assert(false);return 0;}
}
extern "C" void delay105_host_before_cancel_cas(){
 const int cut=cas_cut;cas_cut=0;
 if(cut==1)assert(iq4_delay_cancel_request_105(remote()));
 if(cut==2){assert(iq4_delay_cancel_request_105(remote()));expire(interface_a,30000);assert(iq4_delay_tick_gate_105(interface_a));}
 if(cut==3){expire(interface_a,1000);assert(!iq4_delay_tick_gate_105(interface_a));}
 if(cut==4)begin();
 if(cut==5){expire(interface_a,30000);assert(iq4_delay_tick_gate_105(interface_a));}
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
 // Canceled -> changeOff -> true native initial getter: the direct
 // branch has no timer rearm or10ms sentinel. Every queued old observer must
 // stay consumed so a new immediate shot cannot produce a duplicate later.
 for(unsigned setting=0;setting<1;++setting){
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
 // A second cancel was already pressed when the timer owner stopped.
 // The same input must not leak through as a new RemoteCapture request.
 setup();begin();assert(iq4_delay_cancel_request_105(remote()));cas_cut=5;
 assert(iq4_delay_cancel_request_105(remote())&&!cas_cut);
 assert(!iq4_delay_cancel_request_105(remote())); // fresh press after Stop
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
 assert(!get_bool(remote()));
 assert(iq4_delay_tick_gate_105(interface_a));
 setup();begin();expire(interface_a,30000);assert(iq4_delay_cancel_request_105(remote()));throw_notify=1;
 assert(iq4_delay_tick_gate_105(interface_a));throw_notify=0;assert(!iq4_delay_cancel_request_105(remote()));
 assert(!get_bool(remote()));
 assert(iq4_delay_tick_gate_105(interface_a));
 // Sequential cancel/restart exercises ticket replacement and normal final
 // commitment; neither a stale completed ticket nor error holds the next.
 setup(interface_a,8000);begin();expire(interface_a,8000);assert(!iq4_delay_tick_gate_105(interface_a));
 expire(interface_a,1000);assert(!iq4_delay_tick_gate_105(interface_a));assert(!iq4_delay_cancel_request_105(remote()));
 // Read-only UI snapshots share the native counter even on a different
 // thread. Expiry/retirement, unknown values and foreign sources are absent.
 setup(interface_a,8000);begin();uint32_t ms=777;
 thread=0;const unsigned old_getters=uint_sets+bool_sets;
 assert(iq4_delay_countdown_107(remote(),&ms)==1&&ms==8000);
 assert(iq4_delay_precommit_157(remote())&&!iq4_delay_precommit_157(remote()+8));
 assert(uint_sets+bool_sets==old_getters);ms=777;
 assert(!iq4_delay_countdown_107(remote()+8,&ms)&&ms==777);
 assert(!iq4_delay_countdown_107(remote(),nullptr));
 put<uint32_t>(interface_a,0x5e0,7500);assert(!iq4_delay_countdown_107(remote(),&ms));
 assert(iq4_delay_precommit_157(remote()));
 put<uint32_t>(interface_a,0x5e0,7000);assert(iq4_delay_countdown_107(remote(),&ms)&&ms==7000);
 thread=(uintptr_t)interface_a;expire(interface_a,1000);assert(!iq4_delay_tick_gate_105(interface_a));
 assert(!iq4_delay_countdown_107(remote(),&ms));
 // FA first-frame Stop and Abort requests cancel the *same* native delay.
 // No Stop/Abort is delivered until the XI timer owner consumes the request;
 // then exactly the frozen native Abort is notified, with no synthetic state.
 const bool abort_actions[]={false,true};
 for(bool abort_action:abort_actions){
  setup(interface_a,8000);fa_first();begin();const unsigned old_bools=bool_sets,old_stops=stops;
  iq4_delay_fa_control_107(fa_group+(abort_action?0x440:0x368),true);
  assert(bool_sets==old_bools+1&&stops==old_stops);
  assert(val<uint8_t>((uintptr_t)fa_group,0x500)==1);
  assert(iq4_delay_countdown_107(remote(),&ms)&&ms==8000);
  expire(interface_a,8000);assert(iq4_delay_tick_gate_105(interface_a));
  assert(stops==old_stops+1&&bool_sets==old_bools+2);
  assert(val<uint8_t>((uintptr_t)fa_group,0x500)==1&&val<uint8_t>((uintptr_t)fa_group,0x428)==0);
  assert(!iq4_delay_countdown_107(remote(),&ms));
  assert(iq4_delay_tick_gate_105(interface_a)&&bool_sets==old_bools+2);
 }
 // Committed FA preserves both original Stop and Abort; later collected
 // frames / invalid identities must not turn a normal Stop into an Abort.
 setup(interface_a,2000);fa_first();begin();expire(interface_a,1000);assert(!iq4_delay_tick_gate_105(interface_a));
 unsigned old_bools=bool_sets;iq4_delay_fa_control_107(fa_group+0x368,true);
 assert(bool_sets==old_bools+1&&val<uint8_t>((uintptr_t)fa_group,0x428)==1&&!val<uint8_t>((uintptr_t)fa_group,0x500));
 iq4_delay_fa_control_107(fa_group+0x440,true);assert(bool_sets==old_bools+2);
 setup();fa_first(1);begin();old_bools=bool_sets;iq4_delay_fa_control_107(fa_group+0x368,true);
 assert(bool_sets==old_bools+1&&!val<uint8_t>((uintptr_t)fa_group,0x500));
 setup();fa_first();put<uintptr_t>(fa_group,0x450,0);begin();old_bools=bool_sets;
 iq4_delay_fa_control_107(fa_group+0x368,true);assert(bool_sets==old_bools+1);
 setup();fa_first();begin();old_bools=bool_sets;iq4_delay_fa_control_107(fa_group+0x368,false);assert(bool_sets==old_bools+1);
 // Touch/XT cancellation while FA is waiting gets the same safe retirement.
 setup();fa_first();begin();old_bools=bool_sets;assert(iq4_delay_cancel_request_105(remote()));
 expire(interface_a,30000);assert(iq4_delay_tick_gate_105(interface_a));assert(bool_sets==old_bools+2);
 // FA action must not borrow a new ticket after its old snapshot. A
 // competing fresh arm keeps its countdown and receives the original Stop.
 setup();fa_first();begin();cas_cut=4;old_bools=bool_sets;
 iq4_delay_fa_control_107(fa_group+0x368,true);
 assert(bool_sets==old_bools+1&&!val<uint8_t>((uintptr_t)fa_group,0x500));
 assert(iq4_delay_countdown_107(remote(),&ms));
 // Native setter payload-before-notification failure is not acknowledged as
 // sent. The timer owner retries the same original event, without resetting
 // the Bool or fabricating completion of FA restoration.
 setup();fa_first();begin();throw_fa_bool=1;
 iq4_delay_fa_control_107(fa_group+0x440,true);throw_fa_bool=0;
 const unsigned before_retry=fa_event_notifies;
 expire(interface_a,30000);assert(iq4_delay_tick_gate_105(interface_a));
 assert(fa_event_notifies==before_retry+1&&val<uint8_t>((uintptr_t)fa_group,0x500));
 assert(iq4_delay_tick_gate_105(interface_a)&&fa_event_notifies==before_retry+1);
 // One-second Start now owns the same real native timer as longer delays.
 // An old queued event while Ready=1 cannot commit; expiry commits once.
 setup(interface_a,1000);
 assert(iq4_delay_capture_start_105(settings+0x2800,interface_a)==1000);
 begin();assert(iq4_delay_countdown_107(remote(),&ms)&&ms==1000);
 assert(iq4_delay_tick_gate_105(interface_a)); // Timer still armed.
 expire(interface_a,1000);assert(!iq4_delay_tick_gate_105(interface_a));
 assert(!iq4_delay_precommit_157(remote()));
 assert(!iq4_delay_cancel_request_105(remote()));
 expire(interface_a,10);assert(!iq4_delay_tick_gate_105(interface_a));
 // A temporary counter failure must not release a queued old event. When
 // native expiry is allowed, the old ticket must never consume another tap.
 for(unsigned fault:{0x5e0u,0x5d8u})for(unsigned misses:{1u,2u}){
  setup(interface_a,1000);begin();failing_field157=(uintptr_t)interface_a+fault;
  if(fault==0x5e0||misses==1){
   failures157=misses;assert(iq4_delay_tick_gate_105(interface_a)&&!failures157);
   assert(iq4_delay_precommit_157(remote()));
  }
  expire(interface_a,1000);failures157=misses;
  assert(!iq4_delay_tick_gate_105(interface_a)&&!failures157);
  assert(!iq4_delay_precommit_157(remote())&&!iq4_delay_cancel_request_105(remote()));
  failing_field157=0;
 }
 // Cancel before that first expiry: no capture, and late ticks stay consumed.
 for(unsigned fa=0;fa<2;++fa)for(unsigned change=0;change<2;++change){
  setup(interface_a,1000);if(fa)fa_first();begin();
  if(fa)iq4_delay_fa_control_107(fa_group+0x368,true);
  else assert(iq4_delay_cancel_request_105(remote()));
  if(change)ready_reads157=2;
  else{expire(interface_a,1000);fail_counter157=true;}
  const unsigned before=stops;
  assert(iq4_delay_tick_gate_105(interface_a)==1);
  assert(!fail_counter157&&!ready_reads157&&stops==before+1&&!iq4_delay_precommit_157(remote()));
  assert(iq4_delay_tick_gate_105(interface_a)==1&&stops==before+1);
 }
 setup(interface_a,1000);begin();assert(iq4_delay_cancel_request_105(remote()));
 assert(iq4_delay_precommit_157(remote()));
 const unsigned before_one_stop=stops;
 expire(interface_a,1000);assert(iq4_delay_tick_gate_105(interface_a));
 assert(stops==before_one_stop+1&&val<uint32_t>((uintptr_t)settings,0x28e0+0xc0)==1000);
 assert(iq4_delay_tick_gate_105(interface_a));
 setup(interface_a,1000);begin();assert(iq4_delay_tick_gate_105(interface_a));
 expire(interface_a,1000);assert(!iq4_delay_tick_gate_105(interface_a));
 // The one-second FA precommit has the same Abort route and saved controls.
 setup(interface_a,1000);fa_first();begin();
 old_bools=bool_sets;iq4_delay_fa_control_107(fa_group+0x368,true);
 expire(interface_a,1000);assert(iq4_delay_tick_gate_105(interface_a));
 assert(bool_sets==old_bools+2&&val<uint8_t>((uintptr_t)fa_group,0x500));
 for(unsigned cut=1;cut<=2;++cut){
  setup(interface_a,1000);if(cut==2)fa_first();begin();expire(interface_a,1000);
  const auto before=stops;cancel_in_tick157=cut;
  assert(iq4_delay_tick_gate_105(interface_a)==1&&stops==before+1&&!cancel_in_tick157);
  if(cut==2)assert(val<uint8_t>((uintptr_t)fa_group,0x500));
  assert(iq4_delay_tick_gate_105(interface_a)==1&&stops==before+1);
 }
 for(unsigned direct=0;direct<2;++direct)for(unsigned fault=1;fault<=6;++fault){
  setup(interface_a,8000);begin();assert(iq4_delay_cancel_request_105(remote()));
  expire(interface_a,8000);assert(iq4_delay_tick_gate_105(interface_a));
  if(direct){
   put<uint32_t>(settings,0x2800+0xc0,0);
   assert(!iq4_delay_capture_start_105(settings+0x2800,interface_a));
  }
  put<uint8_t>(group,0xe0+0xc0,1);put<uint32_t>(settings,0x2800+0xc0,2000);
  const uint32_t duration=iq4_delay_capture_start_105(settings+0x2800,interface_a);
  assert(duration==2000);put<uint32_t>(interface_a,0x5e0,duration);
  if(fault==1){failing_field157=(uintptr_t)interface_a+0x5e0;failures157=2;}
  if(fault>=4)counter_cut157=fault-3; // Missing first/second read, then a real mismatch.
  if(fault==2)put<uint32_t>(settings,0x2800+0xc0,3000);
  if(fault==3)throw_get=1;
  const unsigned started=arms;begin();throw_get=0;
  assert(arms==started+1&&!failures157&&!counter_cut157);
  failing_field157=0;
  assert(!!iq4_delay_precommit_157(remote())==(fault==4||fault==5));
  assert(iq4_delay_tick_gate_105(interface_a));
  expire(interface_a,duration);assert(!iq4_delay_tick_gate_105(interface_a));
  // A validated 2 s countdown is still cancellable after the first
  // decrement. Only the actual final expiry commits it.
  assert(!!iq4_delay_precommit_157(remote())==(fault==4||fault==5));
  expire(interface_a,1000);assert(!iq4_delay_tick_gate_105(interface_a));
  assert(!iq4_delay_cancel_request_105(remote()));
  expire(interface_a,10);assert(!iq4_delay_tick_gate_105(interface_a));
 }
 puts("delay_cancel105/107: native timer owner, finite cancellation, expiry boundary, old notification, error and restart PASS");
}
