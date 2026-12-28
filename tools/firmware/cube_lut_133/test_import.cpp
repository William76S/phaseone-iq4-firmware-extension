#include "lut.h"
#include "test_support.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <string>
#include <fstream>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <filesystem>
#include <cerrno>
#include <vector>
static std::string root;static unsigned enters,leaves,held,checks,cancel_at;static int ready=1,retire=1;
static std::string cache_root;static unsigned fail_op,fail_n,op_count[9];
extern "C" const char*iq4_lut_test_root_133(unsigned c){assert(c==10||c==11);return root.c_str();}
extern "C" const char*iq4_lut_test_cache_root_139(){return cache_root.c_str();}
extern "C" int iq4_lut_test_fault_139(unsigned op){assert(op<9);++op_count[op];if(op==fail_op&&!--fail_n){fail_op=0;return EIO;}return 0;}
extern "C" int iq4_stock_jpeg_gallery_card_enter_55(unsigned){++enters;if(ready==1)held=1;return ready;}
extern "C" int iq4_stock_jpeg_gallery_card_present_55(unsigned){return ready==1;}
extern "C" int iq4_stock_jpeg_gallery_card_guard_55(unsigned){assert(held);if(cancel_at&&++checks==cancel_at)iq4_lut_cancel_import_133();return ready;}
extern "C" int iq4_stock_jpeg_gallery_card_leave_55(unsigned){assert(held);held=0;++leaves;return retire;}
static void write(const char*s){std::ofstream f(root+"/LUT.cube");f<<s;f.close();}
static void request(){assert(iq4_lut_request_import_133(11));assert(!iq4_lut_request_import_133(10));assert(iq4_lut_import_drain_133()!=0);assert(!held&&!iq4_lut_import_pending_133());}
static void restored(const char*self,const char*name,const char*mode,const char*strength){
 pid_t pid=fork();assert(pid>=0);if(!pid){execl(self,self,"restore",root.c_str(),cache_root.c_str(),name,mode,strength,(char*)nullptr);_exit(127);}
 int state;assert(waitpid(pid,&state,0)==pid&&WIFEXITED(state)&&WEXITSTATUS(state)==0);
}
int main(int argc,char**argv){
 if(argc==7){root=argv[2];cache_root=argv[3];iq4_lut_startup_139();char title[65];iq4_lut_title_133(title,sizeof title);
  assert(!strcmp(title,argv[4])&&iq4_lut_mode_133()==(unsigned)atoi(argv[5])&&iq4_lut_strength_133()==(unsigned)atoi(argv[6]));
  if(iq4_lut_mode_133()&IQ4_LUT_JPEG133){uint8_t p[3]={12,87,203},out[3]={};uint64_t k=iq4_lut_capture_133();assert(k&&iq4_lut_rgb_133(k,p,out,1,1,nullptr));assert(out[0]==(iq4_lut_strength_133()==25?70:243));iq4_lut_release_133(k);}
  assert(enters==0&&leaves==0&&op_count[3]==0);return 0;}
 char path[]="/tmp/iq4-lut-import-XXXXXX";char*p=mkdtemp(path);assert(p);std::string base=p;root=base+"/card";cache_root=base+"/cache";
 assert(!mkdir(root.c_str(),0700)&&!mkdir(cache_root.c_str(),0700));iq4_lut_startup_139();assert(!iq4_lut_mode_133()&&iq4_lut_status_133()==IQ4_LUT_EMPTY133);
 request();assert(iq4_lut_status_133()==IQ4_LUT_FILE133&&!iq4_lut_mode_133());
 write(lut_invert133);request();assert(iq4_lut_status_133()==IQ4_LUT_READY133&&iq4_lut_mode_133()==3);
 uint64_t key=iq4_lut_capture_133();assert(key);char name[65];iq4_lut_title_133(name,sizeof name);assert(!strcmp(name,"Invert"));
 write("LUT_3D_SIZE 65\n0 0 0\n");request();assert(iq4_lut_status_133()==IQ4_LUT_PARSE133);iq4_lut_title_133(name,sizeof name);assert(!strcmp(name,"Invert"));
 unlink((root+"/LUT.cube").c_str());assert(!symlink("/etc/passwd",(root+"/LUT.cube").c_str()));request();assert(iq4_lut_status_133()==IQ4_LUT_FILE133);unlink((root+"/LUT.cube").c_str());
 write(lut_identity133);cancel_at=1;request();assert(iq4_lut_status_133()==IQ4_LUT_CANCEL133);cancel_at=0;
 iq4_lut_title_133(name,sizeof name);assert(!strcmp(name,"Invert"));
 retire=-1;request();assert(iq4_lut_status_133()==IQ4_LUT_CARD133);retire=1;
 ready=0;request();assert(iq4_lut_status_133()==IQ4_LUT_CARD133);ready=1;
 assert(iq4_lut_request_import_133(10));iq4_lut_cancel_import_133();assert(!iq4_lut_import_pending_133()&&!iq4_lut_import_drain_133());
 request();assert(iq4_lut_status_133()==IQ4_LUT_READY133);iq4_lut_title_133(name,sizeof name);assert(!strcmp(name,"Identity"));
 uint8_t in[3]={13,85,192},out[3];assert(iq4_lut_rgb_133(key,in,out,1,1,nullptr)&&out[0]==242);iq4_lut_release_133(key);
 assert(enters==leaves+1);
 assert(!mkdir((root+"/LUT").c_str(),0700));
 {std::ofstream a(root+"/LUT/Amber.cube");a<<lut_invert133;std::ofstream z(root+"/LUT/中文.cube");z<<lut_identity133;std::ofstream other(root+"/LUT/readme.txt");other<<"ignore";}
 assert(!symlink("/etc/passwd",(root+"/LUT/Link.cube").c_str()));
 assert(iq4_lut_library_refresh_139()&&iq4_lut_import_drain_133()==1);
 assert(iq4_lut_library_count_139(10)==3&&iq4_lut_library_count_139(11)==3&&!iq4_lut_library_count_139(9));
 char entry[128];uint64_t token=iq4_lut_library_item_139(11,0,entry,sizeof entry);assert(token&&!strcmp(entry,"Amber.cube"));
 assert(iq4_lut_library_select_item_139(11,token)&&iq4_lut_import_drain_133()==1);
 assert(iq4_lut_library_selected_139(11,0)&&!iq4_lut_library_selected_139(10,0));
 restored(argv[0],"Invert","3","100");
 unsigned writes_before=op_count[3];struct stat model_before{},model_after{};
 auto stat_active=[&](struct stat*s){for(unsigned slot=0;slot<2;++slot){std::string name=cache_root+"/iq4-lut139-"+std::to_string(slot)+".bin";assert(!stat(name.c_str(),s));}};
 stat_active(&model_before);
 assert(iq4_lut_choose_strength_139(25)&&iq4_lut_strength_133()==100);assert(iq4_lut_import_drain_133()==1);
 assert(iq4_lut_strength_133()==25&&op_count[3]>writes_before);stat_active(&model_after);assert(model_before.st_ino==model_after.st_ino);
 assert(iq4_lut_choose_mode_139(2)&&iq4_lut_import_drain_133()==1);restored(argv[0],"Invert","2","25");
 assert(iq4_lut_choose_mode_139(0)&&iq4_lut_import_drain_133()==1);restored(argv[0],"Invert","0","25");
 fail_op=3;fail_n=1;assert(iq4_lut_choose_mode_139(3)&&iq4_lut_import_drain_133()==1);
 assert(iq4_lut_mode_133()==0&&iq4_lut_status_133()==IQ4_LUT_SAVE_FAILED139);restored(argv[0],"Invert","0","25");
 assert(iq4_lut_choose_mode_139(3)&&iq4_lut_import_drain_133()==1);
 assert(iq4_lut_library_refresh_139()&&iq4_lut_import_drain_133()==1);assert(!iq4_lut_library_select_item_139(11,token));
 token=iq4_lut_library_item_139(11,0,entry,sizeof entry);{std::ofstream changed(root+"/LUT/Amber.cube");changed<<lut_identity133;}
 assert(iq4_lut_library_select_item_139(11,token)&&iq4_lut_import_drain_133()==1&&iq4_lut_status_133()==IQ4_LUT_FILE133);
 iq4_lut_title_133(name,sizeof name);assert(!strcmp(name,"Invert"));
 // A missing card does not affect restoration: the selected table is internal.
 std::filesystem::remove_all(root);restored(argv[0],"Invert","3","25");
 {std::ofstream broken(cache_root+"/iq4-lut139.cfg",std::ios::trunc);broken<<"damaged";}
 restored(argv[0],"Invert","0","25"); // last good preference backup
 std::filesystem::remove_all(base);
 puts("PASS LUT library and persistence: actual card files, UTF-8/symlink filters, stale selection refusal, changed-file refusal, frozen generation, atomic mode/strength, failed write keeps prior choice, fresh-process restore without card and corrupt-config fallback; native card ports mocked");
}
