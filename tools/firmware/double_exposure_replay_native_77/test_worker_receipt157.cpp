/* Join the actual storage worker and receipt implementation. Only the
 * native camera and independent render/transfer services are simulated. */
extern void receipt_lock157();extern void receipt_unlock157();
static bool audit_busy, audit_timeout,fail_idx, busy_abandon, guard_read_fail, guard_replace, fail_write;
static unsigned fail_counter;static void replace_guard();
static bool timeout_pause157;
#define IQ4_JOINED_RECEIPT157
#define main replay_fixture157
#include "test_runtime.cpp"
#undef main
extern "C" void iq4_new_raw_enqueue_55(void*,void*,void*);
extern "C" void iq4_new_raw_refs_55(void*,void*,uint8_t);
extern "C" void iq4_new_raw_node_event_55(void*);
extern "C" void iq4_new_raw_original_jpeg_pending_118(uintptr_t p,uint32_t index){assert(p==ifm&&index==1);++pending;}
extern "C" void iq4_new_raw_original_jpeg_notify_119(uintptr_t p,uint32_t index){assert(p==ifm+0x778&&index==1);}
extern "C" uint32_t iq4_new_raw_original_presence_110(uintptr_t p,uint32_t index){assert(p==ifm&&index==1);return catalog_flags;}
extern unsigned receipt_state157(uint64_t);extern unsigned receipt_scheduled157(uint64_t);
static uintptr_t pool2,cm2,payload2;
static void allocate_photo(){
 pool2=alloc(0x400); cm2=alloc(0x8200);payload2=alloc(0x2500);
 uintptr_t meta2=alloc(0x60),raw2=alloc(0x60),prod2=alloc(0x1500);
 put(pool2,0xdb4980);put(pool2+0x320,ifm);
 put(cm2+0x2090,pool2);put(cm2+0x2098,node);put(cm2+0x80f8,prod2);
 put(node+0x88,raw2);put(node+0x90,meta2);put(node+0xd8,1,4);put(meta2+0x40,payload2);
}
static void enqueue2(uint32_t num,const char*name){
 put(cm2+0x2330,num,4);put(payload2+0xb8,num,4);strcpy((char*)(node+0x25),name);
 iq4_new_raw_enqueue_55((void*)pool2,(void*)node,(void*)cm2);
 iq4_new_raw_refs_55((void*)pool2,(void*)node,catalog_flags);
 Iq4NewRawPolicy55 p{};assert(iq4_new_raw_policy_55(node,1,&p)==1&&p.format==format_saved.mode);
}
static void report(const char*which,int rc){
 int allow=iq4_new_raw_settings_enter_55(); if(allow)iq4_new_raw_settings_leave_55();
 printf("%s rc=%d pending=%u clears=%u active=%u serial1=%u serial2=%u sd2_scheduled=%u settings=%d bound=%d encodes=%u publish_attempts=%u ordinary_ticket_calls=%u read_fails=%u\n",which,rc,pending,pending_clears,iq4_new_raw_active_55(),receipt_state157(1),receipt_state157(2),receipt_scheduled157(2),allow,iq4_stock_jpeg_bound_01(),ordinary_encodes,ordinary_publishes,timing4k_begin_calls,fail_counter);
}
static void replace_guard(){
 iq4_new_raw_node_event_55((void*)node);enqueue2(2,"IMG0001.IIQ");pending=1;
}
int main(int argc,char**argv){
 assert(argc==2);std::string mode2=argv[1];
 auto match=[&](const char*key){return mode2.find(key)!=std::string::npos;};
 bool sd=match("_sd");
 scenario=sd?"replay_busy_sd_only":"replay_busy_both";
 if(match("only"))format_saved.mode=1;
 setup();allocate_photo();
 if(match("host"))catalog_flags|=8;
 if(!match("manual"))enqueue2(1,"IMG0001.IIQ");
 if(sd&&!match("manual")){iq4_new_raw_sd_pending_118(ifm);assert(pending==1);} else pending=1;
 if(match("mount_pause")){
  timeout_pause157=true;audit_timeout=true;
  for(unsigned n=1;n<=2;++n){
   assert(iq4_stock_jpeg_4k_01(task,1)==7);
   assert(requests==n&&releases==n&&pending&&!pending_clears);
   receipt_unlock157();
   assert(iq4_stock_jpeg_4k_01(task,1)==7&&requests==n);
   assert(iq4_de_replay_wait_77(task,0)==0x12345678);
  }
  assert(!pending&&pending_clears==1&&!iq4_new_raw_active_55());
  assert(!ordinary_encodes&&!ordinary_publishes&&iq4_stock_jpeg_bound_01());
  for(auto range:ranges)free((void*)range.a);
  return 0;
 }
 report("initial",0);
 fail_idx=match("readfail");if(match("wrongidx"))put(node+0xd8,2,4);
 audit_timeout=match("timeout");busy_abandon=match("lock");
 guard_read_fail=match("failguard");guard_replace=match("replaceguard");
 fail_write=match("writefail");
 if(match("removed")||busy_abandon)present[sd?0:1]=0;
 if(match("replay")){audit_busy=true;put(ifm+0xfb8,1,4);}
 int rc=iq4_stock_jpeg_4k_01(task,1);
 if(match("lock")||audit_busy)receipt_unlock157();
 report("first",rc);
 if(audit_busy){put(ifm+0xfb8,0,4);audit_busy=false;assert(iq4_de_replay_wait_77(task,0)==0x12345678);report("drain",rc);}
 present[sd?0:1]=1;audit_timeout=match("twice");guard_read_fail=guard_replace=fail_write=false;put(node+0xd8,1,4);
 if(pending&&!match("only")){cleanup_done=0;rc=iq4_stock_jpeg_4k_01(task,1);report("retry",rc);}
 if(match("consecutive")){
  assert(!pending&&!iq4_new_raw_active_55());cleanup_done=0;replace_guard();rc=iq4_stock_jpeg_4k_01(task,1);report("next",rc);
 }
 for(unsigned i=0;i<3;++i)assert(iq4_de_replay_wait_77(task,0)==0x12345678);
 report("after_wait",rc);
 const unsigned expected=match("consecutive")?2u:(match("removed")||match("twice")||match("readfail_only"))?0u:1u;
 assert(ordinary_encodes==expected&&ordinary_publishes==expected);
 assert(iq4_stock_jpeg_bound_01()&&!get(power[0]+0x17c,4)&&!get(power[1]+0x17c,4));
 if(match("replaceguard")){
  assert(pending==1&&pending_clears==0&&receipt_state157(1)==0&&receipt_state157(2)==1);
  iq4_new_raw_node_event_55((void*)node);
 }else if(match("readfail_only")){
  assert(pending&&receipt_state157(1)==1&&fail_counter==1);
  iq4_new_raw_node_event_55((void*)node);
 }else{
  assert(!pending&&pending_clears==(match("removed")||match("twice")||match("failguard")));
  if(!pending_clears)assert(rc==0);
 }
 assert(!iq4_new_raw_active_55()&&iq4_new_raw_settings_enter_55());
 iq4_new_raw_settings_leave_55();
 for(auto range:ranges)free((void*)range.a);
}
