#include "resample.h"
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
static unsigned checks,stop;
static int guard(void){return ++checks!=stop;}
/* Build a camera-coordinate exposure, then rotate its RGB with the native
 * consumer's integer mappings. The scene is an independently projected
 * level plane. Portrait pitch stays the SAME world elevation as landscape. */
static void tilted_source(uint8_t *src,unsigned nw,unsigned nh,unsigned rotation,float pitch){
 const unsigned w=rotation==90||rotation==270?nh:nw;
 const float ax=(rotation==90||rotation==270?.4f:.534f);
 const float ay=(rotation==90||rotation==270?.534f:.4f);
 float sp,cp;pc90_sincos(pitch,&sp,&cp);
 for(unsigned y=0;y<nh;++y)for(unsigned x=0;x<nw;++x){
  unsigned dx=x,dy=y;
  if(rotation==90){dx=nh-1-y;dy=x;}
  else if(rotation==180){dx=nw-1-x;dy=nh-1-y;}
  else if(rotation==270){dx=y;dy=nw-1-x;}
  const unsigned h=rotation==90||rotation==270?nw:nh;
  float rx=(2*(dx+.5f)/w-1)*ax,ry=(2*(dy+.5f)/h-1)*ay;
  float world_x=rx/(sp*ry+cp);
  unsigned char value=(uint8_t)(128+60*world_x/ax+.5f);
  for(unsigned c=0;c<3;++c)src[((size_t)dy*w+dx)*3+c]=value;
 }
}
static void guide_contract(unsigned rotation,const Pc90Plan *plan){
 for(unsigned i=0;i<4;++i){
  Pc90Point q=plan->point[i],raw;assert(pc90_sensor_point(rotation,q,&raw));
  float x=raw.x,y=raw.y;
  if(rotation==90){x=1-raw.y;y=raw.x;}
  else if(rotation==180){x=1-raw.x;y=1-raw.y;}
  else if(rotation==270){x=raw.y;y=1-raw.x;}
  assert(pc90_abs(x-q.x)<1e-6f&&pc90_abs(y-q.y)<1e-6f);
  /* The LCD has a landscape 640x480 image inset in its 800x480 surface.
   * Guide quarter turns must stay in that raw viewport, never the margins. */
  float lcd_x=80+raw.x*640,lcd_y=raw.y*480;
  assert(lcd_x>=80&&lcd_x<=720&&lcd_y>=0&&lcd_y<=480);
 }
}
int main(void){
 const unsigned nw=640,nh=480;const size_t n=(size_t)nw*nh*3;
 uint8_t *src=malloc(n),*copy=malloc(n),*storage=malloc(n+64),*dst=storage+32;
 assert(src&&copy&&storage);memset(storage,0xcc,n+64);
 const unsigned rotations[]={0,90,180,270};
 for(unsigned r=0;r<4;++r)for(int pitch=-30;pitch<=30;pitch+=10){
  const unsigned rotation=rotations[r],w=r&1?nh:nw,h=r&1?nw:nh;
  Pc90Plan p;assert(pc90_plan_oriented(rotation,(float)pitch,50,53.4f,40,&p));
  tilted_source(src,nw,nh,rotation,(float)pitch);guide_contract(rotation,&p);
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
 assert(!pc91_resample(src,src,nw,nh,&p,guard));
 assert(!pc91_resample(src,dst,6000,nh,&p,guard));
 assert(!pc90_plan(0,36,105,53.4f,40,&p));
 assert(!pc90_plan_oriented(45,12,105,53.4f,40,&p));
 assert(!pc90_plan_oriented(360,12,105,53.4f,40,&p));
 assert(!pc90_plan_oriented(90,35,20,53.4f,40,&p)); // Near-horizon inverse is unsafe.
 Pc90Point raw;assert(!pc90_sensor_point(45,(Pc90Point){.5f,.5f},&raw));
 assert(!pc90_sensor_point(90,(Pc90Point){1.01f,.5f},&raw));
 assert(pc90_sensor_point(-90,(Pc90Point){.2f,.7f},&raw));
 assert(pc90_abs(raw.x-.3f)<1e-6f&&pc90_abs(raw.y-.2f)<1e-6f);
 /* Full production dimensions, bounded allocation and constant-image test. */
 free(src);free(copy);free(storage);
 const unsigned fw=5660,fh=4245;size_t full=(size_t)fw*fh*3;
 src=malloc(full);dst=malloc(full);assert(src&&dst);memset(src,137,full);
 for(unsigned r=0;r<4;++r){
  unsigned w=r&1?fh:fw,h=r&1?fw:fh;
  checks=0;stop=0;assert(pc90_plan_oriented(rotations[r],-12,105,53.4f,40,&p));
  assert(pc91_resample(src,dst,w,h,&p,guard));assert(!memcmp(src,dst,full));
 }free(src);free(dst);
 puts("PASS landscape/portrait/inverted pitch-only plane straightening, same world pitch sign, immutable input, guide viewport, output bounds, cancellation, landscape and portrait 24MP buffers");
 return 0;
}
