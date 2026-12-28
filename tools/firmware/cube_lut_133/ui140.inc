/* A process-lifetime event bridges the JPEG worker to the existing UI queue.
 * Menu graphs are also resident. No worker invokes a menu observer directly. */
#if defined(IQ4_LUT_HOST133) && !defined(IQ4_LUT_UI_HOST140)
extern "C" int iq4_lut_ui_bind_140(void(*)(void)){return 1;}
extern "C" void iq4_lut_ui_changed_140(){}
extern "C" void iq4_lut_ui_menu_changed_140(void*){}
#else
#include "../native_runtime_01/self_read.h"
namespace {
struct LutObserver140 {const uintptr_t*vt;uintptr_t queue;const char*name;void*extension;};
struct LutWake140 {alignas(16) unsigned char event[0xb8];LutObserver140 observer;uintptr_t table[5],queue;void(*refresh)();unsigned attempted,ready;};
static LutWake140 ui_wake140;
enum BindPhase157 {Fresh157,Blocked157,Constructed157,Attempted157,Retry157};
#ifdef IQ4_LUT_UI_HOST140
extern "C" uintptr_t iq4_lut_ui_test_target_140(uintptr_t);
#endif
template<class F>static F ui_native140(uintptr_t a){
#ifdef IQ4_LUT_UI_HOST140
 a=iq4_lut_ui_test_target_140(a);
#endif
 return reinterpret_cast<F>(a);
}
template<class T>static bool ui_read140(uintptr_t p,T*out){T a{},b{};return p>=4096&&p<=UINTPTR_MAX-sizeof(T)&&
 iq4_native_self_read_01(nullptr,p,&a,sizeof a)==1&&iq4_native_self_read_01(nullptr,p,&b,sizeof b)==1&&
 !memcmp(&a,&b,sizeof a)&&(*out=a,true);}
static bool ui_type140(uintptr_t p,uintptr_t vt){uintptr_t a;return ui_read140(p,&a)&&a==vt;}
// A completion may be the only wake for an open list. Retry a short
// read once, but never accept an observed foreign queue or changed type.
static bool ui_dispatch_queue157(uintptr_t q){
 if(q!=ui_wake140.queue||q<4096||q>UINTPTR_MAX-sizeof(uintptr_t))return false;
 for(unsigned attempt=0;attempt<2;++attempt){
  uintptr_t a=0,b=0;
  if(iq4_native_self_read_01(nullptr,q,&a,sizeof a)!=1)continue;
  if(a!=0xb91f48)return false;
  if(iq4_native_self_read_01(nullptr,q,&b,sizeof b)==1)return b==a;
 }
 return false;
}
// 70f1a0, 70f6f0 and 4cf224 construct the resident event's listener
// sentinel at +0x98. Registration links the event before queue insertion.
// This private event cannot be posted before ready. Only the UI owner
// checks emptiness after a synchronous subscription attempt has unwound.
static bool event_empty157(){
 const uintptr_t event=(uintptr_t)ui_wake140.event,head=event+0x98;
 return ui_type140(event,0xc237a0)&&ui_type140(event+0x88,0xc23800)&&
  ui_type140(event+0x90,0xc22908)&&ui_type140(head,0xc22960)&&
  ui_type140(head+8,head)&&ui_type140(head+16,head);
}
static int ui_registered140(){
 uintptr_t engine,p,tail,prev,next,back,vt,entry,event,queue,observer;uint32_t kind;
 if(!ui_type140((uintptr_t)ui_wake140.event,0xc237a0)||
    !ui_read140(0xf553d0,&kind)||kind!=1||!ui_read140(0xf553a8,&engine)||!engine)return -1;
 int result=-1;bool locked=false;
 try{ui_native140<void(*)(uintptr_t)>(0x71242c)(0xf553c0);locked=true;
  const uintptr_t head=ui_wake140.queue+0x78;prev=head;unsigned count=0,found=0;
  if(!ui_read140(head+8,&p)||!ui_read140(head+16,&tail))goto done;
  while(p!=head){
   if(++count>4096||!p||(p&7)||!ui_read140(p,&vt)||vt!=0xc23cb8||!ui_read140(p+8,&next)||
      !ui_read140(p+16,&back)||back!=prev||!ui_read140(p+24,&entry)||entry<4096||(entry&7)||
      p!=entry+0x68||!ui_read140(next+16,&back)||back!=p||!ui_read140(entry+8,&event)||
      !ui_read140(entry+0x30,&queue)||queue!=ui_wake140.queue||!ui_read140(entry+0x40,&observer))goto done;
   if(event==(uintptr_t)ui_wake140.event||observer==(uintptr_t)&ui_wake140.observer){
    if(event!=(uintptr_t)ui_wake140.event||observer!=(uintptr_t)&ui_wake140.observer||++found>1)goto done;
   }
   prev=p;p=next;
  }if(prev==tail)result=found?1:0;
  done:;
 }catch(...){if(!locked)ui_wake140.attempted=1;result=-1;}
 if(locked)try{
  if(ui_native140<int(*)(uintptr_t)>(0x40a730)(0xf553c0)){ui_wake140.attempted=1;return -1;}
 }catch(...){ui_wake140.attempted=1;return -1;}
 return result;
}
static void ui_no_dtor140(LutObserver140*){}
static void ui_notified140(LutObserver140*observer,void*event){
 if(observer!=&ui_wake140.observer||event!=ui_wake140.event||!__atomic_load_n(&ui_wake140.ready,__ATOMIC_ACQUIRE))return;
 try{const uintptr_t q=ui_native140<uintptr_t(*)()>(0x710b0c)();
  if(ui_dispatch_queue157(q)&&ui_wake140.refresh)ui_wake140.refresh();
 }catch(...){/* Never unwind an original UI dispatch. */}
}
}
extern "C" int iq4_lut_ui_bind_140(void(*refresh)()){
 try{const uintptr_t q=ui_native140<uintptr_t(*)()>(0x710b0c)();
  if(!refresh||!ui_type140(q,0xb91f48))return 0;
  if(ui_wake140.attempted){
   if(ui_wake140.queue!=q||ui_wake140.refresh!=refresh||ui_wake140.attempted==Blocked157)return 0;
   if(__atomic_load_n(&ui_wake140.ready,__ATOMIC_ACQUIRE))return 1;
   const int registered=ui_registered140();
   if(registered==1){__atomic_store_n(&ui_wake140.ready,1u,__ATOMIC_RELEASE);return 1;}
   if(registered!=0)return 0;
   if(ui_wake140.attempted==Retry157){
    if(!event_empty157())return 0;
   }else if(ui_wake140.attempted!=Constructed157)return 0;
  }else{
  ui_wake140.attempted=Blocked157;ui_wake140.queue=q;ui_wake140.refresh=refresh;
  ui_native140<void(*)(void*,const char*)>(0x70f12c)(ui_wake140.event,"IQ4LutMenu140");
  ui_native140<void(*)(void*,const char*,uintptr_t)>(0x70fe3c)(&ui_wake140.observer,"IQ4LutMenu140",q);
  if(ui_wake140.observer.queue!=q)return 0;
  ui_wake140.table[0]=0;ui_wake140.table[1]=0xc23ab0;ui_wake140.table[2]=(uintptr_t)ui_no_dtor140;
  ui_wake140.table[3]=(uintptr_t)ui_no_dtor140;ui_wake140.table[4]=(uintptr_t)ui_notified140;
  ui_wake140.observer.vt=ui_wake140.table+2;ui_wake140.observer.extension=&ui_wake140;
  ui_wake140.attempted=Constructed157;
  if(ui_registered140()!=0)return 0;
  }
  // On a subsequent menu open, at most one more attempt is possible.
  // Re-entry inside the native call, or a partially linked listener, must
  // never create a second subscription.
  const unsigned next=ui_wake140.attempted==Constructed157?Retry157:Attempted157;
  ui_wake140.attempted=Blocked157;
  try{ui_native140<void(*)(void*,void*)>(0x70fed8)(&ui_wake140.observer,ui_wake140.event);}
  catch(...){ui_wake140.attempted=next;return 0;}
  ui_wake140.attempted=next;
  if(ui_registered140()!=1)return 0;
  __atomic_store_n(&ui_wake140.ready,1u,__ATOMIC_RELEASE);return 1;
 }catch(...){return 0;}
}
extern "C" void iq4_lut_ui_changed_140(){
 if(!__atomic_load_n(&ui_wake140.ready,__ATOMIC_ACQUIRE))return;
 try{ui_native140<void(*)(void*)>(0x70f2f8)(ui_wake140.event);}catch(...){}
}
extern "C" void iq4_lut_ui_menu_changed_140(void*menu){
 if(!menu||!__atomic_load_n(&ui_wake140.ready,__ATOMIC_ACQUIRE))return;
 try{const uintptr_t q=ui_native140<uintptr_t(*)()>(0x710b0c)();
  if(ui_dispatch_queue157(q))ui_native140<void(*)(void*)>(0x70f2f8)((char*)menu+0x60);
 }catch(...){}
}
#endif
