#include "pack.h"
#include <assert.h>
#include <stdlib.h>

/* Independent byte-wise specification of native packing. Padded source
 * rows, nonaligned starts and widths around the 16-pixel SIMD tail are used.
 */
static void widths(void){
    static const uint32_t values[]={1,2,15,16,17,31,32,33,63,
        64,65,66,67,68,69,70,71,72,73,74,75,76,77,78,79,5660};
    for(unsigned n=0;n<sizeof(values)/sizeof(values[0]);++n){
        const uint32_t w=values[n],h=3,rs=w*4+11,ms=w+7;
        const size_t rb=(size_t)(h-1)*rs+w*4,mb=(size_t)(h-1)*ms+w;
        const size_t out=(size_t)w*h*3,mono=(size_t)w*h;
        uint8_t *r=malloc(rb+2),*m=malloc(mb+2),*d=malloc(out+2),*e=malloc(out),*g=malloc(mono+2);
        uint8_t *snapshot=malloc(rb+2),*msnapshot=malloc(mb+2);
        assert(r&&m&&d&&e&&g&&snapshot&&msnapshot);
        // A 256-byte repeat would hide a 64-pixel source displacement.
        uint32_t state=8247;
        for(size_t i=0;i<rb+2;++i){state=1664525u*state+1013904223u;r[i]=(uint8_t)(state>>24);}
        for(size_t i=0;i<mb+2;++i){state=1664525u*state+1013904223u;m[i]=(uint8_t)(state>>24);}
        memcpy(snapshot,r,rb+2);memcpy(msnapshot,m,mb+2);
        memset(d,0xa5,out+2);memset(g,0x5a,mono+2);
        for(uint32_t y=0;y<h;++y)for(uint32_t x=0;x<w;++x)
            for(unsigned c=0;c<3;++c)e[((size_t)y*w+x)*3+c]=r[1+(size_t)y*rs+x*4+c+1];
        assert(iq4_jpeg24_pack_rgb_82(r+1,rb,rs,d+1,out,w,h));
        assert(!memcmp(d+1,e,out)&&d[0]==0xa5&&d[out+1]==0xa5);
        assert(iq4_jpeg24_pack_mono_82(m+1,mb,ms,g+1,mono,w,h));
        for(uint32_t y=0;y<h;++y)assert(!memcmp(g+1+(size_t)y*w,m+1+(size_t)y*ms,w));
        assert(g[0]==0x5a&&g[mono+1]==0x5a);
        assert(!memcmp(snapshot,r,rb+2)&&!memcmp(msnapshot,m,mb+2));
        memset(d,0xa5,out+2);memset(g,0x5a,mono+2);
        assert(!iq4_jpeg24_pack_rgb_82(r+1,rb-1,rs,d+1,out,w,h));
        assert(!iq4_jpeg24_pack_rgb_82(r+1,rb,rs,d+1,out-1,w,h));
        assert(!iq4_jpeg24_pack_rgb_82(r+1,rb,w*4-1,d+1,out,w,h));
        assert(!iq4_jpeg24_pack_mono_82(m+1,mb-1,ms,g+1,mono,w,h));
        assert(!iq4_jpeg24_pack_mono_82(m+1,mb,ms,g+1,mono-1,w,h));
        assert(!iq4_jpeg24_pack_mono_82(m+1,mb,w-1,g+1,mono,w,h));
        for(size_t i=0;i<out+2;++i)assert(d[i]==0xa5);
        for(size_t i=0;i<mono+2;++i)assert(g[i]==0x5a);
        free(r);free(m);free(d);free(e);free(g);free(snapshot);free(msnapshot);
    }
}
int main(void){
    widths();
    uint8_t b[128],before[128];memset(b,0xa5,sizeof b);memcpy(before,b,sizeof b);
    assert(!iq4_jpeg24_pack_rgb_82(b,64,16,b,48,4,4));
    assert(!iq4_jpeg24_pack_rgb_82(b,64,16,b+63,48,4,4));
    assert(!iq4_jpeg24_pack_rgb_82(b+16,64,16,b+8,48,4,4));
    assert(!iq4_jpeg24_pack_mono_82(b,32,8,b+27,16,4,4));
    assert(!memcmp(before,b,sizeof b));
    assert(!iq4_jpeg24_pack_rgb_82(0,64,16,b,48,4,4));
    assert(!iq4_jpeg24_pack_rgb_82(b,64,16,0,48,4,4));
    assert(!iq4_jpeg24_pack_rgb_82(b,64,16,b+64,48,0,4));
    assert(!iq4_jpeg24_pack_rgb_82(b,64,16,b+64,48,4,0));
    assert(!iq4_jpeg24_pack_rgb_82(b,UINT64_MAX,UINT32_MAX,b+64,UINT64_MAX,UINT32_MAX,UINT32_MAX));
    assert(!iq4_jpeg24_pack_rgb_82((void*)(UINTPTR_MAX-15),64,16,b,48,4,4));
    assert(!iq4_jpeg24_pack_rgb_82(b,64,16,(void*)(UINTPTR_MAX-15),48,4,4));
    assert(!iq4_jpeg24_pack_mono_82((void*)(UINTPTR_MAX-3),32,8,b,16,4,4));
    assert(!iq4_jpeg24_pack_mono_82(b,32,8,(void*)(UINTPTR_MAX-3),16,4,4));
    assert(!memcmp(before,b,sizeof b));
    /* Exact adjacency is permitted; conservative input footprint includes
     * row padding so any overlap in that footprint still fails closed. */
    assert(iq4_jpeg24_pack_rgb_82(b,16,16,b+16,12,4,1));
    assert(iq4_jpeg24_pack_mono_82(b,4,4,b+4,4,4,1));
    return 0;
}
