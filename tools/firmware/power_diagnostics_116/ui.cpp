#include "ui.h"
#include "runtime.h"
#include "../power_policy_117/runtime.h"
#include "../localization_70/localization.h"
#include "../f4_native_menu_03/native_calls.h"
#include "../f4_native_source_02/native_calls.h"
#include "../native_runtime_01/self_read.h"
#include <stddef.h>
#include <stdint.h>
#include <string.h>

namespace {
enum { AutoFrequency=0,Start=1,Stop=2,Refresh=3,FirstPolicyField=4,PolicyFields=9,
       FirstField=FirstPolicyField+PolicyFields,Fields=20,
       Watts=FirstField+Fields,Scope,Items };
static void *parent_bound,*power_menu,*items[Items];
static uintptr_t queue,manager,menu_table[24],item_table[22];
static uint64_t ui_tid;
static unsigned building,held;
static const char *const policy_fields[PolicyFields]={
 "Frequency Status","Frequencies (kHz)","Work / Target MHz","Visible / Policy / Hardware",
 "Down / Up Count","Native Resources","Frequency Error","Active Leases / CPU","Idle Level"
};
static const char *const fields[Fields]={
 "Status","Samples / Time","CPU Load (now/max)","App CPU/core (now/max)",
 "Policy Frequency","Governor","Capture active/total","LV Draws / Interval","JPEG queued/work/render",
 "Video","Idle Check","Sensor Temperature","Sample max / dropped","Frequency Range",
 "CPU Driver","Hardware Frequency","Tether Jobs","DE Workers","CPU Average","Unknown Owners"
};
#ifdef IQ4_POWER_UI_HOST116
extern "C" int power116_ui_host_read(uintptr_t,void *,size_t);
extern "C" void power116_ui_host_notify(void *);
static int read(uintptr_t p,void *out,size_t n){return power116_ui_host_read(p,out,n);}
static void notify(void *p){power116_ui_host_notify(p);}
#else
static int read(uintptr_t p,void *out,size_t n){return iq4_native_self_read_01(nullptr,p,out,n);}
static void notify(void *p){((void(*)(void*))0x70f2f8)(p);}
#endif
static bool rd(uintptr_t p,void *out,size_t n){
 return p>=4096&&n&&n<=4096&&p<=UINTPTR_MAX-n&&read(p,out,n)==1;
}
static bool word(uintptr_t p,uintptr_t *out){
 uintptr_t again;return rd(p,out,8)&&rd(p,&again,8)&&again==*out;
}
static bool pointer(const void *p){return (uintptr_t)p>=4096&&!((uintptr_t)p&7);}
static void put(void *p,size_t offset,uintptr_t v){memcpy((char*)p+offset,&v,8);}
static char *copy(char *b,int32_t n,const char *s){return iq4_l10n_copy_70(b,n,s);}
static bool capture_ui(){
 uintptr_t q,v,m,back;const uint64_t tid=iq4_f4_native_tid_02();
 if(!tid||(ui_tid&&tid!=ui_tid)||!iq4_f4_native_current_02(&q)||
  !word(q,&v)||v!=0xb91f48||!word(q+0x1c8,&m)||!word(m,&v)||v!=0xb8f358||
  !word(m+8,&back)||back!=q||(queue&&(queue!=q||manager!=m)))return false;
 queue=q;manager=m;ui_tid=tid;return true;
}
/* Same original SubMenu list layout pinned by melody_99/ui_pins.h. The
 * caller has checked those bytes and its patched branch before invoking us. */
static int present(void *parent,void *item){
 const uintptr_t h=(uintptr_t)parent+0x28;
 uintptr_t v,p,tail,prev=h,next,back,value;unsigned count=0,found=0;
 if(!word((uintptr_t)parent+0x18,&v)||v!=0xb8faa0||
  !word((uintptr_t)parent+0x20,&v)||v!=0xc22908||!word(h,&v)||v!=0xc22960||
  !word(h+8,&p)||!word(h+16,&tail))return -1;
 while(p!=h){
  if(!p||(p&7)||++count>64||!word(p,&v)||v!=0xb8f958||
   !word(p+8,&next)||!word(p+16,&back)||back!=prev||!word(p+24,&value))return -1;
  if(item&&value==(uintptr_t)item)++found;prev=p;p=next;
 }
 return tail==prev&&found<=1?(int)found:-1;
}
static bool active_page(){
 uintptr_t h,tail,v,d,owner;uint32_t depth;
 if(!queue||!capture_ui())return false;
 h=manager+0x50;
 if(!word(h+8,&v)||v!=h||!word(h+16,&v)||v!=h)return false;
 h=manager+0x78;
 return word(h+16,&tail)&&tail!=h&&word(tail+24,&d)&&pointer((void*)d)&&
  word(d,&v)&&v==0xb931b0&&word(d+0xb0,&owner)&&owner==manager&&
  word(d+0x128,&v)&&v==0xb90020&&rd(d+0x128+0x348,&depth,4)&&depth<=7&&
  word(d+0x128+0x308+8*depth,&v)&&v==(uintptr_t)power_menu;
}
static unsigned index(void *p){
 for(unsigned i=0;i<Items;++i)if(p&&p==items[i])return i;return Items;
}
static char *menu_name(void *,char *b,int32_t n){return copy(b,n,"Power Diagnostics");}
static char *menu_value(void *,char *b,int32_t n){return iq4_power_value_116(0,b,n);}
static char *item_name(void *p,char *b,int32_t n){
 const unsigned i=index(p);
 return copy(b,n,i==AutoFrequency?"Auto Frequency":i==Start?"Start (180 s)":i==Stop?"Stop":i==Refresh?"Refresh":
  i>=FirstPolicyField&&i<FirstField?policy_fields[i-FirstPolicyField]:
  i>=FirstField&&i<Watts?fields[i-FirstField]:i==Watts?"Power (W)":i==Scope?"Sampling":"");
}
static char *item_value(void *p,char *b,int32_t n){
 const unsigned i=index(p);
 if(i==AutoFrequency)return iq4_dvfs_value_117(0,b,n);
 if(i>=FirstPolicyField&&i<FirstField)return iq4_dvfs_value_117(i-FirstPolicyField+1,b,n);
 if(i>=FirstField&&i<Watts)return iq4_power_value_116(i-FirstField,b,n);
 return copy(b,n,i==Watts?"Not measured":i==Scope?"Read-only":"");
}
static uint32_t enabled(void *p){
 const unsigned i=index(p);
 if(held||i>=Items||!active_page())return 0;
 if(i==AutoFrequency)return 1; /* Independent of the finite sampler. */
 const unsigned state=iq4_power_state_116();
 if(i==Start)return state==0||state==2||state==3||state==4;
 if(i==Stop)return state==1;
 return 1;
}
static uint32_t activate(void *p){
 const unsigned i=index(p);
 if(i>Refresh||!enabled(p))return 0;
 /* Frequency selection changes the separate opt-in controller. Its readback
  * is authoritative even when enabling is rejected; no UI timer is added. */
 if(i==AutoFrequency){
  if(iq4_dvfs_enabled_117())iq4_dvfs_disable_117();
  else (void)iq4_dvfs_enable_117();
 }
 /* Sampler Start queues bounded work and only joins a completed worker;
  * its Stop is atomic. These sampling actions do not read files or poll. Leaving this page must not stop it:
  * the user needs to capture photographs and use LV during collection. */
 else if(i==Start)(void)iq4_power_start_116();
 else if(i==Stop)iq4_power_stop_116();
 try{notify((char*)power_menu+0x60);}catch(...){}
 return 0;
}
static bool construct(void **out,size_t n,uintptr_t ctor,uintptr_t *table){
 if(!iq4_f4_menu_new_03(n,out)||!*out||!iq4_f4_menu_ctor_03(ctor,*out))return false;
 put(*out,0,(uintptr_t)&table[2]);return true;
}
}
extern "C" void iq4_power_menu_append_116(void *parent){
 uintptr_t vt;uint32_t id;
 if(parent_bound||held||building||!pointer(parent)||!word((uintptr_t)parent,&vt)||
  vt!=0xb8f9b8||!rd((uintptr_t)parent+0x14,&id,4)||id!=0x323||
  present(parent,nullptr)!=0||!capture_ui())return;
 building=1;
 for(unsigned i=0;i<24;++i)if(!word(0xb8f9a8+8*i,menu_table+i))goto fail;
 for(unsigned i=0;i<22;++i)if(!word(0xb90738+8*i,item_table+i))goto fail;
 menu_table[5]=(uintptr_t)menu_name;menu_table[6]=(uintptr_t)menu_value;
 item_table[5]=(uintptr_t)item_name;item_table[6]=(uintptr_t)item_value;
 item_table[12]=(uintptr_t)activate;item_table[14]=(uintptr_t)enabled;
 if(!construct(&power_menu,0x118,0x4e5744,menu_table))goto fail;
 iq4_l10n_title_bind_70(power_menu,IQ4_L10N_POWER116);
 for(unsigned i=0;i<Items;++i)if(!construct(items+i,0x38,0x4e9d30,item_table)||
  !iq4_f4_menu_append_03(power_menu,items[i]))goto fail;
 if(!iq4_f4_menu_append_03(parent,power_menu)||present(parent,power_menu)!=1)goto fail;
 parent_bound=parent;building=0;return;
fail:
 held=1;building=0; /* Leave partial native-owned allocations resident. */
}
