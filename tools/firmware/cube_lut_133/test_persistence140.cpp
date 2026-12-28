#include "lut.h"
#include "test_support.h"
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <fstream>
#include <filesystem>
#include <unistd.h>
#include <sys/wait.h>
#include <cerrno>
static std::string root,cache_root,self;
static unsigned fail_op,fail_n;
extern "C" const char*iq4_lut_test_root_133(unsigned){return root.c_str();}
extern "C" const char*iq4_lut_test_cache_root_139(){return cache_root.c_str();}
extern "C" int iq4_lut_test_fault_139(unsigned op){if(op==fail_op&&!--fail_n){fail_op=0;return EIO;}return 0;}
extern "C" int iq4_stock_jpeg_gallery_card_enter_55(unsigned){return 1;}
extern "C" int iq4_stock_jpeg_gallery_card_present_55(unsigned){return 1;}
extern "C" int iq4_stock_jpeg_gallery_card_guard_55(unsigned){return 1;}
extern "C" int iq4_stock_jpeg_gallery_card_leave_55(unsigned){return 1;}
static std::string read(const std::string&path){std::ifstream f(path,std::ios::binary);return std::string(std::istreambuf_iterator<char>(f),{});}
static void write(const std::string&path,const std::string&bytes){std::ofstream f(path,std::ios::binary|std::ios::trunc);f<<bytes;f.close();assert(f.good());}
static unsigned slot(const std::string&cfg){assert(cfg.size()==172);return (unsigned char)cfg[12];}
static std::string blob(unsigned index){return cache_root+"/iq4-lut139-"+std::to_string(index)+".bin";}
static std::string title(){char name[65];iq4_lut_title_133(name,sizeof name);return name;}
static void import(const char*name){std::string table=lut_identity133;table.replace(table.find("Identity"),8,name);write(root+"/LUT.cube",table);assert(iq4_lut_request_import_133(11));assert(iq4_lut_import_drain_133()==1);}
static void child_result(pid_t id){int result=0;assert(id>0&&waitpid(id,&result,0)==id&&WIFEXITED(result)&&WEXITSTATUS(result)==0);}
static void boot(const char*expected,unsigned mode){pid_t id=fork();assert(id>=0);if(!id){std::string value=std::to_string(mode);execl(self.c_str(),self.c_str(),"boot",root.c_str(),cache_root.c_str(),expected,value.c_str(),(char*)nullptr);_exit(127);}child_result(id);}
static void run_recovery(const char*kind){pid_t id=fork();assert(id>=0);if(!id){execl(self.c_str(),self.c_str(),kind,root.c_str(),cache_root.c_str(),(char*)nullptr);_exit(127);}child_result(id);}
static std::string setup(bool empty=false){char path[]="/tmp/lut-persist-140-XXXXXX";char*p=mkdtemp(path);assert(p);std::string base=p;root=base+"/card";cache_root=base+"/cache";std::filesystem::create_directory(root);std::filesystem::create_directory(cache_root);iq4_lut_startup_139();if(empty)return base;import("A");import("B");assert(title()=="B"&&iq4_lut_status_133()==IQ4_LUT_READY133);return base;}
static void scenario(unsigned kind,unsigned operation=0,unsigned nth=0){
 if(kind==10){
  const auto directory=setup(true);import("C");
  assert(iq4_lut_choose_strength_139(25)&&iq4_lut_import_drain_133()==1);
  assert(iq4_lut_choose_mode_139(0)&&iq4_lut_import_drain_133()==1);
  run_recovery("retry-startup");
  std::filesystem::rename(root,root+"-removed");boot("C",0);
  std::filesystem::remove_all(directory);return;
 }
 if(kind==8||kind==9){
  const auto directory=setup(true);
  fail_op=4;fail_n=kind==8?4:3;import("C");
  assert(!fail_op&&!iq4_lut_mode_133()&&!iq4_lut_has_selection_157());
  assert(iq4_lut_library_refresh_139()&&iq4_lut_import_drain_133()==1);
  assert(iq4_lut_recovery_notice_157()==IQ4_LUT_SAVE_FAILED139);
  assert(iq4_lut_choose_mode_139(0)&&iq4_lut_import_pending_133());
  assert(iq4_lut_import_drain_133()==1&&!iq4_lut_recovery_notice_157());
  if(kind==9){import("C");assert(iq4_lut_status_133()==IQ4_LUT_READY133);}
  assert(!iq4_lut_mode_133()&&!iq4_lut_capture_133()&&!iq4_lut_display_133());
  std::filesystem::rename(root,root+"-removed");boot("C",0);
  std::filesystem::remove_all(directory);return;
 }
 auto base=setup();const auto cfg=cache_root+"/iq4-lut139.cfg",backup=cfg+".bak";
 const auto current_bytes=read(cfg),backup_bytes=read(backup);
 if(kind==0){ // Damaged primary configuration must not trap a recovered LUT on.
  write(cfg,"unknown private bytes");run_recovery("recover-config");assert(read(cfg+".invalid")=="unknown private bytes");boot("A",0);
 }else if(kind==1){ // A bad model must never be copied over the last good backup.
  write(blob(slot(current_bytes)),"bad model");run_recovery("recover-blob");assert(read(backup)==backup_bytes);assert(read(cfg+".invalid")==current_bytes);boot("A",0);
 }else if(kind==2){ // Final rename committed, fsync failed: next DIFFERENT LUT still works.
  uint64_t held=iq4_lut_capture_133();assert(held);fail_op=4;fail_n=6;import("C");assert(iq4_lut_status_133()==IQ4_LUT_SAVE_FAILED139&&title()=="B");boot("C",3);
  import("D");assert(iq4_lut_status_133()==IQ4_LUT_READY133&&title()=="D");boot("D",3);
  unsigned char input[3]={13,87,201},output[3]={};assert(iq4_lut_rgb_133(held,input,output,1,1,nullptr)&&!memcmp(input,output,3));iq4_lut_release_133(held);
 }else if(kind==3){ // The third slot protects BOTH older records before config commit.
  const auto a=read(blob(slot(backup_bytes))),b=read(blob(slot(current_bytes)));
  fail_op=4;fail_n=2;import("C");assert(iq4_lut_status_133()==IQ4_LUT_SAVE_FAILED139);assert(read(cfg)==current_bytes&&read(backup)==backup_bytes);
  assert(read(blob(slot(backup_bytes)))==a&&read(blob(slot(current_bytes)))==b);boot("B",3);
 }else if(kind==4){ // A transient read error is not permission to quarantine anything.
  fail_op=2;fail_n=1;assert(iq4_lut_choose_mode_139(0)&&iq4_lut_import_drain_133()==1);assert(iq4_lut_status_133()==IQ4_LUT_SAVE_FAILED139&&iq4_lut_mode_133()==3);
  assert(read(cfg)==current_bytes&&read(backup)==backup_bytes&&!std::filesystem::exists(cfg+".invalid"));boot("B",3);
 }else if(kind==5){ // Unknown symlinks and existing quarantine records are immutable.
  auto foreign=base+"/foreign";write(foreign,"leave me alone");std::filesystem::remove(cfg);assert(!symlink(foreign.c_str(),cfg.c_str()));
  assert(iq4_lut_choose_mode_139(0)&&iq4_lut_import_drain_133()==1);assert(iq4_lut_status_133()==IQ4_LUT_SAVE_FAILED139&&read(foreign)=="leave me alone"&&std::filesystem::is_symlink(cfg));
  std::filesystem::remove(cfg);write(cfg,"corrupt current");write(cfg+".invalid","older unknown bytes");assert(iq4_lut_choose_mode_139(0)&&iq4_lut_import_drain_133()==1);
  assert(iq4_lut_status_133()==IQ4_LUT_SAVE_FAILED139&&read(cfg)=="corrupt current"&&read(cfg+".invalid")=="older unknown bytes");
 }else if(kind==7){
  for(const char*name:{"C","D"}){
   fail_op=4;fail_n=6;import(name);
   assert(!fail_op&&iq4_lut_status_133()==IQ4_LUT_SAVE_FAILED139&&title()=="B");boot(name,3);
  }
  assert(slot(read(cfg))!=slot(current_bytes)&&slot(read(backup))!=slot(current_bytes)&&
         slot(read(cfg))!=slot(read(backup)));
  import("E");assert(iq4_lut_status_133()==IQ4_LUT_READY133&&title()=="E");boot("E",3);
  assert(read(backup)==current_bytes);
 }else if(kind==6){ // Faults at every write/sync/rename/close leave a valid boot choice.
  fail_op=operation;fail_n=nth;import("C");fail_op=0;
  const std::string disk=read(cfg);const auto active=slot(disk);const std::string table=read(blob(active));assert(table.size()>=105);
  const std::string persisted(table.c_str()+40);assert(persisted=="B"||persisted=="C");boot(persisted.c_str(),3);
  import("D");assert(iq4_lut_status_133()==IQ4_LUT_READY133&&title()=="D");boot("D",3);
 }
 std::filesystem::remove_all(base);
}
int main(int argc,char**argv){self=argv[0];
 if(argc>=4){root=argv[2];cache_root=argv[3];
  if(!strcmp(argv[1],"retry-startup")){
   fail_op=8;fail_n=1;iq4_lut_startup_139();
   assert(iq4_lut_status_133()==IQ4_LUT_RESTORE_FAILED139);
   import("C");assert(title()=="C"&&!iq4_lut_mode_133()&&iq4_lut_strength_133()==25);
   return 0;
  }
  iq4_lut_startup_139();
  if(!strcmp(argv[1],"boot")){assert(argc==6&&title()==argv[4]&&iq4_lut_mode_133()==(unsigned)atoi(argv[5]));return 0;}
  assert(title()=="A"&&iq4_lut_status_133()==IQ4_LUT_RECOVERED139);
  assert(iq4_lut_library_refresh_139()&&iq4_lut_import_drain_133()==1);
  assert(iq4_lut_has_selection_157()&&iq4_lut_recovery_notice_157()==IQ4_LUT_RECOVERED139);
  if(!strcmp(argv[1],"recover-blob")){
   const auto backup=read(cache_root+"/iq4-lut139.cfg.bak");fail_op=3;fail_n=1;assert(iq4_lut_choose_mode_139(0)&&iq4_lut_import_drain_133()==1);
   assert(iq4_lut_status_133()==IQ4_LUT_SAVE_FAILED139&&iq4_lut_mode_133()==3&&read(cache_root+"/iq4-lut139.cfg.bak")==backup);boot("A",3);
  }
  assert(iq4_lut_choose_mode_139(0)&&iq4_lut_import_drain_133()==1);assert(iq4_lut_status_133()==IQ4_LUT_READY133&&iq4_lut_mode_133()==0);return 0;
 }
 for(unsigned kind:{0u,1u,2u,3u,4u,5u,7u,8u,9u,10u}){pid_t id=fork();assert(id>=0);if(!id){scenario(kind);_exit(0);}child_result(id);}
 for(unsigned operation:{3u,4u,5u,6u})for(unsigned nth=1;nth<=10;++nth){pid_t id=fork();assert(id>=0);if(!id){scenario(6,operation,nth);_exit(0);}child_result(id);}
 puts("PASS LUT persistence recovery: complete config/model backups, 3-slot precommit preservation, final-sync different-LUT recovery, safe disable after corruption, immutable symlinks/quarantines, transient read errors and write/sync/rename/close fault matrix; actual store/core, native card ports mocked");
}
