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

const char *iq4_jpeg_crop_settings_test_112_root;
int iq4_jpeg_crop_settings_test_112_ubifs=1;
extern unsigned iq4_jpeg_crop_settings_test_112_sequence(void);
/* Operation numbers are the production I/O port order, not injected record
 * bytes. Each fault is placed at an actual read/write/fsync/rename boundary. */
enum { OPEN=1,STAT,LSTAT,READ,WRITE,FSYNC,CLOSE,RENAME,UNLINK,FS,ID };
static unsigned fault_op,fault_nth,fault_seen,repeat_fault;
static int fault_error;
int iq4_jpeg_crop_settings_test_112_fault(unsigned op){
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
    strcpy(directory,"/tmp/iq4-jpeg-crop112-settings-XXXXXX");assert(mkdtemp(directory));
    iq4_jpeg_crop_settings_test_112_root=directory;iq4_jpeg_crop_settings_test_112_ubifs=1;fault(0,0,0,0);
}
static void finish(void){
    fault(0,0,0,0);DIR *d=opendir(directory);assert(d);struct dirent *e;
    while((e=readdir(d)))if(strcmp(e->d_name,".")&&strcmp(e->d_name,"..")){
        char p[300];path(p,sizeof p,e->d_name);struct stat s;assert(!lstat(p,&s));
        assert(!S_ISDIR(s.st_mode));assert(!unlink(p));
    }
    assert(!closedir(d));assert(!rmdir(directory));
}
static int save(uint32_t choice){return iq4_jpeg_crop_settings_save_112(choice);}
static void load(int result,uint32_t choice){
    uint32_t actual=99;assert(iq4_jpeg_crop_settings_load_112(&actual)==result);assert(actual==choice);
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
    const char *cfg="iq4-jpeg-crop112.cfg",*bak="iq4-jpeg-crop112.cfg.bak";
    unsigned char before[20],other[20];char p[300],q[300];
    assert(IQ4_JPEG_CROP_OFF112==0&&IQ4_JPEG_CROP_17_6_112==8&&
           IQ4_JPEG_CROP_FOLLOW_MASK112==9&&IQ4_JPEG_CROP_CHOICES112==10);
    begin();load(IQ4_JPEG_CROP_SETTINGS_ABSENT112,0);assert(!exists(cfg)&&!exists(bak));
    assert(iq4_jpeg_crop_settings_load_112(NULL)==IQ4_JPEG_CROP_SETTINGS_INVALID112);
    /* All ten choices survive independent reads; each successful change
     * preserves exactly the immediately preceding record. Same-value saves
     * finish directory sync without rotating the backup again. */
    for(uint32_t choice=0;choice<IQ4_JPEG_CROP_CHOICES112;++choice){
        assert(save(choice)==IQ4_JPEG_CROP_SETTINGS_OK112);
        load(IQ4_JPEG_CROP_SETTINGS_OK112,choice);read_leaf(cfg,other);
        assert(!memcmp(other,"IQ4JC112",8)&&other[8]==1&&other[12]==choice);
        if(choice)unchanged_leaf(bak,before);else assert(!exists(bak));
        assert(save(choice)==IQ4_JPEG_CROP_SETTINGS_OK112);unchanged_leaf(cfg,other);
        if(choice)unchanged_leaf(bak,before);memcpy(before,other,20);
    }
    assert(save(10)==IQ4_JPEG_CROP_SETTINGS_INVALID112);unchanged_leaf(cfg,before);
    assert(save(UINT32_MAX)==IQ4_JPEG_CROP_SETTINGS_INVALID112);unchanged_leaf(cfg,before);
    assert(save(0)==IQ4_JPEG_CROP_SETTINGS_OK112);load(IQ4_JPEG_CROP_SETTINGS_OK112,0);
    unchanged_leaf(bak,before);finish();

    /* Accept the unchanged v1 shape with Follow as a configuration intent;
     * do not resolve it to a ratio or modify the original bytes on load. */
    begin();assert(save(8)==IQ4_JPEG_CROP_SETTINGS_OK112);read_leaf(cfg,before);
    memcpy(other,before,20);other[12]=IQ4_JPEG_CROP_FOLLOW_MASK112;checksum(other);
    write_leaf(cfg,other);load(IQ4_JPEG_CROP_SETTINGS_OK112,IQ4_JPEG_CROP_FOLLOW_MASK112);
    unchanged_leaf(cfg,other);assert(!exists(bak));
    assert(save(0)==IQ4_JPEG_CROP_SETTINGS_OK112);unchanged_leaf(bak,other);finish();

    /* Unknown future choice in either v1 record blocks save, preserving both
     * records even when the requested next choice is valid Follow. */
    begin();assert(save(2)==IQ4_JPEG_CROP_SETTINGS_OK112);read_leaf(cfg,before);
    memcpy(other,before,20);other[12]=10;checksum(other);write_leaf(bak,other);
    assert(save(IQ4_JPEG_CROP_FOLLOW_MASK112)==IQ4_JPEG_CROP_SETTINGS_INVALID112);
    unchanged_leaf(cfg,before);unchanged_leaf(bak,other);finish();

    /* Existing size/output settings are unrelated namespaces, even if their
     * record bytes are unknown here. Crop reads and updates never adopt them. */
    begin();memset(other,0x72,20);write_leaf("iq4-jpeg8k80.cfg",other);
    write_leaf("iq4-storage55.cfg",other);
    load(IQ4_JPEG_CROP_SETTINGS_ABSENT112,0);assert(save(8)==IQ4_JPEG_CROP_SETTINGS_OK112);
    assert(save(0)==IQ4_JPEG_CROP_SETTINGS_OK112);
    unchanged_leaf("iq4-jpeg8k80.cfg",other);unchanged_leaf("iq4-storage55.cfg",other);finish();

    begin();assert(save(2)==IQ4_JPEG_CROP_SETTINGS_OK112);read_leaf(cfg,before);
    memcpy(other,before,20);other[0]^=1;write_leaf(cfg,other);
    load(IQ4_JPEG_CROP_SETTINGS_INVALID112,0);assert(save(0)==IQ4_JPEG_CROP_SETTINGS_INVALID112);unchanged_leaf(cfg,other);
    memcpy(other,before,20);other[8]=2;checksum(other);write_leaf(cfg,other);
    assert(save(0)==IQ4_JPEG_CROP_SETTINGS_INVALID112);unchanged_leaf(cfg,other);
    memcpy(other,before,20);other[12]=10;checksum(other);write_leaf(cfg,other);
    load(IQ4_JPEG_CROP_SETTINGS_INVALID112,0);
    assert(save(0)==IQ4_JPEG_CROP_SETTINGS_INVALID112);unchanged_leaf(cfg,other);finish();

    begin();assert(save(0)==IQ4_JPEG_CROP_SETTINGS_OK112);read_leaf(cfg,before);
    memcpy(other,before,20);other[16]^=1;write_leaf(bak,other);
    assert(save(2)==IQ4_JPEG_CROP_SETTINGS_INVALID112);unchanged_leaf(cfg,before);unchanged_leaf(bak,other);finish();

    begin();memset(other,0xa5,20);write_leaf("foreign",other);path(p,sizeof p,cfg);
    assert(!symlink("foreign",p));load(IQ4_JPEG_CROP_SETTINGS_INVALID112,0);
    assert(save(2)==IQ4_JPEG_CROP_SETTINGS_INVALID112);unchanged_leaf("foreign",other);finish();
    begin();assert(save(0)==IQ4_JPEG_CROP_SETTINGS_OK112);read_leaf(cfg,before);
    path(p,sizeof p,bak);assert(!symlink(cfg,p));assert(save(2)==IQ4_JPEG_CROP_SETTINGS_INVALID112);unchanged_leaf(cfg,before);finish();
    begin();assert(save(0)==IQ4_JPEG_CROP_SETTINGS_OK112);read_leaf(cfg,before);
    path(p,sizeof p,cfg);path(q,sizeof q,"foreign-link");assert(!link(p,q));
    assert(save(2)==IQ4_JPEG_CROP_SETTINGS_INVALID112);unchanged_leaf(cfg,before);finish();

    for(unsigned op=WRITE;op<=RENAME;++op)if(op!=CLOSE){
        begin();fault(op,1,EIO,0);assert(save(2)==IQ4_JPEG_CROP_SETTINGS_IO112);
        fault(0,0,0,0);load(IQ4_JPEG_CROP_SETTINGS_ABSENT112,0);assert(!exists(cfg));finish();
    }
    begin();assert(save(0)==IQ4_JPEG_CROP_SETTINGS_OK112);read_leaf(cfg,before);
    fault(WRITE,1,EIO,0);assert(save(2)==IQ4_JPEG_CROP_SETTINGS_IO112);
    fault(0,0,0,0);unchanged_leaf(cfg,before);assert(!exists(bak));finish();
    begin();assert(save(0)==IQ4_JPEG_CROP_SETTINGS_OK112);read_leaf(cfg,before);
    fault(RENAME,2,EIO,0);assert(save(2)==IQ4_JPEG_CROP_SETTINGS_IO112);
    fault(0,0,0,0);unchanged_leaf(cfg,before);unchanged_leaf(bak,before);finish();

    /* Rename succeeded but parent fsync failed: report uncertainty, preserve a
     * valid current record, then require identical retry to complete fsync. */
    begin();fault(FSYNC,2,EIO,0);assert(save(2)==IQ4_JPEG_CROP_SETTINGS_UNCERTAIN157);
    fault(0,0,0,0);load(IQ4_JPEG_CROP_SETTINGS_OK112,2);
    fault(FSYNC,1,EIO,0);assert(save(2)==IQ4_JPEG_CROP_SETTINGS_IO112);
    fault(0,0,0,0);assert(save(2)==IQ4_JPEG_CROP_SETTINGS_OK112);assert(!exists(bak));finish();

    begin();assert(save(2)==IQ4_JPEG_CROP_SETTINGS_OK112);
    fault(READ,1,EINTR,0);load(IQ4_JPEG_CROP_SETTINGS_OK112,2);
    fault(READ,2,EINTR,0);load(IQ4_JPEG_CROP_SETTINGS_OK112,2);assert(fault_seen==3);
    fault(READ,2,EINTR,1);load(IQ4_JPEG_CROP_SETTINGS_IO112,0);assert(fault_seen==65);
    fault(READ,2,EIO,0);load(IQ4_JPEG_CROP_SETTINGS_IO112,0);assert(fault_seen==2);
    fault(READ,1,EINTR,1);load(IQ4_JPEG_CROP_SETTINGS_IO112,0);assert(fault_seen==64);
    fault(CLOSE,1,EIO,0);load(IQ4_JPEG_CROP_SETTINGS_IO112,0);assert(fault_seen==2);finish();
    begin();fault(WRITE,1,EINTR,0);assert(save(2)==IQ4_JPEG_CROP_SETTINGS_OK112);fault(0,0,0,0);load(IQ4_JPEG_CROP_SETTINGS_OK112,2);finish();
    begin();fault(CLOSE,1,EIO,0);assert(save(2)==IQ4_JPEG_CROP_SETTINGS_IO112);fault(0,0,0,0);assert(!exists(cfg));finish();
    begin();iq4_jpeg_crop_settings_test_112_ubifs=0;assert(save(2)==IQ4_JPEG_CROP_SETTINGS_IO112);assert(!exists(cfg));load(IQ4_JPEG_CROP_SETTINGS_IO112,0);finish();

    begin();char collision[96];assert(snprintf(collision,sizeof collision,".iq4-jpeg-crop112-%08x-%08x.tmp",(unsigned)getpid(),iq4_jpeg_crop_settings_test_112_sequence()+1)>0);
    memset(other,0x77,20);write_leaf(collision,other);assert(save(2)==IQ4_JPEG_CROP_SETTINGS_OK112);
    unchanged_leaf(collision,other);load(IQ4_JPEG_CROP_SETTINGS_OK112,2);finish();
    puts("PASS JPEG crop settings: Off default without writes; all ten choices persist; exact previous backup; unknown/version/checksum/links preserved; bounded I/O faults; rename/fsync retry; unrelated temp preservation");return 0;
}
