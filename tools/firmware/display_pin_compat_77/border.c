#include "../f4_quick_control_62/ui.h"
#include "../../../src/display/ratio_mask_display.h"
#include <string.h>
/* 3px screen edges, no allocation and no borrowed source image retained.
 * Restoring only still-red pixels preserves later paint of a different
 * colour. An identical red replacement is indistinguishable. */
enum { WIDTH=800,HEIGHT=480,THICK=3,EDGE_PIXELS=2*WIDTH*THICK+2*(HEIGHT-2*THICK)*THICK };
static struct {uintptr_t lv,manager,surface,pixels,source;uint64_t source_bytes;unsigned ready;} frame;
static struct {uintptr_t lv,manager,surface,pixels,source;uint64_t source_bytes;
 uint32_t old[EDGE_PIXELS],red;unsigned live;} saved;
static uintptr_t ptr(uintptr_t p){uintptr_t v;memcpy(&v,(void*)p,8);return v;}
static uint32_t u32(uintptr_t p){uint32_t v;memcpy(&v,(void*)p,4);return v;}
static F1Rect16 rect(uintptr_t p){F1Rect16 r;memcpy(&r,(void*)p,sizeof r);return r;}
static int aligned(uintptr_t p){return p>=4096&&!(p&7);}
static int disjoint(uintptr_t a,uint64_t an,uintptr_t b,uint64_t bn){return a&&b&&an&&bn&&an<=UINTPTR_MAX-a&&bn<=UINTPTR_MAX-b&&(a+an<=b||b+bn<=a);}
#ifdef IQ4_F4_BORDER_HOST62
extern int border_test_pins(void);
extern void border_test_fill(void*,const F1Rect16*,const F1Rect16*,const F1Color16*);
static int pins(void){return border_test_pins();}
#else
#include "../f4_quick_control_62/border_pins.h"
#include "pins_compat.h"
static int pins(void){static unsigned checked,good;if(!checked){checked=1;good=1;for(unsigned i=0;i<sizeof border_pins62/sizeof*border_pins62;++i){const BorderPin62*p=&border_pins62[i];if(!iq4_display_border_pin_77(p->va,(void*)p->va,p->bytes,p->length)){good=0;break;}}}return good;}
#endif
static int surface_valid(uintptr_t lv,uintptr_t manager,uintptr_t surface,uintptr_t pixels,uintptr_t source,uint64_t source_bytes){
 if(!aligned(lv)||!aligned(manager)||!aligned(surface)||!aligned(pixels)||
    lv!=(uintptr_t)iq4_f4_current_lv_on_ui_62()||manager!=(uintptr_t)iq4_f4_current_manager_on_ui_62()||
    ptr(lv)!=0xb9a9d8||ptr(lv+0xb0)!=manager||ptr(manager)!=0xb8f358||
    ptr(manager+0x108)!=surface+0x58||ptr(surface)!=0xb7cf90||ptr(surface+0x58)!=0xb7cfc0||
    u32(surface+0x14)!=WIDTH||u32(surface+0x18)!=HEIGHT||ptr(surface+0x38)!=pixels)return 0;
 uintptr_t draw=ptr(surface+8);F1Rect16 b=rect(surface+0x20);
 return aligned(draw)&&ptr(draw)==0xb7b7d8&&b.vt==0xb73b98&&b.x==0&&b.y==0&&b.w==WIDTH&&b.h==HEIGHT&&
        disjoint(pixels,WIDTH*HEIGHT*4u,source,source_bytes);
}
/* Snapshot order is top, bottom, then left and right for each inner row. */
static inline void restore_run(uint32_t *dst,const uint32_t *old,unsigned n){
 for(unsigned j=0;j<n;++j)if(dst[j]==saved.red)dst[j]=old[j];
}
static void save_edges(const uint32_t *pixels){
 const unsigned flat=WIDTH*THICK;
 memcpy(saved.old,pixels,flat*sizeof(*pixels));
 memcpy(saved.old+flat,pixels+(HEIGHT-THICK)*WIDTH,flat*sizeof(*pixels));
 uint32_t *old=saved.old+2*flat;
 for(unsigned row=THICK;row<HEIGHT-THICK;++row,old+=2*THICK){
  const uint32_t *p=pixels+row*WIDTH;
  for(unsigned j=0;j<THICK;++j){
   old[j]=p[j];
   old[THICK+j]=p[WIDTH-THICK+j];
  }
 }
}
void iq4_f4_border_restore_on_ui_62(void){
 if(!saved.live)return;
 saved.live=0;
 if(!pins()||!surface_valid(saved.lv,saved.manager,saved.surface,saved.pixels,saved.source,saved.source_bytes))return;
 uint32_t *pixels=(uint32_t*)saved.pixels;
 const unsigned flat=WIDTH*THICK;
 restore_run(pixels,saved.old,flat);
 restore_run(pixels+(HEIGHT-THICK)*WIDTH,saved.old+flat,flat);
 const uint32_t *old=saved.old+2*flat;
 for(unsigned row=THICK;row<HEIGHT-THICK;++row,old+=2*THICK){
  uint32_t *p=pixels+row*WIDTH;
  restore_run(p,old,THICK);
  restore_run(p+WIDTH-THICK,old+THICK,THICK);
 }
}
void iq4_f4_border_cleanup_on_ui_62(void){iq4_f4_border_restore_on_ui_62();frame.ready=0;}
static int call_valid(const F1Call16*c,uintptr_t*lv,uintptr_t*manager,uintptr_t*surface,uintptr_t*pixels,uintptr_t*source,uint64_t*bytes){
 if(!c||!pins())return 0;uintptr_t s=c->caller_sp;
 if(c->return_pc!=0x51ddd0||!s||(s&15)||c->caller_fp!=s||
 c->args[1]!=s+0x110||c->args[4]!=s+0xc0||c->args[6]!=s+0x128||c->args[8]!=s+0xf8||c->args[2]||c->args[3]||c->args[7])return 0;
 *lv=ptr(s+0x38);*surface=ptr(s+0x30);
 /* Stock draw also receives base and non-LCD surfaces. Only the first
  * word belongs to every object passed through this hook. */
 if(!aligned(*lv)||!aligned(*surface)||*surface!=c->args[0]||
    *lv!=(uintptr_t)iq4_f4_current_lv_on_ui_62()||ptr(*lv)!=0xb9a9d8||
    ptr(*surface)!=0xb7cf90)return 0;
 *manager=ptr(*lv+0xb0);*pixels=ptr(*surface+0x38);*source=ptr(s+0xd0);
 uint32_t w=u32(s+0xc4),h=u32(s+0xc8),stride=u32(s+0xcc);
 if(u32(s+0xc0)!=0||!w||!h||w>65535||h>65535||stride!=w*3||*source!=ptr(*lv+0x188))return 0;
 *bytes=(uint64_t)stride*h;
 return surface_valid(*lv,*manager,*surface,*pixels,*source,*bytes);
}
void iq4_f4_before_stock_draw_62(const F1Call16*c){
 uintptr_t lv,m,s,p,source;uint64_t bytes;
 if(call_valid(c,&lv,&m,&s,&p,&source,&bytes))iq4_f4_border_restore_on_ui_62();
}
void iq4_f4_after_stock_draw_62(const F1Call16*c){
 uintptr_t lv,m,s,p,source;uint64_t bytes;frame.ready=0;
 if(!call_valid(c,&lv,&m,&s,&p,&source,&bytes))return;
 frame.lv=lv;frame.manager=m;frame.surface=s;frame.pixels=p;frame.source=source;frame.source_bytes=bytes;frame.ready=1;
}
void iq4_f4_after_composite_62(const F1Call16*c){
 if(!c||!frame.ready||!pins())return;uintptr_t sp=c->caller_sp;
 /* Manager normal paint epilogue, after every widget/dialog/overlay draw.
  * This site also runs when only a toolbar or popup was redrawn. */
 if(c->return_pc!=0x4e3610||!sp||(sp&15)||c->caller_fp!=sp||c->args[0]!=sp+0x30||
    ptr(sp+0x28)!=frame.manager||ptr(sp+0x148)!=frame.surface)return;
 uintptr_t lv=frame.lv,m=frame.manager,s=frame.surface,p=frame.pixels,source=frame.source;uint64_t bytes=frame.source_bytes;
 if(!surface_valid(lv,m,s,p,source,bytes))return;
 iq4_f4_border_restore_on_ui_62();
 if(iq4_f4_recording_active_on_ui_62()!=1)return;
 /* Draw the whole LCD boundary, independent of Ratio Mask, pan or rotation.
  * Only the exact LCD allocation is read/written; source ranges are disjoint. */
 saved.lv=lv;saved.manager=m;saved.surface=s;saved.pixels=p;saved.source=source;saved.source_bytes=bytes;
 uint32_t *pixels=(uint32_t*)p;
 save_edges(pixels);
 static const F1Rect16 clip={0xb73b98,0,0,WIDTH,HEIGHT};
 static const F1Rect16 bands[4]={{0xb73b98,0,0,WIDTH,THICK},{0xb73b98,0,HEIGHT-THICK,WIDTH,THICK},
  {0xb73b98,0,THICK,THICK,HEIGHT-2*THICK},{0xb73b98,WIDTH-THICK,THICK,THICK,HEIGHT-2*THICK}};
 static const F1Color16 red={255,230,32,32};
 for(unsigned i=0;i<4;++i){
#ifdef IQ4_F4_BORDER_HOST62
  border_test_fill((void*)s,&bands[i],&clip,&red);
#else
  ((void(*)(void*,const F1Rect16*,const F1Rect16*,const F1Color16*))0x46f370)((void*)s,&bands[i],&clip,&red);
#endif
 }
 /* Native solid Draw copies the exact Color word; retain the real result,
  * avoiding any assumption about host pixel byte order or screen channels. */
 saved.red=pixels[0];saved.live=1;
}
