#include "display.h"
#include <string.h>

_Static_assert(sizeof(F1Call16)==96&&offsetof(F1Call16,caller_sp)==0x48&&
               offsetof(F1Call16,return_pc)==0x58,"exact 74 wrapper capture layout");
#define RECT_VT ((uintptr_t)0xb73b98)
#define LCD_SURFACE_VT ((uintptr_t)0xb7cf90)
#define LCD_SCREEN_VT ((uintptr_t)0xb7cfc0)
#define DRAW_VT ((uintptr_t)0xb7b7d8)
#define LV_VT ((uintptr_t)0xb9a9d8)

static int disjoint(uintptr_t a,uint64_t an,uintptr_t b,uint64_t bn) {
    if(!a||!b||!an||!bn||an>UINTPTR_MAX-a||bn>UINTPTR_MAX-b)return 0;
    return a+an<=b||b+bn<=a;
}
int iq4_de_display_map_74(const F1Facts16 *f,Iq4DeDisplayMap74 *out) {
    F1Plan16 validated;float sx,sy,scale;int32_t sw,sh,xskip=0,yskip=0;
    Iq4DeDisplayMap74 map;
    if(!f||!out||f->animation_active||iq4_f1_plan_16(f,1,&validated)!=F1_DRAW16)return 0;
    /* Exactly the 476e6c fit, then 47552c's four binary32 truncations. The
     * plan's mask bands are ignored; it validates the original LCD write. */
    sx=(float)f->destination.w/(float)f->source_w;
    sy=(float)f->destination.h/(float)f->source_h;scale=sx<sy?sx:sy;
    map.written=f->projected;sw=f->source_w;sh=f->source_h;
    if(map.written.x<f->clip.x) {
        xskip=(int32_t)((float)(f->clip.x-map.written.x)/scale);
        sw-=xskip;map.written.x=f->clip.x;
    }
    if(map.written.y<f->clip.y) {
        yskip=(int32_t)((float)(f->clip.y-map.written.y)/scale);
        sh-=yskip;map.written.y=f->clip.y;
    }
    if((float)map.written.x+(float)sw*scale>(float)(f->clip.x+f->clip.w))
        sw=(int32_t)((float)(f->clip.x+f->clip.w-map.written.x)/scale);
    if((float)map.written.y+(float)sh*scale>(float)(f->clip.y+f->clip.h))
        sh=(int32_t)((float)(f->clip.y+f->clip.h-map.written.y)/scale);
    map.written.w=(int32_t)((float)sw*scale);map.written.h=(int32_t)((float)sh*scale);
    map.skip_x=(uint32_t)xskip;map.skip_y=(uint32_t)yskip;
    map.samples_w=(uint32_t)sw;map.samples_h=(uint32_t)sh;
    *out=map;return 1;
}

int iq4_de_display_apply_74(const F1Facts16 *f,const uint8_t *rgb,
                          uint32_t w,uint32_t h,uint32_t stride,uint32_t opacity) {
    Iq4DeDisplayMap74 map;uint64_t bytes,delta,tolerance;uint32_t x,y;
    uint8_t *lcd;
    if(!f||!rgb||!w||!h||w>3840u||h>3840u||stride!=w*3u||opacity>100u||
       !iq4_de_display_map_74(f,&map))return 0;
    bytes=(uint64_t)stride*h;
    if(!disjoint((uintptr_t)rgb,bytes,f->surface_pixels,800u*480u*4u)||
       !disjoint((uintptr_t)rgb,bytes,f->source_pixels,(uint64_t)f->stride*f->source_h)||
       !disjoint((uintptr_t)f,sizeof *f,f->surface_pixels,800u*480u*4u))return 0;
    /* A complete frame may round a short edge by one preview pixel. Larger
     * aspect disagreement indicates a crop/rotation and hides the reference. */
    {uint64_t a=(uint64_t)w*(uint32_t)f->engine_h,b=(uint64_t)h*(uint32_t)f->engine_w;
     delta=a>b?a-b:b-a;tolerance=f->engine_w>f->engine_h?(uint32_t)f->engine_w:(uint32_t)f->engine_h;}
    if(delta>tolerance)return 0;
    if(!opacity)return 1;
    /* The validated LCD is at most 800 pixels wide. Keep exact original
     * integer rounding, but compute each horizontal mapping only once. */
    uint32_t columns[800],rows[480];
    if(map.written.w<1||map.written.w>800||map.written.h<1||map.written.h>480)return 0;
    for(x=0;x<(uint32_t)map.written.w;++x) {
        uint64_t sample_x=map.skip_x+(uint64_t)x*map.samples_w/(uint32_t)map.written.w;
        uint64_t sensor_x=(uint64_t)(uint32_t)f->roi.x*(uint32_t)f->source_w+sample_x*(uint32_t)f->roi.w;
        columns[x]=(uint32_t)(sensor_x*w/((uint64_t)(uint32_t)f->engine_w*(uint32_t)f->source_w));
        if(columns[x]>=w)return 0;
    }
    for(y=0;y<(uint32_t)map.written.h;++y) {
        uint64_t sample_y=map.skip_y+(uint64_t)y*map.samples_h/(uint32_t)map.written.h;
        uint64_t sensor_y=(uint64_t)(uint32_t)f->roi.y*(uint32_t)f->source_h+sample_y*(uint32_t)f->roi.h;
        rows[y]=(uint32_t)(sensor_y*h/((uint64_t)(uint32_t)f->engine_h*(uint32_t)f->source_h));
        if(rows[y]>=h)return 0;
    }
    lcd=(uint8_t*)f->surface_pixels;
    for(y=0;y<(uint32_t)map.written.h;++y) {
        uint32_t py=rows[y];
        for(x=0;x<(uint32_t)map.written.w;++x) {
            uint32_t px=columns[x];
            const uint8_t *reference=rgb+(size_t)py*stride+(size_t)px*3u;
            uint8_t *destination=lcd+4u*((size_t)(map.written.y+(int32_t)y)*800u+
                                        (size_t)(map.written.x+(int32_t)x));
            /* Proven native memory order is A,R,G,B. Preserve alpha exactly;
             * code-value alpha blending is display reference opacity only. */
            for(unsigned channel=0;channel<3;++channel)
                destination[channel+1]=(uint8_t)((opacity*reference[channel]+
                                  (100u-opacity)*destination[channel+1]+50u)/100u);
        }
    }
    return 1;
}

