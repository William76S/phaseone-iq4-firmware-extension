#define _GNU_SOURCE
#include "backup.h"
#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <dirent.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
const char *iq4_manual_wb_backup_test_root;
int iq4_manual_wb_backup_test_ubifs=1;
static unsigned fail_op,fail_at,hits;
static int fail_errno;
int iq4_manual_wb_backup_test_fault(unsigned op){if(op!=fail_op)return 0;return ++hits==fail_at?fail_errno:0;}
static char root[128],file[160],linkfile[160];
static const struct Iq4ManualWbBackup84 original={4,{1.2f,1.0f,3.4f},{9.0f,1.0f,2.4f}};
static void fault(unsigned op,unsigned at,int e){fail_op=op;fail_at=at;hits=0;fail_errno=e;}
static void start(void){strcpy(root,"/tmp/iq4-wb84-XXXXXX");assert(mkdtemp(root));iq4_manual_wb_backup_test_root=root;snprintf(file,sizeof file,"%s/iq4-manual-wb-c3.bak",root);snprintf(linkfile,sizeof linkfile,"%s/link",root);fault(0,0,0);iq4_manual_wb_backup_test_ubifs=1;}
static void finish(void){fault(0,0,0);DIR *d=opendir(root);assert(d);struct dirent *e;while((e=readdir(d))){if(!strcmp(e->d_name,".")||!strcmp(e->d_name,".."))continue;assert(!unlinkat(dirfd(d),e->d_name,0));}assert(!closedir(d));assert(!rmdir(root));}
static void bytes(unsigned char out[44]){int f=open(file,O_RDONLY);assert(f>=0);assert(read(f,out,44)==44);assert(!close(f));}
int main(void){
    start();assert(iq4_manual_wb_backup_84(NULL)==-1);
    struct Iq4ManualWbBackup84 bad=original;bad.mode=9;assert(iq4_manual_wb_backup_84(&bad)==-1);
    for(unsigned i=0;i<6;++i){bad=original;if(i<3)bad.active[i]=NAN;else bad.custom3[i-3]=INFINITY;assert(iq4_manual_wb_backup_84(&bad)==-1);}
    assert(iq4_manual_wb_backup_84(&original)==1);unsigned char a[44],b[44];bytes(a);struct stat identity;assert(!stat(file,&identity)&&identity.st_nlink==1&&(identity.st_mode&0777)==0600);
    struct Iq4ManualWbBackup84 changed={7,{2,1,2},{2,1,2}};
    assert(iq4_manual_wb_backup_84(&changed)==1);bytes(b);assert(!memcmp(a,b,44));
    struct stat after;assert(!stat(file,&after)&&after.st_ino==identity.st_ino);
    fault(6,2,EIO);assert(iq4_manual_wb_backup_84(&changed)==-2);fault(0,0,0);bytes(b);assert(!memcmp(a,b,44));finish();
    start();bad=original;memset(bad.custom3,0,sizeof bad.custom3);assert(iq4_manual_wb_backup_84(&bad)==1);bytes(b);for(unsigned i=28;i<40;++i)assert(!b[i]);finish();
    start();iq4_manual_wb_backup_test_ubifs=0;assert(iq4_manual_wb_backup_84(&original)==-2);assert(access(file,F_OK));finish();
    start();assert(!symlink("missing",file));assert(iq4_manual_wb_backup_84(&original)==-1);struct stat sy;assert(!lstat(file,&sy)&&S_ISLNK(sy.st_mode));finish();
    start();int f=open(file,O_WRONLY|O_CREAT|O_EXCL,0600);assert(f>=0&&write(f,"unknown",7)==7&&!close(f));assert(iq4_manual_wb_backup_84(&original)==-1);assert(!stat(file,&after)&&after.st_size==7);finish();
    start();assert(iq4_manual_wb_backup_84(&original)==1);assert(!link(file,linkfile));assert(iq4_manual_wb_backup_84(&changed)==-1);finish();
    start();assert(!mkfifo(file,0600));assert(iq4_manual_wb_backup_84(&original)==-1);finish();
    start();assert(iq4_manual_wb_backup_84(&original)==1);f=open(file,O_RDWR);assert(f>=0);unsigned char c=0;assert(pwrite(f,&c,1,0)==1&&!close(f));assert(iq4_manual_wb_backup_84(&changed)==-1);finish();
    /* Failed open/stat/write/sync/close/rename and wrong filesystem must never
     * permit the backend to apply. A valid published leaf is retained on error. */
    for(unsigned op=1;op<=11;++op){if(op==4||op==9)continue;start();fault(op,1,EIO);assert(iq4_manual_wb_backup_84(&original)<0);fault(0,0,0);if(!access(file,F_OK))assert(iq4_manual_wb_backup_84(&original)==1);finish();}
    start();
    for(unsigned attempt=0;attempt<16;++attempt){
        fault(2,1,EIO);assert(iq4_manual_wb_backup_84(&original)==-2);
    }
    assert(!rmdir(root)); // No backup or abandoned temporary leaf.
    start();fault(5,1,EINTR);assert(iq4_manual_wb_backup_84(&original)==1);finish();
    start();fault(6,3,EIO);assert(iq4_manual_wb_backup_84(&original)==-2);fault(0,0,0);assert(iq4_manual_wb_backup_84(&original)==1);finish();
    puts("manual WB backup: immutable original, malformed/linked leaves and I/O faults passed");return 0;
}
