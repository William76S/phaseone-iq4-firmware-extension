#define _GNU_SOURCE
#include "backup.h"
#include <stdint.h>
#include <stddef.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include "../../../src/runtime/settings_eof.h"
#ifdef IQ4_MANUAL_WB_BACKUP_HOST
#include <stdio.h>
#if !defined(__APPLE__)
#include <sys/syscall.h>
#endif
extern const char *iq4_manual_wb_backup_test_root;
extern int iq4_manual_wb_backup_test_fault(unsigned);
extern int iq4_manual_wb_backup_test_ubifs;
#else
#include <sys/syscall.h>
#include <sys/vfs.h>
#if !defined(__aarch64__) || !defined(__linux__)
#error AArch64 Linux target required
#endif
_Static_assert(sizeof(struct stat)==128 && offsetof(struct stat,st_ino)==8 &&
               offsetof(struct stat,st_mode)==16 && offsetof(struct stat,st_size)==48,
               "AArch64 kernel stat layout");
_Static_assert(sizeof(struct statfs)==120 && SYS_openat==56 && SYS_fstat==80 &&
               SYS_fstatfs==44 && SYS_newfstatat==79 && SYS_renameat2==276 &&
               SYS_fsync==82 && SYS_close==57,"AArch64 Linux filesystem ABI");
extern long iq4_f3_original_syscall_03(long,...);
extern int *iq4_f3_original_errno_location_03(void);
#endif

/* Private one-time pre-Manual WB snapshot, outside factory namespaces. */
static const char backup[]="iq4-manual-wb-c3.bak";
#define RECORD_SIZE 44u
enum Op { OP_OPEN=1,OP_STAT,OP_LSTAT,OP_READ,OP_WRITE,OP_FSYNC,OP_CLOSE,
          OP_RENAME,OP_UNLINK,OP_FS,OP_ID };
