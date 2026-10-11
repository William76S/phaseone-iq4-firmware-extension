#include "downsample.h"
#include <assert.h>
#include <stdlib.h>
#include <string.h>

int main(void) {
    uint32_t w=0,h=0;size_t n=0;
    assert(iq4_jpeg8k80_fit4k_shape_80(5660,4245,&w,&h,&n));
    assert(w==3840&&h==2880&&n==33177600);
    assert(iq4_jpeg8k80_fit4k_shape_80(4245,5660,&w,&h,&n)&&w==2880&&h==3840);
    assert(!iq4_jpeg8k80_fit4k_shape_80(3840,2880,&w,&h,&n));
    assert(!iq4_jpeg8k80_fit4k_shape_80(5661,4245,&w,&h,&n));
    assert(!iq4_jpeg8k80_fit4k_shape_80(4245,5661,&w,&h,&n));
    assert(!iq4_jpeg8k80_fit4k_shape_80(5660,0,&w,&h,&n));
    assert(!iq4_jpeg8k80_fit4k_shape_80(5660,4245,0,&h,&n));
    assert(!iq4_jpeg8k80_fit4k_shape_80(5660,4245,&w,0,&n));
    assert(!iq4_jpeg8k80_fit4k_shape_80(5660,4245,&w,&h,0));

    /* A one-column ramp verifies true native24 source length, centres,
     * final clamping, rotated axes, source preservation and output guards. */
    const uint32_t fh=5660;const size_t fb=(size_t)fh*3;
    assert(iq4_jpeg8k80_fit4k_shape_80(1,fh,&w,&h,&n)&&w==1&&h==3840);
    unsigned char *src=malloc(fb),*snapshot=malloc(fb),*dst=malloc(n+1);
    assert(src&&snapshot&&dst);
    for(uint32_t y=0;y<fh;++y){src[y*3]=77;src[y*3+1]=(uint8_t)((uint64_t)y*255/(fh-1));src[y*3+2]=201;}
    memcpy(snapshot,src,fb);memset(dst,0xa5,n+1);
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
    assert(!iq4_jpeg8k80_fit4k_rgb_80(0,fb,1,fh,dst,n));
    assert(!iq4_jpeg8k80_fit4k_rgb_80(src,fb,1,fh,0,n));
    unsigned char *horizontal=malloc(n+1);assert(horizontal);horizontal[n]=0x5a;
    assert(iq4_jpeg8k80_fit4k_rgb_80(src,fb,fh,1,horizontal,n));
    assert(!memcmp(horizontal,dst,n)&&horizontal[n]==0x5a);
    free(horizontal);free(src);free(snapshot);free(dst);

    /* An odd width and height also exercise 2D centre interpolation. Each
     * axis ramps independently so the expected bilinear result is direct. */
    const uint32_t sw=5659,sh=7;const size_t input=(size_t)sw*sh*3;
    assert(iq4_jpeg8k80_fit4k_shape_80(sw,sh,&w,&h,&n)&&w==3840&&h==5);
    src=malloc(input);snapshot=malloc(input);dst=malloc(n+1);assert(src&&snapshot&&dst);
    for(uint32_t y=0;y<sh;++y)for(uint32_t x=0;x<sw;++x){
        src[((size_t)y*sw+x)*3]=(uint8_t)((uint64_t)x*255/(sw-1));
        src[((size_t)y*sw+x)*3+1]=(uint8_t)(y*31);
        src[((size_t)y*sw+x)*3+2]=149;
    }
    memcpy(snapshot,src,input);memset(dst,0xa5,n+1);
    assert(iq4_jpeg8k80_fit4k_rgb_80(src,input,sw,sh,dst,n));
    for(uint32_t y=0;y<h;++y)for(uint32_t x=0;x<w;++x){
        const double sx=(x+0.5)*sw/w-0.5,sy=(y+0.5)*sh/h-0.5;
        const uint32_t x0=(uint32_t)sx,x1=x0+1<sw?x0+1:x0;
        const double t=sx-x0;
        const int red=(int)(src[x0*3]*(1-t)+src[x1*3]*t+0.5);
        const int green=(int)(sy*31+0.5);
        const size_t p=((size_t)y*w+x)*3;
        assert(abs((int)dst[p]-red)<=1&&abs((int)dst[p+1]-green)<=1&&dst[p+2]==149);
    }
    assert(dst[n]==0xa5&&!memcmp(src,snapshot,input));
    memset(dst,0xa5,n+1);
    assert(!iq4_jpeg8k80_fit4k_rgb_80(src,input-1,sw,sh,dst,n));
    assert(!iq4_jpeg8k80_fit4k_rgb_80(src,input,sw,sh,dst,n-1));
    for(size_t p=0;p<=n;++p)assert(dst[p]==0xa5);
    free(src);free(snapshot);free(dst);
    return 0;
}
