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
    assert(iq4_jpeg8k80_fit4k_shape_80(5660,4245,&w,&h,&n));
    assert(w==3840&&h==2880&&n==33177600);
    assert(iq4_jpeg8k80_fit4k_shape_80(4245,5660,&w,&h,&n)&&w==2880&&h==3840);
    assert(!iq4_jpeg8k80_fit4k_shape_80(3840,2880,&w,&h,&n));
    assert(!iq4_jpeg8k80_fit4k_shape_80(7681,4245,&w,&h,&n));
    assert(!iq4_jpeg8k80_fit4k_shape_80(5660,0,&w,&h,&n));
    /* A one-column 5660-row ramp exercises exact output length, centre
     * interpolation, source preservation and the final clamped edge. */
    const uint32_t fh=5660;const size_t fb=(size_t)fh*3;
    assert(iq4_jpeg8k80_fit4k_shape_80(1,fh,&w,&h,&n)&&w==1&&h==3840);
    src=malloc(fb);snapshot=malloc(fb);dst=malloc(n+1);assert(src&&snapshot&&dst);
    for(uint32_t y=0;y<fh;++y){src[y*3]=77;src[y*3+1]=(uint8_t)((uint64_t)y*255/(fh-1));src[y*3+2]=201;}
    memcpy(snapshot,src,fb);dst[n]=0xa5;
    assert(iq4_jpeg8k80_fit4k_rgb_80(src,fb,1,fh,dst,n));
    for(uint32_t y=0;y<h;++y){
        const double sy=(y+0.5)*fh/h-0.5;
        const uint32_t y0=(uint32_t)sy,y1=y0+1<fh?y0+1:y0;
        const double weight=sy-y0;
        const int expected=(int)(src[y0*3+1]*(1-weight)+src[y1*3+1]*weight+0.5);
        assert(dst[y*3]==77&&dst[y*3+2]==201);
        assert(abs((int)dst[y*3+1]-expected)<=1);
    }
    assert(dst[1]==0&&dst[n-2]==255&&dst[n]==0xa5&&!memcmp(src,snapshot,fb));
    assert(!iq4_jpeg8k80_fit4k_rgb_80(src,fb-1,1,fh,dst,n));
    assert(!iq4_jpeg8k80_fit4k_rgb_80(src,fb,1,fh,dst,n-1));
    assert(!iq4_jpeg8k80_fit4k_rgb_80(src,fb,1,fh,src,n));
    /* Transpose the same ramp: horizontal and vertical interpolation must
     * agree, while the 8K-specific half averaging tests above stay intact. */
    unsigned char *horizontal=malloc(n+1);assert(horizontal);horizontal[n]=0x5a;
    assert(iq4_jpeg8k80_fit4k_rgb_80(src,fb,fh,1,horizontal,n));
    assert(!memcmp(horizontal,dst,n)&&horizontal[n]==0x5a);
    free(horizontal);
    free(src);free(snapshot);free(dst);
    return 0;
}
