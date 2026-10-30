/* SPDX-License-Identifier: GPL-2.0-only */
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

const char *iq4_grain_store_test_143_root;
int iq4_grain_store_test_143_ubifs=1;
extern unsigned iq4_grain_store_test_143_sequence(void);
/* Operation numbers are the production I/O port order, not injected record
 * bytes. Each fault is placed at an actual read/write/fsync/rename boundary. */
enum { OPEN=1,STAT,LSTAT,READ,WRITE,FSYNC,CLOSE,RENAME,UNLINK,FS,ID };
static unsigned fault_op,fault_nth,fault_seen,repeat_fault;
static int fault_error;
int iq4_grain_store_test_143_fault(unsigned op){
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
    strcpy(directory,"/tmp/iq4-film-grain143-settings-XXXXXX");assert(mkdtemp(directory));
    iq4_grain_store_test_143_root=directory;iq4_grain_store_test_143_ubifs=1;fault(0,0,0,0);
}
static void finish(void){
    fault(0,0,0,0);DIR *d=opendir(directory);assert(d);struct dirent *e;
    while((e=readdir(d)))if(strcmp(e->d_name,".")&&strcmp(e->d_name,"..")){
        char p[300];path(p,sizeof p,e->d_name);struct stat s;assert(!lstat(p,&s));
        assert(!S_ISDIR(s.st_mode));assert(!unlink(p));
    }
    assert(!closedir(d));assert(!rmdir(directory));
}
static int save(uint32_t choice){return iq4_glow_store_save_151(choice);}
static void load(int result,uint32_t choice){
    uint32_t actual=99;assert(iq4_glow_store_load_151(&actual)==result);assert(actual==choice);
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
 const char *cfg="iq4-jpeg-glow151.cfg",*bak="iq4-jpeg-glow151.cfg.bak";
 unsigned char before[20],other[20];char p[300];
 begin();load(IQ4_GLOW_STORE_ABSENT151,0x50);assert(!exists(cfg)&&!exists(bak));
 unsigned count=0;
 for(unsigned a=0;a<3;++a)for(unsigned b=0;b<3;++b)for(unsigned c=0;c<3;++c)for(unsigned d=0;d<3;++d){
  unsigned v=a|(b<<2)|(c<<4)|(d<<6);assert(save(v)==0);load(0,v);read_leaf(cfg,other);
  assert(!memcmp(other,"IQ4GL151",8));if(count)unchanged_leaf(bak,before);else assert(!exists(bak));
  assert(save(v)==0);unchanged_leaf(cfg,other);memcpy(before,other,20);++count;
 }
 assert(count==81);assert(save(3)==IQ4_GLOW_STORE_INVALID151);assert(save(256)==IQ4_GLOW_STORE_INVALID151);unchanged_leaf(cfg,before);finish();
 // Other feature settings are untouched, including valid or foreign grain data.
 begin();memset(other,0x72,20);write_leaf("iq4-film-grain143.cfg",other);assert(save(0x55)==0);unchanged_leaf("iq4-film-grain143.cfg",other);finish();
 begin();assert(save(0x55)==0);read_leaf(cfg,before);memcpy(other,before,20);other[12]=3;checksum(other);write_leaf(bak,other);
 assert(save(0x56)==IQ4_GLOW_STORE_INVALID151);unchanged_leaf(cfg,before);unchanged_leaf(bak,other);finish();
 begin();assert(save(0x55)==0);read_leaf(cfg,before);memcpy(other,before,20);other[0]='X';write_leaf(cfg,other);load(IQ4_GLOW_STORE_INVALID151,0x50);assert(save(0x50)==IQ4_GLOW_STORE_INVALID151);unchanged_leaf(cfg,other);finish();
 begin();memset(other,0x61,20);write_leaf("foreign",other);path(p,sizeof p,cfg);assert(!symlink("foreign",p));load(IQ4_GLOW_STORE_INVALID151,0x50);assert(save(0x55)==IQ4_GLOW_STORE_INVALID151);unchanged_leaf("foreign",other);finish();
 for(unsigned op=OPEN;op<=ID;++op){if(op==UNLINK||op==READ)continue;
  begin();fault(op,1,EIO,0);assert(save(0x55)!=0);fault(0,0,0,0);assert(!exists(cfg));finish();
 }
 begin();assert(save(0x55)==0);fault(READ,1,EIO,0);load(IQ4_GLOW_STORE_IO151,0x50);finish();
 begin();assert(save(0x55)==0);read_leaf(cfg,before);fault(WRITE,1,EIO,0);assert(save(0x56)==IQ4_GLOW_STORE_IO151);fault(0,0,0,0);unchanged_leaf(cfg,before);load(0,0x55);finish();
 begin();fault(FSYNC,2,EIO,0);assert(save(0x56)==IQ4_GLOW_STORE_IO151);fault(0,0,0,0);load(0,0x56);assert(save(0x56)==0);finish();
 begin();iq4_grain_store_test_143_ubifs=0;assert(save(0x55)==IQ4_GLOW_STORE_IO151);load(IQ4_GLOW_STORE_IO151,0x50);finish();
 puts("PASS glow persistence: 81 complete settings, namespace isolation, backup, invalid records/links, I/O faults, directory-sync retry; host filesystem");return 0;
}
