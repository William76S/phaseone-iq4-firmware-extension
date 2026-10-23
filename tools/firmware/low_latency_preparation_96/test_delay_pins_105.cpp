#include "delay_pin_compat_105.h"
#include "pins.h"
#include <cassert>
#include <cstdio>
#include <vector>
int main(){
 const uintptr_t sites[]={0x8f7de4,0x8f7e10,0x8f7dfc,0x8f7d88},targets[]={0x1700000,0x1700100,0x1700200,0x1700300};
 unsigned overlap=0,mutations=0;
 for(const auto&p:standby_pins96){
  std::vector<unsigned char> linked(p.bytes,p.bytes+p.size);bool changed=false;
  for(unsigned k=0;k<4;++k)if(sites[k]>=p.va&&sites[k]+4<=p.va+p.size){
   const uint32_t op=(k==2?0x14000000u:0x94000000u)|((uint32_t)((targets[k]-sites[k])/4)&0x3ffffffu);
   memcpy(linked.data()+sites[k]-p.va,&op,4);changed=true;
  }
  assert(iq4_standby_delay_pin_105(p.va,linked.data(),p.bytes,p.size,targets[0],targets[1],targets[2],targets[3]));
  if(changed){
   ++overlap;
   assert(!iq4_standby_delay_pin_105(p.va,p.bytes,p.bytes,p.size,targets[0],targets[1],targets[2],targets[3]));
   for(size_t i=0;i<p.size;++i){
    linked[i]^=1;
    assert(!iq4_standby_delay_pin_105(p.va,linked.data(),p.bytes,p.size,targets[0],targets[1],targets[2],targets[3]));
    linked[i]^=1;++mutations;
   }
   // Match the exact64-byte chunks used by the production memory reader.
   for(size_t i=0;i<p.size;i+=64){const size_t n=p.size-i<64?p.size-i:64;
    assert(iq4_standby_delay_pin_105(p.va+i,linked.data()+i,p.bytes+i,n,targets[0],targets[1],targets[2],targets[3]));
   }
  }
 }
 assert(overlap&&mutations);
 printf("PASS standby shared Delay windows: %u overlaps, %u foreign-byte mutations rejected\n",overlap,mutations);
}
