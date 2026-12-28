/* Exercise the production format setter, persistence and capture policy in
 * distinct processes. All native camera objects come from the replay fixture. */
#include "../stock_storage_router_55/settings.h"
#define iq4_storage55_settings_load_01 fixture_load157
#define iq4_storage55_settings_save_01 fixture_save157
#define main replay_main157
#include "test_runtime.cpp"
#undef main
#undef iq4_storage55_settings_load_01
#undef iq4_storage55_settings_save_01
#include <cerrno>
#include <sys/wait.h>
#include <unistd.h>
static unsigned syncs157,first157,second157;
static unsigned persistent157,blocked157;
extern "C" {
const char *iq4_storage55_settings_test_root;
int iq4_storage55_settings_test_ubifs=1;
int iq4_storage55_settings_test_fault(unsigned op){
 if(blocked157==1&&syncs157>=first157&&(op==5||op==8))return EROFS;
 if(blocked157==2&&op==9)return EIO;
 if(op==6){++syncs157;if(syncs157==first157||syncs157==second157||
    (persistent157&&syncs157>=persistent157))return EIO;}
 return 0;
}
}
static void check_policy157(unsigned expected,int uncertain){
 unsigned value=99;Iq4NewRawPolicy55 snapshot{};
 assert(iq4_stock_xqd_format_get_55(&value)==1);
 assert(receipt_ops113.policy(receipt_ops113.context,&snapshot)==1);
 assert(value==expected&&snapshot.format==expected&&iq4_storage_format_uncertain_157()==uncertain);
}
static void boot157(unsigned stage,unsigned first,unsigned second,unsigned confirm){
 scenario="storage_restart";setup();
 if(stage==0){
  check_policy157(2,0);
  syncs157=0;first157=first;second157=second;
  assert(iq4_stock_xqd_format_set_55(1)==(first==0));
  const bool uncertain=first==6&&(second==7||second==8);
  check_policy157(first==0?1:2,uncertain);
 }else if(stage==1){
  const bool pending=first==6&&second==7;
  check_policy157(pending?0:first==0?1:2,pending);
  assert(iq4_stock_xqd_format_set_55(confirm)==1);
  check_policy157(confirm,0);
 }else check_policy157(confirm,0);
 for(auto range:ranges)free((void*)range.a);
}
static void failed_confirmation157(unsigned stage,bool retry,unsigned failure){
 scenario="storage_restart";setup();
 if(stage==0){
  check_policy157(2,0);syncs157=0;
  if(retry||!failure)persistent157=retry?6:7;
  else {blocked157=failure;first157=failure==1?7:0;}
  assert(!iq4_stock_xqd_format_set_55(1));check_policy157(2,1);
 }else if(stage==1&&retry){
  check_policy157(0,1);syncs157=0;
  if(!failure)persistent157=3;
  else {blocked157=failure;first157=failure==1?3:0;}
  assert(!iq4_stock_xqd_format_set_55(1));check_policy157(0,1);
 }else if(stage==3){
  check_policy157(1,0);
 }else{
  // A failed save or identical retry cannot silently enable JPEG Only.
  check_policy157(0,1);
  if(stage==2){assert(iq4_stock_xqd_format_set_55(1));check_policy157(1,0);}
 }
 for(auto range:ranges)free((void*)range.a);
}
int main(){
 const unsigned cases[][2]={{0,0},{4,5},{6,0},{6,7},{6,8},{7,8}};
 for(unsigned i=0;i<24;++i){
  char path[]="/tmp/iq4-format-restart-XXXXXX";assert(mkdtemp(path));
  iq4_storage55_settings_test_root=path;
  const Iq4Storage55Settings old={2,65,1};
  assert(iq4_storage55_settings_save_01(&old)==IQ4_STORAGE55_SETTINGS_OK);
  for(unsigned stage=0;stage<(i<18?3u:4u);stage++){
   pid_t pid=fork();assert(pid>=0);
   if(pid==0){
    if(i<18)boot157(stage,cases[i/3][0],cases[i/3][1],i%3);
    else failed_confirmation157(stage,i%2,(i-18)/2);
    _exit(0);
   }
   int status=0;assert(waitpid(pid,&status,0)==pid&&WIFEXITED(status)&&WEXITSTATUS(status)==0);
  }
  for(const char*name:{"iq4-storage55.cfg","iq4-storage55.cfg.bak","iq4-storage55.cfg.pending"}){
   char file[256];snprintf(file,sizeof file,"%s/%s",path,name);assert(!unlink(file)||errno==ENOENT);
  }
  assert(!rmdir(path));
 }
 puts("PASS 24 storage transitions across 78 processes, sync, rename, guard cleanup, menu and receipt policy");
}
