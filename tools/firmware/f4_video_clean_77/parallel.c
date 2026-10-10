#define _GNU_SOURCE
#include "parallel.h"
#include <stddef.h>
#include <string.h>
#ifndef IQ4_PARALLEL_HOST69
#include <sched.h>
_Static_assert(sizeof(cpu_set_t)==128,"locked Linux ABI CPU mask");
#else
extern int iq4_parallel_test_affinity_69(void*,size_t);
#endif
uint32_t iq4_h264_eligible_cpus_69(void){
#ifdef IQ4_PARALLEL_HOST69
 unsigned char bits[128]={0};if(iq4_parallel_test_affinity_69(bits,sizeof bits))return 0;
 const unsigned char*p=bits;
#else
 cpu_set_t mask;memset(&mask,0,sizeof mask);if(sched_getaffinity(0,sizeof mask,&mask))return 0;
 const unsigned char*p=(const unsigned char*)&mask;
#endif
 uint32_t n=0;for(unsigned i=0;i<128;++i){unsigned b=p[i];for(unsigned j=0;j<8;++j)n+=(b>>j)&1u;}
 return n;
}
uint32_t iq4_h264_choose_threads_69(uint32_t n){return !n?2:n>4?4:n;}
