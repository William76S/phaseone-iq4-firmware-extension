#define _GNU_SOURCE
#include "settings.h"
#include <stdint.h>
#include <stddef.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include "../../../src/runtime/settings_eof.h"
#ifdef IQ4_STORAGE55_SETTINGS_HOST
#include <stdio.h>
extern const char *iq4_storage55_settings_test_root;
extern int iq4_storage55_settings_test_fault(unsigned);
extern int iq4_storage55_settings_test_ubifs;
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

/* Deliberately outside User/Factory and original configuration namespaces.
 * Reuses the frozen Ratio Mask checked atomic settings implementation with a
 * separate namespace and magic. mode is the independent output-format choice; other fields are
 * fixed reserved values for this first revision.
 * A normal upgrade replaces User, while the UBIFS root remains independent.
 * No boot scripts, EEPROM, security, calibration or card paths are modified. */
static const char current[]="iq4-storage55.cfg";
static const char backup[]="iq4-storage55.cfg.bak";
/* A rejected switch to JPEG Only must not silently retire RAWs after a
 * restart, even if rollback itself runs out of space. This leaf is durable
 * before the first such rename and contains the exact requested v2 record.
 * Other modes ignore it. Only an explicit, confirmed JPEG Only save clears it. */
static const char pending157[]="iq4-storage55.cfg.pending";
/* A directory sync can fail after rename, even on a read-only remount.
 * Both guard names must be discoverable without a successful rollback. */
static const char staged157[]="iq4-storage55.cfg.pending.staged";
#define LEGACY_RECORD_SIZE 24u
#define RECORD_SIZE 28u
enum Op { OP_OPEN=1,OP_STAT,OP_LSTAT,OP_READ,OP_WRITE,OP_FSYNC,OP_CLOSE,
          OP_RENAME,OP_UNLINK,OP_FS,OP_ID };
