#include "ui.h"
#include "ui_pins.h"
#include "runtime.h"
#include "../localization_70/localization.h"
#include "../f4_native_menu_03/native_calls.h"
#include "../f4_native_source_02/native_calls.h"
#include "../f4_native_source_05/native_calls.h"
#include "../native_runtime_01/self_read.h"
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#ifndef IQ4_MELODY_UI_HOST99
#include "../power_diagnostics_116/ui.h"
#endif

extern "C" uint32_t iq4_extensions_installation_stage_02(void);
namespace {
enum { Songs=3,Stop=3,Status=4,Items=5 };
static void *parent_bound,*melody_menu,*items[Items],*owner_dialog;
static uintptr_t queue,manager,menu_table[24],item_table[22];
static unsigned building,held;
struct NativeObserver99 {const uintptr_t *vt;uintptr_t queue;const char *name;void *extension;};
struct UiWake99 {
 alignas(16) unsigned char event[0xb8];NativeObserver99 observer;uintptr_t table[5];
 uintptr_t queue,manager;uint64_t tid;uint32_t attempted,ready,pending;
};
static UiWake99 wake;
static const char *const songs[Songs]={"Two Tigers","Ode to Joy","Fur Elise"};
#ifdef IQ4_MELODY_UI_HOST99
extern "C" int melody99_ui_host_read(uintptr_t,void*,size_t);
extern "C" void melody99_ui_host_append(void*,void*);
extern "C" void melody99_ui_host_transition(void*,void*,void*);
extern "C" void melody99_ui_host_close(void*,void*,uintptr_t);
extern "C" void melody99_ui_host_notify(void*);
static int read(uintptr_t p,void *out,size_t n){return melody99_ui_host_read(p,out,n);}
static void stock_append(void *p,void *c){melody99_ui_host_append(p,c);}
static void stock_transition(void *p,void *o,void *n){melody99_ui_host_transition(p,o,n);}
static void stock_close(void *m,void *d,uintptr_t f){melody99_ui_host_close(m,d,f);}
static void notify(void *p){melody99_ui_host_notify(p);}
static uintptr_t append_target(){return 0xa00000;}
static uintptr_t transition_target(){return 0xa00100;}
static uintptr_t close_target(){return 0xa00200;}
#else
static int read(uintptr_t p,void *out,size_t n){return iq4_native_self_read_01(0,p,out,n);}
static void stock_append(void *p,void *c){((void(*)(void*,void*))0x4e58b8)(p,c);}
static void stock_transition(void *p,void *o,void *n){((void(*)(void*,void*,void*))0x4e8010)(p,o,n);}
static void stock_close(void *m,void *d,uintptr_t f){((void(*)(void*,void*))f)(m,d);}
static void notify(void *p){((void(*)(void*))0x70f2f8)(p);}
static uintptr_t append_target(){return (uintptr_t)&iq4_melody_system_append_99;}
static uintptr_t transition_target(){return (uintptr_t)&iq4_melody_menu_transition_99;}
static uintptr_t close_target(){return (uintptr_t)&iq4_melody_dialog_close_99;}
#endif
static int rd(uintptr_t p,void *out,size_t n){return p>=4096&&n&&n<=4096&&p<=UINTPTR_MAX-n&&read(p,out,n)==1;}
static bool word(uintptr_t p,uintptr_t *out){uintptr_t again;return rd(p,out,8)&&rd(p,&again,8)&&again==*out;}
static bool pointer(const void *p){return (uintptr_t)p>=4096&&!((uintptr_t)p&7);}
static void put(void *p,size_t o,uintptr_t v){memcpy((char*)p+o,&v,8);}
static char *copy(char *b,int32_t n,const char *s){return iq4_l10n_copy_70(b,n,s);}
static bool exact_branch(uintptr_t at,uintptr_t target){
 uint32_t code,again;if(!rd(at,&code,4)||!rd(at,&again,4)||code!=again||(code&0xfc000000u)!=0x94000000u)return false;
 int64_t d=code&0x03ffffffu;if(d&0x02000000)d-=0x04000000;
 return (int64_t)at+4*d==(int64_t)target;
}
static bool pins(){
 unsigned char bytes[64];
 for(const auto &p:melody_ui_pins99)for(size_t at=0;at<p.size;at+=sizeof bytes){
  size_t n=p.size-at;if(n>sizeof bytes)n=sizeof bytes;
  if(!rd(p.va+at,bytes,n)||memcmp(bytes,p.bytes+at,n))return false;
 }
 return exact_branch(0x4f1db4,append_target())&&exact_branch(0x4e7550,transition_target())&&
        exact_branch(0x4e7600,transition_target())&&exact_branch(0x4e1350,close_target());
}
static bool capture_ui(){
 uintptr_t q,v,m,back;if(!iq4_f4_native_current_02(&q)||!word(q,&v)||v!=0xb91f48||
  !word(q+0x1c8,&m)||!word(m,&v)||v!=0xb8f358||!word(m+8,&back)||back!=q)return false;
 if(queue&&(queue!=q||manager!=m))return false;queue=q;manager=m;return true;
}
static bool on_ui(){return queue&&capture_ui();}
static bool wake_on_ui(){return wake.tid&&iq4_f4_native_tid_02()==wake.tid&&on_ui()&&wake.queue==queue&&wake.manager==manager;}
static int wake_registered(){
 uintptr_t p,tail,prev,next,back,vt,entry,event,q,observer,engine;uint32_t kind;
 unsigned count=0,found=0;int result=-1,rc;
 if(!wake_on_ui()||!rd(0xf553d0,&kind,4)||kind!=1||!word(0xf553a8,&engine)||!engine)return -1;
 // An unknown mutex state is terminal for this resident binding.
 // Short reads with a verified unlock can still be retried.
 if(!iq4_f4_native_queue_lock_05(0xf553c0)){wake.attempted=1;return -1;}
 const uintptr_t h=wake.queue+0x78;prev=h;
 if(!word(h+8,&p)||!word(h+16,&tail))goto done;
 while(p!=h){
  if(++count>4096||p>UINTPTR_MAX-32||!word(p,&vt)||vt!=0xc23cb8||!word(p+8,&next)||
   !word(p+16,&back)||back!=prev||!word(p+24,&entry)||entry>UINTPTR_MAX-0x88||
   p!=entry+0x68||!word(next+16,&back)||back!=p||!word(entry+8,&event)||
   !word(entry+0x30,&q)||q!=wake.queue||!word(entry+0x40,&observer))goto done;
  if(event==(uintptr_t)wake.event&&observer==(uintptr_t)&wake.observer&&++found>1)goto done;
  prev=p;p=next;
 }
 if(prev==tail)result=found?1:0;
done:
 if(!iq4_f4_native_mutex_unlock_02(0xf553c0,&rc)||rc){wake.attempted=1;return -1;}
 return result;
}
static void wake_no_dtor(NativeObserver99*){}
static void wake_notified(NativeObserver99 *observer,void *event){
 if(observer!=&wake.observer||event!=wake.event||!__atomic_load_n(&wake.ready,__ATOMIC_ACQUIRE)||!wake_on_ui())return;
 if(__atomic_exchange_n(&wake.pending,0,__ATOMIC_ACQ_REL))iq4_melody_ui_refresh_99();
}
static void bind_wake(){
 if(!wake.attempted){
  const uint64_t tid=iq4_f4_native_tid_02();
  if(!tid||!on_ui())return;wake.attempted=1;wake.queue=queue;wake.manager=manager;wake.tid=tid;
  uintptr_t vt;
  if(!iq4_f4_native_event_construct_02(wake.event,"IQ4MelodyStatus99")||
   !word((uintptr_t)wake.event,&vt)||vt!=0xc237a0||
   !iq4_f4_native_construct_observer_02(&wake.observer,"IQ4MelodyMenu99",queue)||wake.observer.queue!=queue)return;
  wake.table[0]=0;wake.table[1]=0xc23ab0;wake.table[2]=(uintptr_t)wake_no_dtor;
  wake.table[3]=(uintptr_t)wake_no_dtor;wake.table[4]=(uintptr_t)wake_notified;
  wake.observer.vt=wake.table+2;wake.observer.extension=&wake;wake.attempted=2;
 }
 if(wake.attempted<2||!wake_on_ui())return;
 int found=wake_registered();
 if(!found&&wake.attempted==2){
  /* A failed preflight may be retried. A subscribe with an uncertain
   * result can only be observed, never repeated. */
  wake.attempted=3;
  if(!iq4_f4_native_subscribe_02(&wake.observer,(uintptr_t)wake.event))return;
  found=wake_registered();
 }
 if(found==1)__atomic_store_n(&wake.ready,1,__ATOMIC_RELEASE);
}
static int present(void *parent,void *item){
 const uintptr_t h=(uintptr_t)parent+0x28;uintptr_t v,p,tail,prev=h,next,back,value;unsigned count=0,found=0;
 if(!word((uintptr_t)parent+0x18,&v)||v!=0xb8faa0||!word((uintptr_t)parent+0x20,&v)||v!=0xc22908||
  !word(h,&v)||v!=0xc22960||!word(h+8,&p)||!word(h+16,&tail))return -1;
 while(p!=h){if(!p||(p&7)||++count>64||!word(p,&v)||v!=0xb8f958||!word(p+8,&next)||
  !word(p+16,&back)||back!=prev||!word(p+24,&value))return -1;
  if(item&&value==(uintptr_t)item)++found;prev=p;p=next;}
 return tail==prev&&found<=1?(int)found:-1;
}
static bool system_tree(void *p,void *original){
 uintptr_t v;uint32_t id,child_id;
 return pointer(p)&&pointer(original)&&word((uintptr_t)p,&v)&&v==0xb8f9b8&&
  rd((uintptr_t)p+0x14,&id,4)&&id==0x323&&word((uintptr_t)original,&v)&&v==0xb8f9b8&&
  rd((uintptr_t)original+0x14,&child_id,4)&&child_id==0x243&&present(p,original)==1;
}
/* Original manager has separate warning (+0x40) and normal (+0x68) lists.
 * Only the top normal MenuDialog, with no priority popup, owns an action. */
static bool active_page(void **dialog){
 uintptr_t h=manager+0x50,tail,v,d,owner;uint32_t depth;
 if(!on_ui()||!word(h+8,&v)||v!=h||!word(h+16,&v)||v!=h)return false;
 h=manager+0x78;
 if(!word(h+16,&tail)||tail==h||!word(tail+24,&d)||!pointer((void*)d)||
  !word(d,&v)||v!=0xb931b0||!word(d+0xb0,&owner)||owner!=manager||
  !word(d+0x128,&v)||v!=0xb90020||!rd(d+0x128+0x348,&depth,4)||depth>7||
  !word(d+0x128+0x308+8*depth,&v)||v!=(uintptr_t)melody_menu)return false;
 if(dialog)*dialog=(void*)d;return true;
}
static unsigned index(void *p){for(unsigned i=0;i<Items;++i)if(p&&p==items[i])return i;return Items;}
static const char *state(){
 const uint32_t s=iq4_melody_status_99();
 const char *const text[]={"Ready","Playing","Stopped","Backend unavailable","Interrupted","Error"};
 return s<6?text[s]:"Backend unavailable";
}
static char *menu_name(void*,char *b,int32_t n){return copy(b,n,"Melody Test");}
static char *menu_value(void*,char *b,int32_t n){return copy(b,n,state());}
static char *item_name(void *p,char *b,int32_t n){unsigned i=index(p);return copy(b,n,i<Songs?songs[i]:i==Stop?"Stop":i==Status?"Melody Status":"");}
static char *item_value(void *p,char *b,int32_t n){
 const unsigned i=index(p);if(i>=Items)return copy(b,n,"");
 if(i==Status)return copy(b,n,state());
 if(i<Songs&&iq4_melody_status_99()==1&&iq4_melody_song_99()==i)return copy(b,n,"Playing");
 return copy(b,n,"");
}
static uint32_t enabled(void *p){
 const unsigned i=index(p);if(held||i>=Items||!active_page(nullptr))return 0;
 if(i==Status)return 1;
 if(i==Stop)return iq4_melody_status_99()==1?1:0;
 return iq4_melody_available_99()==1?1:0;
}
static uint32_t activate(void *p){
 const unsigned i=index(p);void *d=nullptr;
 if(i>=Status||!enabled(p)||!active_page(&d))return 0;
 /* A canceled shutdown may leave the resident event subscribed. Only a new
  * action on the original UI owner can reopen its atomic notification gate. */
 if(i<Songs&&!__atomic_load_n(&wake.ready,__ATOMIC_ACQUIRE))bind_wake();
 if(i==Stop){iq4_melody_stop_99();owner_dialog=nullptr;}
 else if(iq4_melody_start_99(i)==1)owner_dialog=d;
 try{notify((char*)melody_menu+0x60);}catch(...){}
 /* Zero retains this native page. No sleep, audio loop or hardware call here. */
 return 0;
}
static bool construct(void **out,size_t n,uintptr_t ctor,uintptr_t *table){
 if(!iq4_f4_menu_new_03(n,out)||!*out||!iq4_f4_menu_ctor_03(ctor,*out))return false;
 put(*out,0,(uintptr_t)&table[2]);return true;
}
static void append(void *p,void *original){
 if(parent_bound||held||building||iq4_extensions_installation_stage_02()!=100||!pins()||
    !system_tree(p,original)||!capture_ui())return;
 building=1;
 for(unsigned i=0;i<24;++i)if(!word(0xb8f9a8+8*i,menu_table+i))goto fail;
 for(unsigned i=0;i<22;++i)if(!word(0xb90738+8*i,item_table+i))goto fail;
 menu_table[5]=(uintptr_t)menu_name;menu_table[6]=(uintptr_t)menu_value;
 item_table[5]=(uintptr_t)item_name;item_table[6]=(uintptr_t)item_value;
 item_table[12]=(uintptr_t)activate;item_table[14]=(uintptr_t)enabled;
 if(!construct(&melody_menu,0x118,0x4e5744,menu_table))goto fail;
 iq4_l10n_title_bind_70(melody_menu,IQ4_L10N_MELODY99);
 for(unsigned i=0;i<Items;++i)if(!construct(items+i,0x38,0x4e9d30,item_table)||
  !iq4_f4_menu_append_03(melody_menu,items[i]))goto fail;
 if(!iq4_f4_menu_append_03(p,melody_menu)||present(p,melody_menu)!=1)goto fail;
 parent_bound=p;bind_wake();building=0;
#ifndef IQ4_MELODY_UI_HOST99
 iq4_power_menu_append_116(p);
#endif
 return;
fail:
 held=1;building=0; /* Detached/native-owned partial objects remain resident. */
}
static void stop_owner(){iq4_melody_stop_99();owner_dialog=nullptr;}
}
extern "C" void iq4_melody_system_append_99(void *p,void *o){stock_append(p,o);append(p,o);}
extern "C" void iq4_melody_menu_transition_99(void *nav,void *old_menu,void *new_menu){
 uintptr_t vt;
 if(owner_dialog&&old_menu==melody_menu&&new_menu!=melody_menu&&on_ui()&&
  nav==(char*)owner_dialog+0x128&&word((uintptr_t)nav,&vt)&&vt==0xb90020)stop_owner();
 stock_transition(nav,old_menu,new_menu);
}
extern "C" void iq4_melody_dialog_close_99(void *m,void *d,uintptr_t original){
 uintptr_t vt,owner;
 if(owner_dialog&&d==owner_dialog&&(uintptr_t)m==manager&&original==0x4e2bdc&&on_ui()&&
  word((uintptr_t)d,&vt)&&vt==0xb931b0&&word((uintptr_t)d+0xb0,&owner)&&owner==manager)stop_owner();
 stock_close(m,d,original);
}
extern "C" void iq4_melody_ui_refresh_99(void){
 if(held||!melody_menu||!active_page(nullptr))return;
 try{notify((char*)melody_menu+0x60);}catch(...){}
}
extern "C" void iq4_melody_ui_post_refresh_99(void){
 if(!__atomic_load_n(&wake.ready,__ATOMIC_ACQUIRE))return;
 __atomic_store_n(&wake.pending,1,__ATOMIC_RELEASE);
 // A failed post can be the final state transition. Retry once while
 // still bound. The observer coalesces a late duplicate via pending.
 for(unsigned attempt=0;attempt!=2;++attempt){
  if(!__atomic_load_n(&wake.ready,__ATOMIC_ACQUIRE)||
     !__atomic_load_n(&wake.pending,__ATOMIC_ACQUIRE))return;
  if(iq4_f4_native_event_notify_02(wake.event)==1)return;
 }
}
extern "C" void iq4_melody_ui_quiesce_99(void){
 __atomic_store_n(&wake.ready,0,__ATOMIC_RELEASE);
 __atomic_store_n(&wake.pending,0,__ATOMIC_RELEASE);
}
extern "C" void iq4_melody_ui_before_show_99(void *m,void *d){
 /* The existing native show wrapper calls this before another popup covers
  * the test page. Read-only render/status queries never take this path. */
 if(owner_dialog&&d&&d!=owner_dialog&&(uintptr_t)m==manager&&active_page(nullptr))stop_owner();
}
