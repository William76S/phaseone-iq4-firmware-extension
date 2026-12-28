/* Host native-menu fixture. No factory/device address is executed. */
#define IQ4_MELODY_UI_HOST99
#include "ui.cpp"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdexcept>
#include <vector>
struct Block {uintptr_t address;size_t size;};
static std::vector<Block> blocks;
static void *host_queue,*host_manager,*host_dialog;
static unsigned stock_appends,extension_appends,allocations,fail_allocation,stage=100;
static unsigned starts,stops,transitions,closes,notifications,status_sample,song_sample;
static unsigned posts;static uint64_t host_tid=1;
static bool unavailable,bad_pin,bad_branch,no_thread,throw_original,throw_transition,throw_close,reject_start;
static void *make(size_t n){void *p=calloc(1,n);assert(p);blocks.push_back({(uintptr_t)p,n});return p;}
static void memory(void *p,size_t o,uintptr_t v){memcpy((char*)p+o,&v,8);}
static uintptr_t value(void *p,size_t o=0){uintptr_t v;memcpy(&v,(char*)p+o,8);return v;}
static void u32(void *p,size_t o,uint32_t v){memcpy((char*)p+o,&v,4);}
static uint32_t value32(void *p,size_t o){uint32_t v;memcpy(&v,(char*)p+o,4);return v;}
static unsigned short_read157;
extern "C" int melody99_ui_host_read(uintptr_t p,void *out,size_t n){
 if(p==0xf553d0&&short_read157&&!--short_read157)return 0;
 if(p>=(uintptr_t)&wake&&p+n<=(uintptr_t)&wake+sizeof wake){memcpy(out,(void*)p,n);return 1;}
 if(p==0xf553d0&&n==4){uint32_t one=1;memcpy(out,&one,4);return 1;}
 if(p==0xf553a8&&n==8){uintptr_t engine=0x600000;memcpy(out,&engine,8);return 1;}
 for(const auto &b:blocks)if(p>=b.address&&p+n>=p&&p+n<=b.address+b.size){memcpy(out,(void*)p,n);return 1;}
 const uintptr_t sites[]={0x4f1db4,0x4e7550,0x4e7600,0x4e1350},targets[]={0xa00000,0xa00100,0xa00100,0xa00200};
 for(unsigned i=0;i<4;++i)if(p==sites[i]&&n==4){uint32_t ins=0x94000000u|((targets[i]-sites[i])/4u);if(bad_branch)++ins;memcpy(out,&ins,4);return 1;}
 for(const auto &b:melody_ui_pins99)if(p>=b.va&&p+n>=p&&p+n<=b.va+b.size){memcpy(out,b.bytes+p-b.va,n);if(bad_pin&&p==melody_ui_pins99[0].va)((unsigned char*)out)[0]^=1;return 1;}
 return 0;
}
static void list_append(void *p,void *c){
 const uintptr_t h=(uintptr_t)p+0x28,last=value(p,0x38);void *node=make(0x28);
 memory(node,0,0xb8f958);memory(node,8,h);memory(node,16,last);memory(node,24,(uintptr_t)c);
 memory((void*)last,8,(uintptr_t)node);memory(p,0x38,(uintptr_t)node);
}
extern "C" void melody99_ui_host_append(void *p,void *c){++stock_appends;if(throw_original)throw std::runtime_error("append");list_append(p,c);}
extern "C" void melody99_ui_host_transition(void*,void*,void*){++transitions;if(throw_transition)throw std::runtime_error("transition");}
extern "C" void melody99_ui_host_close(void*,void*,uintptr_t){++closes;if(throw_close)throw std::runtime_error("close");}
extern "C" void melody99_ui_host_notify(void*){++notifications;}
extern "C" int iq4_f4_menu_new_03(size_t n,void **p){if(++allocations==fail_allocation)return 0;*p=make(n);return 1;}
extern "C" int iq4_f4_menu_ctor_03(uintptr_t ctor,void *p){
 if(ctor==0x4e5744){memory(p,0,0xb8f9b8);memory(p,0x18,0xb8faa0);memory(p,0x20,0xc22908);
  memory(p,0x28,0xc22960);memory(p,0x30,(uintptr_t)p+0x28);memory(p,0x38,(uintptr_t)p+0x28);
 }else if(ctor==0x4e9d30)memory(p,0,0xb90748);else return 0;return 1;
}
extern "C" int iq4_f4_menu_append_03(void *p,void *c){++extension_appends;list_append(p,c);return 1;}
extern "C" uint32_t iq4_extensions_installation_stage_02(void){return stage;}
extern "C" int iq4_f4_native_current_02(uintptr_t *q){if(no_thread)return 0;*q=(uintptr_t)host_queue;return 1;}
extern "C" uint64_t iq4_f4_native_tid_02(){return host_tid;}
static unsigned lock_reads157,lock_fault157,unlock_fault157,subscriptions157;
extern "C" int iq4_f4_native_queue_lock_05(uintptr_t p){return ++lock_reads157!=lock_fault157&&p==0xf553c0;}
extern "C" int iq4_f4_native_mutex_unlock_02(uintptr_t p,int *rc){*rc=lock_reads157==unlock_fault157;return p==0xf553c0;}
extern "C" int iq4_f4_native_event_construct_02(void *p,const char*){memory(p,0,0xc237a0);return 1;}
extern "C" int iq4_f4_native_construct_observer_02(void *p,const char*,uintptr_t q){((NativeObserver99*)p)->queue=q;return 1;}
extern "C" int iq4_f4_native_subscribe_02(void *o,uintptr_t e){
 ++subscriptions157;
 void *entry=make(0x88);const uintptr_t h=(uintptr_t)host_queue+0x78,node=(uintptr_t)entry+0x68;
 memory(entry,8,e);memory(entry,0x30,(uintptr_t)host_queue);memory(entry,0x40,(uintptr_t)o);
 memory(entry,0x68,0xc23cb8);memory(entry,0x70,h);memory(entry,0x78,h);memory(entry,0x80,(uintptr_t)entry);
 memory(host_queue,0x80,node);memory(host_queue,0x88,node);return 1;
}
static unsigned post_failures157;
static bool quiesce_post157;
extern "C" int iq4_f4_native_event_notify_02(void*){
 ++posts;
 if(quiesce_post157){iq4_melody_ui_quiesce_99();return 0;}
 if(post_failures157){--post_failures157;return 0;}
 return 1;
}
extern "C" void iq4_l10n_title_bind_70(void *p,uint32_t title){u32(p,0x14,title);}
extern "C" char *iq4_l10n_copy_70(char *b,int32_t n,const char *s){if(n>0){size_t bytes=strlen(s);if(bytes>=(size_t)n)bytes=n-1;memcpy(b,s,bytes);b[bytes]=0;}return b;}
extern "C" int iq4_melody_start_99(uint32_t song){++starts;if(reject_start)return 0;song_sample=song;status_sample=1;return 1;}
extern "C" void iq4_melody_stop_99() noexcept {++stops;status_sample=2;}
extern "C" uint32_t iq4_melody_status_99(){return status_sample;}
extern "C" uint32_t iq4_melody_song_99(){return song_sample;}
extern "C" int iq4_melody_available_99(){return !unavailable;}
static void reset(){
 for(const auto &b:blocks)free((void*)b.address);blocks.clear();parent_bound=melody_menu=owner_dialog=nullptr;memset(items,0,sizeof items);
 queue=manager=building=held=0;wake={};host_tid=1;posts=0;stock_appends=extension_appends=allocations=fail_allocation=starts=stops=transitions=closes=notifications=status_sample=song_sample=0;
 stage=100;unavailable=bad_pin=bad_branch=no_thread=throw_original=throw_transition=throw_close=reject_start=false;
 host_queue=make(0x200);host_manager=make(0x100);host_dialog=nullptr;
 memory(host_queue,0,0xb91f48);memory(host_queue,0x1c8,(uintptr_t)host_manager);memory(host_manager,0,0xb8f358);memory(host_manager,8,(uintptr_t)host_queue);
 const uintptr_t subscribers=(uintptr_t)host_queue+0x78;memory(host_queue,0x80,subscribers);memory(host_queue,0x88,subscribers);
 const uintptr_t priority=(uintptr_t)host_manager+0x50;memory(host_manager,0x58,priority);memory(host_manager,0x60,priority);
}
static void *parent(){void *p=make(0x118);assert(iq4_f4_menu_ctor_03(0x4e5744,p));u32(p,0x14,0x323);return p;}
static void *original(){void *p=make(0x118);assert(iq4_f4_menu_ctor_03(0x4e5744,p));u32(p,0x14,0x243);return p;}
static void page(){
 host_dialog=make(0x4c0);memory(host_dialog,0,0xb931b0);memory(host_dialog,0xb0,(uintptr_t)host_manager);
 memory(host_dialog,0x128,0xb90020);u32(host_dialog,0x128+0x348,2);memory(host_dialog,0x128+0x318,(uintptr_t)melody_menu);
 void *node=make(0x28);memory(node,24,(uintptr_t)host_dialog);memory(host_manager,0x88,(uintptr_t)node);
}
static char *name(void *p,char *out){return ((char*(*)(void*,char*,int32_t))((uintptr_t*)value(p))[3])(p,out,64);}
static char *detail(void *p,char *out){return ((char*(*)(void*,char*,int32_t))((uintptr_t*)value(p))[4])(p,out,64);}
static uint32_t select(void *p){return ((uint32_t(*)(void*))((uintptr_t*)value(p))[10])(p);}
static uint32_t is_enabled(void *p){return ((uint32_t(*)(void*))((uintptr_t*)value(p))[12])(p);}
int main(){
 reset();iq4_melody_system_append_99(parent(),original());page();
 assert(wake.ready);quiesce_post157=true;host_tid=2;
 iq4_melody_ui_post_refresh_99();quiesce_post157=false;
 assert(posts==1&&!wake.ready&&!wake.pending);
 for(unsigned failed:{1u,2u}){
  reset();iq4_melody_system_append_99(parent(),original());page();
  assert(wake.ready);const unsigned prior=notifications;
  post_failures157=failed;host_tid=2;status_sample=4;
  iq4_melody_ui_post_refresh_99();assert(posts==2&&wake.pending&&notifications==prior);
  host_tid=1;
  wake_notified(&wake.observer,wake.event);wake_notified(&wake.observer,wake.event);
  assert(notifications==prior+1&&!wake.pending);
 }
 for(unsigned fault=1;fault<=2;++fault){
  reset();lock_reads157=subscriptions157=0;short_read157=fault;
  iq4_melody_system_append_99(parent(),original());page();
  assert(!wake.ready&&subscriptions157==fault-1);
  for(unsigned i=1;i<=2;++i){
   assert(select(items[0])==0&&starts==i&&subscriptions157==1&&wake.ready);
   unsigned prior=notifications;host_tid=2;status_sample=4;
   iq4_melody_ui_post_refresh_99();host_tid=1;
   wake_notified(&wake.observer,wake.event);assert(notifications==prior+1&&!wake.pending);
  }
 }
 for(unsigned fault:{1u,2u})for(bool unlock:{false,true}){
  reset();lock_reads157=subscriptions157=0;
  lock_fault157=unlock?0:fault;unlock_fault157=unlock?fault:0;
  iq4_melody_system_append_99(parent(),original());page();
  assert(!wake.ready&&subscriptions157==fault-1);
  bind_wake();bind_wake();iq4_melody_ui_post_refresh_99();
  assert(lock_reads157==fault&&!wake.ready&&subscriptions157==fault-1&&!posts);
 }
 lock_fault157=unlock_fault157=0;
 reset();void *p=parent(),*o=original();iq4_melody_system_append_99(p,o);
 assert(stock_appends==1&&extension_appends==6&&present(p,o)==1&&present(p,melody_menu)==1&&parent_bound==p);
 assert(value32(melody_menu,0x14)==IQ4_L10N_MELODY99&&starts==0&&stops==0);
 char b[64];assert(!strcmp(name(melody_menu,b),"Melody Test")&&!strcmp(detail(melody_menu,b),"Ready"));
 const char *const expected[]={"Two Tigers","Ode to Joy","Fur Elise","Stop","Melody Status"};
 for(unsigned i=0;i<5;++i)assert(!strcmp(name(items[i],b),expected[i]));
 assert(select(items[0])==0&&starts==0);page();assert(!is_enabled(items[Stop])&&is_enabled(items[Status]));
 for(unsigned song=0;song<3;++song){assert(select(items[song])==0&&starts==song+1&&song_sample==song&&owner_dialog==host_dialog);assert(!strcmp(detail(items[song],b),"Playing"));}
 unsigned count=stops;for(unsigned i=0;i<5;++i)detail(items[i],b);menu_value(nullptr,b,sizeof b);assert(stops==count);
 assert(select(items[Status])==0&&starts==3);iq4_melody_ui_refresh_99();assert(notifications==4);
 assert(wake.ready==1);unsigned before=notifications;host_tid=2;status_sample=0; iq4_melody_ui_post_refresh_99();assert(posts==1&&notifications==before);
 wake_notified(&wake.observer,wake.event);assert(notifications==before&&wake.pending==1);
 host_tid=1;wake_notified(&wake.observer,wake.event);assert(notifications==before+1&&wake.pending==0);
 iq4_melody_ui_quiesce_99();assert(wake.ready==0&&wake.pending==0);
 host_tid=2;iq4_melody_ui_post_refresh_99();assert(posts==1&&wake.pending==0);
 host_tid=1;select(items[2]);assert(wake.ready==1&&owner_dialog==host_dialog);
 host_tid=2;status_sample=0;iq4_melody_ui_post_refresh_99();assert(posts==2);
 host_tid=1;wake_notified(&wake.observer,wake.event);assert(notifications==before+3);
 status_sample=1;
 assert(select(items[Stop])==0&&stops==count+1&&!owner_dialog);
 unavailable=true;status_sample=3;assert(!is_enabled(items[0])&&select(items[0])==0&&starts==4);assert(!strcmp(detail(items[Status],b),"Backend unavailable"));unavailable=false;
 select(items[0]);void *nav=(char*)host_dialog+0x128;
 iq4_melody_menu_transition_99(nav,o,p);assert(owner_dialog==host_dialog); // Unowned page dispatch.
 iq4_melody_menu_transition_99(nav,melody_menu,melody_menu);assert(owner_dialog==host_dialog);
 iq4_melody_menu_transition_99(nav,melody_menu,p);assert(!owner_dialog&&stops==count+2&&transitions==3);
 select(items[1]);iq4_melody_dialog_close_99(host_manager,o,0x4e2bdc);assert(owner_dialog==host_dialog);
 iq4_melody_dialog_close_99(host_manager,host_dialog,0x4e2bdc);assert(!owner_dialog&&stops==count+3&&closes==2);
 select(items[2]);iq4_melody_ui_before_show_99(host_manager,host_dialog);assert(owner_dialog==host_dialog);
 iq4_melody_ui_before_show_99(host_manager,o);assert(!owner_dialog&&stops==count+4);
 select(items[1]);memory(host_manager,0x58,(uintptr_t)o);assert(!is_enabled(items[0])&&select(items[0])==0);memory(host_manager,0x58,(uintptr_t)host_manager+0x50);
 no_thread=true;assert(select(items[0])==0);no_thread=false;
 reject_start=true;owner_dialog=nullptr;select(items[0]);assert(!owner_dialog);reject_start=false;
 iq4_melody_system_append_99(p,o);assert(stock_appends==2&&extension_appends==6);
 throw_original=true;bool threw=false;try{iq4_melody_system_append_99(p,o);}catch(const std::runtime_error&){threw=true;}assert(threw);throw_original=false;
 throw_transition=true;threw=false;try{iq4_melody_menu_transition_99(nav,o,p);}catch(const std::runtime_error&){threw=true;}assert(threw);
 throw_close=true;threw=false;try{iq4_melody_dialog_close_99(host_manager,o,0x1234);}catch(const std::runtime_error&){threw=true;}assert(threw);
 for(unsigned fail=0;fail<6;++fail){reset();p=parent();o=original();switch(fail){case 0:u32(p,0x14,0x178);break;case 1:bad_pin=true;break;case 2:bad_branch=true;break;case 3:no_thread=true;break;case 4:stage=99;break;case 5:u32(o,0x14,0x244);break;}iq4_melody_system_append_99(p,o);assert(stock_appends==1&&!extension_appends&&!parent_bound&&!starts&&!stops);}
 for(unsigned fail=1;fail<=6;++fail){reset();p=parent();o=original();fail_allocation=fail;iq4_melody_system_append_99(p,o);assert(held&&!building&&!parent_bound&&present(p,melody_menu)==0&&present(p,o)==1&&!starts&&!stops);}
 reset();puts("melody UI native layout, asynchronous action, unavailable, warning, exit and original exception cases pass");
}
