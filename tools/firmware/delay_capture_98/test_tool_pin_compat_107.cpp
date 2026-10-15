#include "tool_pin_compat_107.h"
#include "ui_pins.h"
#include "../manual_white_balance_84/ui_pins.h"
#include "../../../src/display/dual_exposure_pins.h"
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <vector>

struct Window107 {uintptr_t va;size_t n;const unsigned char *stock;};
struct Set107 {const char *name;uintptr_t site,target;uint32_t original,opcode;std::vector<Window107> windows;};
static uint32_t branch107(const Set107 &set,uintptr_t target) {
    const int64_t displacement=(int64_t)target-(int64_t)set.site;
    assert(!(displacement&3));
    return set.opcode|((uint32_t)(displacement/4)&0x03ffffffu);
}
static bool match107(const Set107 &set,const Window107 &w,const void *actual) {
    return iq4_delay_tool_pin_compat_107(w.va,actual,w.stock,w.n,set.site,
                                        set.original,set.target,set.opcode)!=0;
}
template<class T> static T file107(const std::vector<unsigned char> &bytes,size_t at) {
    assert(at<=bytes.size()&&sizeof(T)<=bytes.size()-at);T value;
    memcpy(&value,bytes.data()+at,sizeof value);return value;
}
static std::vector<unsigned char> linked107(const std::vector<unsigned char> &elf,const Window107 &w) {
    assert(elf.size()>=64&&!memcmp(elf.data(),"\177ELF\2\1\1",7));
    assert(file107<uint16_t>(elf,16)==2&&file107<uint16_t>(elf,18)==183);
    const uint64_t ph=file107<uint64_t>(elf,32);
    const uint16_t count=file107<uint16_t>(elf,56);
    assert(file107<uint16_t>(elf,54)==56);unsigned hits=0;uint64_t offset=0;
    for(unsigned i=0;i<count;++i) {
        const uint64_t p=ph+56*i;if(file107<uint32_t>(elf,p)!=1)continue;
        const uint64_t va=file107<uint64_t>(elf,p+16),n=file107<uint64_t>(elf,p+32);
        if(w.va>=va&&w.n<=n&&w.va-va<=n-w.n) {offset=file107<uint64_t>(elf,p+8)+w.va-va;++hits;}
    }
    assert(hits==1&&offset<=elf.size()&&w.n<=elf.size()-offset);
    return {elf.begin()+offset,elf.begin()+offset+w.n};
}
int main(int argc,char **argv) {
    std::vector<Set107> sets={
        {"Dual Exposure",0x536fac,0x1700000,0x9400d979,0x94000000u,{}},
        {"Manual WB",0x4ad4ec,0x1700100,0xf9410fe0,0x14000000u,{}},
        {"Delay Capture",0x4ad4ec,0x1700100,0xf9410fe0,0x14000000u,{}}
    };
    for(const auto &p:dual_pins_03)sets[0].windows.push_back({p.va,p.bytes,p.data});
    for(const auto &p:manual_wb_ui_pins84)sets[1].windows.push_back({p.va,p.size,p.bytes});
    for(const auto &p:delay_ui_pins98)sets[2].windows.push_back({p.va,p.size,p.bytes});
    unsigned overlaps=0,mutations=0,originals=0,chunks=0;
    for(const auto &set:sets)for(const auto &w:set.windows) {
        assert(match107(set,w,w.stock));++originals;
        std::vector<unsigned char> actual(w.stock,w.stock+w.n);
        if(set.site<w.va||set.site+4>w.va+w.n)continue;
        ++overlaps;const size_t at=set.site-w.va;const uint32_t code=branch107(set,set.target);
        memcpy(actual.data()+at,&code,4);assert(match107(set,w,actual.data()));
        for(size_t i=0;i<w.n;++i) {
            actual[i]^=1;assert(!match107(set,w,actual.data()));actual[i]^=1;++mutations;
        }
        for(size_t i=0;i<w.n;i+=64) {
            const Window107 chunk={w.va+i,w.n-i<64?w.n-i:64,w.stock+i};
            assert(match107(set,chunk,actual.data()+i));assert(match107(set,chunk,w.stock+i));++chunks;
        }
        uint32_t wrong=code^0x80000000u;memcpy(actual.data()+at,&wrong,4);
        assert(!match107(set,w,actual.data())); // BL and B are not interchangeable.
        wrong=branch107(set,set.target+4);memcpy(actual.data()+at,&wrong,4);
        assert(!match107(set,w,actual.data())); // Valid same-kind branch, wrong target.
        memcpy(actual.data()+at,&code,4);
        assert(!iq4_delay_tool_pin_compat_107(set.site+1,actual.data()+at+1,w.stock+at+1,3,
            set.site,set.original,set.target,set.opcode));
        assert(!iq4_delay_tool_pin_compat_107(set.site,actual.data()+at,w.stock+at,3,
            set.site,set.original,set.target,set.opcode));
        assert(!iq4_delay_tool_pin_compat_107(w.va,actual.data(),w.stock,w.n,
            set.site,set.original,0,set.opcode));
        assert(!iq4_delay_tool_pin_compat_107(w.va,actual.data(),w.stock,w.n,
            set.site,set.original,set.target+1,set.opcode));
        assert(!iq4_delay_tool_pin_compat_107(w.va,actual.data(),w.stock,w.n,
            set.site,set.original,set.site+0x08000000u,set.opcode));
        std::vector<unsigned char> changed_stock(w.stock,w.stock+w.n);changed_stock[at]^=1;
        assert(!match107(set,{w.va,w.n,changed_stock.data()},changed_stock.data()));
        const uint32_t back=branch107(set,set.site-4);memcpy(actual.data()+at,&back,4);
        assert(iq4_delay_tool_pin_compat_107(w.va,actual.data(),w.stock,w.n,
            set.site,set.original,set.site-4,set.opcode));
    }
    assert(overlaps==3&&mutations==4384);
    unsigned linked_windows=0;
    if(argc!=1) {
        assert(argc==4);std::ifstream input(argv[1],std::ios::binary);assert(input);
        const std::vector<unsigned char> elf{std::istreambuf_iterator<char>(input),std::istreambuf_iterator<char>()};
        sets[0].target=strtoull(argv[2],nullptr,0);
        sets[1].target=sets[2].target=strtoull(argv[3],nullptr,0);
        for(const auto &set:sets)for(const auto &w:set.windows) {
            if(set.site<w.va||set.site+4>w.va+w.n)continue;
            auto actual=linked107(elf,w);const size_t at=set.site-w.va;
            assert(file107<uint32_t>(actual,at)==branch107(set,set.target));
            assert(match107(set,w,actual.data()));++linked_windows;
            for(size_t i=0;i<w.n;++i) {
                actual[i]^=1;assert(!match107(set,w,actual.data()));actual[i]^=1;
            }
        }
        assert(linked_windows==3);
    }
    printf("PASS tool shared pins: %u stock windows, %u hook overlaps, %u byte mutations, %u exact reader chunks, %u actual linked windows\n",
           originals,overlaps,mutations,chunks,linked_windows);
}
