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
static unsigned allocations,fail_allocation,appends,fail_append,starts,stops,notifications;
static unsigned state_sample,value_reads,last_field;
static unsigned frequency_enabled,frequency_enables,frequency_disables,frequency_reads,last_frequency_field;
static const char *frequency_status="Checking frequencies";
static uint64_t host_tid=1;
static bool missing_thread,reject_start,throw_notify,fail_table,reject_frequency_enable;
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
extern "C" int iq4_power_start_116(){++starts;if(reject_start)return 0;state_sample=1;return 1;}
extern "C" void iq4_power_stop_116(){++stops;state_sample=2;}
extern "C" unsigned iq4_power_state_116(){return state_sample;}
extern "C" char *iq4_power_value_116(unsigned field,char *b,int32_t n){
 ++value_reads;last_field=field;
 if(!field)return iq4_l10n_copy_70(b,n,state_sample==1?"Collecting":"Stopped");
 if(n>0)snprintf(b,(size_t)n,"field %u",field);return b;
}
extern "C" int iq4_dvfs_enable_117(){++frequency_enables;if(reject_frequency_enable)return 0;frequency_enabled=1;return 1;}
extern "C" void iq4_dvfs_disable_117(){++frequency_disables;frequency_enabled=0;}
extern "C" unsigned iq4_dvfs_enabled_117(){return frequency_enabled;}
extern "C" char *iq4_dvfs_value_117(unsigned field,char *b,int32_t n){
 ++frequency_reads;last_frequency_field=field;
 if(!field)return iq4_l10n_copy_70(b,n,frequency_enabled?"On (test)":"Off");
 if(field==1)return iq4_l10n_copy_70(b,n,frequency_status);
 if(n>0)snprintf(b,(size_t)n,"frequency %u",field);return b;
}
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
 queue=manager=ui_tid=building=held=0;allocations=fail_allocation=appends=fail_append=starts=stops=notifications=0;
 state_sample=value_reads=last_field=0;host_tid=1;chinese=0;
 frequency_enabled=frequency_enables=frequency_disables=frequency_reads=last_frequency_field=0;
 frequency_status="Checking frequencies";
 missing_thread=reject_start=throw_notify=fail_table=reject_frequency_enable=false;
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
 assert(parent_bound==p&&present(p,power_menu)==1&&appends==Items+1&&starts==0&&stops==0);
 assert(AutoFrequency==0&&!frequency_enabled&&!frequency_enables&&!frequency_disables);
 assert(value32(power_menu,0x14)==1271&&IQ4_L10N_POWER116==1271);
 char b[96];assert(!strcmp(name(power_menu,b),"Power Diagnostics"));
 assert(!strcmp(iq4_l10n_title_text_70(nullptr,1271),"Power Diagnostics"));
 /* Keep the original native inheritance slots and only replace documented
  * naming/action/availability slots. Actual callbacks use native vtable+2. */
 for(unsigned i=0;i<24;++i){uintptr_t native;assert(word(0xb8f9a8+8*i,&native));if(i!=5&&i!=6)assert(menu_table[i]==native);}
 for(unsigned i=0;i<22;++i){uintptr_t native;assert(word(0xb90738+8*i,&native));if(i!=5&&i!=6&&i!=12&&i!=14)assert(item_table[i]==native);}
 assert(select(items[Start])==0&&starts==0);
 assert(select(items[AutoFrequency])==0&&!frequency_enables);
 page();assert(is_enabled(items[Start])&&!is_enabled(items[Stop])&&is_enabled(items[AutoFrequency]));
 assert(!strcmp(name(items[AutoFrequency],b),"Auto Frequency")&&!strcmp(detail(items[AutoFrequency],b),"Off"));
 unsigned before=notifications;
 assert(select(items[AutoFrequency])==0&&frequency_enabled&&frequency_enables==1&&notifications==before+1);
 assert(!strcmp(detail(items[AutoFrequency],b),"On (test)")&&!starts&&!stops);
 assert(select(items[AutoFrequency])==0&&!frequency_enabled&&frequency_disables==1);
 reject_frequency_enable=true;select(items[AutoFrequency]);
 assert(!frequency_enabled&&frequency_enables==2&&!strcmp(detail(items[AutoFrequency],b),"Off"));
 reject_frequency_enable=false;before=notifications;
 assert(select(items[Start])==0&&starts==1&&state_sample==1&&notifications==before+1);
 assert(!is_enabled(items[Start])&&select(items[Start])==0&&starts==1);
 for(unsigned i=0;i<Fields;++i){detail(items[FirstField+i],b);assert(last_field==i);}
 for(unsigned i=0;i<PolicyFields;++i){detail(items[FirstPolicyField+i],b);assert(last_frequency_field==i+1);}
 before=notifications;assert(!strcmp(detail(items[Watts],b),"Not measured"));
 assert(!strcmp(name(items[Scope],b),"Sampling"));
 assert(!strcmp(detail(items[Scope],b),"Read-only")&&starts==1&&stops==0&&notifications==before);
 assert(select(items[Refresh])==0&&notifications==before+1&&starts==1&&stops==0);
 select(items[AutoFrequency]);assert(frequency_enabled&&frequency_enables==3&&starts==1&&state_sample==1);
 /* No UI polling/subscription: leaving for LV/capture does not stop the
  * runtime. Actions from covered/foreign menus or threads are rejected. */
 memory(host_dialog,0x128+0x318,(uintptr_t)p);
 assert(select(items[Stop])==0&&stops==0&&state_sample==1);
 assert(select(items[AutoFrequency])==0&&frequency_enabled&&frequency_disables==1);
 memory(host_dialog,0x128+0x318,(uintptr_t)power_menu);
 memory(host_manager,0x58,(uintptr_t)p);assert(select(items[Stop])==0&&stops==0);
 assert(select(items[AutoFrequency])==0&&frequency_enabled&&frequency_disables==1);
 memory(host_manager,0x58,(uintptr_t)host_manager+0x50);
 host_tid=2;assert(select(items[Stop])==0&&stops==0);
 assert(select(items[AutoFrequency])==0&&frequency_enabled&&frequency_disables==1);host_tid=1;
 missing_thread=true;assert(select(items[Stop])==0&&stops==0);
 assert(select(items[AutoFrequency])==0&&frequency_enabled&&frequency_disables==1);missing_thread=false;
 assert(select(items[Stop])==0&&stops==1&&state_sample==2);
 for(unsigned i=FirstPolicyField;i<Items;++i)assert(select(items[i])==0&&starts==1&&stops==1&&frequency_enabled&&frequency_disables==1);
 chinese=1;assert(!strcmp(name(power_menu,b),"功耗诊断"));
 assert(!strcmp(iq4_l10n_title_text_70(nullptr,1271),"功耗诊断"));
 assert(!strcmp(name(items[AutoFrequency],b),"自动调频"));
 assert(!strcmp(detail(items[AutoFrequency],b),"开启（测试）"));
 select(items[AutoFrequency]);assert(!frequency_enabled&&frequency_disables==2&&!strcmp(detail(items[AutoFrequency],b),"关闭"));
 select(items[AutoFrequency]);assert(frequency_enabled&&frequency_enables==4&&!strcmp(detail(items[AutoFrequency],b),"开启（测试）"));
 const char *const policy_chinese[]={"调频状态","可用频率（千赫）","工作／目标（兆赫）","可见／策略／硬件（兆赫）",
  "降档／升档次数","原厂资源状态","调频错误","活动租约／CPU","待机档位"};
 for(unsigned i=0;i<PolicyFields;++i)assert(!strcmp(name(items[FirstPolicyField+i],b),policy_chinese[i]));
 const char *const statuses[][2]={
  {"Checking frequencies","正在检查频率"},{"Performance for work","工作频率已恢复"},
  {"Native resources active","原厂资源活动中"},{"CPU work detected","检测到CPU活动"},
  {"Waiting for idle","等待空闲"},{"Idle frequency active","待机频率已生效"},
  {"Frequency policy stopped","调频策略已停止"}
 };
 for(const auto &s:statuses){frequency_status=s[0];assert(!strcmp(detail(items[FirstPolicyField],b),s[1]));}
 assert(!strcmp(name(items[Scope],b),"采样"));
 assert(!strcmp(name(items[Start],b),"开始采集（180秒）"));
 assert(!strcmp(name(items[FirstField+8],b),"JPEG排队／执行／渲染"));
 assert(!strcmp(name(items[FirstField+14],b),"CPU驱动"));
 assert(!strcmp(name(items[FirstField+15],b),"硬件报告频率"));
 assert(!strcmp(name(items[FirstField+19],b),"任务归属未知"));
 assert(!strcmp(detail(items[Watts],b),"未测量")&&!strcmp(detail(items[Scope],b),"只读"));
 assert(!strcmp(detail(power_menu,b),"已停止"));
 chinese=0;assert(!strcmp(name(power_menu,b),"Power Diagnostics"));
 for(const auto &s:statuses){frequency_status=s[0];assert(!strcmp(detail(items[FirstPolicyField],b),s[0]));}
 select(items[AutoFrequency]);assert(!frequency_enabled&&frequency_disables==3&&!strcmp(detail(items[AutoFrequency],b),"Off"));
 for(unsigned state=0;state<7;++state){state_sample=state;
  assert(is_enabled(items[Start])==(state==0||state==2||state==3||state==4));
  assert(is_enabled(items[Stop])==(state==1)&&is_enabled(items[AutoFrequency]));}
 state_sample=4;reject_start=true;select(items[Start]);assert(state_sample==4&&starts==2);
 reject_start=false;throw_notify=true;assert(select(items[Start])==0&&state_sample==1&&starts==3);
 unsigned allocated=allocations;iq4_power_menu_append_116(p);assert(allocations==allocated);
 /* Invalid parent/owner/tree does not allocate or launch a sampler. */
 for(unsigned bad=0;bad<6;++bad){reset();p=parent();switch(bad){
  case 0:u32(p,0x14,0x178);break;case 1:memory(p,0,0xb8f958);break;
  case 2:memory(p,0x20,0);break;case 3:missing_thread=true;break;
  case 4:host_tid=0;break;case 5:memory(host_manager,8,0);break;}
  iq4_power_menu_append_116(p);assert(!parent_bound&&!allocations&&!starts&&!stops&&!frequency_enables&&!frequency_disables);}
 for(unsigned fail=1;fail<=Items+1;++fail){reset();p=parent();fail_allocation=fail;
  iq4_power_menu_append_116(p);assert(held&&!building&&!parent_bound&&present(p,power_menu)==0&&!starts&&!stops&&!frequency_enables&&!frequency_disables);}
 for(unsigned fail=1;fail<=Items+1;++fail){reset();p=parent();fail_append=fail;
  iq4_power_menu_append_116(p);assert(held&&!building&&!parent_bound&&present(p,power_menu)==0&&!starts&&!stops&&!frequency_enables&&!frequency_disables);}
 reset();p=parent();fail_table=true;iq4_power_menu_append_116(p);assert(held&&!allocations&&!parent_bound);
 reset();puts("power UI: native virtual slots, bilingual frequency toggle/status, read-only sampling, covered-page rejection, retained collection and failure paths pass");
}
