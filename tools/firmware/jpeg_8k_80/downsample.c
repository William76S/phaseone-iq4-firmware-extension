#include "downsample.h"
#include <stdint.h>

int iq4_jpeg8k80_half_shape_80(uint32_t w, uint32_t h, uint32_t *dw,
                             uint32_t *dh, size_t *bytes) {
    if (!dw || !dh || !bytes || !w || !h || w > 7680 || h > 7680 ||
        (w <= 3840 && h <= 3840)) return 0;
    const uint32_t x = (w + 1) / 2, y = (h + 1) / 2;
    const uint64_t n = (uint64_t)x * y * 3;
    if (n > SIZE_MAX || n > UINT64_C(67108864)) return 0;
    *dw = x; *dh = y; *bytes = (size_t)n;
    return 1;
}

int iq4_jpeg8k80_half_rgb_80(const uint8_t *src, size_t src_bytes,
                           uint32_t w, uint32_t h,
                           uint8_t *dst, size_t dst_bytes) {
    uint32_t dw, dh; size_t n;
    const uint64_t input_bytes = (uint64_t)w * h * 3;
    if (!src || !dst || !iq4_jpeg8k80_half_shape_80(w,h,&dw,&dh,&n) ||
        input_bytes > src_bytes || n > dst_bytes) return 0;
    const uintptr_t a = (uintptr_t)src, b = (uintptr_t)dst;
    if (a > UINTPTR_MAX-input_bytes || b > UINTPTR_MAX-n ||
        (a < b+n && b < a+input_bytes)) return 0;
    for (uint32_t y=0; y<dh; ++y) {
        const uint32_t y0 = y*2, y1 = y0+1<h ? y0+1 : y0;
        const uint8_t *r0 = src+(size_t)y0*w*3;
        const uint8_t *r1 = src+(size_t)y1*w*3;
        uint8_t *out = dst+(size_t)y*dw*3;
        for (uint32_t x=0; x<dw; ++x) {
            const uint32_t x0=x*2, x1=x0+1<w ? x0+1 : x0;
            for (unsigned c=0; c<3; ++c)
                out[x*3+c]=(uint8_t)((r0[x0*3+c]+r0[x1*3+c]+
                                      r1[x0*3+c]+r1[x1*3+c]+2u)/4u);
        }
    }
    return 1;
}
