#include "glow.h"
#include "settings.h"
#include <cassert>
#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <filesystem>
#include <unistd.h>
#include <sys/wait.h>
extern "C" {const char *iq4_grain_store_test_143_root=nullptr;int iq4_grain_store_test_143_ubifs=1;}
static unsigned writes,reads,fail_write,fail_read;
static bool check_off157;
extern "C" int iq4_grain_store_test_143_fault(unsigned op){
 if(op==4){++reads;if(fail_read){fail_read=0;return EIO;}}
 if(op==5){++writes;if(check_off157)assert(!iq4_glow_capture_142());if(fail_write){fail_write=0;return EIO;}}
 return 0;
}
static void restart(const char*self,const char*root,unsigned expected){
 pid_t pid=fork();assert(pid>=0);if(!pid){char n[32];snprintf(n,sizeof n,"%u",expected);execl(self,self,"restore",root,n,(char*)nullptr);_exit(127);}
 int status;assert(waitpid(pid,&status,0)==pid&&WIFEXITED(status)&&WEXITSTATUS(status)==0);
}
int main(int argc,char**argv){
 if(argc==4){iq4_grain_store_test_143_root=argv[2];unsigned expected=(unsigned)strtoul(argv[3],nullptr,10);
  iq4_glow_restore_151();assert(iq4_glow_settings_142()==expected&&!writes);
  const unsigned before=reads;for(unsigned i=0;i<100;++i)assert(iq4_glow_capture_142()==((expected&3)?expected:0));assert(reads==before);return 0;
 }
 assert(argc==1);char folder[]="/tmp/iq4-glow-restart-XXXXXX";assert(mkdtemp(folder));iq4_grain_store_test_143_root=folder;
 // Persist an existing complete setting before lazy startup restoration.
 assert(iq4_glow_store_save_151(0x55)==0);fail_read=1;iq4_glow_restore_151();assert(iq4_glow_settings_142()==0x50);
 check_off157=true;fail_write=1;
 assert(!iq4_glow_set_142(0,0)&&!iq4_glow_capture_142()&&iq4_glow_settings_142()==0x50);
 check_off157=false;
 iq4_glow_restore_151();assert(iq4_glow_settings_142()==0x55);
 assert(iq4_glow_set_142(0,2)&&iq4_glow_set_142(1,2)&&iq4_glow_set_142(2,0)&&iq4_glow_set_142(3,2));
 assert(iq4_glow_settings_142()==0x8a);const uint32_t frozen=iq4_glow_capture_142();restart(argv[0],folder,0x8a);
 fail_write=1;assert(!iq4_glow_set_142(2,1)&&iq4_glow_settings_142()==0x8a);restart(argv[0],folder,0x8a);
 assert(iq4_glow_set_142(0,0)&&iq4_glow_settings_142()==0x88&&!iq4_glow_capture_142());restart(argv[0],folder,0x88);
 assert(frozen==0x8a&&iq4_glow_valid_142(frozen));
 assert(!iq4_glow_set_142(4,0)&&!iq4_glow_set_142(0,3));
 std::filesystem::remove_all(folder);
 puts("PASS glow fresh-process restore: all fields, saved Off keeps parameter choices, transient-read retry, failed write preserves active selection, capture snapshot performs no I/O");
}
