#include "timer_ui.h"
#include "timer_pins.h"
#include "timer_value_pins_105.h"
#include "draw_pins_106.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
namespace {
alignas(16) unsigned char control[0x2d8],child[0xe8],dto[0x100],numeric[0xe0];
unsigned active,native_state,delay_ms,queries,state_calls,delay_calls;
uintptr_t corrupt_va;
bool pause_on_state,state_throw,delay_throw,read_fail;
template<class T>void put(unsigned char *p,size_t off,T value){memcpy(p+off,&value,sizeof value);}
void reset(){
 memset(control,0,sizeof control);memset(child,0,sizeof child);memset(dto,0,sizeof dto);memset(numeric,0,sizeof numeric);
 put<uintptr_t>(control,0,0xbadbb0);put<uintptr_t>(control,0x80,0xbadd10);
 put<uintptr_t>(control,0x98,(uintptr_t)child);put<uintptr_t>(control,0x288,(uintptr_t)dto);
 put<uintptr_t>(control,0x280,(uintptr_t)numeric);put<uintptr_t>(child,0,0xba6ef8);
 put<uintptr_t>(child,8,(uintptr_t)control);put<uintptr_t>(dto,0,0xbb2078);
 put<uintptr_t>(numeric,0,0x9f1c50);put<uintptr_t>(numeric,8,0x9f1cf8);put<uintptr_t>(numeric,0x10,0xbb1638);
 put<uintptr_t>(child,0x98,(uintptr_t)numeric);put<uintptr_t>(child,0xc0,(uintptr_t)control+0x2a1);
 strcpy((char*)control+0x2a1,"17s");put<unsigned>(control,0x2c8,17);control[0x2cc]=1;
 active=1;native_state=1;delay_ms=1000;queries=state_calls=delay_calls=0;corrupt_va=0;
 pause_on_state=state_throw=delay_throw=read_fail=false;
}
int run(void *p=child){
 unsigned char before[sizeof control+sizeof child+sizeof dto+sizeof numeric];
 memcpy(before,control,sizeof control);memcpy(before+sizeof control,child,sizeof child);
 memcpy(before+sizeof control+sizeof child,dto,sizeof dto);memcpy(before+sizeof control+sizeof child+sizeof dto,numeric,sizeof numeric);
 int result=iq4_standby_button_overlay_106(p);
 assert(!memcmp(before,control,sizeof control));assert(!memcmp(before+sizeof control,child,sizeof child));
 assert(!memcmp(before+sizeof control+sizeof child,dto,sizeof dto));assert(!memcmp(before+sizeof control+sizeof child+sizeof dto,numeric,sizeof numeric));
 return result;
}
template<class Pins>int pin_read(const Pins &pins,uintptr_t p,void *out,size_t n){
 for(const auto &pin:pins)if(p>=pin.va&&p+n<=pin.va+pin.size){
  memcpy(out,pin.bytes+(p-pin.va),n);if(corrupt_va>=p&&corrupt_va<p+n)((unsigned char*)out)[corrupt_va-p]^=1;return 1;
 }
 return 0;
}
}
extern "C" unsigned iq4_standby_active_103(){++queries;return active;}
extern "C" int iq4_native_self_read_01(void *,uintptr_t p,void *out,size_t n){
 if(read_fail)return 0;
 if(pin_read(standby_timer_pins96,p,out,n)||pin_read(standby_value_pins105,p,out,n)||pin_read(standby_draw_pins106,p,out,n))return 1;
 unsigned char *regions[]={control,child,dto,numeric};const size_t lengths[]={sizeof control,sizeof child,sizeof dto,sizeof numeric};
 for(unsigned i=0;i<4;++i)if(p>=(uintptr_t)regions[i]&&p+n<=(uintptr_t)regions[i]+lengths[i]){memcpy(out,(void*)p,n);return 1;}
 return 0;
}
struct StateTime {uint64_t first,second;};
extern "C" StateTime standby_timer96_host_state(void *p){
 assert(p==dto);++state_calls;if(state_throw)throw 7;if(pause_on_state)active=0;
 return {UINT64_C(0xabcdef1200000000)|native_state,UINT64_C(0x123456789abcdef0)};
}
extern "C" unsigned standby_timer106_host_delay(void *p){assert(p==numeric);++delay_calls;if(delay_throw)throw 8;return delay_ms;}
int main(){
 reset();assert(run()==1&&queries==2&&state_calls==1&&delay_calls==1);
 for(unsigned st=0;st<=2;++st){reset();native_state=st;control[0x2cc]=0;assert(run()==1);} // Cached direction does not gate presentation.
 for(unsigned st=3;st<=6;++st){reset();native_state=st;assert(run()==0);} // Black Ref/sequence/unknown.
 reset();active=0;assert(run()==0&&state_calls==0&&delay_calls==0&&queries==1); // Original or LV suspension.
 reset();control[0x2cd]=1;assert(run()==0&&state_calls==0&&delay_calls==0);
 reset();delay_ms=30000;assert(run()==0&&state_calls==0); // Delay before UI observer sets its flag.
 reset();delay_ms=1001;assert(run()==0);reset();delay_ms=0;assert(run()==1);
 reset();pause_on_state=true;assert(run()==0&&queries==2); // Concurrent pause/Off.
 reset();state_throw=true;assert(run()==0);reset();delay_throw=true;assert(run()==0); // Mid-draw failure is fail-open.
 reset();read_fail=true;assert(run()==0);reset();assert(run(nullptr)==0);reset();assert(run(child+1)==0);
 const struct {unsigned char *p;size_t off;uintptr_t value;} faults[]={
  {child,0,0xba6ef0},{child,8,0},{control,0,0xbadbb8},{control,0x80,0},{control,0x98,0},
  {control,0x288,0},{dto,0,0xbb2070},{control,0x280,0},{numeric,0,0},{numeric,8,0},{numeric,0x10,0xbb1618}};
 for(const auto &f:faults){reset();put<uintptr_t>(f.p,f.off,f.value);assert(run()==0);}
 for(const auto &p:standby_timer_pins96){reset();corrupt_va=p.va;assert(run()==0);}
 for(const auto &p:standby_value_pins105){reset();corrupt_va=p.va+p.size-1;assert(run()==0);}
 for(const auto &p:standby_draw_pins106){reset();corrupt_va=p.va+p.size/2;assert(run()==0);}
 // Historic direction/body receipt caches do not control this predicate; the
 // native graph remains byte-identical for every accepted/rejected decision.
 reset();control[0xa0]=1;control[0x2cc]=0;assert(run()==1);
 puts("standby draw layer106: effective mode, native graph identity, both state directions, Delay/BlackRef/Original, no writes, fail-open PASS");
}
