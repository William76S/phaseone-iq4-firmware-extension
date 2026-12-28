#include "backend.h"
#include "../native_runtime_01/self_read.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

namespace {
alignas(16) unsigned char raw_a[0xe0],raw_b[0xe0];
alignas(16) uintptr_t thread_a=0xb91f48,thread_b=0xb91f48;
uintptr_t thread=(uintptr_t)&thread_a;
unsigned setter_calls,notifications;
int pins_ok=1,read_ok=1,throw_mode,drop_write,reenter,unstable;
template<class T> void put(void *p,size_t at,T value){memcpy((char*)p+at,&value,sizeof value);}
template<class T> T at(uintptr_t p,size_t offset){T value;memcpy(&value,(void*)(p+offset),sizeof value);return value;}
void initialize(void *p,uint32_t ms=0){
    memset(p,0,0xe0);put<uintptr_t>(p,0,0x9f1c50);put<uintptr_t>(p,8,0x9f1cf8);
    put<uintptr_t>(p,0x10,0xbb1618);put<uintptr_t>(p,0x20,0x9f1d38);
    put<uint32_t>(p,0xc0,ms);put<uint32_t>(p,0xc8,1);
}
uint32_t getter(uintptr_t p){
    if(throw_mode==1)throw 1;
    uint32_t result=at<uint32_t>(p,0xc0);
    if(unstable==2){put<uint32_t>((void*)p,0xc0,7000);unstable=0;}
    else if(unstable)put<uint32_t>((void*)p,0xc0,result+1);
    return result;
}
void setter(uintptr_t p,uint32_t value){
    ++setter_calls;if(throw_mode==2)throw 2;
    if(reenter){uint32_t result=123;assert(!iq4_delay_get_98(&result));assert(result==123);assert(!iq4_delay_apply_98(1));assert(!iq4_delay_bind_98(raw_b));}
    if(!drop_write&&value!=at<uint32_t>(p,0xc0)){put<uint32_t>((void*)p,0xc0,value);++notifications;}
    if(throw_mode==3)throw 3;
}
uintptr_t owner(){return thread;}
bool inside(uintptr_t p,size_t n,uintptr_t start,size_t size){return p>=start&&p<=start+size&&n<=start+size-p;}
uint32_t get(){uint32_t result=~0u;assert(iq4_delay_get_98(&result)==1);return result;}
}
extern "C" int iq4_native_self_read_01(void*,uintptr_t p,void *out,size_t n){
    if(!read_ok)return 0;
    if(!inside(p,n,(uintptr_t)raw_a,sizeof raw_a)&&!inside(p,n,(uintptr_t)raw_b,sizeof raw_b)&&
       !inside(p,n,(uintptr_t)&thread_a,sizeof thread_a)&&!inside(p,n,(uintptr_t)&thread_b,sizeof thread_b))return 0;
    memcpy(out,(void*)p,n);return 1;
}
extern "C" uintptr_t delay98_backend_host_target(uintptr_t p){
    if(p==0x414b28)return (uintptr_t)&getter;
    if(p==0x4175a8)return (uintptr_t)&setter;
    if(p==0x710b0c)return (uintptr_t)&owner;
    assert(false);return 0;
}
extern "C" int delay98_backend_host_pins(){return pins_ok;}

