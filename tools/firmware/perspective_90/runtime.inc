#include "perspective.h"
#include "capture.h"
#include "geometry.h"
#include "sample.h"
#ifndef IQ4_F1_DISPLAY16_HOST
#include "../native_runtime_01/self_read.h"
#include "pins.h"
#include "capture_pins.h"
#endif
static unsigned pc91_config;
static uint64_t pc92_photo=UINT64_C(0x8000000000000000);
/* All writer-side token/order decisions share this tiny lock. No allocation,
 * callback, native service, I/O or wait is performed while it is held. The
 * one published word keeps angle and status together for lock-free readers. */
static unsigned pc114_lock;
static uint64_t pc114_sequence,pc114_current,pc114_legacy;
static unsigned pc90_status,pc90_retained;
static int pc90_roll,pc90_pitch;
unsigned iq4_pc_config_91(void){return __atomic_load_n(&pc91_config,__ATOMIC_RELAXED);}
unsigned iq4_pc_enabled_90(void){return iq4_pc_config_91()&1;}
unsigned iq4_pc_focal_90(void){return iq4_pc_config_91()>>1;}
unsigned iq4_pc_photo_status_91(void){return (unsigned)__atomic_load_n(&pc92_photo,__ATOMIC_ACQUIRE);}
int32_t iq4_pc_photo_pitch_92(void){return (int32_t)(__atomic_load_n(&pc92_photo,__ATOMIC_ACQUIRE)>>32);}
static void pc114_enter(void){
 for(;;){unsigned free=0;
  if(__atomic_compare_exchange_n(&pc114_lock,&free,1,0,__ATOMIC_ACQUIRE,__ATOMIC_RELAXED))return;
  while(__atomic_load_n(&pc114_lock,__ATOMIC_RELAXED)){}
 }
}
static void pc114_leave(void){__atomic_store_n(&pc114_lock,0,__ATOMIC_RELEASE);}
static unsigned pc114_priority(unsigned status){
 if(status==PC91_NONE)return 0;
 if(status==PC91_WORKING)return 1;
 if(status==PC91_SAVED||status==PC92_LEVEL_SAVED||status==PC92_DISABLED||
    status==PC104_UNCORRECTED_SAVED)return 2;
 return 3; /* Known metadata/source/processing/save failures and no capture. */
}
uint64_t iq4_pc_photo_admit_114(void){
 uint64_t token=0;pc114_enter();
 if(pc114_sequence!=UINT64_MAX)token=++pc114_sequence;
 pc114_leave();return token;
}
void iq4_pc_photo_begin_114(uint64_t token,float pitch,unsigned valid){
 if(!token)return;
 const int32_t angle=valid&&pitch>=-90&&pitch<=90?
  (int32_t)(pitch*10+(pitch<0?-0.5f:0.5f)):INT32_MIN;
 pc114_enter();
 if(token>pc114_current&&token<=pc114_sequence){
  pc114_current=token;
  __atomic_store_n(&pc92_photo,(uint64_t)(uint32_t)angle<<32,__ATOMIC_RELEASE);
 }
 pc114_leave();
}
void iq4_pc_photo_report_114(uint64_t token,unsigned status){
 if(!token||status>PC104_UNCORRECTED_SAVED)return;
 pc114_enter();
 if(token==pc114_current){
  const uint64_t old=__atomic_load_n(&pc92_photo,__ATOMIC_RELAXED);
  if(pc114_priority(status)>pc114_priority((unsigned)old))
   __atomic_store_n(&pc92_photo,(old&UINT64_C(0xffffffff00000000))|status,__ATOMIC_RELEASE);
 }
 pc114_leave();
}
void iq4_pc_photo_start_92(float pitch,unsigned valid){
 const uint64_t token=iq4_pc_photo_admit_114();
 __atomic_store_n(&pc114_legacy,token,__ATOMIC_RELEASE);
 iq4_pc_photo_begin_114(token,pitch,valid);
}
void iq4_pc_photo_report_91(unsigned status){
 iq4_pc_photo_report_114(__atomic_load_n(&pc114_legacy,__ATOMIC_ACQUIRE),status);
}
void iq4_pc_enable_90(unsigned v){
 unsigned old=iq4_pc_config_91();
 if(v==1&&!(old>>1)){
  __atomic_store_n(&pc90_status,PC90_LENS,__ATOMIC_RELAXED);return;
 }
 while(!__atomic_compare_exchange_n(&pc91_config,&old,(old&~1u)|(v==1),0,__ATOMIC_RELAXED,__ATOMIC_RELAXED)){}
 __atomic_store_n(&pc90_status,v==1?PC90_WAIT:PC90_OFF,__ATOMIC_RELAXED);
}
void iq4_pc_set_focal_90(unsigned v){if(v>=20&&v<=250){unsigned old=iq4_pc_config_91();
 while(!__atomic_compare_exchange_n(&pc91_config,&old,(v<<1)|(old&1),0,__ATOMIC_RELAXED,__ATOMIC_RELAXED)){}
}}
Pc90View iq4_pc_view_90(void){return (Pc90View){__atomic_load_n(&pc90_status,__ATOMIC_RELAXED),
 __atomic_load_n(&pc90_roll,__ATOMIC_RELAXED),__atomic_load_n(&pc90_pitch,__ATOMIC_RELAXED),
 __atomic_load_n(&pc90_retained,__ATOMIC_RELAXED)};}
