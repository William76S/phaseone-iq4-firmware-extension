#define _GNU_SOURCE
#include "settings.h"
#include <assert.h>
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

const char *iq4_dvfs_settings_test_117_root;
int iq4_dvfs_settings_test_117_ubifs=1;
extern unsigned iq4_dvfs_settings_test_117_sequence(void);
/* Operation numbers are the production I/O port order, not injected record
 * bytes. Each fault is placed at an actual read/write/fsync/rename boundary. */
enum { OPEN=1,STAT,LSTAT,READ,WRITE,FSYNC,CLOSE,RENAME,UNLINK,FS,ID };
static unsigned fault_op,fault_nth,fault_seen,repeat_fault;
static int fault_error;
int iq4_dvfs_settings_test_117_fault(unsigned op){
    if(op!=fault_op)return 0;
    ++fault_seen;
    return fault_seen==fault_nth||(repeat_fault&&fault_seen>=fault_nth)?fault_error:0;
}
static char directory[128];
static void fault(unsigned op,unsigned nth,int error,unsigned repeat){
    fault_op=op;fault_nth=nth;fault_error=error;repeat_fault=repeat;fault_seen=0;
}
static void path(char *out,size_t n,const char *leaf){assert(snprintf(out,n,"%s/%s",directory,leaf)>0);}
static void begin(void){
    strcpy(directory,"/tmp/iq4-dvfs117-settings-XXXXXX");assert(mkdtemp(directory));
    iq4_dvfs_settings_test_117_root=directory;iq4_dvfs_settings_test_117_ubifs=1;fault(0,0,0,0);
}
static void finish(void){
    fault(0,0,0,0);DIR *d=opendir(directory);assert(d);struct dirent *e;
    while((e=readdir(d)))if(strcmp(e->d_name,".")&&strcmp(e->d_name,"..")){
        char p[300];path(p,sizeof p,e->d_name);struct stat s;assert(!lstat(p,&s));
        assert(!S_ISDIR(s.st_mode));assert(!unlink(p));
    }
    assert(!closedir(d));assert(!rmdir(directory));
}
static int save(uint32_t choice){return iq4_dvfs_settings_save_117(choice);}
static void load(int result,uint32_t choice){
    uint32_t actual=99;assert(iq4_dvfs_settings_load_117(&actual)==result);assert(actual==choice);
}
static void read_leaf(const char *leaf,unsigned char bytes[20]){
    char p[300];path(p,sizeof p,leaf);int f=open(p,O_RDONLY|O_NOFOLLOW);assert(f>=0);
    assert(read(f,bytes,20)==20);unsigned char extra;assert(!read(f,&extra,1));assert(!close(f));
}
static void write_leaf(const char *leaf,const unsigned char bytes[20]){
    char p[300];path(p,sizeof p,leaf);int f=open(p,O_WRONLY|O_CREAT|O_TRUNC|O_NOFOLLOW,0600);assert(f>=0);
    assert(write(f,bytes,20)==20);assert(!close(f));
}
static void unchanged_leaf(const char *leaf,const unsigned char bytes[20]){
    unsigned char actual[20];read_leaf(leaf,actual);assert(!memcmp(actual,bytes,20));
}
static int exists(const char *leaf){char p[300];path(p,sizeof p,leaf);struct stat s;return !lstat(p,&s);}
static void checksum(unsigned char b[20]){
    uint32_t h=2166136261u;for(unsigned i=0;i<16;++i)h=(h^b[i])*16777619u;
    for(unsigned i=0;i<4;++i)b[16+i]=(unsigned char)(h>>(8*i));
}
int main(void){
    const char *cfg="iq4-dvfs117.cfg",*bak="iq4-dvfs117.cfg.bak";
    unsigned char before[20],other[20];char p[300],q[300];
    begin();load(IQ4_DVFS_SETTINGS_ABSENT117,0);assert(!exists(cfg)&&!exists(bak));
    assert(iq4_dvfs_settings_load_117(NULL)==IQ4_DVFS_SETTINGS_INVALID117);
    for(uint32_t choice=0;choice<2;++choice){
        assert(save(choice)==IQ4_DVFS_SETTINGS_OK117);load(IQ4_DVFS_SETTINGS_OK117,choice);read_leaf(cfg,other);
        assert(!memcmp(other,"IQ4DV117",8)&&other[8]==1&&other[12]==choice);
        if(choice)unchanged_leaf(bak,before);else assert(!exists(bak));
        assert(save(choice)==IQ4_DVFS_SETTINGS_OK117);unchanged_leaf(cfg,other);
        if(choice)unchanged_leaf(bak,before);memcpy(before,other,20);
    }
    assert(save(2)==IQ4_DVFS_SETTINGS_INVALID117);unchanged_leaf(cfg,before);
    assert(save(UINT32_MAX)==IQ4_DVFS_SETTINGS_INVALID117);unchanged_leaf(cfg,before);
    assert(save(0)==IQ4_DVFS_SETTINGS_OK117);load(IQ4_DVFS_SETTINGS_OK117,0);unchanged_leaf(bak,before);finish();
    /* Corrupt/future records fail Off and are not overwritten or restored from
     * backup automatically: an obsolete On backup must not silently enable. */
    for(unsigned offset=0;offset<3;++offset){
        begin();assert(save(1)==IQ4_DVFS_SETTINGS_OK117);read_leaf(cfg,before);memcpy(other,before,20);
        if(offset==0)other[0]^=1;else {other[offset==1?8:12]=2;checksum(other);}
        write_leaf(cfg,other);load(IQ4_DVFS_SETTINGS_INVALID117,0);
        assert(save(0)==IQ4_DVFS_SETTINGS_INVALID117);unchanged_leaf(cfg,other);finish();
    }
    begin();assert(save(0)==IQ4_DVFS_SETTINGS_OK117);read_leaf(cfg,before);
    memcpy(other,before,20);other[16]^=1;write_leaf(bak,other);
    assert(save(1)==IQ4_DVFS_SETTINGS_INVALID117);unchanged_leaf(cfg,before);unchanged_leaf(bak,other);finish();
    begin();memset(other,0xa5,20);write_leaf("foreign",other);path(p,sizeof p,cfg);
    assert(!symlink("foreign",p));load(IQ4_DVFS_SETTINGS_INVALID117,0);
    assert(save(1)==IQ4_DVFS_SETTINGS_INVALID117);unchanged_leaf("foreign",other);finish();
    begin();assert(save(0)==IQ4_DVFS_SETTINGS_OK117);read_leaf(cfg,before);
    path(p,sizeof p,cfg);path(q,sizeof q,"foreign-link");assert(!link(p,q));
    assert(save(1)==IQ4_DVFS_SETTINGS_INVALID117);unchanged_leaf(cfg,before);finish();
    /* Configuration namespace and unknown original files remain untouched. */
    begin();memset(other,0x72,20);write_leaf("iq4-jpeg-crop112.cfg",other);write_leaf("iq4-storage55.cfg",other);
    assert(save(1)==IQ4_DVFS_SETTINGS_OK117);assert(save(0)==IQ4_DVFS_SETTINGS_OK117);
    unchanged_leaf("iq4-jpeg-crop112.cfg",other);unchanged_leaf("iq4-storage55.cfg",other);finish();
    for(unsigned op=WRITE;op<=RENAME;++op)if(op!=CLOSE){
        begin();fault(op,1,EIO,0);assert(save(1)==IQ4_DVFS_SETTINGS_IO117);
        fault(0,0,0,0);load(IQ4_DVFS_SETTINGS_ABSENT117,0);assert(!exists(cfg));finish();
    }
    begin();assert(save(0)==IQ4_DVFS_SETTINGS_OK117);read_leaf(cfg,before);
    fault(RENAME,2,EIO,0);assert(save(1)==IQ4_DVFS_SETTINGS_IO117);
    fault(0,0,0,0);unchanged_leaf(cfg,before);unchanged_leaf(bak,before);finish();
    begin();fault(FSYNC,2,EIO,0);assert(save(1)==IQ4_DVFS_SETTINGS_UNCERTAIN157);
    fault(0,0,0,0);load(IQ4_DVFS_SETTINGS_OK117,1);
    fault(FSYNC,1,EIO,0);assert(save(1)==IQ4_DVFS_SETTINGS_IO117);
    fault(0,0,0,0);assert(save(1)==IQ4_DVFS_SETTINGS_OK117);assert(!exists(bak));finish();
    begin();assert(save(1)==IQ4_DVFS_SETTINGS_OK117);fault(READ,1,EINTR,0);load(IQ4_DVFS_SETTINGS_OK117,1);
    fault(READ,2,EINTR,0);load(IQ4_DVFS_SETTINGS_OK117,1);assert(fault_seen==3);
    fault(READ,2,EINTR,1);load(IQ4_DVFS_SETTINGS_IO117,0);assert(fault_seen==65);
    fault(READ,2,EIO,0);load(IQ4_DVFS_SETTINGS_IO117,0);assert(fault_seen==2);
    fault(READ,1,EINTR,1);load(IQ4_DVFS_SETTINGS_IO117,0);assert(fault_seen==64);
    fault(CLOSE,1,EIO,0);load(IQ4_DVFS_SETTINGS_IO117,0);finish();
    begin();fault(WRITE,1,EINTR,0);assert(save(1)==IQ4_DVFS_SETTINGS_OK117);finish();
    begin();fault(CLOSE,1,EIO,0);assert(save(1)==IQ4_DVFS_SETTINGS_IO117);fault(0,0,0,0);assert(!exists(cfg));finish();
    begin();iq4_dvfs_settings_test_117_ubifs=0;assert(save(1)==IQ4_DVFS_SETTINGS_IO117);assert(!exists(cfg));load(IQ4_DVFS_SETTINGS_IO117,0);finish();
    begin();char collision[96];assert(snprintf(collision,sizeof collision,".iq4-dvfs117-%08x-%08x.tmp",(unsigned)getpid(),iq4_dvfs_settings_test_117_sequence()+1)>0);
    memset(other,0x77,20);write_leaf(collision,other);assert(save(1)==IQ4_DVFS_SETTINGS_OK117);unchanged_leaf(collision,other);load(IQ4_DVFS_SETTINGS_OK117,1);finish();
    puts("PASS DVFS settings: Off default; atomic On/Off and previous backup; corrupt/unknown/link records preserved; bounded I/O, rename/fsync faults and retries; no native configuration writes");
}
