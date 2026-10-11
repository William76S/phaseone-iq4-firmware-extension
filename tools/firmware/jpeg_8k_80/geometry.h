#ifndef IQ4_JPEG8K80_GEOMETRY_H
#define IQ4_JPEG8K80_GEOMETRY_H
#include <stdint.h>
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
#endif
