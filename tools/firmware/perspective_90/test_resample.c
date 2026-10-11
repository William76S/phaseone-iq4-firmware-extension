#include "resample.h"
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
static unsigned checks,stop;
static int guard(void){return ++checks!=stop;}
int main(void){
 const unsigned w=640,h=480;const size_t n=(size_t)w*h*3;
 uint8_t *src=malloc(n),*copy=malloc(n),*storage=malloc(n+64),*dst=storage+32;
 assert(src&&copy&&storage);memset(storage,0xcc,n+64);
 for(int pitch=-30;pitch<=30;pitch+=10){
  Pc90Plan p;assert(pc90_plan(0,(float)pitch,50,53.4f,40,&p));
  /* Synthetic tilted plane: brightness encodes the horizontal coordinate
   * on the level plane. After pitch correction each column is constant.
   * Generate with the forward pinhole transform, independently of pc91_row. */
  float sp,cp;pc90_sincos((float)pitch,&sp,&cp);
  for(unsigned y=0;y<h;++y)for(unsigned x=0;x<w;++x){
   float rx=(2*(x+.5f)/w-1)*.534f,ry=(2*(y+.5f)/h-1)*.4f;
   float value=128+60*(rx/(sp*ry+cp))/.534f;
   for(unsigned c=0;c<3;++c)src[((size_t)y*w+x)*3+c]=(uint8_t)(value+.5f);
  }
  memcpy(copy,src,n);checks=0;stop=0;assert(pc91_resample(src,dst,w,h,&p,guard));
  assert(!memcmp(copy,src,n));
  for(unsigned x=80;x<w-80;x+=40){
   unsigned lo=255,hi=0;
   for(unsigned y=0;y<h;++y){unsigned value=dst[((size_t)y*w+x)*3];if(value<lo)lo=value;if(value>hi)hi=value;}
   assert(hi-lo<=2);
  }
  for(unsigned i=0;i<32;++i)assert(storage[i]==0xcc&&storage[n+32+i]==0xcc);
  checks=0;stop=3;assert(!pc91_resample(src,dst,w,h,&p,guard)&&checks==3);
 }
 Pc90Plan p;assert(pc90_plan(0,12,105,53.4f,40,&p));checks=0;stop=0;
 assert(!pc91_resample(src,src,w,h,&p,guard));
 assert(!pc91_resample(src,dst,6000,h,&p,guard));
 assert(!pc90_plan(0,36,105,53.4f,40,&p));
 /* Full production dimensions, bounded allocation and constant-image test. */
 free(src);free(copy);free(storage);
 const unsigned fw=5660,fh=4245;size_t full=(size_t)fw*fh*3;
 src=malloc(full);dst=malloc(full);assert(src&&dst);memset(src,137,full);
 assert(pc90_plan(0,-12,105,53.4f,40,&p));assert(pc91_resample(src,dst,fw,fh,&p,guard));
 assert(!memcmp(src,dst,full));free(src);free(dst);
 puts("PASS pitch-only plane straightening, positive and negative pitch, immutable input, output bounds, cancellation, 24MP buffer");
 return 0;
}
