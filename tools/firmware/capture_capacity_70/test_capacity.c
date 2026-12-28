#include "capacity.h"
#include <assert.h>
#include <stdio.h>
#include <limits.h>
static uint32_t estimate(struct Iq4CapacityInput70 s){uint32_t n=0;assert(iq4_capacity_estimate_70(&s,&n));return n;}
int main(void){
 struct Iq4CapacityInput70 s={1000,1,0,2,0,{0,0},{0,UINT64_C(128)*1024*1024*1024},UINT64_C(180)*1024*1024,UINT64_C(320)*1024*1024,IQ4_CAPACITY_JPEG_BYTES_70,0};
 uint32_t only=estimate(s);assert(only>1000);s.format=2;assert(estimate(s)<1000);
 s.format=0;uint32_t unchanged=17;assert(!iq4_capacity_estimate_70(&s,&unchanged)&&unchanged==17);
 s.format=1;s.native_count=0;assert(!estimate(s));s.native_count=1000;
 s.free_bytes[1]=s.raw_maximum;assert(!estimate(s));s.free_bytes[1]=s.raw_maximum+IQ4_CAPACITY_SLACK_BYTES_70+IQ4_CAPACITY_JPEG_BYTES_70-1;assert(!estimate(s));
 s.free_bytes[1]++;assert(estimate(s)==1);s.pending[1]=1;assert(!estimate(s));s.pending[1]=0;
 s.pending_composites=1;assert(!estimate(s));s.free_bytes[1]+=s.jpeg_budget;
 assert(estimate(s)==1);s.pending_composites=0;assert(estimate(s)==2);
 s.free_bytes[1]=UINT64_C(128)*1024*1024*1024;s.jpeg_budget=16u*1024u*1024u;uint32_t observed=estimate(s);assert(observed>only);
 s.de_save=1;assert(estimate(s)<observed);s.de_save=0;s.jpeg_budget=IQ4_CAPACITY_JPEG_BYTES_70;
 s.presence=1;s.free_bytes[0]=UINT64_C(64)*1024*1024*1024;uint32_t sd=estimate(s);assert(sd>0&&sd<only);
 s.presence=3;s.sd_mode=5;assert(estimate(s)==sd);s.sd_mode=0;assert(estimate(s)==only);
 s.sd_mode=1;assert(estimate(s)==only+sd);
 for(unsigned mode=2;mode!=5;++mode){s.sd_mode=mode;assert(estimate(s)<only);}
 s.sd_mode=4;s.format=2;uint32_t archive=estimate(s);s.sd_mode=2;assert(estimate(s)>archive);
 s.format=1;s.sd_mode=0;s.presence=0;assert(!iq4_capacity_estimate_70(&s,&unchanged));
 s.presence=2;s.free_bytes[1]=UINT64_MAX;s.jpeg_budget=1;s.raw_typical=1;s.raw_maximum=1;assert(estimate(s)==UINT32_MAX);
 s.pending[1]=UINT32_MAX;assert(!iq4_capacity_estimate_70(&s,&unchanged));s.pending[1]=0;s.raw_maximum=0;assert(!iq4_capacity_estimate_70(&s,&unchanged));
 puts("PASS native RAW passthrough, native zero gate, RAW staging, JPEG sample, DE budget, XQD/SD primary/overflow/mirror/archive and saturation");return 0;
}