int main(){
    uint32_t result=77;
    assert(!iq4_delay_get_98(&result)&&result==77);assert(!iq4_delay_apply_98(1));
    initialize(raw_a);initialize(raw_b,8000);
    assert(iq4_delay_bind_98(raw_a)==1);assert(get()==0);assert(setter_calls==0);
    // A draft/cancel only reads; no native value or observer is touched.
    for(unsigned i=0;i<4;++i)assert(get()==0);
    assert(setter_calls==0&&notifications==0);
    for(uint32_t seconds=0;seconds<=30;++seconds){
        assert(iq4_delay_apply_98(seconds)==1);assert(get()==seconds);
        assert(at<uint32_t>((uintptr_t)raw_a,0xc0)==seconds*1000);
    }
    assert(notifications==30);unsigned calls=setter_calls;
    assert(!iq4_delay_apply_98(31)&&!iq4_delay_apply_98(UINT32_MAX));assert(setter_calls==calls);
    assert(iq4_delay_apply_98(30)==1&&notifications==30);assert(iq4_delay_apply_98(0)==1&&get()==0);
    put<uint32_t>(raw_a,0xc0,1500);result=77;assert(!iq4_delay_get_98(&result)&&result==77);
    put<uint32_t>(raw_a,0xc0,31000);assert(!iq4_delay_get_98(&result));assert(iq4_delay_apply_98(0)==1);
    assert(!iq4_delay_get_98(nullptr));
    // Wrong native type, wrong property name, unreadable object and pin failure fail closed.
    put<uintptr_t>(raw_a,0x10,0xbb1638);calls=setter_calls;assert(!iq4_delay_apply_98(1)&&setter_calls==calls);
    assert(!iq4_delay_bind_98(raw_a));initialize(raw_a);assert(!iq4_delay_get_98(&result));
    put<uintptr_t>(raw_a,0,0x9f18e0);assert(!iq4_delay_bind_98(raw_a));initialize(raw_a);
    read_ok=0;assert(!iq4_delay_bind_98(raw_a));read_ok=1;
    pins_ok=0;assert(!iq4_delay_bind_98(raw_a));pins_ok=1;assert(iq4_delay_bind_98(raw_a));
    assert(get()==0);pins_ok=0;calls=setter_calls;assert(!iq4_delay_apply_98(1)&&setter_calls==calls);pins_ok=1;
    thread_b=0;thread=(uintptr_t)&thread_b;assert(!iq4_delay_apply_98(1));
    thread_b=0xb91f48;assert(!iq4_delay_apply_98(1)); // Another UI-looking owner is not our bound owner.
    thread=(uintptr_t)&thread_a;assert(get()==0);
    // Opening a second valid named instance binds that exact instance, without changing either.
    assert(iq4_delay_bind_98(raw_b));assert(get()==8);assert(iq4_delay_apply_98(30));assert(get()==30);
    assert(at<uint32_t>((uintptr_t)raw_a,0xc0)==0);assert(iq4_delay_bind_98(raw_a));
    throw_mode=1;assert(!iq4_delay_get_98(&result));throw_mode=0;
    throw_mode=2;assert(!iq4_delay_apply_98(5));throw_mode=0;assert(get()==0);
    throw_mode=3;assert(!iq4_delay_apply_98(5));throw_mode=0;assert(get()==5); // Do not report disk/RAM success after throw.
    drop_write=1;assert(!iq4_delay_apply_98(6));drop_write=0;assert(get()==5);
    unstable=1;assert(!iq4_delay_get_98(&result));unstable=0;put<uint32_t>(raw_a,0xc0,5000);
    reenter=1;assert(iq4_delay_apply_98(6));reenter=0;assert(get()==6);
    unsigned before=setter_calls;
    put<uint32_t>(raw_a,0xc8,0);
    assert(!iq4_delay_apply_98(5)&&setter_calls==before);
    put<uint32_t>(raw_a,0xc8,1);
    unstable=2;
    assert(!iq4_delay_apply_98(5)&&get()==7);
    assert(iq4_delay_apply_98(5)&&get()==5);
    unsigned emitted=notifications;
    throw_mode=3;
    assert(!iq4_delay_apply_98(8));
    throw_mode=0;
    assert(get()==8&&notifications==emitted+1);
    assert(iq4_delay_apply_98(8)&&notifications==emitted+1);
    assert(!iq4_delay_bind_98(nullptr));assert(!iq4_delay_apply_98(1));
    puts("delay98 backend: range, conversion, native notification, identity, owner, readback, cancel and reentry passed");
}
