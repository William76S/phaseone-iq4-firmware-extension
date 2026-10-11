#ifndef IQ4_JPEG8K80_GEOMETRY_H
#define IQ4_JPEG8K80_GEOMETRY_H
#include <stdint.h>
#include <string.h>
/* Four even-aligned segments per axis limit native intermediate workspace.
 * Boundaries partition the complete RAW; sampling remains global, so changing
 * tile count does not change the output scale or introduce seam rounding. */
static inline int iq4_jpeg8k_segment_80(uint32_t dimension,uint32_t index,
                                      uint32_t *start,uint32_t *length) {
    if(!start||!length||dimension<8||(dimension&1)||index>=4)return 0;
    const uint32_t a=(uint32_t)(((uint64_t)dimension*index/4)&~UINT64_C(1));
    const uint32_t b=(uint32_t)(((uint64_t)dimension*(index+1)/4)&~UINT64_C(1));
    if(b<=a)return 0;
    *start=a;*length=b-a;return 1;
}
/* Native 9227b0 constructs a 16-bit decoded view using the initialized
 * RenderEngine reader. A RAW package pointer is a different object type.
 * 922170 uses max(full, crop+active) and a 32-byte row alignment. Validate
 * in 64 bits before the original constructor can perform uint32 arithmetic. */
static inline int iq4_jpeg8k_decoded_bytes_80(uint32_t fullw,uint32_t fullh,
    uint32_t cropx,uint32_t cropy,uint32_t activew,uint32_t activeh,
    uint64_t *bytes) {
    if(!bytes||!fullw||!fullh||!activew||!activeh||fullw<activew||fullh<activeh)return 0;
    const uint64_t xend=(uint64_t)cropx+activew,yend=(uint64_t)cropy+activeh;
    const uint64_t w=fullw>xend?fullw:xend,h=fullh>yend?fullh:yend;
    if(w>UINT32_MAX||h>UINT32_MAX)return 0;
    const uint64_t stride=(w*2+31)&~UINT64_C(31);
    if(stride>UINT32_MAX||h>UINT32_MAX/stride)return 0;
    *bytes=stride*h;return 1;
}
/* Global-coordinate sampling avoids giving each tile a different rounding
 * phase. Native scale=1 produces these samples directly from RAW. */
static inline uint32_t iq4_jpeg8k_sample_80(uint32_t p,uint32_t raw_long,
                                         uint32_t output_long,uint32_t limit) {
    const uint64_t n=(uint64_t)p*raw_long+output_long/2;
    const uint32_t q=(uint32_t)(n/output_long);
    return q<limit?q:limit-1;
}
static inline int iq4_jpeg8k_shape_80(uint32_t w,uint32_t h,uint32_t edge,
                                    uint32_t *ow,uint32_t *oh) {
    if(!w||!h||!edge||!ow||!oh||w>16384||h>16384)return 0;
    const uint32_t large=w>h?w:h;
    if(large<=edge)return 0; /* Never upscale a smaller source. */
    *ow=(uint32_t)(((uint64_t)w*edge+large-1)/large);
    *oh=(uint32_t)(((uint64_t)h*edge+large-1)/large);
    return *ow&&*oh&&(*ow==edge||*oh==edge);
}
/* Match native single-precision scale and ceil output, not a power-of-two
 * preview enlargement. Small-scale graph is admitted only at <=0.5.
 * If multiplication rounds above the requested long edge, step the positive
 * scale down by one representable float before deriving both dimensions. */
static inline int iq4_jpeg24_shape_81(uint32_t w,uint32_t h,uint32_t edge,
                                    uint32_t *ow,uint32_t *oh,float *scale) {
    if(!w||!h||!edge||!ow||!oh||!scale||w>16384||h>16384)return 0;
    const uint32_t large=w>h?w:h;
    if((uint64_t)edge*2>large)return 0;
    float s=(float)edge/(float)large;
    if(!(s>0.0f&&s<=0.5f))return 0;
    uint32_t bits;memcpy(&bits,&s,sizeof bits);
    for(unsigned i=0;i<3&&(float)large*s>(float)edge;++i){--bits;memcpy(&s,&bits,sizeof s);}
    const float fw=(float)w*s,fh=(float)h*s;
    uint32_t x=(uint32_t)fw,y=(uint32_t)fh;
    if(fw>(float)x)++x;if(fh>(float)y)++y;
    if(!x||!y||(x>y?x:y)!=edge)return 0;
    *ow=x;*oh=y;*scale=s;return 1;
}
#endif
