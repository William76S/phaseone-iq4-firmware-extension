#define _GNU_SOURCE
#include "settings.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <string.h>
#include <errno.h>
const char *iq4_storage55_settings_test_root;
int iq4_storage55_settings_test_ubifs=1;
static unsigned syncs,closes,fail_sync,fail_close,fail_rollback;
int iq4_storage55_settings_test_fault(unsigned op){
 if(op==6&&++syncs==fail_sync)return EIO;
 if(op==7&&++closes==fail_close)return EIO;
 if(op==6&&fail_rollback&&syncs==fail_rollback)return EIO;
 return 0;
}
static void faults157(unsigned sync,unsigned close,unsigned rollback){
 syncs=closes=0;fail_sync=sync;fail_close=close;fail_rollback=rollback;
}
static void legacy157(const char*root){
 char path[256];snprintf(path,sizeof path,"%s/iq4-storage55.cfg",root);
 unsigned char record[24]="IQ4STOR5";record[8]=1;record[12]=2;record[16]=65;
 uint32_t check=2166136261u;
 for(unsigned i=0;i<20;++i)check=(check^record[i])*16777619u;
 for(unsigned i=0;i<4;++i)record[20+i]=(unsigned char)(check>>(8*i));
 int f=open(path,O_WRONLY|O_EXCL|O_CREAT,0600);
 assert(f>=0&&write(f,record,sizeof record)==sizeof record&&!close(f));
 struct Iq4Storage55Settings cfg={0};
 assert(iq4_storage55_settings_load_01(&cfg)==IQ4_STORAGE55_SETTINGS_OK&&cfg.mode==2&&cfg.remembered_mode==1);
 assert(iq4_storage55_settings_save_01(&cfg)==IQ4_STORAGE55_SETTINGS_OK);
 snprintf(path,sizeof path,"%s/iq4-storage55.cfg.bak",root);
 unsigned char old[28];f=open(path,O_RDONLY);
 assert(f>=0&&read(f,old,sizeof old)==24&&!memcmp(old,record,24)&&!close(f));
}
int main(void){char root[]="/tmp/iq4-storage55-config-XXXXXX";assert(mkdtemp(root));iq4_storage55_settings_test_root=root;
 struct Iq4Storage55Settings current={99,99,99};assert(iq4_storage55_settings_load_01(&current)==IQ4_STORAGE55_SETTINGS_ABSENT&&current.mode==0);
 const struct Iq4Storage55Settings only={1,65,1};
 char marker[256];snprintf(marker,sizeof marker,"%s/iq4-storage55.cfg.pending",root);
 faults157(2,0,0);
 assert(iq4_storage55_settings_save_01(&only)==IQ4_STORAGE55_SETTINGS_IO);
 assert(iq4_storage55_settings_load_01(&current)==IQ4_STORAGE55_SETTINGS_ABSENT);
 assert(!unlink(marker));
 faults157(0,0,0);legacy157(root);
 /* Backup, guard, current, guard validation and final directory sync. */
 for(unsigned fault=1;fault<=14;++fault){
  faults157(fault<=7?fault:0,fault>7?fault-7:0,0);
  assert(iq4_storage55_settings_save_01(&only)==IQ4_STORAGE55_SETTINGS_IO);
  faults157(0,0,0);
  assert(iq4_storage55_settings_load_01(&current)==IQ4_STORAGE55_SETTINGS_OK&&current.mode==2);
  assert(!unlink(marker)||errno==ENOENT);
 }
 faults157(6,0,8);
 assert(iq4_storage55_settings_save_01(&only)==IQ4_STORAGE55_SETTINGS_UNCERTAIN157);
 faults157(0,0,0);
 assert(iq4_storage55_settings_load_01(&current)==IQ4_STORAGE55_SETTINGS_OK&&current.mode==2);
 assert(!unlink(marker));
 faults157(6,0,7);
 assert(iq4_storage55_settings_save_01(&only)==IQ4_STORAGE55_SETTINGS_UNCERTAIN157);
 faults157(0,0,0);
 assert(iq4_storage55_settings_load_01(&current)==IQ4_STORAGE55_SETTINGS_UNCERTAIN157&&current.mode==0);
 assert(iq4_storage55_settings_save_01(&only)==IQ4_STORAGE55_SETTINGS_OK);
 assert(iq4_storage55_settings_load_01(&current)==IQ4_STORAGE55_SETTINGS_OK&&current.mode==1);
 assert(access(marker,F_OK)&&errno==ENOENT);
 assert(!symlink("unrelated",marker));
 assert(iq4_storage55_settings_load_01(&current)==IQ4_STORAGE55_SETTINGS_UNCERTAIN157&&current.mode==0);
 assert(iq4_storage55_settings_save_01(&only)==IQ4_STORAGE55_SETTINGS_INVALID);
 assert(!unlink(marker));
 for(unsigned mode=0;mode<3;++mode){struct Iq4Storage55Settings s={mode,65,1};assert(iq4_storage55_settings_save_01(&s)==IQ4_STORAGE55_SETTINGS_OK);assert(iq4_storage55_settings_load_01(&current)==IQ4_STORAGE55_SETTINGS_OK&&current.mode==mode);}
 struct Iq4Storage55Settings bad={3,65,1};assert(iq4_storage55_settings_save_01(&bad)==IQ4_STORAGE55_SETTINGS_INVALID);assert(iq4_storage55_settings_load_01(&current)==IQ4_STORAGE55_SETTINGS_OK&&current.mode==2);
 char path[256];snprintf(path,sizeof path,"%s/iq4-storage55.cfg",root);assert(!unlink(path));assert(!symlink("unrelated-private-config",path));assert(iq4_storage55_settings_save_01(&current)==IQ4_STORAGE55_SETTINGS_INVALID);assert(!unlink(path));snprintf(path,sizeof path,"%s/iq4-storage55.cfg.bak",root);assert(!unlink(path));assert(!rmdir(root));
 puts("PASS format0/1/2 atomic config roundtrip; invalid choice/symlink refused in isolated temp directory");}
