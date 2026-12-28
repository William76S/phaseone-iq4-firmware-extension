#define IQ4_F1_DISPLAY16_HOST
#define IQ4_PC_TEST_NATIVE
#include "../ratio_landscape_78/display.c"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

static unsigned mode,opacity=65,draws;static int pins_ok=1,torn;
static unsigned char lv[0x1310] __attribute__((aligned(16)));
static unsigned char control[0xd0] __attribute__((aligned(16)));
static unsigned char group[0x200] __attribute__((aligned(16)));
static unsigned char screen[800*480*4];
static F1Rect16 lastclip;
static void setptr(void *p,size_t o,uintptr_t v){memcpy((char*)p+o,&v,8);}
static void set32(void *p,size_t o,uint32_t v){memcpy((char*)p+o,&v,4);}
static uint32_t fbits(float f){uint32_t r;memcpy(&r,&f,4);return r;}
static void pose(float r,float p){float v[2]={r,p};memcpy(group+0x1a8,v,8);}
static F1Rect16 box(int x,int y,int w,int h){return (F1Rect16){RECT_VT,x,y,w,h};}
unsigned iq4_f1_mode_get_01(void){return mode;}
unsigned iq4_f1_opacity_get_01(void){return opacity;}
unsigned iq4_digital_zoom_active_132(void){return 0;}
void iq4_f1_report_16(unsigned c,const F1Facts16*f,unsigned n){(void)c;(void)f;(void)n;}
uintptr_t iq4_f1_fixture_table_word_16(uintptr_t p){
 static const uintptr_t a[]={0,0xb7d030,0x485e54,0x485eb4,0x4865a0,0x486da4,UINTPTR_MAX-0x57,0xb7d030,0x485eac,0x485edc,0x486738,0x486db8};
 static const uintptr_t b[]={0,0xb7b7b8,0x47e798,0x47f378,0x47ee78,0x47e9d0};
 if(p>=0xb7cf80&&p<0xb7cfe0)return a[(p-0xb7cf80)/8];
 assert(p>=0xb7b7c8&&p<0xb7b7f8);return b[(p-0xb7b7c8)/8];
}
uintptr_t iq4_grid_fixture_bounds_77(void*a,const F1Rect16*b){(void)a;(void)b;return 0;}
unsigned iq4_grid_fixture_dispatch_77(void*a,void*b,const F1Rect16*c,const F1Rect16*d,unsigned e,uintptr_t f){(void)a;(void)b;(void)c;(void)d;(void)e;(void)f;return 0;}
void iq4_f1_fixture_fill_16(void *s,const F1Rect16*r,const F1Rect16*c,const F1Color16*k){
 (void)s;assert(r->w>0&&r->h>0&&r->w<=802&&r->h<=482);++draws;lastclip=*c;
 int left=r->x>c->x?r->x:c->x,top=r->y>c->y?r->y:c->y;
 int right=r->x+r->w<c->x+c->w?r->x+r->w:c->x+c->w;
 int bottom=r->y+r->h<c->y+c->h?r->y+r->h:c->y+c->h;
 for(int y=top;y<bottom;++y)for(int x=left;x<right;++x){assert(x>=0&&x<800&&y>=0&&y<480);screen[4*(800*y+x)]=k->c2;}
}
int iq4_pc_test_pins(void){return pins_ok;}
int iq4_pc_test_read(uintptr_t p,void*out,size_t n){
 void*start[]={lv,control,group};size_t sizes[]={sizeof lv,sizeof control,sizeof group};
 for(unsigned i=0;i<3;++i)if(p>=(uintptr_t)start[i]&&p-(uintptr_t)start[i]<=sizes[i]&&n<=sizes[i]-(p-(uintptr_t)start[i])){
  memcpy(out,(void*)p,n);if(torn&&p==(uintptr_t)group+0x1a8)++group[0x1a8];return 1;
 }
 return 0;
}
static void sample_tests(void){
 setptr(lv,0,LV_VT);setptr(lv,0x1300,(uintptr_t)control);setptr(control,0,0xba73f0);
 setptr(control,0x80,(uintptr_t)group);setptr(group,0,0xbee6e0);setptr(group,0xe8,0xbee700);
 float r=99,p=99;pose(350,-12.5f);assert(pc90_sample(pc90_read,(uintptr_t)lv,&r,&p)&&r==-10&&p==-12.5f);
 torn=1;assert(!pc90_sample(pc90_read,(uintptr_t)lv,&r,&p));torn=0;
 setptr(group,0xe8,0);assert(!pc90_sample(pc90_read,(uintptr_t)lv,&r,&p));setptr(group,0xe8,0xbee700);
 set32(group,0x1a8,0x7fc00000);assert(!pc90_sample(pc90_read,(uintptr_t)lv,&r,&p));
 assert(!pc90_sample(pc90_read,UINTPTR_MAX-7,&r,&p));pose(0,0);
}
static void geometry_tests(void){
 Pc90Plan g;assert(pc90_plan(0,0,50,53.4f,40,&g));
 assert(pc90_abs(g.point[0].x-.01f)<1e-5f&&pc90_abs(g.point[0].y-.01f)<1e-5f);
 assert(pc90_abs(g.point[2].x-.99f)<1e-5f&&g.retained_percent==96);
 Pc90Plan a,b;assert(pc90_plan(0,15,50,53.4f,40,&a)&&pc90_plan(0,-15,50,53.4f,40,&b));
 /* Pitch sign mirrors around the horizontal centre; neither guide can be a
  * constant rectangle or a ratio mask masquerading as a projection. */
 for(unsigned i=0;i<4;++i){unsigned j=3-i;assert(pc90_abs(a.point[i].x-b.point[j].x)<1e-5f);assert(pc90_abs(a.point[i].y+b.point[j].y-1)<1e-5f);}
 assert(pc90_abs(a.point[0].x-a.point[3].x)>.001f);
 /* An already-upright portrait JPEG has the long sensor axis vertically.
  * Opposite quarter turns use the same world pitch, not opposite angles. */
 Pc90Plan portrait,other,inverted;
 assert(pc90_plan_oriented(90,15,50,53.4f,40,&portrait));
 assert(pc90_plan_oriented(270,15,50,53.4f,40,&other));
 assert(pc90_plan_oriented(180,15,50,53.4f,40,&inverted));
 assert(pc90_abs(portrait.aspect-40/53.4f)<1e-6f);
 assert(pc90_abs(portrait.ax-.4f)<1e-6f&&pc90_abs(portrait.ay-.534f)<1e-6f);
 assert(!memcmp(&portrait,&other,sizeof portrait)&&!memcmp(&inverted,&a,sizeof a));
 assert(pc90_plan_oriented(-90,15,50,53.4f,40,&other));
 assert(!memcmp(&portrait,&other,sizeof portrait));
 Pc90Point raw[4];
 for(unsigned i=0;i<4;++i)assert(pc90_sensor_point(90,portrait.point[i],&raw[i]));
 /* In the unrotated LCD frame this is a horizontal-axis projection. It
  * must not reuse the original landscape trapezoid or correct roll. */
 assert(pc90_abs(raw[0].x-raw[1].x)<1e-6f);
 assert(pc90_abs(raw[0].y-raw[3].y)>.001f);
 assert(!pc90_plan_oriented(45,15,50,53.4f,40,&other));
 for(int r=-30;r<=30;r+=5)for(int p=-35;p<=35;p+=5)for(int f=46;f<=250;f+=23){
  assert(pc90_plan((float)r,(float)p,(float)f,53.4f,40,&g));
  assert(g.retained_percent>0&&g.retained_percent<=96);
  for(unsigned i=0;i<4;++i)assert(g.point[i].x>=0&&g.point[i].x<=1&&g.point[i].y>=0&&g.point[i].y<=1);
 }
 assert(!pc90_plan(31,0,50,53.4f,40,&g)&&!pc90_plan(0,36,50,53.4f,40,&g));
 assert(!pc90_plan(0,0,0,53.4f,40,&g));
}
static void ingress(void){
 unsigned char stack[0x170] __attribute__((aligned(16)))={0},surface[0x188] __attribute__((aligned(8)))={0};
 unsigned char engine[0x60] __attribute__((aligned(8)))={0},manager[0x110] __attribute__((aligned(8)))={0},draw[8] __attribute__((aligned(8)))={0};
 unsigned char *source=malloc(640*480*3);assert(source);memset(source,123,640*480*3);
 setptr(lv,0xb0,(uintptr_t)manager);setptr(lv,0x188,(uintptr_t)source);set32(lv,0x190,fbits(22));set32(lv,0x194,fbits(22));
 setptr(manager,0,0xb8f358);setptr(manager,0x108,(uintptr_t)surface+0x58);
 setptr(surface,0,LCD_SURFACE_VT);setptr(surface,0x58,LCD_SCREEN_VT);setptr(surface,8,(uintptr_t)draw);setptr(draw,0,DRAW_VT);
 set32(surface,0x14,800);set32(surface,0x18,480);F1Rect16 full=box(0,0,800,480);memcpy(surface+0x20,&full,sizeof full);setptr(surface,0x38,(uintptr_t)screen);
 setptr(stack,0x30,(uintptr_t)surface);setptr(stack,0x38,(uintptr_t)lv);setptr(stack,0x168,(uintptr_t)engine);
 set32(engine,4,14204);set32(engine,8,10652);set32(engine,0x58,640);set32(engine,0x5c,480);
 F1Rect16 roi=box(0,0,14204,10652),proj=box(80,0,640,480);
 memcpy(stack+0xa0,&roi,sizeof roi);memcpy(stack+0x110,&full,sizeof full);memcpy(stack+0x128,&full,sizeof full);memcpy(stack+0xf8,&proj,sizeof proj);
 set32(stack,0xb8,640);set32(stack,0xbc,480);set32(stack,0xc4,640);set32(stack,0xc8,480);set32(stack,0xcc,1920);setptr(stack,0xd0,(uintptr_t)source);
 F1Call16 call={0};call.caller_sp=call.caller_fp=(uintptr_t)stack;call.return_pc=0x51ddd0;
 call.args[0]=(uintptr_t)surface;call.args[1]=(uintptr_t)stack+0x110;call.args[4]=(uintptr_t)stack+0xc0;call.args[6]=(uintptr_t)stack+0x128;call.args[8]=(uintptr_t)stack+0xf8;
 assert(!iq4_pc_enabled_90()&&!iq4_pc_focal_90());mode=0;iq4_f1_after_stock_draw_16(&call);assert(draws==0);
 iq4_pc_enable_90(1);iq4_f1_after_stock_draw_16(&call);assert(iq4_pc_view_90().status==PC90_LENS&&draws==0);
 assert(!iq4_pc_enabled_90());iq4_pc_set_focal_90(50);assert(!iq4_pc_enabled_90());iq4_pc_enable_90(1);
 pose(3,12);iq4_f1_after_stock_draw_16(&call);assert(iq4_pc_view_90().status==PC90_READY&&draws>4);
 unsigned char expected[sizeof screen];memcpy(expected,screen,sizeof screen);
 memset(screen,0,sizeof screen);pose(-25,12);iq4_f1_after_stock_draw_16(&call);
 assert(!memcmp(expected,screen,sizeof screen)); // Minor roll never levels the horizon.
 /* The screen remains a sensor-coordinate landscape viewport while holding
  * the back vertically. Only the nearest native orientation selects which
  * axis gets the pitch projection; within that quadrant no roll is leveled. */
 unsigned char portrait_view[sizeof screen];
 memset(screen,0,sizeof screen);draws=0;pose(90,12);iq4_f1_after_stock_draw_16(&call);
 assert(iq4_pc_view_90().status==PC90_READY&&draws>4);
 assert(memcmp(expected,screen,sizeof screen));memcpy(portrait_view,screen,sizeof screen);
 memset(screen,0,sizeof screen);pose(80,12);iq4_f1_after_stock_draw_16(&call);
 assert(!memcmp(portrait_view,screen,sizeof screen));
 memset(screen,0,sizeof screen);pose(100,12);iq4_f1_after_stock_draw_16(&call);
 assert(!memcmp(portrait_view,screen,sizeof screen));
 memset(screen,0,sizeof screen);pose(-90,12);iq4_f1_after_stock_draw_16(&call);
 assert(iq4_pc_view_90().status==PC90_READY&&memcmp(portrait_view,screen,sizeof screen));
 memset(screen,0,sizeof screen);pose(180,12);iq4_f1_after_stock_draw_16(&call);
 assert(iq4_pc_view_90().status==PC90_READY&&memcmp(expected,screen,sizeof screen));
 assert(iq4_pc_config_91()==101);
 assert(iq4_pc_photo_pitch_92()==INT32_MIN);
 iq4_pc_photo_start_92(8.7f,1);iq4_pc_photo_report_91(PC91_SAVED);
 assert(iq4_pc_photo_status_91()==PC91_SAVED&&iq4_pc_photo_pitch_92()==87);
 pose(0,-20);iq4_f1_after_stock_draw_16(&call);assert(iq4_pc_photo_pitch_92()==87);
 iq4_pc_photo_start_92(0,1);iq4_pc_photo_report_91(PC92_LEVEL_SAVED);
 assert(iq4_pc_photo_status_91()==PC92_LEVEL_SAVED&&iq4_pc_photo_pitch_92()==0);
 iq4_pc_photo_start_92(0,0);assert(iq4_pc_photo_pitch_92()==INT32_MIN);
 pose(-25,12);
 assert(lastclip.x==80&&lastclip.w==640);for(unsigned x=0;x<sizeof screen;++x)screen[x]=0;
 mode=1;draws=0;iq4_f1_after_stock_draw_16(&call);assert(iq4_pc_view_90().status==PC90_READY);
 /* No cyan guide can enter blackened mask bands or margins. */
 for(int y=0;y<480;++y)for(int x=0;x<800;++x)if(screen[4*(800*y+x)]==220)assert(x>=80&&x<720&&y>=122&&y<358);
 memset(screen,0,sizeof screen);pose(90,12);iq4_f1_after_stock_draw_16(&call);
 assert(iq4_pc_view_90().status==PC90_READY);
 for(int y=0;y<480;++y)for(int x=0;x<800;++x)if(screen[4*(800*y+x)]==220)assert(x>=80&&x<720&&y>=122&&y<358);
 mode=0;pins_ok=0;draws=0;iq4_f1_after_stock_draw_16(&call);assert(draws==0&&iq4_pc_view_90().status==PC90_POSE);pins_ok=1;
 pose(0,50);iq4_f1_after_stock_draw_16(&call);assert(draws==0&&iq4_pc_view_90().status==PC90_ANGLE);
 pose(0,0);set32(lv,0x190,fbits(11));iq4_f1_after_stock_draw_16(&call);assert(draws==0&&iq4_pc_view_90().status==PC90_ZOOM);
 set32(lv,0x190,fbits(22));iq4_pc_enable_90(0);iq4_f1_after_stock_draw_16(&call);assert(draws==0&&iq4_pc_view_90().status==PC90_OFF);
 for(size_t n=0;n<640*480*3;++n)assert(source[n]==123);free(source);
}
int main(void){geometry_tests();sample_tests();ingress();puts("PASS perspective geometry, typed cached pose, landscape/portrait/inverted real display ingress, no roll leveling, rejection, ratio-mask clipping, unchanged source and disabled bypass");return 0;}
