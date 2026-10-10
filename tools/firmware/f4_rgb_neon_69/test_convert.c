#include "convert.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
void iq4_rgb_reference_68(const uint8_t*,uint8_t*,uint32_t,uint32_t);
static uint32_t random_state=0x31415926,cases;
static uint64_t compared;
static uint32_t rng(void){uint32_t x=random_state;x^=x<<13;x^=x>>17;x^=x<<5;return random_state=x;}
static void fill(uint8_t*p,uint32_t w,uint32_t h,unsigned mode){
 for(uint32_t y=0;y<h;++y)for(uint32_t x=0;x<w;++x){
  uint8_t*r=p+((size_t)y*w+x)*3;
  for(unsigned c=0;c<3;++c){
   if(mode==0)r[c]=(uint8_t)rng();
   else if(mode==1)r[c]=0;
   else if(mode==2)r[c]=255;
   else if(mode>=3&&mode<=5)r[c]=(c==mode-3)?255:0;
   else if(mode==6)r[c]=((x^y)&1)?255:0;
   else if(mode==7)r[c]=(uint8_t)((x*13+y*17+c*73)&255);
   else if(mode==8)r[c]=(uint8_t)(x+y*7);
   else {static const uint8_t edge[]={0,1,2,3,127,128,129,252,253,254,255};r[c]=edge[rng()%11];}
  }
 }
}
static void one(uint32_t w,uint32_t h,unsigned mode,unsigned in_offset,unsigned out_offset){
 const size_t n=(size_t)w*h*3,m=n/2;
 /* Right edge is the actual allocation boundary, so sanitizer catches even
  * read-only SIMD overreads on tails. Prefix exercises every misalignment. */
 uint8_t*src=malloc(n+in_offset),*dst=malloc(m+out_offset),*ref=malloc(m),*before=malloc(n);
 assert(src&&dst&&ref&&before);memset(src,0x5a,n+in_offset);memset(dst,0xa5,m+out_offset);
 uint8_t*rgb=src+in_offset,*got=dst+out_offset;fill(rgb,w,h,mode);memcpy(before,rgb,n);
 iq4_rgb_reference_68(rgb,ref,w,h);iq4_rgb_to_i420_69(rgb,got,w,h);
 if(memcmp(ref,got,m)){
  size_t i=0;while(i<m&&ref[i]==got[i])++i;
  fprintf(stderr,"mismatch %ux%u mode%u align%u/%u byte%zu ref%u actual%u\n",w,h,mode,in_offset,out_offset,i,ref[i],got[i]);abort();
 }
 assert(!memcmp(before,rgb,n));for(unsigned i=0;i<in_offset;++i)assert(src[i]==0x5a);
 for(unsigned i=0;i<out_offset;++i)assert(dst[i]==0xa5);
 if(mode==1)for(size_t i=0;i<m;++i)assert(got[i]==(i<(size_t)w*h?16:128));
 if(mode==2)for(size_t i=0;i<m;++i)assert(got[i]==(i<(size_t)w*h?235:128));
 if(mode==8)for(size_t i=(size_t)w*h;i<m;++i)assert(got[i]==128);
 ++cases;compared+=m;free(src);free(dst);free(ref);free(before);
}
static uint64_t now(void){struct timespec t;assert(!clock_gettime(CLOCK_MONOTONIC,&t));return (uint64_t)t.tv_sec*1000000000u+(uint64_t)t.tv_nsec;}
static void bounded_host_timing(void){
 const uint32_t w=1920,h=1080;size_t n=(size_t)w*h*3,m=n/2;uint8_t*rgb=malloc(n),*a=malloc(m),*b=malloc(m);assert(rgb&&a&&b);fill(rgb,w,h,0);
 iq4_rgb_reference_68(rgb,a,w,h);iq4_rgb_to_i420_69(rgb,b,w,h);assert(!memcmp(a,b,m));
 uint64_t original=0,neon=0;
 for(unsigned i=0;i<5;++i){uint64_t t=now();iq4_rgb_reference_68(rgb,a,w,h);original+=now()-t;t=now();iq4_rgb_to_i420_69(rgb,b,w,h);neon+=now()-t;assert(!memcmp(a,b,m));}
 printf("HOST_ONLY_TIMING_5_FRAMES original_ns=%llu neon_ns=%llu\n",(unsigned long long)original,(unsigned long long)neon);free(rgb);free(a);free(b);
}
int main(int argc,char**argv){
 (void)argv;
 for(uint32_t w=2;w<=126;w+=2)for(uint32_t h=2;h<=32;h+=2)one(w,h,(w/2+h/2)%10,(w+h)%32,(w*3+h)%32);
 const uint32_t widths[]={14,16,18,30,32,34,62,64,66,638,640,642,1022,1024,1026,1918,1920};
 for(unsigned i=0;i<sizeof widths/sizeof widths[0];++i)for(unsigned mode=0;mode<10;++mode)one(widths[i],2+(mode%3)*2,mode,mode,31-mode);
 for(unsigned i=0;i<256;++i){uint32_t w=2+2*(rng()%256),h=2+2*(rng()%64);one(w,h,i%10,rng()%32,rng()%32);}
 for(unsigned mode=0;mode<10;++mode)one(1920,1080,mode,mode*3,31-mode*3);
 one(640,480,0,1,7);one(1024,768,9,3,1);one(1918,1078,0,31,31);
 printf("PASS cases=%u bytes=%llu bitexact RGB/Y/U/V; immutable input and tight tails\n",cases,(unsigned long long)compared);
 if(argc>1)bounded_host_timing();return 0;
}
