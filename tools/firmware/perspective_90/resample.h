#ifndef IQ4_PC_RESAMPLE91_H
#define IQ4_PC_RESAMPLE91_H
#include <stdint.h>
#include <stddef.h>
#include "geometry.h"
#include "../jpeg_crop_112/crop.h"
#if defined(__aarch64__) && defined(__ARM_NEON) && !defined(IQ4_PC_SCALAR_ONLY157)
#include <arm_neon.h>
static inline uint16x8_t pc91_horizontal_neon157(uint8x16_t row,uint8x8_t ix,uint8x8_t jx,uint8x8_t wx){
    uint8x8_t a=vqtbl1_u8(row,ix),b=vqtbl1_u8(row,jx);
    /* a + (255-wx)*a + wx*b is the full 256-weight sum. Preserve
     * all 16 bits until after vertical interpolation. */
    return vmlal_u8(vmlal_u8(vmovl_u8(a),a,vmvn_u8(wx)),b,wx);
}
static inline uint8x8_t pc91_vertical_neon157(uint16x8_t t,uint16x8_t b,unsigned wy){
    uint32x4_t lo=vmull_n_u16(vget_low_u16(t),256-wy);
    uint32x4_t hi=vmull_high_n_u16(t,256-wy);
    lo=vmlal_n_u16(lo,vget_low_u16(b),wy);
    hi=vmlal_high_n_u16(hi,b,wy);
    return vmovn_u16(vrshrn_high_n_u32(vrshrn_n_u32(lo,16),hi,16));
}
#endif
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
static inline int pc91_resample_crop157(const uint8_t *src,uint8_t *dst,unsigned w,unsigned h,
                        const Pc90Plan *p,int(*guard)(void),struct Iq4JpegCrop112 cut){
 if(!src||!dst||src==dst||!p||!guard||w<2||h<2||w>5660||h>5660||
    (uint64_t)w*h>24026700u||!cut.width||!cut.height||cut.width>w||cut.height>h||
    cut.x>w-cut.width||cut.y>h-cut.height||cut.bytes!=(size_t)cut.width*cut.height*3)return 0;
 const size_t stride=(size_t)w*3;
 uintptr_t a0,a1,b0,b1;
 if(!iq4_jpeg_crop_range_112(src,stride*h,&a0,&a1)||
    !iq4_jpeg_crop_range_112(dst,cut.bytes,&b0,&b1)||(a0<b1&&b0<a1))return 0;
 for(unsigned y=0;y<h;++y){
  if(!(y&15)&&!guard())return 0;
  int64_t sx,dx,sy;if(!pc91_row(p,w,h,y,&sx,&dx,&sy))return 0;
  /* Keep full-frame projection, rounding and checks even on discarded
   * rows. Only skip interpolation outside the frozen JPEG crop. */
  const int64_t last=sx+dx*(w-1);
  if(cut.width!=w||cut.height!=h){
   if(sx<0||dx<0||last>((int64_t)(w-1)<<16))return 0;
   if(y<cut.y||y-cut.y>=cut.height)continue;
   sx+=dx*cut.x;
  }
  uint8_t *out=dst+(size_t)(y-cut.y)*cut.width*3;
  unsigned iy=(unsigned)(sy>>16),wy=(unsigned)(sy>>8)&255;
  unsigned iy1=iy+1<h?iy+1:iy;
  unsigned x=0;
#if defined(__aarch64__) && defined(__ARM_NEON) && !defined(IQ4_PC_SCALAR_ONLY157)
  /* Use the scalar loop if the final Q16 point is invalid to retain its
   * original failure and partial-write behavior. No new rejection path. */
  if(sx>=0 && dx>=0 && dx<=65536 && last<=((int64_t)(w-1)<<16)){
    const uint8_t *up=src+iy*stride,*down=src+iy1*stride;
    const uint32x4_t offs=vmulq_n_u32((uint32x4_t){0,1,2,3},(uint32_t)dx);
    /* A step of at most one source pixel keeps both neighbours in the
     * loaded window. Leave the final columns to the scalar edge path. */
    for(;x+8<=cut.width && (sx>>16)+16<=w;x+=8,sx+=8*dx){
        const unsigned i=sx>>16;
        uint32x4_t lo=vaddq_u32(vdupq_n_u32(sx&65535),offs);
        uint32x4_t hi=vaddq_u32(lo,vdupq_n_u32(4*dx));
        uint16x8_t fx=vshrn_high_n_u32(vshrn_n_u32(lo,8),hi,8);
        uint8x8_t ix=vshrn_n_u16(fx,8),jx=vadd_u8(ix,vdup_n_u8(1)),wx=vmovn_u16(fx);
        uint8x16x3_t a=vld3q_u8(up+i*3),b=vld3q_u8(down+i*3);
        uint8x8x3_t pixel;
        for(unsigned k=0;k<3;++k){
            pixel.val[k]=pc91_vertical_neon157(pc91_horizontal_neon157(a.val[k],ix,jx,wx),pc91_horizontal_neon157(b.val[k],ix,jx,wx),wy);
        }
        vst3_u8(out+x*3,pixel);
    }
  }
#endif
  for(;x<cut.width;++x,sx+=dx){
   if(sx<0||sx>((int64_t)(w-1)<<16))return 0;
   unsigned ix=(unsigned)(sx>>16),wx=(unsigned)(sx>>8)&255,ix1=ix+1<w?ix+1:ix;
   const uint8_t *a=src+iy*stride+ix*3,*b=src+iy*stride+ix1*3;
   const uint8_t *c=src+iy1*stride+ix*3,*d=src+iy1*stride+ix1*3;
   for(unsigned k=0;k<3;++k){
    unsigned top=a[k]*(256-wx)+b[k]*wx,bot=c[k]*(256-wx)+d[k]*wx;
    out[x*3+k]=(uint8_t)((top*(256-wy)+bot*wy+32768)>>16);
   }
  }
 }
 return guard();
}
static inline int pc91_resample(const uint8_t *src,uint8_t *dst,unsigned w,unsigned h,
                        const Pc90Plan *p,int(*guard)(void)){
 const struct Iq4JpegCrop112 full={0,0,w,h,(size_t)w*h*3};
 return pc91_resample_crop157(src,dst,w,h,p,guard,full);
}
#endif
