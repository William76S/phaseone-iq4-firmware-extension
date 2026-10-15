#include "timer_ui.h"
#include "timer_pins.h"
#include "timer_value_pins_105.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

namespace {
alignas(16) unsigned char control[0x2d8],child[0xe8],dto[0x100],numeric[0x100];
struct alignas(16) ValueStack {uintptr_t child;char text[16];};
ValueStack value_stack;
unsigned display_owned,native_state,formats,value_formats,state_calls,queries,corrupt_pin,cancel_on_get;
int native_error;
bool format_throw;
template<class T>void put(unsigned char *p,size_t off,T value){memcpy(p+off,&value,sizeof value);}
unsigned seconds(){unsigned v;memcpy(&v,control+0x2c8,4);return v;}
char *text(){return (char *)control+0x2a1;}
void reset(){
    memset(control,0,sizeof control);memset(child,0,sizeof child);memset(dto,0,sizeof dto);
    put<uintptr_t>(control,0,0xbadbb0);put<uintptr_t>(control,0x80,0xbadd10);
    put<uintptr_t>(control,0x98,(uintptr_t)child);put<uintptr_t>(control,0x288,(uintptr_t)dto);
    put<uintptr_t>(child,0,0xba6ef8);put<uintptr_t>(dto,0,0xbb2078);
    put<uintptr_t>(child,8,(uintptr_t)control);
    put<uintptr_t>(child,0x98,(uintptr_t)numeric);
    put<uintptr_t>(control,0x280,(uintptr_t)numeric);
    value_stack.child=(uintptr_t)child;memset(value_stack.text,0,sizeof value_stack.text);
    put<unsigned>(control,0x2c8,45);control[0x2cc]=1;
    display_owned=1;native_state=1;formats=value_formats=state_calls=queries=corrupt_pin=cancel_on_get=0;
    native_error=0;format_throw=false;
}
int run(size_t size=32,const char *fmt=(const char *)0xbadab0,const char *prefix=(const char *)0xbadaa8){
    return iq4_standby_timer_text_96(text(),size,fmt,prefix,seconds());
}
void original(){assert(run()==3);assert(!strcmp(text(),"45s"));assert(seconds()==45);assert(formats==1);}
int value_run(size_t n=10,const char *fmt=(const char *)0xba6ee0,int s=45) {
    return iq4_standby_timer_button_value_105(value_stack.text,n,fmt,s);
}
void value_original(){assert(value_run()==3);assert(!strcmp(value_stack.text,"45s"));assert(seconds()==45);assert(value_formats==1);}
}
extern "C" unsigned iq4_standby_display_policy_105(){++queries;return display_owned;}
extern "C" int iq4_native_self_read_01(void *,uintptr_t p,void *out,size_t n){
    for(const auto &pin:standby_timer_pins96)if(p>=pin.va&&p+n<=pin.va+pin.size){
        memcpy(out,pin.bytes+(p-pin.va),n);if(corrupt_pin)((unsigned char *)out)[0]^=1;return 1;
    }
    for(const auto &pin:standby_value_pins105)if(p>=pin.va&&p+n<=pin.va+pin.size){
        memcpy(out,pin.bytes+(p-pin.va),n);if(corrupt_pin)((unsigned char *)out)[0]^=1;return 1;
    }
    unsigned char *regions[]={control,child,dto,numeric,(unsigned char *)&value_stack};
    for(auto start:regions) {
        const size_t length=start==control?sizeof control:start==child?sizeof child:
            start==dto?sizeof dto:start==numeric?sizeof numeric:sizeof value_stack;
        if(p>=(uintptr_t)start&&p+n<=(uintptr_t)start+length){memcpy(out,(void *)p,n);return 1;}
    }
    return 0;
}
struct StateTime {uint64_t first,second;};
extern "C" StateTime standby_timer96_host_state(void *p){
    assert(p==dto);++state_calls;if(cancel_on_get)display_owned=0;
    return {UINT64_C(0xabcdef1200000000)|native_state,UINT64_C(0x123456789abcdef0)};
}
extern "C" int standby_timer96_host_format(char *b,size_t n,const char *,const char *,unsigned s){
    ++formats;if(format_throw)throw 7;if(native_error)return -1;
    return snprintf(b,n,"%us",s);
}
extern "C" int standby_timer105_host_value_format(char *b,size_t n,const char *,int s){
    ++value_formats;if(format_throw)throw 7;if(native_error)return -1;
    return snprintf(b,n,"%ds",s);
}
int main(){
    reset();assert(run()==0&&*text()==0&&seconds()==0&&formats==1&&state_calls==1);
    // Every standby tick stays blank and resets only the UI seconds cache.
    for(unsigned i=0;i<30;++i){put<unsigned>(control,0x2c8,1);assert(run()==0&&*text()==0&&seconds()==0);}
    // End of display ownership restores the next tick without rearming.
    display_owned=0;put<unsigned>(control,0x2c8,1);assert(run()==2&&!strcmp(text(),"1s")&&seconds()==1);
    reset();display_owned=0;original();assert(state_calls==0); // Original and body finished
    const unsigned states[]={0u,2u,3u,4u,5u,6u};
    for(unsigned s:states){reset();native_state=s;original();}
    reset();control[0x2cd]=1;original();assert(state_calls==0); // Delay Capture
    reset();control[0x2cc]=0;original(); // descending black/countdown
    reset();control[0xa0]=1;original(); // unknown image-bearing variant
    reset();put<uintptr_t>(control,0,0xbadbb8);original();
    reset();put<uintptr_t>(control,0x80,0);original();
    reset();put<uintptr_t>(child,0,0xba6ef0);original();
    reset();put<uintptr_t>(dto,0,0xbb2070);original();
    reset();put<uintptr_t>(control,0x98,0);original();
    reset();corrupt_pin=1;original();
    reset();cancel_on_get=1;original();assert(queries==2);
    reset();assert(run(31)==3&&seconds()==45&&state_calls==0);
    reset();assert(run(32,(const char *)0xbadaa0)==3&&seconds()==45&&state_calls==0);
    reset();assert(run(32,(const char *)0xbadab0,"prefix")==3&&seconds()==45&&state_calls==0);
    reset();assert(iq4_standby_timer_text_96(text(),32,(const char *)0xbadab0,(const char *)0xbadaa8,46)==3&&seconds()==45);
    reset();native_error=1;assert(run()==-1&&seconds()==45&&queries==0);
    reset();format_throw=true;try{run();assert(false);}catch(int n){assert(n==7&&queries==0&&seconds()==45);}
    // Pre-sync state 2 is hidden only with the separate pre-sync policy bit.
    reset();native_state=2;display_owned=3;assert(run()==0&&!*text()&&seconds()==0);
    reset();native_state=2;display_owned=1;original(); // genuine later long exposure
    reset();native_state=1;display_owned=2;original(); // wrong ownership bit
    reset();native_state=3;display_owned=3;control[0x2cc]=0;original();
    // The separate numeric DTO renderer previously bypassed the elapsed hook.
    reset();assert(value_run()==0&&!*value_stack.text&&seconds()==45&&value_formats==1&&state_calls==1);
    reset();native_state=2;display_owned=3;assert(value_run()==0&&!*value_stack.text&&seconds()==45);
    reset();native_state=2;display_owned=1;value_original();
    reset();display_owned=0;value_original();assert(!state_calls);
    for(unsigned s:states){reset();native_state=s;value_original();}
    reset();control[0x2cd]=1;value_original();assert(!state_calls); // genuine Delay
    reset();control[0x2cc]=0;value_original();
    reset();put<uintptr_t>(child,8,0);value_original();
    reset();value_stack.child=0;value_original();
    reset();put<uintptr_t>(control,0x98,0);value_original();
    reset();put<uintptr_t>(control,0x280,(uintptr_t)numeric+8);value_original();
    reset();put<uintptr_t>(child,0x98,0);value_original();
    reset();put<uintptr_t>(dto,0,0xbb2070);value_original();
    reset();corrupt_pin=1;value_original();
    reset();cancel_on_get=1;value_original();assert(queries==2);
    reset();assert(value_run(9)==3&&!state_calls&&!queries);
    reset();assert(value_run(10,(const char *)0xbadaa0)==3&&!queries);
    reset();assert(value_run(10,(const char *)0xba6ee0,-1)==3&&!strcmp(value_stack.text,"-1s")&&!queries);
    reset();native_error=1;assert(value_run()==-1&&!queries&&seconds()==45);
    reset();format_throw=true;try{value_run();assert(false);}catch(int n){assert(n==7&&!queries&&seconds()==45);}
    puts("standby elapsed and numeric UI: exact source/ownership, pre-sync state2, Original/long/black/delay, parent binding/pins/failure PASS");
}