static uint32_t u32(uintptr_t p) {uint32_t v;memcpy(&v,(const void*)p,4);return v;}
#ifdef IQ4_DE_DISPLAY_HOST74
extern uintptr_t de_display_test_table_word_74(uintptr_t);
extern int de_display_test_pins_74(void);
#endif
static uintptr_t ptr(uintptr_t p) {
    uintptr_t v;
#ifdef IQ4_DE_DISPLAY_HOST74
    if((p>=0xb7cf80&&p<0xb7cfe0)||(p>=0xb7b7c8&&p<0xb7b7f8))
        return de_display_test_table_word_74(p);
#endif
    memcpy(&v,(const void*)p,sizeof v);return v;
}
static int lcd_tables(void) {
    static const uintptr_t lcd[12]={0,0xb7d030,0x485e54,0x485eb4,0x4865a0,0x486da4,
        UINTPTR_MAX-0x57,0xb7d030,0x485eac,0x485edc,0x486738,0x486db8};
    static const uintptr_t draw[6]={0,0xb7b7b8,0x47e798,0x47f378,0x47ee78,0x47e9d0};
    for(unsigned i=0;i<12;++i)if(ptr(0xb7cf80+i*8)!=lcd[i])return 0;
    for(unsigned i=0;i<6;++i)if(ptr(0xb7b7c8+i*8)!=draw[i])return 0;
    return 1;
}
#ifndef IQ4_DE_DISPLAY_HOST74
#include "display_pins.h"
#endif
static int code_pins(void) {
#ifdef IQ4_DE_DISPLAY_HOST74
    return de_display_test_pins_74();
#else
    static unsigned checked,allowed;
    if(!checked) {
        checked=1;allowed=1;
        for(size_t i=0;i<sizeof de_display_pins_74/sizeof *de_display_pins_74;++i)
            if(memcmp((void*)de_display_pins_74[i].va,de_display_pins_74[i].data,de_display_pins_74[i].bytes)) {allowed=0;break;}
    }
    return (int)allowed;
#endif
}
static F1Rect16 rect(uintptr_t p) {F1Rect16 r;memcpy(&r,(const void*)p,sizeof r);return r;}
static int facts(const F1Call16 *c,F1Facts16 *f) {
    uintptr_t s,lv,surface,engine,draw,manager,provider;
    if(!c||!f)return 0;
#include "facts_body.inc"
}
static int visit(void *context,const uint8_t *rgb,uint32_t w,uint32_t h,uint32_t stride,uint32_t opacity) {
    return iq4_de_display_apply_74((const F1Facts16*)context,rgb,w,h,stride,opacity);
}
void iq4_de_after_stock_draw_74(const F1Call16 *c) {
    F1Facts16 f;Iq4DeDisplayMap74 map;
    if(!facts(c,&f)||!iq4_de_display_map_74(&f,&map))return;
    (void)iq4_de_preview_visit_on_ui_74(visit,&f);
}