static unsigned sequence;
#ifdef IQ4_STORAGE55_SETTINGS_HOST
unsigned iq4_storage55_settings_test_sequence(void){return __atomic_load_n(&sequence,__ATOMIC_RELAXED);}
#endif
static int error_code(void) {
#ifdef IQ4_STORAGE55_SETTINGS_HOST
    return errno;
#else
    return *iq4_f3_original_errno_location_03();
#endif
}
#ifdef IQ4_STORAGE55_SETTINGS_HOST
static int fault(unsigned op) {int e=iq4_storage55_settings_test_fault(op);if(e)errno=e;return e;}
#endif
static int opendir_leaf(int d,const char *p,int flags) {
#ifdef IQ4_STORAGE55_SETTINGS_HOST
    if(fault(OP_OPEN))return -1;return openat(d,p,flags,0600);
#else
    return (int)iq4_f3_original_syscall_03(SYS_openat,d,p,flags,0600);
#endif
}
static int fdstat(int d,struct stat *s) {
#ifdef IQ4_STORAGE55_SETTINGS_HOST
    if(fault(OP_STAT))return -1;return fstat(d,s);
#else
    return (int)iq4_f3_original_syscall_03(SYS_fstat,d,s);
#endif
}
static int leafstat(int d,const char *p,struct stat *s) {
#ifdef IQ4_STORAGE55_SETTINGS_HOST
    if(fault(OP_LSTAT))return -1;return fstatat(d,p,s,AT_SYMLINK_NOFOLLOW);
#else
    return (int)iq4_f3_original_syscall_03(SYS_newfstatat,d,p,s,AT_SYMLINK_NOFOLLOW);
#endif
}
static long readbytes(int d,void *p,size_t n) {
#ifdef IQ4_STORAGE55_SETTINGS_HOST
    if(fault(OP_READ))return -1;return read(d,p,n);
#else
    return iq4_f3_original_syscall_03(SYS_read,d,p,n);
#endif
}
static long writebytes(int d,const void *p,size_t n) {
#ifdef IQ4_STORAGE55_SETTINGS_HOST
    if(fault(OP_WRITE))return -1;return write(d,p,n);
#else
    return iq4_f3_original_syscall_03(SYS_write,d,p,n);
#endif
}
static int syncfd(int d) {
#ifdef IQ4_STORAGE55_SETTINGS_HOST
    if(fault(OP_FSYNC))return -1;return fsync(d);
#else
    return (int)iq4_f3_original_syscall_03(SYS_fsync,d);
#endif
}
static int closefd(int d) {
#ifdef IQ4_STORAGE55_SETTINGS_HOST
    /* Model a Linux close error after descriptor release; never retry close. */
    int e=fault(OP_CLOSE);int r=close(d);return e?-1:r;
#else
    return (int)iq4_f3_original_syscall_03(SYS_close,d);
#endif
}
static int moveleaf(int d,const char *from,const char *to,int absent) {
#ifdef IQ4_STORAGE55_SETTINGS_HOST
    if(fault(OP_RENAME))return -1;
    if(absent){struct stat s;if(!fstatat(d,to,&s,AT_SYMLINK_NOFOLLOW)){errno=EEXIST;return -1;}}
    return renameat(d,from,d,to);
#else
    return (int)iq4_f3_original_syscall_03(SYS_renameat2,d,from,d,to,absent?1u:0u);
#endif
}
static int unlinkleaf(int d,const char *p) {
#ifdef IQ4_STORAGE55_SETTINGS_HOST
    if(fault(OP_UNLINK))return -1;return unlinkat(d,p,0);
#else
    return (int)iq4_f3_original_syscall_03(SYS_unlinkat,d,p,0);
#endif
}
static int ubifs(int d) {
#ifdef IQ4_STORAGE55_SETTINGS_HOST
    (void)d;return !fault(OP_FS)&&iq4_storage55_settings_test_ubifs;
#else
    struct statfs s;
    return iq4_f3_original_syscall_03(SYS_fstatfs,d,&s)==0 &&
           (uint64_t)s.f_type==UINT64_C(0x24051905);
#endif
}
static unsigned process_id(void) {
#ifdef IQ4_STORAGE55_SETTINGS_HOST
    if(fault(OP_ID))return 0;return (unsigned)getpid();
#else
    long n=iq4_f3_original_syscall_03(SYS_getpid);return n>0?(unsigned)n:0;
#endif
}
static int rootfd(void) {
#ifdef IQ4_STORAGE55_SETTINGS_HOST
    int d=opendir_leaf(AT_FDCWD,iq4_storage55_settings_test_root,O_RDONLY|O_DIRECTORY|O_NOFOLLOW|O_CLOEXEC);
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
static uint32_t get32(const unsigned char *p) {return (uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;}
static void put32(unsigned char *p,uint32_t n){for(unsigned i=0;i<4;++i)p[i]=(unsigned char)(n>>(i*8));}
static uint32_t checksum(const unsigned char *p,unsigned n){uint32_t h=2166136261u;for(unsigned i=0;i<n;++i)h=(h^p[i])*16777619u;return h;}
static int values(const struct Iq4Storage55Settings *s){
    return s&&s->mode<=2u&&s->opacity==65u&&s->remembered_mode==1u;
}
static void encode(unsigned char *p,const struct Iq4Storage55Settings *s){
    static const unsigned char magic[8]={'I','Q','4','S','T','O','R','5'};
    for(unsigned i=0;i<8;++i)p[i]=magic[i];
    put32(p+8,2);put32(p+12,s->mode);put32(p+16,s->opacity);
    put32(p+20,s->remembered_mode);put32(p+24,checksum(p,24));
}
static int decode(const unsigned char *p,unsigned n,struct Iq4Storage55Settings *s){
    static const unsigned char magic[8]={'I','Q','4','S','T','O','R','5'};
    if(n!=LEGACY_RECORD_SIZE&&n!=RECORD_SIZE)return 0;
    for(unsigned i=0;i<8;++i)if(p[i]!=magic[i])return 0;
    unsigned version=get32(p+8);
    if((version==1&&n!=LEGACY_RECORD_SIZE)||(version==2&&n!=RECORD_SIZE)||
       (version!=1&&version!=2)||get32(p+n-4)!=checksum(p,n-4))return 0;
    s->mode=get32(p+12);s->opacity=get32(p+16);
    /* v1 had no reserved remembered-mode field. Output format 2 (Both)
     * is valid and is independent of this fixed v2 compatibility value. */
    s->remembered_mode=version==1?1u:get32(p+20);
    return values(s);
}
static int same(const struct stat *a,const struct stat *b){return a->st_dev==b->st_dev&&a->st_ino==b->st_ino&&a->st_size==b->st_size&&a->st_mode==b->st_mode&&a->st_nlink==b->st_nlink;}
static int unchanged(int d,const char *p,const struct stat *old,int absent){struct stat s;int r=leafstat(d,p,&s);return absent?(r<0&&error_code()==ENOENT):(!r&&same(old,&s));}
/* UNKNOWN bytes, symlinks, special files and hardlinks are never overwritten. */
static int readrecord(int d,const char *name,unsigned char *bytes,unsigned *length,struct stat *identity){
    struct stat before,held,after;struct Iq4Storage55Settings s;
    if(leafstat(d,name,&before))return error_code()==ENOENT?IQ4_STORAGE55_SETTINGS_ABSENT:IQ4_STORAGE55_SETTINGS_IO;
    if(!S_ISREG(before.st_mode)||before.st_nlink!=1||
       (before.st_size!=RECORD_SIZE&&before.st_size!=LEGACY_RECORD_SIZE))return IQ4_STORAGE55_SETTINGS_INVALID;
    unsigned nbytes=(unsigned)before.st_size;
    int f=opendir_leaf(d,name,O_RDONLY|O_NOFOLLOW|O_CLOEXEC);if(f<0)return IQ4_STORAGE55_SETTINGS_IO;
    int result=IQ4_STORAGE55_SETTINGS_IO;
    if(!fdstat(f,&held)&&same(&before,&held)){
        unsigned used=0,attempts=0;while(used<nbytes&&attempts++<64){long n=readbytes(f,bytes+used,nbytes-used);if(n<0){if(error_code()==EINTR)continue;break;}if(!n)break;used+=(unsigned)n;}
        if(used==nbytes&&iq4_settings_eof_157(f,readbytes,error_code,64)&&!fdstat(f,&after)&&same(&held,&after)&&unchanged(d,name,&after,0))result=decode(bytes,nbytes,&s)?IQ4_STORAGE55_SETTINGS_OK:IQ4_STORAGE55_SETTINGS_INVALID;
    }
    if(closefd(f))result=IQ4_STORAGE55_SETTINGS_IO;
    if(result==IQ4_STORAGE55_SETTINGS_OK){*identity=before;*length=nbytes;}return result;
}
static void hex8(char *p,unsigned n){static const char digit[]="0123456789abcdef";for(unsigned i=0;i<8;++i)p[i]=digit[(n>>(28-4*i))&15];}
struct Commit157 {int moved;struct stat file;};
static int publish(int d,const char *name,const unsigned char *bytes,unsigned nbytes,const struct stat *old,int absent,
                   struct Commit157 *commit){
    char temporary[]=".iq4-storage55-00000000-00000000.tmp";unsigned pid=process_id();if(!pid)return IQ4_STORAGE55_SETTINGS_IO;
    hex8(temporary+16,pid);int f=-1;
    /* A reboot may reuse a PID and leave a former temporary leaf. Skip a
     * bounded number of names; never truncate or remove a collision. */
    for(unsigned attempt=0;attempt<16;++attempt){
        hex8(temporary+25,__atomic_add_fetch(&sequence,1,__ATOMIC_RELAXED));
        f=opendir_leaf(d,temporary,O_WRONLY|O_CREAT|O_EXCL|O_NOFOLLOW|O_CLOEXEC);
        if(f>=0||error_code()!=EEXIST)break;
    }
    if(f<0)return IQ4_STORAGE55_SETTINGS_IO;
    struct stat own;int own_ok=!fdstat(f,&own)&&S_ISREG(own.st_mode)&&own.st_nlink==1;
    unsigned used=0,attempts=0;
    while(own_ok&&used<nbytes&&attempts++<64){long n=writebytes(f,bytes+used,nbytes-used);if(n<0){if(error_code()==EINTR)continue;break;}if(!n)break;used+=(unsigned)n;}
    int ready=own_ok&&used==nbytes&&!syncfd(f);struct stat finished;
    if(ready)ready=!fdstat(f,&finished)&&finished.st_ino==own.st_ino&&finished.st_dev==own.st_dev&&finished.st_size==(off_t)nbytes&&finished.st_nlink==1;
    if(closefd(f))ready=0;
    if(ready)ready=unchanged(d,temporary,&finished,0)&&unchanged(d,name,old,absent);
    if(ready&&!moveleaf(d,temporary,name,absent)){
        if(commit){commit->file=finished;commit->moved=1;}
        return syncfd(d)?IQ4_STORAGE55_SETTINGS_IO:IQ4_STORAGE55_SETTINGS_OK;
    }
    /* Delete only the newly-created file, after exact inode validation. */
    struct stat left;if(own_ok&&!leafstat(d,temporary,&left)&&left.st_dev==own.st_dev&&left.st_ino==own.st_ino)unlinkleaf(d,temporary);
    return IQ4_STORAGE55_SETTINGS_IO;
}
/* A directory sync or close error after rename can leave a rejected JPEG
 * Only choice visible at reboot. Reopen the root and undo only this exact
 * publication. Do not consume the backup or retry an uncertain close. */
static int restore157(const struct Commit157 *commit,const unsigned char *next,
                      const unsigned char *previous,unsigned previous_n){
    int d=rootfd();if(d<0)return 0;
    unsigned char bytes[RECORD_SIZE];unsigned n=0;struct stat current_id;
    int ok=readrecord(d,current,bytes,&n,&current_id)==IQ4_STORAGE55_SETTINGS_OK&&
        n==RECORD_SIZE&&same(&current_id,&commit->file)&&!__builtin_memcmp(bytes,next,n);
    if(ok&&previous_n){
        ok=publish(d,current,previous,previous_n,&current_id,0,NULL)==IQ4_STORAGE55_SETTINGS_OK;
        if(ok)ok=readrecord(d,current,bytes,&n,&current_id)==IQ4_STORAGE55_SETTINGS_OK&&
            n==previous_n&&!__builtin_memcmp(bytes,previous,n);
    }else if(ok){
        ok=unchanged(d,current,&current_id,0)&&!unlinkleaf(d,current)&&
            !syncfd(d)&&unchanged(d,current,&current_id,1);
    }
    return !closefd(d)&&ok;
}
static int prepare_only157(int d,const unsigned char *next,int enabling,struct Commit157 *marker){
    unsigned char record[RECORD_SIZE];unsigned n=0;struct stat id;
    int status=readrecord(d,pending157,record,&n,&id);
    if(status==IQ4_STORAGE55_SETTINGS_ABSENT){
        status=readrecord(d,staged157,record,&n,&id);
        if(status==IQ4_STORAGE55_SETTINGS_OK){
            if(n!=RECORD_SIZE||__builtin_memcmp(record,next,n))return IQ4_STORAGE55_SETTINGS_INVALID;
            if(!unchanged(d,staged157,&id,0)||!unchanged(d,pending157,&id,1)||
               moveleaf(d,staged157,pending157,1))return IQ4_STORAGE55_SETTINGS_IO;
        }
    }else if(status==IQ4_STORAGE55_SETTINGS_OK&&!unchanged(d,staged157,&id,1))
        return IQ4_STORAGE55_SETTINGS_INVALID;
    if(status==IQ4_STORAGE55_SETTINGS_ABSENT&&!enabling)return IQ4_STORAGE55_SETTINGS_OK;
    if(status==IQ4_STORAGE55_SETTINGS_OK){
        if(n!=RECORD_SIZE||__builtin_memcmp(next,record,n))return IQ4_STORAGE55_SETTINGS_INVALID;
        marker->file=id;marker->moved=1;
        return syncfd(d)?IQ4_STORAGE55_SETTINGS_IO:IQ4_STORAGE55_SETTINGS_OK;
    }
    if(status!=IQ4_STORAGE55_SETTINGS_ABSENT)return status;
    return publish(d,pending157,next,RECORD_SIZE,&id,1,marker);
}
/* Keep the exact pending record until the directory update is acknowledged.
 * A failed sync must not make recovery depend on a fresh file write. */
static int stage_only157(int d,const unsigned char *next,const struct Commit157 *marker){
    unsigned char bytes[RECORD_SIZE];unsigned n=0;struct stat id;
    if(readrecord(d,pending157,bytes,&n,&id)!=IQ4_STORAGE55_SETTINGS_OK||
       !same(&marker->file,&id)||n!=RECORD_SIZE||__builtin_memcmp(bytes,next,n))return 0;
    return unchanged(d,pending157,&id,0)&&unchanged(d,staged157,&id,1)&&
           !moveleaf(d,pending157,staged157,1);
}
/* A positive result means the guard is visible again. A directory sync
 * failure still leaves the overall save unsuccessful. */
static int put_back157(int d,const char *retired,const struct Commit157 *marker,
                       const struct stat *installed){
    if(!unchanged(d,current,installed,0)||!unchanged(d,retired,&marker->file,0)||
       !unchanged(d,pending157,&marker->file,1)||moveleaf(d,retired,pending157,1))return 0;
    (void)syncfd(d);
    return unchanged(d,pending157,&marker->file,0);
}
/* If the final marker removal was not acknowledged, restore the guard
 * before attempting the normal rollback. Never claim another writer's file. */
static void rearm_only157(const unsigned char *next,const struct stat *installed){
    int d=rootfd();if(d<0)return;
    unsigned char bytes[RECORD_SIZE];unsigned n=0;struct stat id;
    if(readrecord(d,current,bytes,&n,&id)==IQ4_STORAGE55_SETTINGS_OK&&
       same(installed,&id)&&n==RECORD_SIZE&&!__builtin_memcmp(bytes,next,n)&&
       unchanged(d,pending157,&id,1)&&unchanged(d,staged157,&id,1))
        (void)publish(d,pending157,next,RECORD_SIZE,&id,1,NULL);
    (void)closefd(d);
}
enum Iq4Storage55SettingsResult iq4_storage55_settings_load_01(struct Iq4Storage55Settings *out){
    if(!out)return IQ4_STORAGE55_SETTINGS_INVALID;*out=(struct Iq4Storage55Settings){0,65,1};
    int d=rootfd();if(d<0)return IQ4_STORAGE55_SETTINGS_IO;
    unsigned char bytes[RECORD_SIZE];unsigned nbytes=0;struct stat s;int result=readrecord(d,current,bytes,&nbytes,&s);
    if(result==IQ4_STORAGE55_SETTINGS_OK){
        decode(bytes,nbytes,out);
        if(out->mode==1&&(!unchanged(d,pending157,&s,1)||!unchanged(d,staged157,&s,1)))
            result=IQ4_STORAGE55_SETTINGS_UNCERTAIN157;
    }
    if(closefd(d))result=IQ4_STORAGE55_SETTINGS_IO;
    if(result!=IQ4_STORAGE55_SETTINGS_OK)*out=(struct Iq4Storage55Settings){0,65,1};return result;
}
enum Iq4Storage55SettingsResult iq4_storage55_settings_save_01(const struct Iq4Storage55Settings *value){
    if(!values(value))return IQ4_STORAGE55_SETTINGS_INVALID;
    int d=rootfd();if(d<0)return IQ4_STORAGE55_SETTINGS_IO;
    struct Commit157 commit={0},marker={0};int cleared=0,restored=0;
    unsigned char previous[RECORD_SIZE],saved_backup[RECORD_SIZE],next[RECORD_SIZE];unsigned previous_n=0,backup_n=0;struct stat old,bak;
    int state=readrecord(d,current,previous,&previous_n,&old),bs=readrecord(d,backup,saved_backup,&backup_n,&bak),result=IQ4_STORAGE55_SETTINGS_IO;
    if(state==IQ4_STORAGE55_SETTINGS_INVALID||bs==IQ4_STORAGE55_SETTINGS_INVALID)result=IQ4_STORAGE55_SETTINGS_INVALID;
    else if((state==IQ4_STORAGE55_SETTINGS_OK||state==IQ4_STORAGE55_SETTINGS_ABSENT)&&(bs==IQ4_STORAGE55_SETTINGS_OK||bs==IQ4_STORAGE55_SETTINGS_ABSENT)){
        encode(next,value);unsigned same_bytes=state==IQ4_STORAGE55_SETTINGS_OK&&previous_n==RECORD_SIZE;
        if(same_bytes)for(unsigned i=0;i<RECORD_SIZE;++i)if(next[i]!=previous[i])same_bytes=0;
        result=IQ4_STORAGE55_SETTINGS_OK;
        if(!same_bytes&&state==IQ4_STORAGE55_SETTINGS_OK)
            result=publish(d,backup,previous,previous_n,&bak,bs==IQ4_STORAGE55_SETTINGS_ABSENT,NULL);
        if(result==IQ4_STORAGE55_SETTINGS_OK&&value->mode==1)
            result=prepare_only157(d,next,!previous_n||get32(previous+12)!=1,&marker);
        /* An identical-value retry still has to confirm the directory. */
        if(result==IQ4_STORAGE55_SETTINGS_OK&&same_bytes)
            result=syncfd(d)?IQ4_STORAGE55_SETTINGS_IO:IQ4_STORAGE55_SETTINGS_OK;
        else if(result==IQ4_STORAGE55_SETTINGS_OK)
            result=publish(d,current,next,RECORD_SIZE,&old,state==IQ4_STORAGE55_SETTINGS_ABSENT,&commit);
        if(result==IQ4_STORAGE55_SETTINGS_OK&&marker.moved){
            cleared=unchanged(d,current,commit.moved?&commit.file:&old,0)&&stage_only157(d,next,&marker);
            if(!cleared)result=IQ4_STORAGE55_SETTINGS_IO;
            else if(syncfd(d)){
                result=IQ4_STORAGE55_SETTINGS_IO;
                restored=put_back157(d,staged157,&marker,commit.moved?&commit.file:&old);
            }
        }
    }
    if(closefd(d))result=IQ4_STORAGE55_SETTINGS_IO;
    if(cleared){
        const struct stat *installed=commit.moved?&commit.file:&old;
        if(result==IQ4_STORAGE55_SETTINGS_OK){
            /* Policy and staged guard were both synced and closed. Remove
             * only that exact guard. Lost cleanup on power loss keeps RAW. */
            int clean=rootfd();
            if(clean<0)return IQ4_STORAGE55_SETTINGS_UNCERTAIN157;
            int released=unchanged(clean,current,installed,0)&&
                unchanged(clean,pending157,&marker.file,1)&&
                unchanged(clean,staged157,&marker.file,0)&&!unlinkleaf(clean,staged157);
            if(released)(void)syncfd(clean);
            (void)closefd(clean);
            if(!released)return IQ4_STORAGE55_SETTINGS_UNCERTAIN157;
        }else{
            if(!restored){
                int retry=rootfd();
                if(retry>=0){
                    restored=put_back157(retry,staged157,&marker,installed);
                    (void)closefd(retry);
                }
                if(!restored)rearm_only157(next,installed);
            }
            if(!commit.moved)return IQ4_STORAGE55_SETTINGS_UNCERTAIN157;
        }
    }
    if(commit.moved&&result!=IQ4_STORAGE55_SETTINGS_OK&&!restore157(&commit,next,previous,previous_n))
        return IQ4_STORAGE55_SETTINGS_UNCERTAIN157;
    return result;
}