static void pc90_state(unsigned state){__atomic_store_n(&pc90_status,state,__ATOMIC_RELAXED);}
static int pc90_read(uintptr_t a,void *b,size_t n){
#if defined(IQ4_PC_TEST_NATIVE)
 extern int iq4_pc_test_read(uintptr_t,void*,size_t);return iq4_pc_test_read(a,b,n);
#elif defined(IQ4_F1_DISPLAY16_HOST)
 (void)a;(void)b;(void)n;return 0;
#else
 return a>=4096&&n<=512&&a<=UINTPTR_MAX-n&&iq4_native_self_read_01(0,a,b,n)==1;
#endif
}
static int pc90_pins(void){
#if defined(IQ4_PC_TEST_NATIVE)
 extern int iq4_pc_test_pins(void);return iq4_pc_test_pins();
#elif defined(IQ4_F1_DISPLAY16_HOST)
 return 0;
#else
 static unsigned state;
 unsigned checked=__atomic_load_n(&state,__ATOMIC_ACQUIRE);
 if(!checked){unsigned char b[512];int valid=1;
  for(unsigned i=0;i<sizeof pc90_pins_table/sizeof *pc90_pins_table;++i){
   const Pc90Pin *p=&pc90_pins_table[i];
   if(p->n>sizeof b){valid=0;break;}
   if(!pc90_read(p->va,b,p->n))return 0;
   if(memcmp(b,p->bytes,p->n)){valid=0;break;}
  }
  if(valid)for(unsigned i=0;i<sizeof Pc91CapturePins/sizeof *Pc91CapturePins;++i){
   const Pc91CapturePin *p=&Pc91CapturePins[i];
   if(p->bytes>sizeof b){valid=0;break;}
   if(!pc90_read(p->va,b,p->bytes))return 0;
   if(memcmp(b,p->data,p->bytes)){valid=0;break;}
  }
  /* A read interruption can recover on a later draw. An actual mismatch
   * stays disabled even if a concurrent complete pass observed good bytes. */
  if(!valid)__atomic_store_n(&state,2u,__ATOMIC_RELEASE);
  else (void)__atomic_compare_exchange_n(&state,&checked,1u,0,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE);
  checked=__atomic_load_n(&state,__ATOMIC_ACQUIRE);
 }return checked==1;
#endif
}
static void pc90_fill(uintptr_t surface,F1Rect16 *r,const F1Rect16 *clip){
 const F1Color16 cyan={255,0,220,255};
#ifdef IQ4_F1_DISPLAY16_HOST
 iq4_f1_fixture_fill_16((void*)surface,r,clip,&cyan);
#else
 ((void(*)(void*,const F1Rect16*,const F1Rect16*,const F1Color16*))NATIVE_FILL)
  ((void*)surface,r,clip,&cyan);
#endif
}
/* One fill per run of identical minor-axis coordinates. For major-axis
 * distance i, the minor offset is floor(i * steps / length). Solve for
 * each run's last i directly. A straight line has one run, even at zero
 * length. Bounds are those of the original 800-pixel LCD surface. */