static unsigned sequence;
#ifdef IQ4_MANUAL_WB_BACKUP_HOST
unsigned iq4_manual_wb_backup_test_sequence(void){return __atomic_load_n(&sequence,__ATOMIC_RELAXED);}
#endif
static int error_code(void) {
#ifdef IQ4_MANUAL_WB_BACKUP_HOST
    return errno;
#else
    return *iq4_f3_original_errno_location_03();
#endif
}
#ifdef IQ4_MANUAL_WB_BACKUP_HOST
static int fault(unsigned op) {int e=iq4_manual_wb_backup_test_fault(op);if(e)errno=e;return e;}
#endif
static int opendir_leaf(int d,const char *p,int flags) {
#ifdef IQ4_MANUAL_WB_BACKUP_HOST
    if(fault(OP_OPEN))return -1;return openat(d,p,flags,0600);
#else
    return (int)iq4_f3_original_syscall_03(SYS_openat,d,p,flags,0600);
#endif
}
static int fdstat(int d,struct stat *s) {
#ifdef IQ4_MANUAL_WB_BACKUP_HOST
    if(fault(OP_STAT))return -1;return fstat(d,s);
#else
    return (int)iq4_f3_original_syscall_03(SYS_fstat,d,s);
#endif
}
static int leafstat(int d,const char *p,struct stat *s) {
#ifdef IQ4_MANUAL_WB_BACKUP_HOST
    if(fault(OP_LSTAT))return -1;return fstatat(d,p,s,AT_SYMLINK_NOFOLLOW);
#else
    return (int)iq4_f3_original_syscall_03(SYS_newfstatat,d,p,s,AT_SYMLINK_NOFOLLOW);
#endif
}
static long readbytes(int d,void *p,size_t n) {
#ifdef IQ4_MANUAL_WB_BACKUP_HOST
    if(fault(OP_READ))return -1;return read(d,p,n);
#else
    return iq4_f3_original_syscall_03(SYS_read,d,p,n);
#endif
}
static long writebytes(int d,const void *p,size_t n) {
#ifdef IQ4_MANUAL_WB_BACKUP_HOST
    if(fault(OP_WRITE))return -1;return write(d,p,n);
#else
    return iq4_f3_original_syscall_03(SYS_write,d,p,n);
#endif
}
static int syncfd(int d) {
#ifdef IQ4_MANUAL_WB_BACKUP_HOST
    if(fault(OP_FSYNC))return -1;return fsync(d);
#else
    return (int)iq4_f3_original_syscall_03(SYS_fsync,d);
#endif
}
static int closefd(int d) {
#ifdef IQ4_MANUAL_WB_BACKUP_HOST
    /* Model a Linux close error after descriptor release; never retry close. */
    int e=fault(OP_CLOSE);int r=close(d);return e?-1:r;
#else
    return (int)iq4_f3_original_syscall_03(SYS_close,d);
#endif
}
static int moveleaf(int d,const char *from,const char *to) {
#ifdef IQ4_MANUAL_WB_BACKUP_HOST
    if(fault(OP_RENAME))return -1;
#if defined(__APPLE__)
    return renameatx_np(d,from,d,to,RENAME_EXCL);
#else
    return (int)syscall(SYS_renameat2,d,from,d,to,1u);
#endif
#else
    return (int)iq4_f3_original_syscall_03(SYS_renameat2,d,from,d,to,1u);
#endif
}
static int unlinkleaf(int d,const char *p) {
#ifdef IQ4_MANUAL_WB_BACKUP_HOST
    if(fault(OP_UNLINK))return -1;return unlinkat(d,p,0);
#else
    return (int)iq4_f3_original_syscall_03(SYS_unlinkat,d,p,0);
#endif
}
static int ubifs(int d) {
#ifdef IQ4_MANUAL_WB_BACKUP_HOST
    (void)d;return !fault(OP_FS)&&iq4_manual_wb_backup_test_ubifs;
#else
    struct statfs s;
    return iq4_f3_original_syscall_03(SYS_fstatfs,d,&s)==0 &&
           (uint64_t)s.f_type==UINT64_C(0x24051905);
#endif
}
static unsigned process_id(void) {
#ifdef IQ4_MANUAL_WB_BACKUP_HOST
    if(fault(OP_ID))return 0;return (unsigned)getpid();
#else
    long n=iq4_f3_original_syscall_03(SYS_getpid);return n>0?(unsigned)n:0;
#endif
}
static int rootfd(void) {
#ifdef IQ4_MANUAL_WB_BACKUP_HOST
    int d=opendir_leaf(AT_FDCWD,iq4_manual_wb_backup_test_root,O_RDONLY|O_DIRECTORY|O_NOFOLLOW|O_CLOEXEC);
#else
    int base=opendir_leaf(AT_FDCWD,"/",O_RDONLY|O_DIRECTORY|O_NOFOLLOW|O_CLOEXEC);
    if(base<0)return -1;
    int parent=opendir_leaf(base,"mnt",O_RDONLY|O_DIRECTORY|O_NOFOLLOW|O_CLOEXEC);
    int closed=closefd(base);if(parent<0)return -1;if(closed){closefd(parent);return -1;}
    int d=opendir_leaf(parent,"qspi",O_RDONLY|O_DIRECTORY|O_NOFOLLOW|O_CLOEXEC);
    closed=closefd(parent);if(d<0)return -1;if(closed){closefd(d);return -1;}
#endif
    if(d>=0&&!ubifs(d)){closefd(d);return -1;}return d;
}
static uint32_t get32(const unsigned char *p){return (uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;}
static void put32(unsigned char *p,uint32_t v){for(unsigned i=0;i<4;++i)p[i]=(unsigned char)(v>>(8*i));}
static uint32_t checksum(const unsigned char *p){uint32_t h=2166136261u;for(unsigned i=0;i<40;++i)h=(h^p[i])*16777619u;return h;}
/* A backup preserves native slot bytes, including an unset zero sentinel.
 * New applied gains are separately checked as positive/bounded by backend. */
static int finite_float(float v){uint32_t b;__builtin_memcpy(&b,&v,4);return (b&0x7f800000u)!=0x7f800000u;}
static int values(const struct Iq4ManualWbBackup84 *s){
    if(!s||s->mode>8)return 0;
    for(unsigned i=0;i<3;++i)if(!finite_float(s->active[i])||!finite_float(s->custom3[i]))return 0;
    return 1;
}
static void encode(unsigned char *p,const struct Iq4ManualWbBackup84 *s){
    static const unsigned char magic[8]={'I','Q','4','W','B','C','3',0};
    __builtin_memcpy(p,magic,8);put32(p+8,1);put32(p+12,s->mode);
    __builtin_memcpy(p+16,s->active,12);__builtin_memcpy(p+28,s->custom3,12);
    put32(p+40,checksum(p));
}
static int decode(const unsigned char *p){
    static const unsigned char magic[8]={'I','Q','4','W','B','C','3',0};
    for(unsigned i=0;i<8;++i)if(p[i]!=magic[i])return 0;
    if(get32(p+8)!=1||get32(p+40)!=checksum(p))return 0;
    struct Iq4ManualWbBackup84 s;s.mode=get32(p+12);
    __builtin_memcpy(s.active,p+16,12);__builtin_memcpy(s.custom3,p+28,12);
    return values(&s);
}
static int same(const struct stat *a,const struct stat *b){return a->st_dev==b->st_dev&&a->st_ino==b->st_ino&&a->st_size==b->st_size&&a->st_mode==b->st_mode&&a->st_nlink==b->st_nlink;}
/* A missing leaf is 0. Anything unknown is refused, rather than overwritten. */
static int readrecord(int d,unsigned char *bytes,struct stat *identity){
    struct stat before,held,after,leaf;
    if(leafstat(d,backup,&before))return error_code()==ENOENT?0:-2;
    if(!S_ISREG(before.st_mode)||before.st_nlink!=1||before.st_size!=RECORD_SIZE)return -1;
    int f=opendir_leaf(d,backup,O_RDONLY|O_NOFOLLOW|O_CLOEXEC);if(f<0)return -2;
    int result=-2;
    if(!fdstat(f,&held)&&same(&before,&held)){
        unsigned used=0,attempt=0;while(used<RECORD_SIZE&&attempt++<64){long n=readbytes(f,bytes+used,RECORD_SIZE-used);if(n<0){if(error_code()==EINTR)continue;break;}if(!n)break;used+=(unsigned)n;}
        if(used==RECORD_SIZE&&iq4_settings_eof_157(f,readbytes,error_code,64)&&!fdstat(f,&after)&&same(&held,&after)&&!leafstat(d,backup,&leaf)&&same(&after,&leaf)){
            result=decode(bytes)?1:-1;
            if(result==1&&syncfd(f))result=-2;
        }
    }
    if(closefd(f))result=-2;
    if(result==1)*identity=before;
    return result;
}
static void hex8(char *p,unsigned n){static const char digits[]="0123456789abcdef";for(unsigned i=0;i<8;++i)p[i]=digits[(n>>(28-4*i))&15];}
static int publish(int d,const unsigned char *bytes){
    char temp[]=".iq4-wb-00000000-00000000.tmp";unsigned pid=process_id();if(!pid)return -2;
    hex8(temp+8,pid);int f=-1;
    for(unsigned attempt=0;attempt<16;++attempt){hex8(temp+17,__atomic_add_fetch(&sequence,1,__ATOMIC_RELAXED));f=opendir_leaf(d,temp,O_WRONLY|O_CREAT|O_EXCL|O_NOFOLLOW|O_CLOEXEC);if(f>=0||error_code()!=EEXIST)break;}
    if(f<0)return -2;
    struct stat own,finished,leaf;int own_ok=!fdstat(f,&own)&&S_ISREG(own.st_mode)&&own.st_nlink==1;
    unsigned used=0,attempt=0;
    while(own_ok&&used<RECORD_SIZE&&attempt++<64){long n=writebytes(f,bytes+used,RECORD_SIZE-used);if(n<0){if(error_code()==EINTR)continue;break;}if(!n)break;used+=(unsigned)n;}
    int ready=own_ok&&used==RECORD_SIZE&&!syncfd(f);
    if(ready)ready=!fdstat(f,&finished)&&finished.st_dev==own.st_dev&&finished.st_ino==own.st_ino&&finished.st_size==RECORD_SIZE&&finished.st_nlink==1;
    /* A transient first stat must still reject this backup. A second
     * successful check may identify only our empty, exclusively opened temp. */
    if(!own_ok&&!fdstat(f,&own)&&S_ISREG(own.st_mode)&&own.st_nlink==1&&!own.st_size&&
       !leafstat(d,temp,&leaf)&&same(&own,&leaf))unlinkleaf(d,temp);
    if(closefd(f))ready=0;
    if(ready)ready=!leafstat(d,temp,&leaf)&&same(&finished,&leaf);
    if(ready&&!moveleaf(d,temp,backup)){
        unsigned char checked[RECORD_SIZE];struct stat actual;
        int identical=1;if(readrecord(d,checked,&actual)!=1||!same(&finished,&actual))return -2;
        for(unsigned i=0;i<RECORD_SIZE;++i)if(checked[i]!=bytes[i])identical=0;
        return identical&&!syncfd(d)?1:-2;
    }
    /* Cleanup only our own temporary inode, including a failed publication. */
    if(own_ok&&!leafstat(d,temp,&leaf)&&leaf.st_dev==own.st_dev&&leaf.st_ino==own.st_ino)unlinkleaf(d,temp);
    return -2;
}
int iq4_manual_wb_backup_84(const struct Iq4ManualWbBackup84 *s){
    if(!values(s))return -1;
    int d=rootfd();if(d<0)return -2;
    unsigned char previous[RECORD_SIZE];struct stat identity;
    int result=readrecord(d,previous,&identity);
    if(result==0){unsigned char next[RECORD_SIZE];encode(next,s);result=publish(d,next);}
    else if(result==1&&syncfd(d))result=-2;
    if(closefd(d))result=-2;
    return result;
}
