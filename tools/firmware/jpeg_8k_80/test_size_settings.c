#define _GNU_SOURCE
#include "size_settings.h"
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

const char *iq4_jpeg8k80_settings_test_root;
int iq4_jpeg8k80_settings_test_ubifs=1;
extern unsigned iq4_jpeg8k80_settings_test_sequence(void);
/* Operation numbers are the production I/O port order, not injected record
 * bytes. Each fault is placed at an actual read/write/fsync/rename boundary. */
enum { OPEN=1,STAT,LSTAT,READ,WRITE,FSYNC,CLOSE,RENAME,UNLINK,FS,ID };
static unsigned fault_op,fault_nth,fault_seen,repeat_fault;
static int fault_error;
int iq4_jpeg8k80_settings_test_fault(unsigned op){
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
    strcpy(directory,"/tmp/iq4-jpeg8k80-settings-XXXXXX");assert(mkdtemp(directory));
    iq4_jpeg8k80_settings_test_root=directory;iq4_jpeg8k80_settings_test_ubifs=1;fault(0,0,0,0);
}
static void finish(void){
    fault(0,0,0,0);DIR *d=opendir(directory);assert(d);struct dirent *e;
    while((e=readdir(d)))if(strcmp(e->d_name,".")&&strcmp(e->d_name,"..")){
        char p[300];path(p,sizeof p,e->d_name);struct stat s;assert(!lstat(p,&s));
        assert(!S_ISDIR(s.st_mode));assert(!unlink(p));
    }
    assert(!closedir(d));assert(!rmdir(directory));
}
static int save(uint32_t choice){struct Iq4Jpeg8k80Settings s={choice};return iq4_jpeg8k80_settings_save_80(&s);}
static void load(enum Iq4Jpeg8k80SettingsResult result,uint32_t choice){
    struct Iq4Jpeg8k80Settings s={99};assert(iq4_jpeg8k80_settings_load_80(&s)==result);assert(s.choice==choice);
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
    const char *cfg="iq4-jpeg8k80.cfg",*bak="iq4-jpeg8k80.cfg.bak";
    unsigned char before[20],other[20];char p[300],q[300];
    begin();load(IQ4_JPEG8K80_SETTINGS_ABSENT,0);
    assert(iq4_jpeg8k80_settings_load_80(NULL)==IQ4_JPEG8K80_SETTINGS_INVALID);
    assert(save(0)==IQ4_JPEG8K80_SETTINGS_OK);read_leaf(cfg,before);
    assert(!memcmp(before,"IQ4J8K80",8)&&before[8]==1&&before[12]==0);
    assert(save(1)==IQ4_JPEG8K80_SETTINGS_OK);load(IQ4_JPEG8K80_SETTINGS_OK,1);
    /* Reopen from persistent bytes, with no in-memory choice or backup replay. */
    unchanged_leaf(bak,before);read_leaf(cfg,other);
    assert(save(2)==IQ4_JPEG8K80_SETTINGS_INVALID);unchanged_leaf(cfg,other);
    assert(save(0)==IQ4_JPEG8K80_SETTINGS_OK);load(IQ4_JPEG8K80_SETTINGS_OK,0);unchanged_leaf(bak,other);finish();

    begin();assert(save(1)==IQ4_JPEG8K80_SETTINGS_OK);read_leaf(cfg,before);
    memcpy(other,before,20);other[0]^=1;write_leaf(cfg,other);
    load(IQ4_JPEG8K80_SETTINGS_INVALID,0);assert(save(0)==IQ4_JPEG8K80_SETTINGS_INVALID);unchanged_leaf(cfg,other);
    memcpy(other,before,20);other[8]=2;checksum(other);write_leaf(cfg,other);
    assert(save(0)==IQ4_JPEG8K80_SETTINGS_INVALID);unchanged_leaf(cfg,other);
    memcpy(other,before,20);other[12]=2;checksum(other);write_leaf(cfg,other);
    assert(save(0)==IQ4_JPEG8K80_SETTINGS_INVALID);unchanged_leaf(cfg,other);finish();

    begin();assert(save(0)==IQ4_JPEG8K80_SETTINGS_OK);read_leaf(cfg,before);
    memcpy(other,before,20);other[16]^=1;write_leaf(bak,other);
    assert(save(1)==IQ4_JPEG8K80_SETTINGS_INVALID);unchanged_leaf(cfg,before);unchanged_leaf(bak,other);finish();

    begin();memset(other,0xa5,20);write_leaf("foreign",other);path(p,sizeof p,cfg);
    assert(!symlink("foreign",p));load(IQ4_JPEG8K80_SETTINGS_INVALID,0);
    assert(save(1)==IQ4_JPEG8K80_SETTINGS_INVALID);unchanged_leaf("foreign",other);finish();
    begin();assert(save(0)==IQ4_JPEG8K80_SETTINGS_OK);read_leaf(cfg,before);
    path(p,sizeof p,bak);assert(!symlink(cfg,p));assert(save(1)==IQ4_JPEG8K80_SETTINGS_INVALID);unchanged_leaf(cfg,before);finish();
    begin();assert(save(0)==IQ4_JPEG8K80_SETTINGS_OK);read_leaf(cfg,before);
    path(p,sizeof p,cfg);path(q,sizeof q,"foreign-link");assert(!link(p,q));
    assert(save(1)==IQ4_JPEG8K80_SETTINGS_INVALID);unchanged_leaf(cfg,before);finish();

    for(unsigned op=WRITE;op<=RENAME;++op)if(op!=CLOSE){
        begin();fault(op,1,EIO,0);assert(save(1)==IQ4_JPEG8K80_SETTINGS_IO);
        fault(0,0,0,0);load(IQ4_JPEG8K80_SETTINGS_ABSENT,0);assert(!exists(cfg));finish();
    }
    begin();assert(save(0)==IQ4_JPEG8K80_SETTINGS_OK);read_leaf(cfg,before);
    fault(WRITE,1,EIO,0);assert(save(1)==IQ4_JPEG8K80_SETTINGS_IO);
    fault(0,0,0,0);unchanged_leaf(cfg,before);assert(!exists(bak));finish();
    begin();assert(save(0)==IQ4_JPEG8K80_SETTINGS_OK);read_leaf(cfg,before);
    fault(RENAME,2,EIO,0);assert(save(1)==IQ4_JPEG8K80_SETTINGS_IO);
    fault(0,0,0,0);unchanged_leaf(cfg,before);unchanged_leaf(bak,before);finish();

    /* Rename succeeded but parent fsync failed: report uncertainty, preserve a
     * valid current record, then require identical retry to complete fsync. */
    begin();fault(FSYNC,2,EIO,0);assert(save(1)==IQ4_JPEG8K80_SETTINGS_IO);
    fault(0,0,0,0);load(IQ4_JPEG8K80_SETTINGS_OK,1);
    fault(FSYNC,1,EIO,0);assert(save(1)==IQ4_JPEG8K80_SETTINGS_IO);
    fault(0,0,0,0);assert(save(1)==IQ4_JPEG8K80_SETTINGS_OK);assert(!exists(bak));finish();

    begin();assert(save(1)==IQ4_JPEG8K80_SETTINGS_OK);
    fault(READ,1,EINTR,0);load(IQ4_JPEG8K80_SETTINGS_OK,1);
    fault(READ,1,EINTR,1);load(IQ4_JPEG8K80_SETTINGS_IO,0);assert(fault_seen==64);
    fault(CLOSE,1,EIO,0);load(IQ4_JPEG8K80_SETTINGS_IO,0);assert(fault_seen==2);finish();
    begin();fault(WRITE,1,EINTR,0);assert(save(1)==IQ4_JPEG8K80_SETTINGS_OK);fault(0,0,0,0);load(IQ4_JPEG8K80_SETTINGS_OK,1);finish();
    begin();fault(CLOSE,1,EIO,0);assert(save(1)==IQ4_JPEG8K80_SETTINGS_IO);fault(0,0,0,0);assert(!exists(cfg));finish();
    begin();iq4_jpeg8k80_settings_test_ubifs=0;assert(save(1)==IQ4_JPEG8K80_SETTINGS_IO);assert(!exists(cfg));load(IQ4_JPEG8K80_SETTINGS_IO,0);finish();

    begin();char collision[96];assert(snprintf(collision,sizeof collision,".iq4-jpeg8k80-%08x-%08x.tmp",(unsigned)getpid(),iq4_jpeg8k80_settings_test_sequence()+1)>0);
    memset(other,0x77,20);write_leaf(collision,other);assert(save(1)==IQ4_JPEG8K80_SETTINGS_OK);
    unchanged_leaf(collision,other);load(IQ4_JPEG8K80_SETTINGS_OK,1);finish();
    puts("PASS JPEG 4K/8K settings: independent record, reboot load, checked backups, rejected unknown/links, finite I/O faults, post-rename retry and foreign temp preservation");return 0;
}