static void pc90_line(uintptr_t surface,const F1Rect16 *clip,int x0,int y0,int x1,int y1){
 const int dx=x1>x0?x1-x0:x0-x1,dy=y1>y0?y1-y0:y0-y1;
 const int horizontal=dx>=dy,length=horizontal?dx:dy,steps=horizontal?dy:dx;
 if(length>800)return;
 const int sx=x1<x0?-1:1,sy=y1<y0?-1:1;
 int first=0;
 for(int j=0;j<=steps;++j){
  const int last=j==steps?length:((j+1)*length-1)/steps;
  const int x=x0+sx*(horizontal?(sx>0?first:last):j);
  const int y=y0+sy*(horizontal?j:(sy>0?first:last));
  const int span=last-first+2;
  F1Rect16 r={RECT_VT,x,y,horizontal?span:2,horizontal?2:span};
  pc90_fill(surface,&r,clip);first=last+1;
 }
}
static void pc90_draw(uintptr_t lv,uintptr_t surface,const F1Facts16 *f,const Iq4GridGeometry77 *g){
 if(!iq4_pc_enabled_90())return;
 unsigned focal=iq4_pc_focal_90();float roll=0,pitch=0;Pc90Plan plan;int32_t orientation=0;
 if(!focal){pc90_state(PC90_LENS);return;}
 if(f->rotation||f->roi.x||f->roi.y||f->roi.w!=f->engine_w||f->roi.h!=f->engine_h||
    f->scale_bits!=f->normal_scale_bits||f->animation_active){pc90_state(PC90_ZOOM);return;}
 if(f->engine_w!=14204||f->engine_h!=10652){pc90_state(PC90_SENSOR);return;}
 if(!pc90_pins()||!pc90_sample(pc90_read,lv,&roll,&pitch)||
    !pc90_pose_rotation_101(roll,&orientation)){pc90_state(PC90_POSE);return;}
 __atomic_store_n(&pc90_roll,(int)(roll*10+(roll<0?-0.5f:0.5f)),__ATOMIC_RELAXED);
 __atomic_store_n(&pc90_pitch,(int)(pitch*10+(pitch<0?-0.5f:0.5f)),__ATOMIC_RELAXED);
 /* Nominal 150MP active area. This is a zero-shift preview approximation,
  * not a calibrated lens profile. Crop and focal length define the field. */
 float width=53.4f*g->full.w/f->projected.w,height=40.0f*g->full.h/f->projected.h;
 if(!pc90_plan_oriented(orientation,pitch,(float)focal,width,height,&plan)){pc90_state(PC90_ANGLE);return;}
 /* Native LCD buffer remains in sensor coordinates here. JPEG pixels are
  * rotated upright by their renderer, so put only the guide points back
  * through that quarter turn; never swap pitch with roll or rotate RAW. */
 for(unsigned i=0;i<4;++i){Pc90Point sensor;
  if(!pc90_sensor_point(orientation,plan.point[i],&sensor)){pc90_state(PC90_POSE);return;}
  plan.point[i]=sensor;
 }
 F1Rect16 clip=g->full;
 int right=clip.x+clip.w,bottom=clip.y+clip.h;
 if(clip.x<g->written.x)clip.x=g->written.x;if(clip.y<g->written.y)clip.y=g->written.y;
 if(right>g->written.x+g->written.w)right=g->written.x+g->written.w;
 if(bottom>g->written.y+g->written.h)bottom=g->written.y+g->written.h;
 clip.w=right-clip.x;clip.h=bottom-clip.y;if(clip.w<=0||clip.h<=0){pc90_state(PC90_WAIT);return;}
 for(unsigned i=0;i<4;++i){Pc90Point a=plan.point[i],b=plan.point[(i+1)%4];
  pc90_line(surface,&clip,g->full.x+(int)(a.x*g->full.w),g->full.y+(int)(a.y*g->full.h),
   g->full.x+(int)(b.x*g->full.w),g->full.y+(int)(b.y*g->full.h));
 }
 __atomic_store_n(&pc90_retained,plan.retained_percent,__ATOMIC_RELAXED);pc90_state(PC90_READY);
}
