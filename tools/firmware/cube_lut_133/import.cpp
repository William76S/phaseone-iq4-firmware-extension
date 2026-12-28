#include "lut.h"
#include "../stock_storage_router_55/gallery_lease.h"
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#include "../../../src/runtime/settings_eof.h"
#include <stdio.h>
#include <initializer_list>
#ifndef IQ4_LUT_HOST133
#include <sys/syscall.h>
#include <sys/vfs.h>
extern "C" long iq4_f3_original_syscall_03(long,...);
extern "C" int *iq4_f3_original_errno_location_03(void);
static_assert(sizeof(struct stat)==128&&offsetof(struct stat,st_size)==48&&SYS_openat==56&&SYS_fstat==80&&
 SYS_getdents64==61&&SYS_newfstatat==79&&SYS_renameat2==276&&SYS_fsync==82&&sizeof(struct statfs)==120,"native filesystem ABI");
#else
#include <dirent.h>
extern "C" const char *iq4_lut_test_root_133(unsigned);
extern "C" int iq4_lut_test_fault_139(unsigned);
#endif
#include "ui140.inc"
namespace {
static unsigned pending,working,status,epoch,gate,committing,startup;
static unsigned recovery_notice157;
static void enter(){unsigned n;do{n=0;}while(!__atomic_compare_exchange_n(&gate,&n,1u,false,__ATOMIC_ACQUIRE,__ATOMIC_RELAXED));}
static void leave(){__atomic_store_n(&gate,0u,__ATOMIC_RELEASE);}
static int open_file(int at,const char*name,int flags){
#ifdef IQ4_LUT_HOST133
 int error=iq4_lut_test_fault_139(1);if(error){errno=error;return -1;}return openat(at,name,flags,0600);
#else
 return (int)iq4_f3_original_syscall_03(SYS_openat,at,name,flags,0600);
#endif
}
static int stat_file(int fd,struct stat*s){
#ifdef IQ4_LUT_HOST133
 return fstat(fd,s);
#else
 return (int)iq4_f3_original_syscall_03(SYS_fstat,fd,s);
#endif
}
static long read_file(int fd,void*p,size_t n){
#ifdef IQ4_LUT_HOST133
 int error=iq4_lut_test_fault_139(2);if(error){errno=error;return -1;}return read(fd,p,n);
#else
 return iq4_f3_original_syscall_03(SYS_read,fd,p,n);
#endif
}
static int close_file(int fd){
#ifdef IQ4_LUT_HOST133
 int error=iq4_lut_test_fault_139(5);int r=close(fd);if(error){errno=error;return -1;}return r;
#else
 return (int)iq4_f3_original_syscall_03(SYS_close,fd);
#endif
}
static int error_code(){
#ifdef IQ4_LUT_HOST133
 return errno;
#else
 return *iq4_f3_original_errno_location_03();
#endif
}
static bool same(const struct stat&a,const struct stat&b){
 if(a.st_dev!=b.st_dev||a.st_ino!=b.st_ino||a.st_size!=b.st_size||a.st_mode!=b.st_mode||a.st_nlink!=b.st_nlink)return false;
#ifdef __APPLE__
 return a.st_mtimespec.tv_sec==b.st_mtimespec.tv_sec&&a.st_mtimespec.tv_nsec==b.st_mtimespec.tv_nsec;
#else
 return a.st_mtim.tv_sec==b.st_mtim.tv_sec&&a.st_mtim.tv_nsec==b.st_mtim.tv_nsec;
#endif
}
// Card entries can be edited in place with the original modification
// time restored. Include the change timestamp where the filesystem supplies
// it. A cache publication has separate, rename-specific identity rules.
static bool same_source157(const struct stat&a,const struct stat&b){
#ifdef __APPLE__
 const auto&first=a.st_ctimespec;const auto&second=b.st_ctimespec;
#else
 const auto&first=a.st_ctim;const auto&second=b.st_ctim;
#endif
 return same(a,b)&&first.tv_sec==second.tv_sec&&first.tv_nsec==second.tv_nsec;
}
#include "store139.inc"
struct Entry139 {char name[128];unsigned folder,card;struct stat identity;};
struct Library139 {unsigned count=0,revision=0;Entry139 entries[IQ4_LUT_LIBRARY_MERGED139];};
struct Request139 {unsigned kind=0,card=0,mode=0,strength=0;Entry139 entry{};bool check=false;};
enum {Read139=1,Scan139=2,Settings139=3};
static Library139 library[3];static Request139 request;static Cache139 cache;static bool cached;
static bool off_without_model157;
// Only a successful card import proves a source file identity. On a
// cache-only boot keep the model and its name, with no card row checked.
static struct stat source157;
static bool source_known157;
static const char*card_root139(unsigned card){
#ifdef IQ4_LUT_HOST133
 return iq4_lut_test_root_133(card);
#else
 return card==11?"/run/media/xqdcard":"/run/media/sdcard";
#endif
}
static bool valid_card139(unsigned c){return c==10||c==11;}
static bool valid_library139(unsigned c){return !c||valid_card139(c);}
static unsigned library_index139(unsigned c){return c?c-10:2;}
static unsigned char fold150(unsigned char c){return c>='A'&&c<='Z'?c+('a'-'A'):c;}
static int compare_name150(const char*a,const char*b){
 while(*a&&fold150((unsigned char)*a)==fold150((unsigned char)*b)){++a;++b;}
 return (int)fold150((unsigned char)*a)-(int)fold150((unsigned char)*b);
}
/* Called under the gate after scan results are published. No I/O here.
 * Prefer XQD for equal filenames, independent of source-card sort order.
 * Within one card prefer LUT/ over the legacy root file. */
static void merge_library150(){
 auto&out=library[2];out.count=0;if(!++out.revision)++out.revision;
 for(unsigned c=2;c-->0;)for(unsigned i=0;i<library[c].count;++i){
  Entry139 e=library[c].entries[i];e.card=c+10;
  unsigned at=0;while(at<out.count&&compare_name150(out.entries[at].name,e.name)<0)++at;
  if(at<out.count&&!compare_name150(out.entries[at].name,e.name)){
   if(out.entries[at].card==e.card&&e.folder>out.entries[at].folder)out.entries[at]=e;
   continue;
  }
  if(out.count>=IQ4_LUT_LIBRARY_MERGED139)continue;
  for(unsigned j=out.count;j>at;--j)out.entries[j]=out.entries[j-1];
  out.entries[at]=e;++out.count;
 }
}

static bool live139(unsigned generation,unsigned card){return generation==__atomic_load_n(&epoch,__ATOMIC_ACQUIRE)&&iq4_stock_jpeg_gallery_card_guard_55(card)==1;}
static bool enqueue139(const Request139&r){
 enter();if(__atomic_load_n(&pending,__ATOMIC_ACQUIRE)||__atomic_load_n(&working,__ATOMIC_ACQUIRE)){leave();return false;}request=r;__atomic_add_fetch(&epoch,1u,__ATOMIC_ACQ_REL);
 __atomic_store_n(&status,IQ4_LUT_WAIT133,__ATOMIC_RELEASE);__atomic_store_n(&pending,1u,__ATOMIC_RELEASE);leave();iq4_lut_ui_changed_140();return true;
}
static bool before_commit139(unsigned generation){enter();bool ok=generation==epoch;if(ok)committing=1;leave();return ok;}
static bool add_entry139(Library139&out,int fd,const char*name,unsigned folder){
 if(!leaf139(name))return true;struct stat s{};
 if(leaf_stat139(fd,name,&s))return error_code()==ENOENT;
 if(!S_ISREG(s.st_mode)||s.st_nlink!=1||s.st_size<=0||s.st_size>16*1024*1024)return true;
 unsigned at=0;
 while(at<out.count&&compare_name150(out.entries[at].name,name)<0)++at;
 if(at<out.count&&!compare_name150(out.entries[at].name,name)){
  // Apply the same per-card priority as the merged list before the 32-row
  // limit. Keep the chosen name, identity and directory together.
  const auto&old=out.entries[at];
  if(old.folder>folder||(old.folder==folder&&strcmp(old.name,name)<=0))return true;
 }else{
  if(at>=IQ4_LUT_LIBRARY_MAX139)return true;
  if(out.count<IQ4_LUT_LIBRARY_MAX139)++out.count;
  for(unsigned i=out.count-1;i>at;--i)out.entries[i]=out.entries[i-1];
 }
 auto&e=out.entries[at];memset(&e,0,sizeof e);memcpy(e.name,name,strlen(name)+1);e.folder=folder;e.identity=s;
 return true;
}
static bool scan_dir139(int fd,unsigned generation,unsigned card,Library139&out){
 unsigned seen=0;
#ifdef IQ4_LUT_HOST133
 int duplicate=dup(fd);if(duplicate<0)return false;DIR*d=fdopendir(duplicate);if(!d){close(duplicate);return false;}
 bool ok=true;errno=0;for(;;){struct dirent*e=readdir(d);if(!e){if(errno)ok=false;break;}
  if(++seen>4096||!live139(generation,card)||!add_entry139(out,fd,e->d_name,1)){ok=false;break;}errno=0;}
 if(closedir(d))ok=false;return ok;
#else
 alignas(8) uint8_t bytes[4096];unsigned calls=0;
 for(;;){if(++calls>4096||!live139(generation,card))return false;
  long count=iq4_f3_original_syscall_03(SYS_getdents64,fd,bytes,sizeof bytes);if(count<0)return false;if(!count)return true;
  size_t at=0;while(at<(size_t)count){if((size_t)count-at<20||++seen>4096)return false;
   uint16_t size;memcpy(&size,bytes+at+16,2);if(size<20||size>(size_t)count-at)return false;
   const char*name=(const char*)bytes+at+19;
   if(!memchr(name,0,size-19)||!add_entry139(out,fd,name,1))return false;
   at+=size;}}
#endif
}
// 0 absent, 1 scanned, 2 incomplete scan, -1 uncertain card ownership.
static int scan_card139(unsigned card,unsigned generation,Library139&out){
 int entered=0;
 try{
  entered=iq4_stock_jpeg_gallery_card_enter_55(card);
  if(entered!=1)return entered<0?-1:iq4_stock_jpeg_gallery_card_present_55(card)==0?0:2;
 }catch(...){return -1;}
 int root=-1,dir=-1;bool ok=false;
 try{root=open_file(AT_FDCWD,card_root139(card),O_RDONLY|O_DIRECTORY|O_NOFOLLOW|O_CLOEXEC);
  if(root>=0&&live139(generation,card)&&add_entry139(out,root,"LUT.cube",0)){
   dir=open_file(root,"LUT",O_RDONLY|O_DIRECTORY|O_NOFOLLOW|O_CLOEXEC);
   ok=dir>=0?scan_dir139(dir,generation,card,out):error_code()==ENOENT;}}
 catch(...){ok=false;}
 if(dir>=0&&close_file(dir))ok=false;if(root>=0&&close_file(root))ok=false;
 // An EOF from the final directory read does not imply a live card.
 // Verify it once more before releasing the lease and publishing rows.
 if(ok)try{ok=live139(generation,card);}catch(...){ok=false;}
 int left=0;try{left=iq4_stock_jpeg_gallery_card_leave_55(card);}catch(...){left=-1;}
 return left!=1?-1:ok?1:2;
}
static char*read_cube139(Request139&r,unsigned generation,size_t*bytes){
 int root=-1,dir=-1,fd=-1;char*data=nullptr;bool ok=false;struct stat before{},after{};
 root=open_file(AT_FDCWD,card_root139(r.card),O_RDONLY|O_DIRECTORY|O_CLOEXEC|O_NOFOLLOW);
 if(root>=0)dir=r.entry.folder?open_file(root,"LUT",O_RDONLY|O_DIRECTORY|O_CLOEXEC|O_NOFOLLOW):root;
 if(dir>=0)fd=open_file(dir,r.entry.name,O_RDONLY|O_CLOEXEC|O_NOFOLLOW|O_NONBLOCK);
 if(fd>=0&&!stat_file(fd,&before)&&S_ISREG(before.st_mode)&&before.st_nlink==1&&before.st_size>0&&before.st_size<=16*1024*1024&&(!r.check||same_source157(before,r.entry.identity))){
  const size_t n=(size_t)before.st_size;data=(char*)malloc(n);
  if(data){size_t got=0;unsigned interruptions=0;
   while(got<n&&live139(generation,r.card)){size_t take=n-got;if(take>65536)take=65536;long count=read_file(fd,data+got,take);
    if(count<0&&error_code()==EINTR&&interruptions++<16)continue;if(count<=0||(size_t)count>take)break;got+=(size_t)count;}
   ok=got==n&&iq4_settings_eof_157(fd,read_file,error_code,16)&&!stat_file(fd,&after)&&same_source157(before,after)&&unchanged139(dir,r.entry.name,after,false);
   if(ok){*bytes=n;r.entry.identity=after;}}}
 if(fd>=0&&close_file(fd))ok=false;if(dir>=0&&dir!=root&&close_file(dir))ok=false;if(root>=0&&close_file(root))ok=false;
 if(!ok){free(data);return nullptr;}return data;
}
}
extern "C" unsigned iq4_lut_status_133(){return __atomic_load_n(&status,__ATOMIC_ACQUIRE);}
extern "C" unsigned iq4_lut_recovery_notice_157(){return __atomic_load_n(&recovery_notice157,__ATOMIC_ACQUIRE);}
extern "C" int iq4_lut_has_selection_157(){enter();const bool have=cached;leave();return have;}
extern "C" int iq4_lut_import_pending_133(){return __atomic_load_n(&pending,__ATOMIC_ACQUIRE)!=0||__atomic_load_n(&working,__ATOMIC_ACQUIRE)!=0;}
extern "C" int iq4_lut_request_import_133(unsigned card){
 if(!valid_card139(card))return 0;Request139 r;r.kind=Read139;r.card=card;memcpy(r.entry.name,"LUT.cube",9);return enqueue139(r);
}
extern "C" void iq4_lut_cancel_import_133(){
 enter();if(!committing){__atomic_add_fetch(&epoch,1u,__ATOMIC_ACQ_REL);__atomic_store_n(&pending,0u,__ATOMIC_RELEASE);__atomic_store_n(&status,IQ4_LUT_CANCEL133,__ATOMIC_RELEASE);}leave();iq4_lut_ui_changed_140();
}
extern "C" int iq4_lut_library_refresh_139(){Request139 r;r.kind=Scan139;return enqueue139(r);}
extern "C" void iq4_lut_selected_name_139(char*out,size_t n){
 if(!out||!n)return;*out=0;enter();if(cached){size_t k=strlen(cache.name);if(k>=n)k=n-1;while(k&&((uint8_t)cache.name[k]&192)==128)--k;memcpy(out,cache.name,k);out[k]=0;}leave();
}
extern "C" unsigned iq4_lut_library_count_139(unsigned card){if(!valid_library139(card))return 0;enter();unsigned n=library[library_index139(card)].count;leave();return n;}
extern "C" uint64_t iq4_lut_library_item_139(unsigned card,unsigned index,char*out,size_t n){
 if(!out||!n)return 0;*out=0;if(!valid_library139(card))return 0;enter();bool ok=index<library[library_index139(card)].count;
 uint64_t token=0;if(ok){const auto&e=library[library_index139(card)].entries[index];size_t size=strlen(e.name);if(size>=n)size=n-1;while(size&&((uint8_t)e.name[size]&192)==128)--size;memcpy(out,e.name,size);out[size]=0;token=((uint64_t)library[library_index139(card)].revision<<8)|(index+1);}leave();return token;
}
extern "C" int iq4_lut_library_name_139(unsigned card,unsigned index,char*out,size_t n){return iq4_lut_library_item_139(card,index,out,n)!=0;}
extern "C" int iq4_lut_library_selected_139(unsigned card,unsigned index){
 if(!valid_library139(card))return 0;
 enter();bool selected=false;
 const auto&list=library[library_index139(card)];
 if(cached&&source_known157&&index<list.count){
  const auto&e=list.entries[index];
  selected=cache.card==(card?card:e.card)&&cache.folder==e.folder&&
           !strcmp(cache.name,e.name)&&same_source157(source157,e.identity);
 }
 leave();return selected;
}
extern "C" int iq4_lut_library_select_139(unsigned card,unsigned index){
 if(!valid_library139(card))return 0;Request139 r;enter();bool ok=index<library[library_index139(card)].count;
 if(ok){r.entry=library[library_index139(card)].entries[index];r.card=card?card:r.entry.card;r.kind=Read139;r.check=true;}leave();return ok&&enqueue139(r);
}
extern "C" int iq4_lut_library_select_item_139(unsigned card,uint64_t token){
 if(!valid_library139(card)||!(token&255))return 0;Request139 r;enter();unsigned index=(unsigned)((token&255)-1);
 bool ok=index<library[library_index139(card)].count&&(token>>8)==library[library_index139(card)].revision;
 if(ok){r.entry=library[library_index139(card)].entries[index];r.card=card?card:r.entry.card;r.kind=Read139;r.check=true;}leave();return ok&&enqueue139(r);
}
extern "C" int iq4_lut_choose_mode_139(unsigned mode){
 if(mode>3)return 0;enter();bool exists=cached;leave();
 if(!exists){
  if(mode)return 0;
  if(!iq4_lut_recovery_notice_157())return iq4_lut_set_mode_133(0);
 }
 Request139 r;r.kind=Settings139;r.mode=mode;r.strength=iq4_lut_strength_133();return enqueue139(r);
}
extern "C" int iq4_lut_choose_strength_139(unsigned strength){
 if(strength>100)return 0;enter();bool exists=cached;leave();if(!exists)return 0;
 Request139 r;r.kind=Settings139;r.mode=iq4_lut_mode_133();r.strength=strength;return enqueue139(r);
}
extern "C" void iq4_lut_startup_139(){
 unsigned zero=0;if(!__atomic_compare_exchange_n(&startup,&zero,1u,false,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE))return;
 Cache139 loaded;Iq4Cube133*model=nullptr;int result=-1;try{result=cache_load139(&loaded,&model);}catch(...){result=-1;}
 if(result>0&&model){uint64_t key=iq4_lut_reserve_139(model);if(key){model=nullptr;if(iq4_lut_commit_139(key,loaded.mode,loaded.strength)){enter();cache=loaded;cached=true;source_known157=false;leave();}else{iq4_lut_release_133(key);result=-1;}}else result=-1;}
 iq4_cube_free_133(model);__atomic_store_n(&status,result<0?IQ4_LUT_RESTORE_FAILED139:result==2?IQ4_LUT_RECOVERED139:result==1?IQ4_LUT_READY133:IQ4_LUT_EMPTY133,__ATOMIC_RELEASE);
 __atomic_store_n(&recovery_notice157,result==2?IQ4_LUT_RECOVERED139:result<0?IQ4_LUT_RESTORE_FAILED139:0u,__ATOMIC_RELEASE);
 __atomic_store_n(&startup,2u,__ATOMIC_RELEASE);
}
// A first import can reach the filesystem before its final sync fails.
// An explicit Off must resolve that disk state on the worker. Never
// activate the recovered settings while confirming the user's choice.
static bool confirm_off157(){
 Cache139 restored{};Iq4Cube133*model=nullptr;uint64_t key=0;bool ok=false;
 try{
  const int found=cache_load139(&restored,&model);
  if(found==0){
   ok=iq4_lut_set_mode_133(0)==1;
   if(ok){enter();off_without_model157=true;leave();}
  }
  else if(found>0&&model&&(key=iq4_lut_reserve_139(model))!=0){
   model=nullptr;
   restored.mode=0;
   if(cache_save139(restored,nullptr)&&iq4_lut_commit_139(key,0,restored.strength)==1){
    key=0;
    enter();cache=restored;cached=true;source_known157=false;leave();
    ok=true;
   }
  }
 }catch(...){ok=false;}
 if(key)iq4_lut_release_133(key);
 iq4_cube_free_133(model);
 return ok;
}
extern "C" int iq4_lut_import_drain_133(){
 unsigned zero=0;if(!__atomic_compare_exchange_n(&working,&zero,1u,false,__ATOMIC_ACQUIRE,__ATOMIC_RELAXED))return 0;
 struct Finish{bool notify=false;~Finish(){enter();committing=0;__atomic_store_n(&working,0u,__ATOMIC_RELEASE);leave();if(notify)iq4_lut_ui_changed_140();}}finish;
 enter();if(!pending){leave();return 0;}Request139 r=request;unsigned generation=epoch;__atomic_store_n(&pending,0u,__ATOMIC_RELEASE);leave();finish.notify=true;
 if(r.kind==Scan139){
  __atomic_store_n(&status,IQ4_LUT_SCANNING139,__ATOMIC_RELEASE);
  auto*found=(Library139*)calloc(2,sizeof(Library139));
  if(!found){__atomic_store_n(&status,IQ4_LUT_MEMORY133,__ATOMIC_RELEASE);return 1;}
  bool any=false,incomplete=false;int unsafe=0;
  for(unsigned card=11;card>=10&&!unsafe&&generation==__atomic_load_n(&epoch,__ATOMIC_ACQUIRE);--card){
   int rc=scan_card139(card,generation,found[card-10]);
   if(rc==1)any=true;else found[card-10].count=0;
   if(rc<0)unsafe=1;
   if(rc==2)incomplete=true;
  }
  enter();
  if(epoch==generation&&!unsafe&&!incomplete){
   for(unsigned c=0;c<2;++c){unsigned next=library[c].revision+1;library[c]=found[c];library[c].revision=next?next:1;}
   merge_library150();
  }
  __atomic_store_n(&status,epoch!=generation?IQ4_LUT_CANCEL133:unsafe||incomplete||!any?IQ4_LUT_CARD133:IQ4_LUT_READY133,__ATOMIC_RELEASE);
  leave();free(found);return unsafe?-1:1;
 }
 if(r.kind==Settings139){
  Cache139 next;enter();next=cache;bool have=cached;leave();
  if(!before_commit139(generation))return 1;
  __atomic_store_n(&status,IQ4_LUT_SAVING139,__ATOMIC_RELEASE);
  bool ok=false;
  if(have){
   next.mode=r.mode;next.strength=r.strength;
   try{ok=cache_save139(next,nullptr)&&iq4_lut_settings_139(next.mode,next.strength)==1;}
   catch(...){ok=false;}
   if(ok){enter();cache=next;leave();}
  }else if(!r.mode){
   ok=confirm_off157();
  }
  __atomic_store_n(&recovery_notice157,ok?0u:unsigned(IQ4_LUT_SAVE_FAILED139),__ATOMIC_RELEASE);
  __atomic_store_n(&status,ok?IQ4_LUT_READY133:IQ4_LUT_SAVE_FAILED139,__ATOMIC_RELEASE);return 1;
 }
 __atomic_store_n(&status,IQ4_LUT_READING133,__ATOMIC_RELEASE);int entered=0;
 try{entered=iq4_stock_jpeg_gallery_card_enter_55(r.card);}catch(...){entered=0;}
 if(entered!=1){__atomic_store_n(&status,IQ4_LUT_CARD133,__ATOMIC_RELEASE);return entered<0?-1:1;}
 size_t bytes=0;char*data=nullptr;Iq4Cube133*model=nullptr;unsigned result=IQ4_LUT_FILE133;int left=0;
 bool verified=false;
 try{data=read_cube139(r,generation,&bytes);verified=data&&live139(generation,r.card);}catch(...){verified=false;}
 // All file descriptors are closed and the complete buffer is private.
 // Release the card before parsing. An uncertain release cannot publish.
 try{left=iq4_stock_jpeg_gallery_card_leave_55(r.card);}catch(...){left=-1;}
 if(left!=1)result=IQ4_LUT_CARD133;
 else if(verified&&generation==__atomic_load_n(&epoch,__ATOMIC_ACQUIRE)){
  try{model=iq4_cube_parse_133(data,bytes,&result);if(model)result=IQ4_LUT_READY133;}catch(...){result=IQ4_LUT_FILE133;}
 }
 free(data);
 if(generation!=__atomic_load_n(&epoch,__ATOMIC_ACQUIRE))result=IQ4_LUT_CANCEL133;
 uint64_t key=0;void*blob=nullptr;size_t blob_bytes=0;
 if(result==IQ4_LUT_READY133&&model){blob=iq4_cube_encode_139(model,&blob_bytes);if(!blob)result=IQ4_LUT_MEMORY133;
  else{key=iq4_lut_reserve_139(model);if(key)model=nullptr;else result=IQ4_LUT_MEMORY133;}}
 if(result==IQ4_LUT_READY133){
  if(!before_commit139(generation))result=IQ4_LUT_CANCEL133;
  else{Cache139 next;unsigned ram_slot;enter();next=cached?cache:Cache139{};ram_slot=cached?cache.slot:3u;
   if(!cached&&off_without_model157)next.mode=0;
   leave();
   Cache139 resident=next;
   next.bytes=(unsigned)blob_bytes;next.hash=hash139(blob,blob_bytes);next.card=r.card;next.folder=r.entry.folder;memcpy(next.name,r.entry.name,sizeof next.name);
   __atomic_store_n(&status,IQ4_LUT_SAVING139,__ATOMIC_RELEASE);bool saved=false;
   try{
    bool split_slots=false;
    saved=cache_save139(next,(const uint8_t*)blob,ram_slot,&split_slots);
    // Two failed final directory syncs can leave RAM, current and backup
    // on three different verified models. Recommit the active selection
    // through the normal validated settings transaction before retrying.
    if(!saved&&split_slots&&cache_save139(resident,nullptr))
     saved=cache_save139(next,(const uint8_t*)blob,ram_slot);
   }catch(...){saved=false;}
   if(saved&&iq4_lut_commit_139(key,next.mode,next.strength)){
    key=0;enter();cache=next;cached=true;source157=r.entry.identity;source_known157=true;leave();
    __atomic_store_n(&recovery_notice157,0u,__ATOMIC_RELEASE);
   }else{
    result=IQ4_LUT_SAVE_FAILED139;
    __atomic_store_n(&recovery_notice157,result,__ATOMIC_RELEASE);
   }
  }
 }
 free(blob);if(key)iq4_lut_release_133(key);iq4_cube_free_133(model);__atomic_store_n(&status,result,__ATOMIC_RELEASE);return left<0?-1:1;
}
