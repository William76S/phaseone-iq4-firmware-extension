#include "backend.h"
#include "../native_runtime_01/self_read.h"
#include <stddef.h>
#include <string.h>
#if !defined(IQ4_DELAY_BACKEND_HOST98) && (!defined(__aarch64__) || !defined(__linux__))
#error "Delay backend requires original AArch64 Linux or explicit host ports."
#endif

namespace {
static_assert(sizeof(uintptr_t)==8,"native pointer ABI");
constexpr uintptr_t getter=0x414b28, setter=0x4175a8, current_thread=0x710b0c;
struct Binding {uintptr_t raw,owner;unsigned busy;};
static Binding binding;
#ifdef IQ4_DELAY_BACKEND_HOST98
extern "C" uintptr_t delay98_backend_host_target(uintptr_t);
extern "C" int delay98_backend_host_pins(void);
#endif
template<class F> static F native(uintptr_t p) {
#ifdef IQ4_DELAY_BACKEND_HOST98
    p=delay98_backend_host_target(p);
#endif
    return reinterpret_cast<F>(p);
}
static bool read(uintptr_t p,void *out,size_t n) {
    unsigned char copy[64];
    return p>=4096&&n<=sizeof copy&&p<=UINTPTR_MAX-n&&
        iq4_native_self_read_01(nullptr,p,out,n)==1&&
        iq4_native_self_read_01(nullptr,p,copy,n)==1&&!memcmp(out,copy,n);
}
template<class T> static bool equal(uintptr_t p,T wanted) {
    T value{};return read(p,&value,sizeof value)&&value==wanted;
}
static bool pins() {
#ifdef IQ4_DELAY_BACKEND_HOST98
    return delay98_backend_host_pins()==1;
#else
#include "backend_pins.h"
    unsigned char b[64];
    for(const auto &p:delay98_backend_pins)for(size_t i=0;i<p.size;i+=sizeof b) {
        size_t n=p.size-i;if(n>sizeof b)n=sizeof b;
        if(!read(p.va+i,b,n)||memcmp(b,p.bytes+i,n))return false;
    }
    return true;
#endif
}
static bool identity(uintptr_t p) {
    return p>=4096&&!(p&7)&&p<=UINTPTR_MAX-0xe0&&
        equal<uintptr_t>(p,0x9f1c50)&&equal<uintptr_t>(p+8,0x9f1cf8)&&
        equal<uintptr_t>(p+0x10,0xbb1618)&&equal<uintptr_t>(p+0x20,0x9f1d38)&&
        equal<uint32_t>(p+0xc8,1);
}
struct Guard {
    bool owned;
    Guard():owned(!__atomic_exchange_n(&binding.busy,1u,__ATOMIC_ACQUIRE)){}
    ~Guard(){if(owned)__atomic_store_n(&binding.busy,0u,__ATOMIC_RELEASE);}
};
static bool gate() {
    if(!binding.raw||!pins()||!identity(binding.raw))return false;
    const uintptr_t owner=native<uintptr_t(*)()>(current_thread)();
    if(!equal<uintptr_t>(owner,0xb91f48)||(binding.owner&&binding.owner!=owner))return false;
    binding.owner=owner;
    return true;
}
static bool value(uint32_t *ms) {
    const uint32_t a=native<uint32_t(*)(uintptr_t)>(getter)(binding.raw);
    const uint32_t b=native<uint32_t(*)(uintptr_t)>(getter)(binding.raw);
    if(a!=b)return false;*ms=a;return true;
}
}

extern "C" int iq4_delay_bind_98(void *raw) {
    Guard guard;if(!guard.owned)return 0;
    const uintptr_t p=reinterpret_cast<uintptr_t>(raw);
    try {
        if(!pins()||!identity(p)){binding.raw=0;binding.owner=0;return 0;}
        if(binding.raw!=p){binding.raw=p;binding.owner=0;}
        return 1;
    } catch(...) {binding.raw=0;binding.owner=0;return 0;}
}
extern "C" int iq4_delay_get_98(uint32_t *seconds) {
    if(!seconds)return 0;
    Guard guard;if(!guard.owned)return 0;
    try {
        uint32_t ms;
        if(!gate()||!value(&ms)||ms>30000||ms%1000)return 0;
        *seconds=ms/1000;return 1;
    } catch(...) {return 0;}
}
extern "C" int iq4_delay_apply_98(uint32_t seconds) {
    if(seconds>30)return 0;
    Guard guard;if(!guard.owned)return 0;
    try {
        if(!gate())return 0;
        const uint32_t ms=seconds*1000;
        /* Exactly the original enum adapter's raw VT+0x48 operation. The
         * native setter locks its value and publishes the original event. */
        native<void(*)(uintptr_t,uint32_t)>(setter)(binding.raw,ms);
        uint32_t actual;
        return value(&actual)&&actual==ms?1:0;
    } catch(...) {return 0;}
}
