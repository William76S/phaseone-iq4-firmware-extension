#include "resample.h"
/* Build the scalar path in the same binary for exact output, cancellation
 * and partial-write comparisons across vector widths and right edges. */
#undef IQ4_PC_RESAMPLE91_H
#define IQ4_PC_SCALAR_ONLY157 1
#define pc91_row reference_row157
#define pc91_resample reference_resample157
#define pc91_resample_crop157 reference_crop157
#include "resample.h"
#undef pc91_row
#undef pc91_resample
#undef pc91_resample_crop157
#undef IQ4_PC_SCALAR_ONLY157
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
static unsigned checks,stop;
static int guard(void){return ++checks!=stop;}
static void compare_edges157(void){
 /* Native orientation at each tie and both adjacent float values. */
 const struct {float edge;int lower,tie,higher;} axes[]={
  {-135,180,180,270},{-45,270,0,0},{45,0,0,90},{135,90,90,180}
 };
 for(unsigned i=0;i<4;i++)for(int d=-8;d<=8;d++){
  uint32_t bits;float roll;int32_t angle=-1;
  memcpy(&bits,&axes[i].edge,4);bits+=axes[i].edge<0?-d:d;
  memcpy(&roll,&bits,4);
  assert(pc90_pose_rotation_101(roll,&angle));
  assert(angle==(d<0?axes[i].lower:d>0?axes[i].higher:axes[i].tie));
 }
 uint8_t input[81*55*3+2],actual[sizeof input],expected[sizeof input];
 uint32_t rng=5471;
 for(size_t i=0;i<sizeof input;++i){rng=1664525u*rng+1013904223u;input[i]=(uint8_t)(rng>>24);}
 for(unsigned w=2;w<=81;++w)for(unsigned angle=0;angle<360;angle+=90){
  const unsigned h=2+w*37%54;
  for(int pitch=-30;pitch<=30;pitch+=10){
   Pc90Plan p;assert(pc90_plan_oriented(angle,(float)pitch,50,53.4f,40,&p));
   for(stop=0;stop<=2;stop+=2){
    memset(expected,0x9b,sizeof expected);memset(actual,0x9b,sizeof actual);
    checks=0;int rc=reference_resample157(input+1,expected+1,w,h,&p,guard);
    const unsigned called=checks;checks=0;
    assert(pc91_resample(input+1,actual+1,w,h,&p,guard)==rc);
    assert(checks==called&&!memcmp(actual,expected,sizeof actual));
    for(unsigned mode=1;mode<=8;++mode){
     struct Iq4JpegCrop112 cut;
     assert(iq4_jpeg_crop_plan_112(w,h,mode,&cut));
     memset(actual,0x9b,sizeof actual);checks=0;
     assert(pc91_resample_crop157(input+1,actual+1,w,h,&p,guard,cut)==rc);
     assert(checks==called&&actual[0]==0x9b&&actual[1+cut.bytes]==0x9b);
     if(rc)for(unsigned y=0;y<cut.height;++y)
      assert(!memcmp(actual+1+3*y*cut.width,expected+1+3*((cut.y+y)*w+cut.x),3*cut.width));
    }
   }
  }
 }
}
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
 compare_edges157();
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
 struct Iq4JpegCrop112 cut;
 assert(iq4_jpeg_crop_plan_112(nw,nh,4,&cut));
 assert(!pc91_resample_crop157(src,src+1,nw,nh,&p,guard,cut));
 assert(!pc91_resample_crop157(src,(uint8_t*)(UINTPTR_MAX-3),nw,nh,&p,guard,cut));
 cut.bytes--;
 assert(!pc91_resample_crop157(src,dst,nw,nh,&p,guard,cut));
 cut.bytes++;cut.x=nw-cut.width+1;
 assert(!pc91_resample_crop157(src,dst,nw,nh,&p,guard,cut));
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
