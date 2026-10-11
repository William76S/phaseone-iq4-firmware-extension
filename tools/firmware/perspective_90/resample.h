#ifndef IQ4_PC_RESAMPLE91_H
#define IQ4_PC_RESAMPLE91_H
#include <stdint.h>
#include <stddef.h>
#include "geometry.h"
/* Output-to-input mapping. Only Rx(pitch) is used; no roll or horizon leveling.
 * Pixel centres and edge coordinates stay consistent with the LV guide.
 * Preserve output dimensions, with an inscribed same-aspect crop. */
static int pc91_row(const Pc90Plan *p,unsigned w,unsigned h,unsigned y,
                   int64_t *x0,int64_t *dx,int64_t *sy){
 float qy=p->centre_y+(2*((float)y+0.5f)/h-1)*p->half_y;
 float z=-p->sin_pitch*qy+p->cos_pitch;
 if(!(z>0.15f))return 0;
 float step=p->half_y*p->aspect/(z*p->ax);
 float x=(0.5f+(((0.5f/w)-0.5f)*step))*w-0.5f;
 float py=(0.5f+(p->cos_pitch*qy+p->sin_pitch)/(z*2*p->ay))*h-0.5f;
 if(!pc90_finite(x)||!pc90_finite(py)||!pc90_finite(step)||step<=0||
    x<0||py<0||py>h-1||x+step*(w-1)>w-1)return 0;
 *x0=(int64_t)(x*65536.0f);*dx=(int64_t)(step*65536.0f+0.5f);*sy=(int64_t)(py*65536.0f);
 return 1;
}
/* src is immutable; dst must be a distinct, tightly packed RGB24 buffer.
 * One floating-point projection per row, integer bilinear work per pixel.
 * Cancellation never publishes the partly written buffer. */
static int pc91_resample(const uint8_t *src,uint8_t *dst,unsigned w,unsigned h,
                        const Pc90Plan *p,int(*guard)(void)){
 if(!src||!dst||src==dst||!p||!guard||w<2||h<2||w>5660||h>5660||
    (uint64_t)w*h>24026700u)return 0;
 const size_t stride=(size_t)w*3;
 for(unsigned y=0;y<h;++y){
  if(!(y&15)&&!guard())return 0;
  int64_t sx,dx,sy;if(!pc91_row(p,w,h,y,&sx,&dx,&sy))return 0;
  unsigned iy=(unsigned)(sy>>16),wy=(unsigned)(sy>>8)&255;
  unsigned iy1=iy+1<h?iy+1:iy;
  for(unsigned x=0;x<w;++x,sx+=dx){
   if(sx<0||sx>((int64_t)(w-1)<<16))return 0;
   unsigned ix=(unsigned)(sx>>16),wx=(unsigned)(sx>>8)&255,ix1=ix+1<w?ix+1:ix;
   const uint8_t *a=src+iy*stride+ix*3,*b=src+iy*stride+ix1*3;
   const uint8_t *c=src+iy1*stride+ix*3,*d=src+iy1*stride+ix1*3;
   for(unsigned k=0;k<3;++k){
    unsigned top=a[k]*(256-wx)+b[k]*wx,bot=c[k]*(256-wx)+d[k]*wx;
    dst[y*stride+x*3+k]=(uint8_t)((top*(256-wy)+bot*wy+32768)>>16);
   }
  }
 }
 return guard();
}
#endif
