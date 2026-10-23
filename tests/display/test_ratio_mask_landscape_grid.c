#define main old_main
#include "test_ratio_mask_landscape_zoom.c"
#undef main
#include "tools/firmware/ratio_grid_77/grid.h"
static unsigned bounds_calls,dispatch_calls;
static F1Rect16 actual_bounds,actual_clip;
static uintptr_t actual_target;
uintptr_t iq4_grid_fixture_bounds_77(void*g,const F1Rect16*r){
 ++bounds_calls;actual_bounds=*r;memcpy((unsigned char*)g+0x28,r,sizeof *r);return 0x123456;
}
unsigned iq4_grid_fixture_dispatch_77(void*g,void*s,const F1Rect16*p,const F1Rect16*c,unsigned f,uintptr_t t){
 (void)g;(void)s;(void)p;assert(f==1);++dispatch_calls;actual_clip=*c;actual_target=t;return 0x59;
}
extern void iq4_grid_fixture_publish_77(uintptr_t,uintptr_t,uintptr_t,uintptr_t,unsigned,const Iq4GridGeometry77*,const F1Rect16*);
extern void iq4_grid_fixture_clear_77(void);
static unsigned newgroups;
static int in(const F1Rect16*r,int x,int y){return x>=r->x&&y>=r->y&&x<(int64_t)r->x+r->w&&y<(int64_t)r->y+r->h;}
static void frame_geometry(void){
 unsigned src,m,z,pan;for(src=0;src<3;src++)for(m=1;m<=8;m++)for(z=1;z<=4;z++)for(pan=0;pan<3;pan++){
 F1Facts16 f=base();Iq4GridGeometry77 g;F1Plan16 p;
 f.engine_w=14204;f.engine_h=10652;f.normal_scale_bits=bits(22);f.scale_bits=bits(22.0f/z);
 f.roi=rect((f.engine_w-f.engine_w/(int)z)*(int)pan/2,(f.engine_h-f.engine_h/(int)z)*(int)pan/2,f.engine_w/(int)z,f.engine_h/(int)z);
 if(src){f.requested_w=f.locked_w=f.source_w=1024;f.requested_h=768;f.locked_h=f.source_h=src==1?764:768;f.stride=3072;}
 project(&f);assert(iq4_ratio_grid_geometry_77(&f,m,&g));assert(iq4_f1_plan_16(&f,m,&p)==F1_DRAW16);
 /* This independent pixel partition must hold even when no composition edge
  * is visible. A clipped viewport substituted as full grid fails here. */
 for(int y=0;y<480;y+=7)for(int x=0;x<800;x+=7)
  assert(marked(&p,x,y)==(in(&g.written,x,y)&&!in(&g.full,x,y)));
 if(z==4&&pan==1)assert(g.full.w>g.written.w||g.full.h>g.written.h);
 ++newgroups;
 }
 F1Facts16 f=base();Iq4GridGeometry77 g;f.rotation=90;assert(!iq4_ratio_grid_geometry_77(&f,1,&g));
 f=base();assert(!iq4_ratio_grid_geometry_77(&f,0,&g));f.roi.w=0;assert(!iq4_ratio_grid_geometry_77(&f,1,&g));newgroups+=3;
}
static void cache_and_dispatch(void){
 _Alignas(8) unsigned char grid[0x200]={0},lv[8]={0},surf[8]={0};
 F1Rect16 parent=rect(10,20,790,460),original=rect(0,0,1280,960),clip=rect(0,0,800,480);
 Iq4GridGeometry77 g={rect(-200,40,1200,400),rect(20,0,700,479)};
 sptr(grid,0,0xba6540);sptr(grid,8,(uintptr_t)lv);mode=1;
 iq4_grid_fixture_publish_77(0x1110,(uintptr_t)lv,(uintptr_t)grid,(uintptr_t)surf,mode,&g,&parent);
 assert(iq4_ratio_grid_bounds_77(grid,&original,0x1110)==0x123456);
 assert(actual_bounds.x==-210&&actual_bounds.y==20&&actual_bounds.w==1200&&actual_bounds.h==400);
 assert(iq4_ratio_grid_dispatch_77(grid,surf,&parent,&clip,1,0x4abd24)==0x59);
 assert(actual_clip.x==20&&actual_clip.y==40&&actual_clip.w==700&&actual_clip.h==400);++newgroups;
 /* Non-grid/foreign target, surface, parent, policy and untrusted bounds pass
  * every original argument through; no arbitrary widget is dereferenced. */
 unsigned prev=dispatch_calls;
 assert(iq4_ratio_grid_dispatch_77((void*)1,surf,&parent,&clip,1,0x1234)==0x59);assert(actual_target==0x1234&&!memcmp(&clip,&actual_clip,sizeof clip));
 assert(iq4_ratio_grid_dispatch_77(grid,(void*)1,&parent,&clip,1,0x4abd24)==0x59);assert(!memcmp(&clip,&actual_clip,sizeof clip));
 F1Rect16 other=parent;other.x++;
 assert(iq4_ratio_grid_dispatch_77(grid,surf,&other,&clip,1,0x4abd24)==0x59);assert(!memcmp(&clip,&actual_clip,sizeof clip));
 mode=0;assert(iq4_ratio_grid_dispatch_77(grid,surf,&parent,&clip,1,0x4abd24)==0x59);assert(!memcmp(&clip,&actual_clip,sizeof clip));mode=1;
 assert(dispatch_calls==prev+4);newgroups+=4;
 /* Wrong stack or a second bounds call cannot consume a past-frame cache. */
 assert(iq4_ratio_grid_bounds_77(grid,&original,0x1110)==0x123456);assert(!memcmp(&actual_bounds,&original,sizeof original));
 iq4_grid_fixture_publish_77(0x1110,(uintptr_t)lv,(uintptr_t)grid,(uintptr_t)surf,mode,&g,&parent);
 iq4_ratio_grid_bounds_77(grid,&original,0x1120);assert(!memcmp(&actual_bounds,&original,sizeof original));newgroups+=2;
 /* Entire sensor composition outside viewport: no wrong recentered grid. */
 g.full=rect(1200,1200,100,100);iq4_grid_fixture_publish_77(0x1110,(uintptr_t)lv,(uintptr_t)grid,(uintptr_t)surf,mode,&g,&parent);
 iq4_ratio_grid_bounds_77(grid,&original,0x1110);prev=dispatch_calls;
 assert(iq4_ratio_grid_dispatch_77(grid,surf,&parent,&clip,1,0x4abd24)==0&&dispatch_calls==prev);++newgroups;
 iq4_grid_fixture_clear_77();iq4_ratio_grid_dispatch_77(grid,surf,&parent,&clip,1,0x4abd24);assert(dispatch_calls==prev+1);++newgroups;
}
static void grid_ingress(void){
 _Alignas(16) unsigned char stack[0x170]={0};_Alignas(8) unsigned char lv[0x1310]={0};
 _Alignas(8) unsigned char surface[0x188]={0},draw[8]={0},engine[0x60]={0},manager[0x110]={0};
 _Alignas(8) unsigned char grid[0x200]={0};F1Rect16 parent=rect(0,0,800,480);
 unsigned char before[sizeof stack],lv_before[sizeof lv];
 unsigned char *source=malloc(640*480*3),*screen=malloc(800*480*4);F1Call16 c={0};
 assert(source&&screen);memset(source,23,640*480*3);memset(screen,100,800*480*4);
 sptr(lv,0,0xb9a9d8);sptr(lv,0xb0,(uintptr_t)manager);sptr(lv,0x188,(uintptr_t)source);
 s32(lv,0x190,bits(1));s32(lv,0x194,bits(2));
 sptr(manager,0,0xb8f358);sptr(manager,0x108,(uintptr_t)surface+0x58);
 sptr(surface,0,0xb7cf90);sptr(surface,0x58,0xb7cfc0);sptr(surface,8,(uintptr_t)draw);
 sptr(draw,0,0xb7b7d8);s32(surface,0x14,800);s32(surface,0x18,480);
 sr(surface,0x20,rect(0,0,800,480));sptr(surface,0x38,(uintptr_t)screen);
 sptr(stack,0x30,(uintptr_t)surface);sptr(stack,0x38,(uintptr_t)lv);sptr(stack,0x168,(uintptr_t)engine);
 s32(engine,4,1280);s32(engine,8,960);s32(engine,0x58,640);s32(engine,0x5c,480);
 sr(stack,0xa0,rect(0,240,640,480));s32(stack,0xb8,640);s32(stack,0xbc,480);
 s32(stack,0xc4,640);s32(stack,0xc8,480);s32(stack,0xcc,1920);sptr(stack,0xd0,(uintptr_t)source);
 sr(stack,0x110,rect(0,0,800,480));sr(stack,0x128,rect(0,0,800,480));sr(stack,0xf8,rect(80,0,640,480));
 c.caller_sp=c.caller_fp=(uintptr_t)stack;c.return_pc=0x51ddd0;
 c.args[0]=(uintptr_t)surface;c.args[1]=(uintptr_t)stack+0x110;c.args[4]=(uintptr_t)stack+0xc0;
 c.args[6]=(uintptr_t)stack+0x128;c.args[8]=(uintptr_t)stack+0xf8;
 sptr(lv,0xd48,(uintptr_t)grid);sptr(grid,0,0xba6540);sptr(grid,8,(uintptr_t)lv);sptr(stack,0x28,(uintptr_t)&parent);
 opacity=0;
 memcpy(before,stack,sizeof stack);memcpy(lv_before,lv,sizeof lv);mode=4;fill_count=0;
 iq4_f1_after_stock_draw_16(&c);assert(fill_count==0);
 F1Rect16 orig=rect(0,0,1280,960);iq4_ratio_grid_bounds_77(grid,&orig,(uintptr_t)stack);
 assert(actual_bounds.x==240&&actual_bounds.y==-240&&actual_bounds.w==960&&actual_bounds.h==960);
 assert(iq4_ratio_grid_dispatch_77(grid,surface,&parent,&parent,1,0x4abd24)==0x59);
 assert(actual_clip.x==240&&actual_clip.y==0&&actual_clip.w==480&&actual_clip.h==480);
 assert(!memcmp(stack,before,sizeof stack)&&!memcmp(lv,lv_before,sizeof lv));
 for(size_t n=0;n<640*480*3;n++)assert(source[n]==23);
 ++newgroups;mode=0;fill_count=0;iq4_f1_after_stock_draw_16(&c);assert(fill_count==0);++newgroups;
 /* Mask Off and opacity zero must still hide the sensor area outside the
  * selected digital format. Neither the source nor native objects are edited. */
 digital_mode132=2;mode=0;opacity=0;
 s32(engine,4,14204);s32(engine,8,10652);
 sr(stack,0xa0,rect(0,0,14204,10652));
 s32(lv,0x190,bits(6388.f/480));s32(lv,0x194,bits(22));
 F1Facts16 f=base();f.destination=rect(-134,-160,1067,800);project(&f);
 sr(stack,0x110,f.destination);sr(stack,0xf8,f.projected);
 memcpy(before,stack,sizeof stack);memcpy(lv_before,lv,sizeof lv);
 fill_count=0;iq4_f1_after_stock_draw_16(&c);assert(fill_count>0);
 for(unsigned i=0;i<fill_count;++i)assert(fill_alpha132[i]==255);
 unsigned outer=fill_count;
 opacity=65;mode=4;fill_count=0;iq4_f1_after_stock_draw_16(&c);assert(fill_count>outer);
 for(unsigned i=0;i<outer;++i)assert(fill_alpha132[i]==255);
 for(unsigned i=outer;i<fill_count;++i)assert(fill_alpha132[i]==166);
 assert(!memcmp(stack,before,sizeof stack)&&!memcmp(lv,lv_before,sizeof lv));
 for(size_t n=0;n<640*480*3;n++)assert(source[n]==23);
 digital_mode132=0;mode=0;iq4_grid_fixture_clear_77();newgroups+=2;
 free(source);free(screen);
}
static void panorama_exact(void){
 F1Facts16 f=base();Iq4GridGeometry77 g;F1Plan16 p;
 assert(iq4_ratio_grid_geometry_77(&f,8,&g));
 assert(g.full.x==80&&g.full.y==127&&g.full.w==640&&g.full.h==225);
 assert(iq4_f1_plan_16(&f,8,&p)==F1_DRAW16&&p.count==2);
 assert(p.bands[0].y==0&&p.bands[0].h==127);
 assert(p.bands[1].y==352&&p.bands[1].h==128);
 assert(iq4_f1_plan_16(&f,9,&p)==F1_BAD_MODE16);
 /* Exercise actual native bounds/paint dispatch, not geometry alone. */
 _Alignas(8) unsigned char grid[0x200]={0},lv[8]={0},surf[8]={0};
 F1Rect16 parent=rect(0,0,800,480),original=rect(80,0,640,480);
 sptr(grid,0,0xba6540);sptr(grid,8,(uintptr_t)lv);mode=8;
 iq4_grid_fixture_publish_77(0x1210,(uintptr_t)lv,(uintptr_t)grid,(uintptr_t)surf,mode,&g,&parent);
 assert(iq4_ratio_grid_bounds_77(grid,&original,0x1210)==0x123456);
 assert(!memcmp(&actual_bounds,&g.full,sizeof actual_bounds));
 assert(iq4_ratio_grid_dispatch_77(grid,surf,&parent,&parent,1,0x4abd24)==0x59);
 assert(!memcmp(&actual_clip,&g.full,sizeof actual_clip));
 mode=0;iq4_grid_fixture_clear_77();
 ++newgroups;
}
static void landscape_exact(void){
 F1Facts16 f=base();Iq4GridGeometry77 g;F1Plan16 p;
 for(unsigned m=5;m<=6;++m){
  assert(iq4_ratio_grid_geometry_77(&f,m,&g));
  int w=m==5?600:560,x=m==5?100:120,bar=m==5?20:40;
  assert(g.full.x==x&&g.full.y==0&&g.full.w==w&&g.full.h==480&&g.full.w>g.full.h);
  assert(iq4_f1_plan_16(&f,m,&p)==F1_DRAW16&&p.count==2);
  assert(p.bands[0].x==80&&p.bands[0].y==0&&p.bands[0].w==bar&&p.bands[0].h==480);
  assert(p.bands[1].x==x+w&&p.bands[1].y==0&&p.bands[1].w==bar&&p.bands[1].h==480);
  ++newgroups;
 }
}
static void digital_formats132(void){
 const Iq4ZoomRect132 expected[3]={{1278,946,11648,8760},{2316,2132,9572,6388},{3978,3250,6248,4152}};
 for(unsigned d=1;d<=3;++d){
  digital_mode132=d;Iq4ZoomRect132 crop;assert(iq4_digital_zoom_frame_132(d,14204,10652,&crop));
  assert(!memcmp(&crop,&expected[d-1],sizeof crop));
  F1Facts16 f=base();f.engine_w=14204;f.engine_h=10652;f.roi=rect(0,0,14204,10652);
  float scale=(float)crop.h/480;float sx=(float)crop.w/800;if(sx>scale)scale=sx;
  int width=(int)(14204.f/scale),height=(int)(10652.f/scale);
  int x=width>800?(800-width)/2:0,y=height>480?(480-height)/2:0;
  if(width<800)x+=(800-width)/2;if(height<480)y+=(480-height)/2;
  f.destination=rect(x,y,width,height);project(&f);f.scale_bits=bits(scale);f.normal_scale_bits=bits(22);
  for(unsigned m=0;m<=8;++m){Iq4GridGeometry77 g;F1Plan16 p;
   assert(iq4_ratio_grid_geometry_77(&f,m,&g));assert(iq4_f1_plan_16(&f,m,&p)==F1_DRAW16);
   if(!m){assert(abs(g.full.h-480)<=2);assert(abs(g.full.w-(int)((float)crop.w/scale))<=2);
    assert(abs(2*g.full.x+g.full.w-800)<=3&&abs(2*g.full.y+g.full.h-480)<=3);}
   for(int py=0;py<480;py+=7)for(int px=0;px<800;px+=7)
    assert(marked(&p,px,py)==(in(&g.written,px,py)&&!in(&g.full,px,py)));
   ++newgroups;
  }
 }
 _Alignas(8) unsigned char grid[0x200]={0},lv[8]={0},surface[8]={0};
 F1Rect16 parent=rect(0,0,800,480),original=rect(0,0,800,480);
 Iq4GridGeometry77 g={rect(40,0,720,480),original};
 sptr(grid,0,0xba6540);sptr(grid,8,(uintptr_t)lv);mode=0;digital_mode132=2;
 iq4_grid_fixture_publish_77(0x1410,(uintptr_t)lv,(uintptr_t)grid,(uintptr_t)surface,0,&g,&parent);
 iq4_ratio_grid_bounds_77(grid,&original,0x1410);assert(!memcmp(&actual_bounds,&g.full,sizeof actual_bounds));
 digital_mode132=3;unsigned before=dispatch_calls;
 iq4_ratio_grid_dispatch_77(grid,surface,&parent,&original,1,0x4abd24);
 assert(dispatch_calls==before+1&&!memcmp(&actual_clip,&original,sizeof original));
 digital_mode132=0;mode=1;iq4_grid_fixture_clear_77();newgroups+=2;
}
int main(void){int r=old_main();assert(r==0);frame_geometry();cache_and_dispatch();grid_ingress();landscape_exact();panorama_exact();digital_formats132();
 printf("{\"grid_groups\":%u,\"bounds_calls\":%u,\"dispatch_calls\":%u}\n",newgroups,bounds_calls,dispatch_calls);return 0;}
