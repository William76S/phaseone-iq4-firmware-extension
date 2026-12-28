#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <stdint.h>

static _Alignas(8) uint8_t alt_surface[0x188];
static int alt_pixel_reads;
static void *trace_copy(void *to,const void *from,size_t size){
    if(from==alt_surface+0x38) ++alt_pixel_reads;
    return memcpy(to,from,size);
}
#define IQ4_F4_BORDER_HOST62
#undef memcpy
#define memcpy trace_copy
#include "border.c"
#undef memcpy
static _Alignas(8) uint8_t lv[0x1310],mgr[0x110],surf[0x188],draw[8],src[640*480*3];
static _Alignas(16) uint8_t st[0x180],co[0x180];
static _Alignas(8) uint32_t storage[800*480+32];
static uint32_t *lcd=storage+16;
static int rec, fills;
static void wp(uint8_t *p,uintptr_t v){memcpy(p,&v,8);}
static void wi(uint8_t *p,uint32_t v){memcpy(p,&v,4);}
static void wr(uint8_t *p,F1Rect16 v){memcpy(p,&v,sizeof v);}
void *iq4_f4_current_lv_on_ui_62(void){return lv;}
void *iq4_f4_current_manager_on_ui_62(void){return mgr;}
int iq4_f4_recording_active_on_ui_62(void){return rec;}
int border_test_pins(void){return 1;}
void border_test_fill(void *s,const F1Rect16 *r,const F1Rect16 *clip,const F1Color16 *color){
    assert(s==surf && clip->x==0 && clip->y==0 && clip->w==800 && clip->h==480);
    assert(r->x>=0 && r->y>=0 && r->w>0 && r->h>0 && r->x+r->w<=800 && r->y+r->h<=480);
    assert(color->alpha==255 && color->c1==230 && color->c2==32 && color->c3==32);
    for(int y=r->y;y<r->y+r->h;y++) for(int x=r->x;x<r->x+r->w;x++){
        assert(lcd[y*800+x]!=0x2020e6ff);
        memcpy(lcd+y*800+x,color,4);
    }
    ++fills;
}
int main(void){
    F1Call16 stock={0},comp={0};
    memset(src,0x5a,sizeof src);
    memset(storage,0xcc,sizeof storage);
    wp(lv,0xb9a9d8);wp(lv+0xb0,(uintptr_t)mgr);wp(lv+0x188,(uintptr_t)src);
    wp(mgr,0xb8f358);wp(mgr+0x108,(uintptr_t)surf+0x58);
    wp(surf,0xb7cf90);wp(surf+0x58,0xb7cfc0);wp(surf+8,(uintptr_t)draw);wp(draw,0xb7b7d8);
    wi(surf+0x14,800);wi(surf+0x18,480);wr(surf+0x20,(F1Rect16){0xb73b98,0,0,800,480});wp(surf+0x38,(uintptr_t)lcd);
    wp(st+0x30,(uintptr_t)surf);wp(st+0x38,(uintptr_t)lv);
    wi(st+0xc4,640);wi(st+0xc8,480);wi(st+0xcc,1920);wp(st+0xd0,(uintptr_t)src);
    wr(st+0x110,(F1Rect16){0xb73b98,-40,12,680,475});
    wr(st+0x128,(F1Rect16){0xb73b98,400,180,65,74});
    stock.caller_sp=stock.caller_fp=(uintptr_t)st;stock.return_pc=0x51ddd0;
    stock.args[0]=(uintptr_t)surf;stock.args[1]=(uintptr_t)st+0x110;stock.args[4]=(uintptr_t)st+0xc0;
    stock.args[6]=(uintptr_t)st+0x128;stock.args[8]=(uintptr_t)st+0xf8;
    comp.caller_sp=comp.caller_fp=(uintptr_t)co;comp.return_pc=0x4e3610;comp.args[0]=(uintptr_t)co+0x30;
    wp(co+0x28,(uintptr_t)mgr);wp(co+0x148,(uintptr_t)surf);
    for(unsigned rot=0;rot<360;rot+=90){
        wi(lv+0x1b0,rot);stock.args[5]=rot;rec=1;fills=0;
        for(unsigned i=0;i<384000;i++) lcd[i]=i;
        iq4_f4_before_stock_draw_62(&stock);iq4_f4_after_stock_draw_62(&stock);iq4_f4_after_composite_62(&comp);
        assert(fills==4);unsigned edges=0;
        for(unsigned i=0;i<384000;i++){
            unsigned x=i%800,y=i/800,edge=(x<3||x>=797||y<3||y>=477);
            edges+=edge;assert(lcd[i]==(edge?0x2020e6ff:i));
        }
        assert(edges==7644);
        /* Independently verify both 2,400-pixel runs and the interleaved
         * three-column sides, including each corner exactly once. */
        unsigned index=0;
        for(unsigned y=0;y<480;y++)if(y<3||y>=477)
            for(unsigned x=0;x<800;x++)assert(saved.old[index++]==y*800+x);
        for(unsigned y=3;y<477;y++)
            for(unsigned x=0;x<800;x++)if(x<3||x>=797)
                assert(saved.old[index++]==y*800+x);
        assert(index==edges);
        lcd[201]=0x12345678;iq4_f4_after_composite_62(&comp);assert(fills==8);
        rec=0;iq4_f4_after_composite_62(&comp);assert(fills==8);
        for(unsigned i=0;i<384000;i++) assert(lcd[i]==(i==201?0x12345678:i));
        rec=1;iq4_f4_after_composite_62(&comp);assert(fills==12);
        iq4_f4_border_cleanup_on_ui_62();iq4_f4_after_composite_62(&comp);assert(fills==12);
        for(unsigned i=0;i<384000;i++) assert(lcd[i]==(i==201?0x12345678:i));
    }
    for(unsigned i=0;i<16;i++)assert(storage[i]==0xcccccccc && storage[16+384000+i]==0xcccccccc);
    for(unsigned i=0;i<sizeof src;i++)assert(src[i]==0x5a);
    puts("PASS 4 orientations, partial LV clip, 7644 unique edge pixels per frame, toolbar update, stop, cleanup, source and LCD guards.");
    wp(st+0xd0,(uintptr_t)lcd);wp(lv+0x188,(uintptr_t)lcd);fills=0;
    iq4_f4_after_stock_draw_62(&stock);iq4_f4_after_composite_62(&comp);assert(fills==0);
    puts("PASS overlapping source declined.");
    wp(st+0xd0,(uintptr_t)src);wp(lv+0x188,(uintptr_t)src);
    wp(st+0x30,(uintptr_t)alt_surface);stock.args[0]=(uintptr_t)alt_surface;
    for(unsigned k=0;k<2;k++){
        wp(alt_surface,k?0xb7c990:0xb7b780);alt_pixel_reads=0;
        iq4_f4_before_stock_draw_62(&stock);iq4_f4_after_stock_draw_62(&stock);iq4_f4_after_composite_62(&comp);
        assert(fills==0);
        assert(!alt_pixel_reads);
        printf("non-LCD surface %#x: +0x38 reads=%d, fills=%d\n",k?0xb7c990:0xb7b780,alt_pixel_reads,fills);
    }
}
