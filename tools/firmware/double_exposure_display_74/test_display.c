#include "display.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { LCD_BYTES=800*480*4, SRC_BYTES=640*480*3, REF_BYTES=800*600*3 };
static unsigned groups,visitor_calls,mode,mask_fills;
static uintptr_t corrupt_table;
static int pins_valid=1;
static uint8_t *visitor_rgb;
static unsigned visitor_opacity=50;
static F1Rect16 r(int x,int y,int w,int h) {F1Rect16 a={0xb73b98,x,y,w,h};return a;}
static F1Facts16 normal(uint8_t *source,uint8_t *lcd) {
    F1Facts16 f={0};f.destination=f.clip=f.surface_bounds=r(0,0,800,480);f.projected=r(80,0,640,480);
    f.roi=r(0,0,640,480);f.source_w=f.locked_w=f.engine_w=f.requested_w=640;
    f.source_h=f.locked_h=f.engine_h=f.requested_h=480;f.stride=1920;
    f.surface_pitch=800;f.surface_height=480;f.scale_bits=f.normal_scale_bits=0x3f800000;
    f.surface_vt=0xb7cf90;f.screen_vt=0xb7cfc0;f.draw_vt=0xb7b7d8;
    f.provider_matches_surface=f.native_tables_valid=1;f.source_pixels=(uintptr_t)source;f.surface_pixels=(uintptr_t)lcd;return f;
}
static void pattern(uint8_t *p) {
    for(unsigned y=0;y<600;++y)for(unsigned x=0;x<800;++x) {
        p[3u*(y*800u+x)]=(uint8_t)x;p[3u*(y*800u+x)+1]=(uint8_t)y;p[3u*(y*800u+x)+2]=(uint8_t)(x^y);
    }
}
static void canvas(uint8_t *p) {
    for(unsigned i=0;i<800u*480u;++i) {p[4u*i]=43;p[4u*i+1]=10;p[4u*i+2]=20;p[4u*i+3]=30;}
}
static void unchanged(const F1Facts16 *f,const uint8_t *preview,unsigned w,unsigned h,unsigned stride,unsigned opacity,uint8_t *lcd) {
    uint8_t *saved=malloc(LCD_BYTES);assert(saved);memcpy(saved,lcd,LCD_BYTES);
    assert(iq4_de_display_apply_74(f,preview,w,h,stride,opacity)==0);
    assert(!memcmp(saved,lcd,LCD_BYTES));free(saved);
}
uintptr_t de_display_test_table_word_74(uintptr_t a) {
    static const uintptr_t lcd[12]={0,0xb7d030,0x485e54,0x485eb4,0x4865a0,0x486da4,
        UINTPTR_MAX-0x57,0xb7d030,0x485eac,0x485edc,0x486738,0x486db8};
    static const uintptr_t draw[6]={0,0xb7b7b8,0x47e798,0x47f378,0x47ee78,0x47e9d0};
    uintptr_t v;
    if(a>=0xb7cf80&&a<0xb7cfe0)v=lcd[(a-0xb7cf80)/8];
    else {assert(a>=0xb7b7c8&&a<0xb7b7f8);v=draw[(a-0xb7b7c8)/8];}
    return a==corrupt_table?v^1u:v;
}
uintptr_t iq4_f1_fixture_table_word_16(uintptr_t a) {return de_display_test_table_word_74(a);}
int de_display_test_pins_74(void) {return pins_valid;}
uintptr_t iq4_grid_fixture_bounds_77(void*a,const F1Rect16*b){(void)a;(void)b;assert(0);return 0;}
unsigned iq4_grid_fixture_dispatch_77(void*a,void*b,const F1Rect16*c,const F1Rect16*d,unsigned e,uintptr_t f){(void)a;(void)b;(void)c;(void)d;(void)e;(void)f;assert(0);return 0;}
unsigned iq4_digital_zoom_active_132(void){return 0;}
void iq4_f1_report_16(unsigned r,const F1Facts16*f,unsigned c){(void)r;(void)f;(void)c;}
unsigned iq4_f1_mode_get_01(void) {return mode;}
unsigned iq4_f1_opacity_get_01(void) {return 100;}
int iq4_de_preview_visit_on_ui_74(int (*callback)(void *,const uint8_t *,uint32_t,uint32_t,uint32_t,uint32_t),void *context) {
    ++visitor_calls;return callback(context,visitor_rgb,800,600,2400,visitor_opacity);
}
void iq4_f1_fixture_fill_16(void *surface,const F1Rect16 *band,const F1Rect16 *clip,const F1Color16 *color) {
    uint8_t *pixels;assert(color->alpha==255&&clip->w==800&&clip->h==480);memcpy(&pixels,(char*)surface+0x38,8);
    for(int y=band->y;y<band->y+band->h;++y)for(int x=band->x;x<band->x+band->w;++x) {
        uint8_t *p=pixels+4u*((size_t)y*800u+(size_t)x);p[0]=255;p[1]=p[2]=p[3]=0;
    }
    ++mask_fills;
}
static void direct_tests(uint8_t *source,uint8_t *lcd,uint8_t *preview) {
    F1Facts16 f=normal(source,lcd);Iq4DeDisplayMap74 map;
    unsigned weights[]={0,25,50,100};
    assert(iq4_de_display_map_74(&f,&map)==1&&map.written.x==80&&map.written.y==0&&map.written.w==640&&map.written.h==480);
    for(unsigned wi=0;wi<sizeof weights/sizeof *weights;++wi) {
        unsigned op=weights[wi];canvas(lcd);
        assert(iq4_de_display_apply_74(&f,preview,800,600,2400,op)==1);
        for(unsigned y=0;y<480;++y)for(unsigned x=0;x<800;++x) {
            const uint8_t *p=lcd+4u*(y*800u+x);assert(p[0]==43);
            if(x<80||x>=720) {assert(p[1]==10&&p[2]==20&&p[3]==30);continue;}
            unsigned rx=(x-80u)*800u/640u,ry=y*600u/480u;
            const uint8_t *q=preview+3u*(ry*800u+rx);
            for(unsigned k=0;k<3;++k)assert(p[k+1]==(op*q[k]+(100u-op)*(10u+10u*k)+50u)/100u);
        }
    }
    ++groups;
    /* User normal projection: stock bottom clip truncates 483 to 479 rows. */
    f.engine_w=14204;f.engine_h=10652;f.roi=r(0,0,14204,10652);
    f.scale_bits=f.normal_scale_bits=0x41b00000;
    f.destination=r(77,0,645,484);f.projected=r(77,0,645,483);
    assert(iq4_de_display_map_74(&f,&map)==1&&map.written.x==77&&map.written.w==645&&map.written.h==479);
    canvas(lcd);assert(iq4_de_display_apply_74(&f,preview,800,600,2400,100)==1);
    for(unsigned x=0;x<800;++x)assert(lcd[4u*(479u*800u+x)]==43&&lcd[4u*(479u*800u+x)+1]==10);
    for(unsigned y=0;y<479;++y) {assert(lcd[4u*(y*800u+76u)+1]==10&&lcd[4u*(y*800u+722u)+1]==10);}
    ++groups;
    /* Pan/zoom: four-sided clipping maps through the full sensor ROI. */
    f=normal(source,lcd);f.engine_w=1280;f.engine_h=960;f.roi=r(320,240,640,480);
    f.normal_scale_bits=0x40000000;f.scale_bits=0x40800000;
    f.destination=r(-100,-50,1000,750);f.projected=f.destination;
    assert(iq4_de_display_map_74(&f,&map)==1&&map.skip_x==64&&map.skip_y==32&&map.samples_w==512&&map.samples_h==307&&map.written.w==800&&map.written.h==479);
    canvas(lcd);assert(iq4_de_display_apply_74(&f,preview,800,600,2400,100)==1);
    for(unsigned y=0;y<479;++y)for(unsigned x=0;x<800;++x) {
        unsigned sx=64u+x*512u/800u,sy=32u+y*307u/479u;
        unsigned px=(320u+sx)*800u/1280u,py=(240u+sy)*600u/960u;
        assert(!memcmp(lcd+4u*(y*800u+x)+1,preview+3u*(py*800u+px),3));
    }
    for(unsigned i=800u*479u*4u;i<LCD_BYTES;++i)assert(lcd[i]==(i%4u==0?43:10u*(i%4u)));
    ++groups;
    /* Invalid geometry/packing/aspect/transitions never touches LCD bytes. */
    f=normal(source,lcd);
    for(unsigned bad=0;bad<14;++bad) {
        F1Facts16 g=f;
        switch(bad) {
        case 0:g.clip=r(-1,0,800,480);break;case 1:g.clip=r(0,0,800,481);break;
        case 2:g.projected.x++;break;case 3:g.rotation=180;break;case 4:g.animation_active=1;break;
        case 5:g.countdown=1;break;case 6:g.format=2;break;case 7:g.stride=1919;break;
        case 8:g.source_pixels=(uintptr_t)lcd;break;case 9:g.surface_vt=0xb7c990;break;
        case 10:g.screen_vt=0xb7c9c0;break;case 11:g.native_tables_valid=0;break;
        case 12:g.roi.x=-1;break;case 13:g.surface_pitch=799;break;
        }
        unchanged(&g,preview,800,600,2400,50,lcd);
    }
    unchanged(&f,NULL,800,600,2400,50,lcd);unchanged(&f,preview,800,600,2400,101,lcd);
    unchanged(&f,preview,800,600,2401,50,lcd);unchanged(&f,preview,800,400,2400,50,lcd);
    unchanged(&f,preview,3841,600,3841*3,50,lcd);unchanged(&f,lcd,800,600,2400,50,lcd);
    unchanged(&f,source,800,600,2400,50,lcd);
    unchanged(&f,(const uint8_t *)(uintptr_t)(UINTPTR_MAX-3u),800,600,2400,50,lcd);
    ++groups;
}
static void store32(uint8_t *p,size_t offset,uint32_t value) {memcpy(p+offset,&value,4);}
static void storeptr(uint8_t *p,size_t offset,uintptr_t value) {memcpy(p+offset,&value,8);}
static void storerect(uint8_t *p,size_t offset,F1Rect16 value) {memcpy(p+offset,&value,sizeof value);}
static void native_capture_tests(uint8_t *source,uint8_t *lcd,uint8_t *preview) {
    _Alignas(16) uint8_t stack[0x170]={0};_Alignas(8) uint8_t lv[0x1310]={0};
    _Alignas(8) uint8_t surface[0x188]={0},draw[8]={0},engine[0x60]={0},manager[0x110]={0};
    F1Call16 call={0};unsigned visits;
    storeptr(lv,0,0xb9a9d8);storeptr(lv,0xb0,(uintptr_t)manager);storeptr(lv,0x188,(uintptr_t)source);
    storeptr(manager,0,0xb8f358);storeptr(manager,0x108,(uintptr_t)surface+0x58);
    store32(lv,0x190,0x3f800000);store32(lv,0x194,0x3f800000);
    storeptr(surface,0,0xb7cf90);storeptr(surface,0x58,0xb7cfc0);storeptr(surface,8,(uintptr_t)draw);storeptr(draw,0,0xb7b7d8);
    store32(surface,0x14,800);store32(surface,0x18,480);storerect(surface,0x20,r(0,0,800,480));storeptr(surface,0x38,(uintptr_t)lcd);
    storeptr(stack,0x30,(uintptr_t)surface);storeptr(stack,0x38,(uintptr_t)lv);storeptr(stack,0x168,(uintptr_t)engine);
    store32(engine,4,640);store32(engine,8,480);store32(engine,0x58,640);store32(engine,0x5c,480);
    storerect(stack,0xa0,r(0,0,640,480));store32(stack,0xb8,640);store32(stack,0xbc,480);
    store32(stack,0xc4,640);store32(stack,0xc8,480);store32(stack,0xcc,1920);storeptr(stack,0xd0,(uintptr_t)source);
    storerect(stack,0x110,r(0,0,800,480));storerect(stack,0x128,r(0,0,800,480));storerect(stack,0xf8,r(80,0,640,480));
    call.caller_sp=call.caller_fp=(uintptr_t)stack;call.return_pc=0x51ddd0;call.args[0]=(uintptr_t)surface;
    call.args[1]=(uintptr_t)stack+0x110;call.args[4]=(uintptr_t)stack+0xc0;
    call.args[6]=(uintptr_t)stack+0x128;call.args[8]=(uintptr_t)stack+0xf8;
    visitor_rgb=preview;visitor_opacity=100;canvas(lcd);mode=0;visits=visitor_calls;
    iq4_de_after_stock_draw_74(&call);assert(visitor_calls==visits+1&&lcd[4u*80u+1]==preview[0]);
    /* Ratio Mask executes afterwards, so first reference cannot paint over it. */
    mode=1;mask_fills=0;iq4_f1_after_stock_draw_16(&call);assert(mask_fills==2);
    assert(lcd[4u*80u+1]==0&&lcd[4u*(240u*800u+80u)+1]==preview[3u*(300u*800u)]);mode=0;
    ++groups;
    for(unsigned i=0;i<18;++i) {
        corrupt_table=i<12?0xb7cf80+i*8u:0xb7b7c8+(i-12u)*8u;visits=visitor_calls;
        iq4_de_after_stock_draw_74(&call);assert(visitor_calls==visits);
    }
    corrupt_table=0;pins_valid=0;visits=visitor_calls;iq4_de_after_stock_draw_74(&call);assert(visitor_calls==visits);pins_valid=1;
    call.return_pc--;iq4_de_after_stock_draw_74(&call);assert(visitor_calls==visits);call.return_pc++;
    call.args[8]+=8;iq4_de_after_stock_draw_74(&call);assert(visitor_calls==visits);call.args[8]-=8;
    call.caller_fp+=16;iq4_de_after_stock_draw_74(&call);assert(visitor_calls==visits);call.caller_fp-=16;
    lv[0x138]=1;iq4_de_after_stock_draw_74(&call);assert(visitor_calls==visits);lv[0x138]=0;
    store32(lv,0x1b8,1);iq4_de_after_stock_draw_74(&call);assert(visitor_calls==visits);store32(lv,0x1b8,0);
    storeptr(manager,0x108,(uintptr_t)surface);iq4_de_after_stock_draw_74(&call);assert(visitor_calls==visits);storeptr(manager,0x108,(uintptr_t)surface+0x58);
    /* Classify a tiny base/HDMI object before accessing LCD subobject fields. */
    _Alignas(8) uint8_t tiny[8]={0};storeptr(tiny,0,0xb7b780);storeptr(stack,0x30,(uintptr_t)tiny);call.args[0]=(uintptr_t)tiny;
    iq4_de_after_stock_draw_74(&call);assert(visitor_calls==visits);
    storeptr(tiny,0,0xb7c990);iq4_de_after_stock_draw_74(&call);assert(visitor_calls==visits);
    ++groups;
}
int main(void) {
    uint8_t *source=malloc(SRC_BYTES),*lcd_all=malloc(LCD_BYTES+128u),*preview=malloc(REF_BYTES),*saved_preview=malloc(REF_BYTES);
    assert(source&&lcd_all&&preview&&saved_preview);memset(source,0x6a,SRC_BYTES);memset(lcd_all,0xbe,LCD_BYTES+128u);
    uint8_t *lcd=lcd_all+64;pattern(preview);memcpy(saved_preview,preview,REF_BYTES);
    direct_tests(source,lcd,preview);native_capture_tests(source,lcd,preview);
    for(unsigned i=0;i<SRC_BYTES;++i)assert(source[i]==0x6a);
    assert(!memcmp(preview,saved_preview,REF_BYTES));
    for(unsigned i=0;i<64;++i)assert(lcd_all[i]==0xbe&&lcd_all[LCD_BYTES+64u+i]==0xbe);
    free(saved_preview);free(preview);free(lcd_all);free(source);
    printf("PASS %u display groups: exact LCD byte order, fullframe+pan/zoom mapping, truncated written rows, clip/canary/source identity, mask priority, native owner/pin/provenance rejection\n",groups);
    return 0;
}
