#include "downsample.h"
#include <assert.h>
#include <stdlib.h>
#include <string.h>

int main(void) {
    uint32_t w=0,h=0; size_t n=0;
    assert(iq4_jpeg8k80_half_shape_80(7680,5760,&w,&h,&n));
    assert(w==3840 && h==2880 && n==33177600);
    assert(iq4_jpeg8k80_half_shape_80(5759,7680,&w,&h,&n));
    assert(w==2880 && h==3840);
    assert(!iq4_jpeg8k80_half_shape_80(3840,2880,&w,&h,&n));
    assert(!iq4_jpeg8k80_half_shape_80(7681,5760,&w,&h,&n));
    assert(!iq4_jpeg8k80_half_shape_80(0,5760,&w,&h,&n));
    assert(!iq4_jpeg8k80_half_shape_80(7680,5760,0,&h,&n));
    /* Tall narrow image exercises odd bottom and right edges without a
     * large allocation. Every source cell has a distinct colour. */
    const uint32_t sw=3,sh=3841;
    const size_t input=(size_t)sw*sh*3;
    assert(iq4_jpeg8k80_half_shape_80(sw,sh,&w,&h,&n));
    unsigned char *src=malloc(input), *dst=malloc(n+1), *snapshot=malloc(input);
    assert(src && dst && snapshot);
    for(uint32_t y=0;y<sh;++y)for(uint32_t x=0;x<sw;++x)
        for(unsigned c=0;c<3;++c)src[((size_t)y*sw+x)*3+c]=(unsigned char)(y+x*10+c);
    memcpy(snapshot,src,input); memset(dst,0,n+1); dst[n]=0xa5;
    assert(iq4_jpeg8k80_half_rgb_80(src,input,sw,sh,dst,n));
    assert(dst[0]==6 && dst[1]==7 && dst[2]==8);
    assert(dst[3]==21 && dst[4]==22 && dst[5]==23);
    assert(dst[(h-1)*w*3]==5 && dst[(h-1)*w*3+3]==20);
    assert(dst[n]==0xa5 && !memcmp(src,snapshot,input));
    assert(!iq4_jpeg8k80_half_rgb_80(src,input-1,sw,sh,dst,n));
    assert(!iq4_jpeg8k80_half_rgb_80(src,input,sw,sh,dst,n-1));
    assert(!iq4_jpeg8k80_half_rgb_80(src,input,sw,sh,src,n));
    free(src); free(dst); free(snapshot);
    return 0;
}
