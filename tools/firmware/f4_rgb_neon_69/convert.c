#include "convert.h"
#include <stddef.h>
#include <arm_neon.h>

/* Same scalar operations as67/68; positive Y sums fit unsigned32 and signed
 * UV sums fit signed32. Right shift is performed before adding16/128. */
static inline uint8_t clip(int x){return (uint8_t)(x<0?0:x>255?255:x);}
static inline uint8_t y_scalar(const uint8_t*p){
 return clip(16+((11966*p[0]+40254*p[1]+4064*p[2]+32768)>>16));
}
static inline uint8x8_t y8(uint8x8_t rb,uint8x8_t gb,uint8x8_t bb){
 uint16x8_t r=vmovl_u8(rb),g=vmovl_u8(gb),b=vmovl_u8(bb);
 uint32x4_t lo=vmull_n_u16(vget_low_u16(r),11966);
 uint32x4_t hi=vmull_n_u16(vget_high_u16(r),11966);
 lo=vmlal_n_u16(lo,vget_low_u16(g),40254);hi=vmlal_n_u16(hi,vget_high_u16(g),40254);
 lo=vmlal_n_u16(lo,vget_low_u16(b),4064);hi=vmlal_n_u16(hi,vget_high_u16(b),4064);
 /* Rounded high half of x + (16 << 16), exactly the Q16 rule. */
 uint32x4_t bias=vdupq_n_u32(16<<16);
 uint16x8_t y=vcombine_u16(vraddhn_u32(lo,bias),vraddhn_u32(hi,bias));
 return vqmovn_u16(y);
}
static inline uint8x16_t y16(uint8x16x3_t a){
 return vcombine_u8(y8(vget_low_u8(a.val[0]),vget_low_u8(a.val[1]),vget_low_u8(a.val[2])),
                    y8(vget_high_u8(a.val[0]),vget_high_u8(a.val[1]),vget_high_u8(a.val[2])));
}
static inline int16x8_t mean2x2(uint8x16_t a,uint8x16_t b){
 uint16x8_t pairs=vaddq_u16(vpaddlq_u8(a),vpaddlq_u8(b));
 return vreinterpretq_s16_u16(vrshrq_n_u16(pairs,2));
}
static inline uint8x8_t uv8(int16x8_t rg,int16x8_t bg,int16_t cr,int16_t cb){
 int32x4_t lo=vmull_n_s16(vget_low_s16(rg),cr),hi=vmull_n_s16(vget_high_s16(rg),cr);
 lo=vmlal_n_s16(lo,vget_low_s16(bg),cb);hi=vmlal_n_s16(hi,vget_high_s16(bg),cb);
 /* Rounded high half of x + (128 << 16), exactly the Q16 rule. */
 int32x4_t bias=vdupq_n_s32(128<<16);
 int16x8_t value=vcombine_s16(vraddhn_s32(lo,bias),vraddhn_s32(hi,bias));
 return vqmovun_s16(value);
}
void iq4_rgb_to_i420_69(const uint8_t *restrict rgb,uint8_t *restrict yuv,uint32_t w,uint32_t h){
 const size_t pixels=(size_t)w*h;
 uint8_t *u=yuv+pixels,*v=u+pixels/4;
 for(uint32_t y=0;y<h;y+=2){
  const uint8_t *a=rgb+(size_t)y*w*3,*b=a+(size_t)w*3;
  uint8_t *ya=yuv+(size_t)y*w,*yb=ya+w;
  uint8_t *ur=u+(size_t)(y/2)*(w/2),*vr=v+(size_t)(y/2)*(w/2);
  uint32_t x=0;
  for(;x+16<=w;x+=16){
   /* Load each RGB byte once; retain these channels for Y and UV together. */
   uint8x16x3_t top=vld3q_u8(a+(size_t)x*3),bottom=vld3q_u8(b+(size_t)x*3);
   vst1q_u8(ya+x,y16(top));vst1q_u8(yb+x,y16(bottom));
   int16x8_t r=mean2x2(top.val[0],bottom.val[0]);
   int16x8_t g=mean2x2(top.val[1],bottom.val[1]);
   int16x8_t blue=mean2x2(top.val[2],bottom.val[2]);
   /* Both UV row sums are zero. Subtract G after the exact 2x2 mean. */
   int16x8_t rg=vsubq_s16(r,g),bg=vsubq_s16(blue,g);
   vst1_u8(ur+x/2,uv8(rg,bg,-6596,28785));
   vst1_u8(vr+x/2,uv8(rg,bg,28785,-2640));
  }
  /* At most 7 pairs. Avoid compiling a second, unused SIMD loop. */
#if defined(__clang__)
#pragma clang loop vectorize(disable) interleave(disable)
#endif
  for(;x<w;x+=2){
   const uint8_t *p=a+(size_t)x*3,*q=b+(size_t)x*3;
   ya[x]=y_scalar(p);ya[x+1]=y_scalar(p+3);yb[x]=y_scalar(q);yb[x+1]=y_scalar(q+3);
   int r=(p[0]+p[3]+q[0]+q[3]+2)/4;
   int g=(p[1]+p[4]+q[1]+q[4]+2)/4;
   int blue=(p[2]+p[5]+q[2]+q[5]+2)/4;
   ur[x/2]=clip(128+((-6596*r-22189*g+28785*blue+32768)>>16));
   vr[x/2]=clip(128+((28785*r-26145*g-2640*blue+32768)>>16));
  }
 }
}
