/* Native-menu ABI fixture; all factory reads resolve to checked byte fixtures,
 * and no factory address or device/file sampling is executed on the host. */
#define IQ4_POWER_UI_HOST116
#include "ui.cpp"
#include "../melody_99/ui_pins.h"
#define IQ4_L10N_HOST
extern "C" {
#include "../localization_70/localization.c"
}
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdexcept>
#include <vector>

struct Block {uintptr_t address;size_t size;};
static std::vector<Block> blocks;
static void *host_queue,*host_manager,*host_dialog;
static unsigned allocations,fail_allocation,appends,fail_append,notifications;
static unsigned frequency_desired,frequency_sets;
static uint64_t host_tid=1;
static bool missing_thread,throw_notify,fail_table,reject_frequency_set;
static int chinese;
static void *make(size_t n){void *p=calloc(1,n);assert(p);blocks.push_back({(uintptr_t)p,n});return p;}
static void memory(void *p,size_t o,uintptr_t v){memcpy((char*)p+o,&v,8);}
static uintptr_t value(void *p,size_t o=0){uintptr_t v;memcpy(&v,(char*)p+o,8);return v;}
static void u32(void *p,size_t o,uint32_t v){memcpy((char*)p+o,&v,4);}
static uint32_t value32(void *p,size_t o){uint32_t v;memcpy(&v,(char*)p+o,4);return v;}
extern "C" int power116_ui_host_read(uintptr_t p,void *out,size_t n){
 for(const auto &b:blocks)if(p>=b.address&&p+n>=p&&p+n<=b.address+b.size){memcpy(out,(void*)p,n);return 1;}
 for(const auto &b:melody_ui_pins99)if(p>=b.va&&p+n>=p&&p+n<=b.va+b.size){
  if(fail_table&&p==0xb90738)return 0;memcpy(out,b.bytes+p-b.va,n);return 1;
 }
 return 0;
}
extern "C" void power116_ui_host_notify(void *p){assert(p==(char*)power_menu+0x60);++notifications;if(throw_notify)throw std::runtime_error("notify");}
extern "C" int iq4_f4_native_current_02(uintptr_t *out){if(missing_thread)return 0;*out=(uintptr_t)host_queue;return 1;}
extern "C" uint64_t iq4_f4_native_tid_02(){return host_tid;}
extern "C" int iq4_l10n_host_chinese_70(){return chinese;}
extern "C" int iq4_dvfs_set_desired_117(unsigned setting){
 ++frequency_sets;assert(setting<=1);
 if(reject_frequency_set)return 0;
 frequency_desired=setting;return 1;
}
extern "C" unsigned iq4_dvfs_desired_117(){return frequency_desired;}
static unsigned known157=1;
extern "C" unsigned iq4_dvfs_preference_known_157(){return known157;}
extern "C" int iq4_f4_menu_new_03(size_t n,void **out){
 if(++allocations==fail_allocation)return 0;*out=make(n);return 1;
}
extern "C" int iq4_f4_menu_ctor_03(uintptr_t ctor,void *p){
 if(ctor==0x4e5744){memory(p,0,0xb8f9b8);memory(p,0x18,0xb8faa0);memory(p,0x20,0xc22908);
  memory(p,0x28,0xc22960);memory(p,0x30,(uintptr_t)p+0x28);memory(p,0x38,(uintptr_t)p+0x28);
 }else if(ctor==0x4e9d30)memory(p,0,0xb90748);else return 0;return 1;
}
extern "C" int iq4_f4_menu_append_03(void *p,void *c){
 if(++appends==fail_append)return 0;
 const uintptr_t h=(uintptr_t)p+0x28,last=value(p,0x38);void *node=make(0x28);
 memory(node,0,0xb8f958);memory(node,8,h);memory(node,16,last);memory(node,24,(uintptr_t)c);
 memory((void*)last,8,(uintptr_t)node);memory(p,0x38,(uintptr_t)node);return 1;
}
static void reset(){
 for(const auto &b:blocks)free((void*)b.address);blocks.clear();parent_bound=power_menu=nullptr;
 memset(items,0,sizeof items);memset(menu_table,0,sizeof menu_table);memset(item_table,0,sizeof item_table);
 queue=manager=ui_tid=building=held=0;allocations=fail_allocation=appends=fail_append=notifications=0;
 host_tid=1;chinese=0;frequency_desired=frequency_sets=0;
 missing_thread=throw_notify=fail_table=reject_frequency_set=false;
 host_queue=make(0x200);host_manager=make(0x100);host_dialog=nullptr;
 memory(host_queue,0,0xb91f48);memory(host_queue,0x1c8,(uintptr_t)host_manager);
 memory(host_manager,0,0xb8f358);memory(host_manager,8,(uintptr_t)host_queue);
 const uintptr_t priority=(uintptr_t)host_manager+0x50;
 memory(host_manager,0x58,priority);memory(host_manager,0x60,priority);
 const uintptr_t normal=(uintptr_t)host_manager+0x78;
 memory(host_manager,0x80,normal);memory(host_manager,0x88,normal);
}
static void *parent(){void *p=make(0x118);assert(iq4_f4_menu_ctor_03(0x4e5744,p));u32(p,0x14,0x323);return p;}
static void page(){
 host_dialog=make(0x4c0);memory(host_dialog,0,0xb931b0);memory(host_dialog,0xb0,(uintptr_t)host_manager);
 memory(host_dialog,0x128,0xb90020);u32(host_dialog,0x128+0x348,2);
 memory(host_dialog,0x128+0x318,(uintptr_t)power_menu);
 void *node=make(0x28);memory(node,24,(uintptr_t)host_dialog);memory(host_manager,0x88,(uintptr_t)node);
}
static char *name(void *p,char *b){return ((char*(*)(void*,char*,int32_t))((uintptr_t*)value(p))[3])(p,b,96);}
static char *detail(void *p,char *b){return ((char*(*)(void*,char*,int32_t))((uintptr_t*)value(p))[4])(p,b,96);}
static uint32_t select(void *p){return ((uint32_t(*)(void*))((uintptr_t*)value(p))[10])(p);}
static uint32_t is_enabled(void *p){return ((uint32_t(*)(void*))((uintptr_t*)value(p))[12])(p);}
int main(){
 reset();void *p=parent();iq4_power_menu_append_116(p);
 assert(parent_bound==p&&present(p,power_menu)==1&&appends==3&&Items==2&&!frequency_sets);
 assert(value32(power_menu,0x14)==1271&&IQ4_L10N_POWER116==1271);
 char b[96];assert(!strcmp(name(power_menu,b),"Dynamic Frequency"));
 assert(!strcmp(iq4_l10n_title_text_70(nullptr,1271),"Dynamic Frequency"));
 assert(!strcmp(detail(power_menu,b),"Off"));
 known157=0;
 assert(!strcmp(detail(power_menu,b),"Settings Unavailable"));
 assert(!*detail(items[Off],b)&&!*detail(items[On],b));
 chinese=1;assert(!strcmp(detail(power_menu,b),"设置不可用"));chinese=0;
 known157=1;
 /* This menu exposes exactly the two desired-state choices. Diagnostic
  * start/stop/refresh and numeric status fields no longer exist in its tree. */
 assert(present(power_menu,items[Off])==1&&present(power_menu,items[On])==1);
 assert(!strcmp(name(items[Off],b),"Off")&&!strcmp(name(items[On],b),"On"));
 assert(!strcmp(detail(items[Off],b),"Selected")&&!strcmp(detail(items[On],b),""));
 for(unsigned i=0;i<24;++i){uintptr_t native;assert(word(0xb8f9a8+8*i,&native));if(i!=5&&i!=6)assert(menu_table[i]==native);}
 for(unsigned i=0;i<22;++i){uintptr_t native;assert(word(0xb90738+8*i,&native));if(i!=5&&i!=6&&i!=12&&i!=14)assert(item_table[i]==native);}
 /* Choices cannot write outside their validated native foreground page. */
 assert(select(items[On])==0&&!frequency_sets);
 page();assert(is_enabled(items[Off])&&is_enabled(items[On]));
 unsigned before=notifications;
 assert(select(items[On])==1&&frequency_desired==1&&frequency_sets==1&&notifications==before+1);
 assert(!strcmp(detail(power_menu,b),"On"));
 assert(!strcmp(detail(items[Off],b),"")&&!strcmp(detail(items[On],b),"Selected"));
 assert(select(items[Off])==1&&!frequency_desired&&frequency_sets==2);
 /* Failed persistence/admission must not show the attempted value as saved
  * or close the choice page. Backend errors stay internal to the controller. */
 reject_frequency_set=true;before=notifications;
 assert(select(items[On])==0&&!frequency_desired&&frequency_sets==3&&notifications==before+1);
 assert(!strcmp(detail(power_menu,b),"Off")&&!strcmp(detail(items[On],b),""));
 reject_frequency_set=false;
 memory(host_dialog,0x128+0x318,(uintptr_t)p);
 assert(select(items[On])==0&&frequency_sets==3);
 memory(host_dialog,0x128+0x318,(uintptr_t)power_menu);
 memory(host_manager,0x58,(uintptr_t)p);assert(select(items[On])==0&&frequency_sets==3);
 memory(host_manager,0x58,(uintptr_t)host_manager+0x50);
 host_tid=2;assert(select(items[On])==0&&frequency_sets==3);host_tid=1;
 missing_thread=true;assert(select(items[On])==0&&frequency_sets==3);missing_thread=false;
 assert(!enabled(nullptr)&&activate(nullptr)==0&&frequency_sets==3);
 chinese=1;assert(!strcmp(name(power_menu,b),"动态调频"));
 assert(!strcmp(iq4_l10n_title_text_70(nullptr,1271),"动态调频"));
 assert(!strcmp(name(items[Off],b),"关闭")&&!strcmp(name(items[On],b),"开启"));
 assert(!strcmp(detail(power_menu,b),"关闭"));
 assert(select(items[On])==1&&frequency_desired==1);
 assert(!strcmp(detail(power_menu,b),"开启")&&!strcmp(detail(items[On],b),"已选择"));
 chinese=0;assert(!strcmp(name(power_menu,b),"Dynamic Frequency")&&!strcmp(detail(power_menu,b),"On"));
 throw_notify=true;assert(select(items[Off])==1&&!frequency_desired);
 unsigned allocated=allocations;iq4_power_menu_append_116(p);assert(allocations==allocated);
 /* Loading a previously saved On is a pure display query: constructor and
  * repaint do not re-enable, sample or save anything. Runtime startup owns it. */
 reset();frequency_desired=1;p=parent();iq4_power_menu_append_116(p);
 assert(parent_bound==p&&!frequency_sets&&!strcmp(detail(power_menu,b),"On"));
 assert(!strcmp(detail(items[On],b),"Selected")&&!frequency_sets);
 for(unsigned bad=0;bad<6;++bad){reset();p=parent();switch(bad){
  case 0:u32(p,0x14,0x178);break;case 1:memory(p,0,0xb8f958);break;
  case 2:memory(p,0x20,0);break;case 3:missing_thread=true;break;
  case 4:host_tid=0;break;case 5:memory(host_manager,8,0);break;}
  iq4_power_menu_append_116(p);assert(!parent_bound&&!allocations&&!frequency_sets);}
 for(unsigned fail=1;fail<=Items+1;++fail){reset();p=parent();fail_allocation=fail;
  iq4_power_menu_append_116(p);assert(held&&!building&&!parent_bound&&present(p,power_menu)==0&&!frequency_sets);}
 for(unsigned fail=1;fail<=Items+1;++fail){reset();p=parent();fail_append=fail;
  iq4_power_menu_append_116(p);assert(held&&!building&&!parent_bound&&present(p,power_menu)==0&&!frequency_sets);}
 reset();p=parent();fail_table=true;iq4_power_menu_append_116(p);assert(held&&!allocations&&!parent_bound);
 reset();puts("dynamic frequency UI: only bilingual Off/On choices, saved preference display, rejected save, native owner and failure paths pass");
}
