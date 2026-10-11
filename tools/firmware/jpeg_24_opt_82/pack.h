#ifndef IQ4_JPEG24_OPT82_PACK_H
#define IQ4_JPEG24_OPT82_PACK_H
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#if defined(__aarch64__) && !defined(IQ4_JPEG24_PACK_HOST82)
#include <arm_neon.h>
#endif

/* Native 7b982c consumes bytes 1,2,3 of each four-byte source pixel.
 * These routines accept an already checked view-region pointer, not an
 * allocation base. src_bytes is the accessible byte extent AFTER that
 * pointer. Destinations are packed, independently owned and nonoverlapping.
 * All validation precedes writes; no allocation or native state is touched.
 */
static inline int iq4_jpeg24_pack_bounds_82(const void *src,uint64_t src_bytes,
    uint32_t src_stride,void *dst,uint64_t dst_bytes,uint32_t width,
    uint32_t height,uint32_t input_components,uint32_t output_components){
    if(!src||!dst||!width||!height||!input_components||!output_components)return 0;
    const uint64_t row=(uint64_t)width*input_components;
    const uint64_t pixels=(uint64_t)width*height;
    if(row>src_stride||pixels>UINT64_MAX/output_components)return 0;
    const uint64_t input=(uint64_t)(height-1)*src_stride+row;
    const uint64_t output=pixels*output_components;
    const uintptr_t s=(uintptr_t)src,d=(uintptr_t)dst;
    if(input>src_bytes||output>dst_bytes||
       input>SIZE_MAX||output>SIZE_MAX||
       input>UINTPTR_MAX-s||output>UINTPTR_MAX-d)return 0;
    if(s<d+(uintptr_t)output&&d<s+(uintptr_t)input)return 0;
    return 1;
}

static inline int iq4_jpeg24_pack_rgb_82(const void *src,uint64_t src_bytes,
    uint32_t src_stride,void *dst,uint64_t dst_bytes,
    uint32_t width,uint32_t height){
    if(!iq4_jpeg24_pack_bounds_82(src,src_bytes,src_stride,dst,dst_bytes,width,height,4,3))return 0;
    const uint8_t *input=(const uint8_t*)src;uint8_t *output=(uint8_t*)dst;
    for(uint32_t y=0;y<height;++y){
        const uint8_t *s=input+(size_t)y*src_stride;
        uint8_t *d=output+(size_t)y*width*3;uint32_t x=0;
#if defined(__aarch64__) && !defined(IQ4_JPEG24_PACK_HOST82)
        for(;width-x>=16;x+=16){
            const uint8x16x4_t in=vld4q_u8(s+(size_t)x*4);
            uint8x16x3_t out;out.val[0]=in.val[1];out.val[1]=in.val[2];out.val[2]=in.val[3];
            vst3q_u8(d+(size_t)x*3,out);
        }
#endif
        for(;x<width;++x){
            d[(size_t)x*3]=s[(size_t)x*4+1];
            d[(size_t)x*3+1]=s[(size_t)x*4+2];
            d[(size_t)x*3+2]=s[(size_t)x*4+3];
        }
    }
    return 1;
}

static inline int iq4_jpeg24_pack_mono_82(const void *src,uint64_t src_bytes,
    uint32_t src_stride,void *dst,uint64_t dst_bytes,
    uint32_t width,uint32_t height){
    if(!iq4_jpeg24_pack_bounds_82(src,src_bytes,src_stride,dst,dst_bytes,width,height,1,1))return 0;
    const uint8_t *input=(const uint8_t*)src;uint8_t *output=(uint8_t*)dst;
    for(uint32_t y=0;y<height;++y)
        memcpy(output+(size_t)y*width,input+(size_t)y*src_stride,width);
    return 1;
}
#endif
