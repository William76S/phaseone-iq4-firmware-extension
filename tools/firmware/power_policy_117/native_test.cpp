#include "native.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <map>
#include <stdexcept>

static std::map<uintptr_t,unsigned char> memory;
static unsigned entered,left,active,calls,reads;
static bool pin_ok=true,throws=false;
static uintptr_t bad_read=0,mutate_read=0,mutate_address=0;
static uintptr_t seen_api;static uint64_t seen_first,seen_client,seen_timeout;
static constexpr uint64_t result=UINT64_C(0xfedcba9876543210);
template<class T>static void write(uintptr_t p,T v){
    const auto*b=(const unsigned char*)&v;for(size_t i=0;i<sizeof v;++i)memory[p+i]=b[i];
}
extern "C" int iq4_native_self_read_01(void*,uintptr_t p,void*out,size_t n){
    ++reads;if(p==bad_read)return 0;
    auto*b=(unsigned char*)out;
    for(size_t i=0;i<n;++i){auto it=memory.find(p+i);if(it==memory.end())return 0;b[i]=it->second;}
    if(p==mutate_read){write<uint32_t>(mutate_address,1);mutate_read=0;}
    return 1;
}
extern "C" int iq4_dvfs_native_host_pins_117(){return pin_ok;}
extern "C" uintptr_t iq4_dvfs_native_host_target_117(unsigned i){return 0x4000000+i*0x100;}
extern "C" void iq4_dvfs_enter_117(){++entered;++active;}
extern "C" void iq4_dvfs_leave_117(){++left;assert(active);--active;}
static uint64_t async_callback(uintptr_t api,uint64_t first,uint64_t client){
    assert(active);++calls;seen_api=api;seen_first=first;seen_client=client;
    if(throws)throw std::runtime_error("native exception");return result;
}
static uint64_t wait_callback(uintptr_t api,uint64_t first,uint64_t client,uint64_t timeout){
    seen_timeout=timeout;return async_callback(api,first,client);
}
static constexpr uintptr_t table[]={0xdb6a20,0xdb6628,0xdb6e20};
static constexpr uintptr_t literal[]={0x9f3fd8,0x9f3fd0,0x9f4df8};
static constexpr uintptr_t api[]={0x10000000,0x10001000,0x10002000};
static constexpr unsigned requested[]={0x240,0x240,0x2a0};
static constexpr unsigned actual[]={0x320,0x320,0x29c};
static void object(unsigned i,uintptr_t p){
    write<uintptr_t>(p,table[i]);write<uintptr_t>(p+0x68,literal[i]);
    write<uintptr_t>(table[i]+0x10,(uintptr_t)&async_callback);
    write<uintptr_t>(table[i]+0x28,(uintptr_t)&wait_callback);
    write<uint32_t>(p+0x17c,4);write<uint8_t>(p+0x178,0);
    write<uint32_t>(p+requested[i],0);write<uint32_t>(p+actual[i],0);
}
static void reset(){
    iq4_dvfs_native_reset_host_117();memory.clear();entered=left=active=calls=reads=0;
    pin_ok=true;throws=false;bad_read=mutate_read=mutate_address=0;
    for(unsigned i=0;i<3;++i)object(i,api[i]);
    for(unsigned i=0;i<2;++i){
        const uintptr_t site=i?0x8ca9cc:0x8ca6cc;
        write<uint32_t>(site,0x94000000u|((uint32_t)((iq4_dvfs_native_host_target_117(i)-site)/4)&0x03ffffffu));
    }
}
static void bind_all(bool good=true){
    for(unsigned i=0;i<3;++i){
        assert(iq4_dvfs_native_request_117(api[i],1,2,(uintptr_t)&async_callback)==result);
        assert(seen_api==api[i]&&seen_first==1&&seen_client==2);
        write<uint32_t>(api[i]+0x17c,0);
    }
    if(good)assert(iq4_dvfs_native_bound_117()==7);
}
static uint32_t branch(unsigned i){
    const uintptr_t site=i?0x8ca9cc:0x8ca6cc;
    return 0x94000000u|((uint32_t)((iq4_dvfs_native_host_target_117(i)-site)/4)&0x03ffffffu);
}
static void test_pin(){
    const uint32_t old[]={0xd63f0060,0xd63f0080};
    for(unsigned i=0;i<2;++i){
        const uintptr_t site=i?0x8ca9cc:0x8ca6cc;
        uint32_t patched=branch(i);
        assert(iq4_dvfs_native_pin_117(site,&old[i],&old[i],4));
        assert(iq4_dvfs_native_pin_117(site,&patched,&old[i],4));
        const uint32_t foreign=patched^1;
        assert(!iq4_dvfs_native_pin_117(site,&foreign,&old[i],4));
        const uint32_t wrong_old=old[i]^1;
        assert(!iq4_dvfs_native_pin_117(site,&patched,&wrong_old,4));
        write<uint32_t>(site,patched);
        for(unsigned k=0;k<4;++k)
            assert(iq4_dvfs_native_pin_117(site+k,((unsigned char*)&patched)+k,((unsigned char*)&old[i])+k,1));
        const uint32_t hybrid=(patched&0xffffff00)|(old[i]&0xff);
        assert(hybrid!=old[i]&&hybrid!=patched);
        write<uint32_t>(site,hybrid);
        assert(!iq4_dvfs_native_pin_117(site,&hybrid,&old[i],4));
        assert(!iq4_dvfs_native_pin_117(site,&hybrid,&old[i],1));
        unsigned char original_window[68]={},changed_window[68]={};
        std::memcpy(original_window+32,&old[i],4);
        std::memcpy(changed_window,original_window,sizeof original_window);
        std::memcpy(changed_window+32,&patched,4);
        assert(iq4_dvfs_native_pin_117(site-32,changed_window,original_window,sizeof original_window));
        changed_window[31]=1;
        assert(!iq4_dvfs_native_pin_117(site-32,changed_window,original_window,sizeof original_window));
    }
}
int main(){
    for(unsigned i=0;i<2;++i){
        reset();bind_all();write<uint32_t>(i?0x8ca9cc:0x8ca6cc,i?0xd63f0080:0xd63f0060);
        assert(!iq4_dvfs_native_idle_117()); // Missing hook must never admit downshift.
    }
    reset();assert(!iq4_dvfs_native_idle_117());bind_all();assert(iq4_dvfs_native_idle_117());
    assert(entered==left&&calls==3&&!active);
    const unsigned before=reads;
    assert(iq4_dvfs_native_request_wait_117(api[0],UINT64_C(0x123400000001),2,
           UINT64_C(0xdeadbeef12345678),(uintptr_t)&wait_callback)==result);
    assert(reads==before); // Once bound, off/active Request adds no self reads.
    assert(seen_first==UINT64_C(0x123400000001)&&seen_timeout==UINT64_C(0xdeadbeef12345678));
    throws=true;
    try{iq4_dvfs_native_request_117(api[0],1,2,(uintptr_t)&async_callback);assert(false);}catch(const std::runtime_error&){}
    try{iq4_dvfs_native_request_wait_117(api[0],1,2,123,(uintptr_t)&wait_callback);assert(false);}catch(const std::runtime_error&){}
    assert(entered==left&&!active);throws=false;
    for(unsigned i=0;i<3;++i){
        for(unsigned offset:{0x17cu,requested[i],actual[i]}){
            write<uint32_t>(api[i]+offset,1);assert(!iq4_dvfs_native_idle_117());
            write<uint32_t>(api[i]+offset,0);assert(iq4_dvfs_native_idle_117());
        }
        write<uint8_t>(api[i]+0x178,1);assert(!iq4_dvfs_native_idle_117());write<uint8_t>(api[i]+0x178,0);
        write<uintptr_t>(api[i],table[i]+8);assert(!iq4_dvfs_native_idle_117());write<uintptr_t>(api[i],table[i]);
        bad_read=api[i]+actual[i];assert(!iq4_dvfs_native_idle_117());bad_read=0;
    }
    mutate_read=api[2]+requested[2];mutate_address=api[0]+0x17c;
    assert(!iq4_dvfs_native_idle_117());write<uint32_t>(mutate_address,0);
    reset();bind_all();pin_ok=false;assert(!iq4_dvfs_native_idle_117());pin_ok=true;assert(iq4_dvfs_native_idle_117());
    reset();object(0,0x10003000);
    iq4_dvfs_native_request_117(api[0],1,2,(uintptr_t)&async_callback);
    iq4_dvfs_native_request_117(0x10003000,1,2,(uintptr_t)&async_callback);
    bind_all(false);assert(!iq4_dvfs_native_idle_117()); // Duplicate identity is not adopted.
    reset();write<uintptr_t>(api[0],table[1]);bind_all(false);assert(!iq4_dvfs_native_idle_117());
    reset();write<uintptr_t>(api[0]+0x68,0x12345678);
    iq4_dvfs_native_request_117(api[0],1,2,(uintptr_t)&async_callback);
    assert(calls==1&&entered==left&&iq4_dvfs_native_bound_117()==0);
    reset();
    write<uintptr_t>(0x41fc5e8,api[0]);write<uintptr_t>(0x41fc5f0,api[2]);
    for(unsigned i=0;i<3;++i){write<uintptr_t>(api[i]+0x170,i==2?0:api[i+1]);write<uint32_t>(api[i]+0x17c,0);}
    assert(iq4_dvfs_native_idle_117()&&iq4_dvfs_native_bound_117()==7&&calls==0);
    iq4_dvfs_native_reset_host_117();write<uintptr_t>(api[2]+0x170,api[0]);
    assert(!iq4_dvfs_native_idle_117()&&iq4_dvfs_native_bound_117()==0); // Cycle.
    write<uintptr_t>(api[2]+0x170,0);write<uintptr_t>(0x41fc5f0,api[1]);
    assert(!iq4_dvfs_native_idle_117()&&iq4_dvfs_native_bound_117()==0); // Wrong tail.
    test_pin();
    std::puts("native117: exact identities, all native owner/request/actual gates, change/read/pin failures, both 64-bit callback ABIs, exceptions and exact hook compatibility PASS");
}
