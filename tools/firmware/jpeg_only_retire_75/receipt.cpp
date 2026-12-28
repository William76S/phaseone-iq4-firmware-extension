#include "../stock_new_raw_receipt_55/receipt.h"
#include "../cube_lut_133/lut.h"
#include "../halation_142/glow.h"
#include "../film_grain_143/grain.h"
#include "../stock_new_raw_receipt_55/pins.h"
#include "cardless_completion_pins_110.h"
#include "sd_wake_pins_119.h"
#include "../double_exposure_74/core.h"
/* Additive observation only. Keep the frozen core header and old receipt
 * branches unchanged; policy is reported before the original queue call. */
extern "C" void iq4_de_capture_policy_native_74(uintptr_t,uint32_t,unsigned);
extern "C" void iq4_standby_raw_queued_96(uintptr_t,uint32_t);
#include "../perspective_90/capture.h"
#include "../perspective_90/capture_pins.h"
#include "../perspective_90/capture_ready_pins104.h"
#include "../jpeg_metadata_97/capture_pins.h"
#include "../tether_jpeg_97/router.h"
#include <cstring>
#include <cstdio>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <unistd.h>
#include <errno.h>
#include <limits.h>
#if defined(IQ4_NEW_RAW_TEST) && defined(__APPLE__)
#undef SYS_gettid
#define SYS_gettid 1000001
#define SYS_newfstatat 1000002
#define SYS_renameat2 1000003
#define st_mtim st_mtimespec
#endif
extern "C" long iq4_new_raw_syscall_55(long,...);
extern "C" int *iq4_new_raw_errno_55();
extern "C" int iq4_new_raw_original_open_55(const char*,int,unsigned);
/* Native 8c58e8 preserves the boolean returned by locked push 8c709c.
 * The original caller ignores it; observing it does not alter RAW ownership. */
extern "C" unsigned iq4_new_raw_original_enqueue_55(void*,void*);
extern "C" unsigned iq4_new_raw_original_route_done_110(void*,void*);
extern "C" void iq4_new_raw_original_jpeg_notify_119(uintptr_t,uint32_t);
extern "C" void iq4_new_raw_original_jpeg_pending_118(uintptr_t,uint32_t);
extern "C" uint32_t iq4_new_raw_original_presence_110(uintptr_t,uint32_t);
extern "C" unsigned iq4_new_raw_route_done_110(void*,void*);
extern "C" void iq4_new_raw_original_node_event_55(void*);
extern "C" void iq4_new_raw_original_backup_enqueue_55(void*,uint32_t);
extern "C" void iq4_new_raw_backup_enqueue_55(void*,uint32_t);
extern "C" bool iq4_new_raw_original_xqd_store_55(void*,void*,const char*);
extern "C" bool iq4_new_raw_original_sd_store_55(void*,void*,void*,void*,void*,void*,const char*);
extern "C" bool iq4_new_raw_original_writer_close_55(void*);
extern "C" bool iq4_new_raw_original_file_close_55(void*);
extern "C" void iq4_new_raw_original_file_dtor_55(void*);
extern "C" void iq4_new_raw_enqueue_thunk_55();
extern "C" void iq4_new_raw_node_event_55(void*);
extern "C" bool iq4_new_raw_xqd_store_55(void*,void*,const char*);
extern "C" bool iq4_new_raw_sd_store_55(void*,void*,void*,void*,void*,void*,const char*,uintptr_t);
extern "C" int iq4_new_raw_open_55(const char*,int,unsigned);
extern "C" bool iq4_new_raw_sd_close_55(void*);
extern "C" void iq4_new_raw_xqd_dtor_55(void*);
extern "C" void iq4_new_raw_refs_55(void*,void*,uint8_t);
namespace {
constexpr unsigned Count=32;constexpr uint32_t Xqd=2,Sd=4,Cards=6;
struct Identity {uintptr_t pool,node,raw,meta,payload;uint32_t number,black;};
struct File {int held=-1,dir=-1;uint32_t card=0,closed=0;uint64_t dev=0,ino=0,size=0;int64_t mtime=0,mtime_ns=0;char path[256]{},base[64]{};};
struct Entry {
 uint64_t serial=0,epoch=0,status_id=0;
 uint32_t state=0,index=UINT32_MAX,published=0,expected=0,sealed=0,backup_suppressed=0;
 uint32_t retire_ready=0,retire_started=0,capture_seconds=0,sd_scheduled=0,mount_retried=0;
 // Retrying before publication clears the public ticket. Keep the entire
 // set of destinations already promised for this particular capture.
 uint32_t required_jpeg=0;
 int32_t retire_result=0;Identity id{};Iq4NewRawPolicy55 policy{};Iq4PcCapture91 perspective{};File files[2]{};
};
/* Reserve the eventual Entry slot before native enqueue, without the receipt
 * mutex. The producer owns Preparing; the receipt mutex owns Pending/Live.
 * Route identities are published before Pending, so even callbacks inside
 * native enqueue can retain route bits and closed-file ownership immediately. */
enum AdmissionPhase156 : uint32_t { Free156, Preparing156, Pending156, Live156 };
struct Admission156 {
 uint32_t phase=Free156;uint64_t cancelled=0,serial=0,epoch=0,status_id=0;
 Identity id{};Iq4NewRawPolicy55 policy{};Iq4PcCapture91 perspective{};uint32_t capture_seconds=0;
};
static Admission156 admissions156[Count]{};
// Stock checkout/reclaim (8c5844 / 8c5c54) affects one ImageNode. The
// fixed pool creates 64 nodes and never grows. Keep stable keys for the
// process lifetime so delayed actions can verify the node even after the
// receipt slot was freed. A full table cannot evict another node's stamp.
struct NodeEpoch157 {uintptr_t node=0;uint64_t value=0;};
static NodeEpoch157 node_epochs157[128]{};
static uint64_t node_epoch157(uintptr_t node,bool advance=false){
 if(!node)return 0;
 for(unsigned i=0;i<128;++i){
  auto&slot=node_epochs157[((node>>3)+i)&127];
  uintptr_t key=__atomic_load_n(&slot.node,__ATOMIC_ACQUIRE);
  if(!key){
   if(!advance)return 0;
   if(__atomic_compare_exchange_n(&slot.node,&key,node,false,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE))key=node;
  }
  if(key!=node)continue;
  uint64_t old=__atomic_load_n(&slot.value,__ATOMIC_SEQ_CST);
  if(!advance)return old;
  while(old<UINT64_MAX){
   if(__atomic_compare_exchange_n(&slot.value,&old,old+1,false,__ATOMIC_SEQ_CST,__ATOMIC_SEQ_CST))return old+1;
  }
  return 0;
 }
 return 0;
}
static bool current_epoch157(uintptr_t node,uint64_t value){
 return value&&value!=UINT64_MAX&&node_epoch157(node)==value;
}
struct Scope {uint64_t owner=0,serial=0;uintptr_t storage=0,node=0,fs=0;uint32_t card=0,bad=0,close_count=0,completion=UINT32_MAX;File file{};};
/* Each receipt owns one completion latch. Unlike a separate notification
 * queue this cannot overflow when the receipt lock is busy. The unique serial
 * prevents a delayed callback from marking a slot reused by another capture. */
constexpr uint64_t RouteDoneFlag110=UINT64_C(1)<<63;
constexpr uint64_t RouteRefsFlag130=UINT64_C(1)<<62;
constexpr uint64_t RouteSerialMask130=(UINT64_C(1)<<60)-1;
struct RouteDone110 {uint64_t token=0,epoch=0;uint32_t format=0;Identity id{};};
static RouteDone110 route_done110[Count]{};
/* A failed native SD notification must remain retryable even when another
 * receipt owner holds the mutex. Only serials cross this lock-free mailbox;
 * a late failure cannot reset scheduling on a recycled receipt slot. */
static uint64_t sd_notify_retry155[Count]{};
static uint32_t sd_notify_retry_pending155=0;
static void defer_sd_notify_retry155(unsigned slot,uint64_t serial){
 uint64_t old=__atomic_load_n(&sd_notify_retry155[slot],__ATOMIC_ACQUIRE);
 while(old<serial&&!__atomic_compare_exchange_n(&sd_notify_retry155[slot],&old,serial,
       false,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE)){}
 __atomic_store_n(&sd_notify_retry_pending155,1u,__ATOMIC_RELEASE);
}
/* A writer reserves its own mailbox before native I/O. Only state 2 transfers
 * a closed file to the receipt owner; invalidation never closes a producer's
 * descriptor. There are at most two native writers plus two files per receipt.
 * Neither completion nor a new writer has to wait on the receipt/catalog lock. */
constexpr unsigned FileCompletionCount130=Count*2+2;
struct FileCompletion130 {
 uint32_t state=0,ok=0,index=UINT32_MAX;uint64_t serial=0,epoch=0;Identity id{};File file{};
};
static FileCompletion130 file_completions130[FileCompletionCount130]{};
static uint32_t file_owners130=0;
static Iq4NewRawOps55 ops{};static Entry entries[Count]{};static Scope scopes[2]{};
static uint32_t admitting157;
static uint32_t bound=0,lock=0,active=0;static uint64_t nextSerial=0;
static void purge();
static bool enter(){uint32_t z=0;if(!__atomic_compare_exchange_n(&lock,&z,1,false,__ATOMIC_ACQUIRE,__ATOMIC_RELAXED))return false;purge();return true;}
static void leave(){__atomic_store_n(&lock,0,__ATOMIC_RELEASE);}
static bool sample157(uintptr_t p,void*b,size_t n,bool*retry){
 if(ops.read(ops.context,p,b,n)==1)return true;
 if(!retry||!*retry)return false;
 *retry=false;
 return ops.read(ops.context,p,b,n)==1;
}
static bool read(uintptr_t p,void*b,size_t n,bool*retry=nullptr){
 unsigned char other[256];
 return ops.read&&p&&n<=sizeof other&&p<=UINTPTR_MAX-n&&
  sample157(p,b,n,retry)&&sample157(p,other,n,retry)&&!std::memcmp(b,other,n);
}
static uint64_t tid(){long n=iq4_new_raw_syscall_55(SYS_gettid);return n>0?uint64_t(n):0;}
static long call(long n,long a=0,long b=0,long c=0,long d=0,long e=0,long f=0){return iq4_new_raw_syscall_55(n,a,b,c,d,e,f);}
static bool same(const Identity&a,const Identity&b){return a.pool==b.pool&&a.node==b.node&&a.raw==b.raw&&a.meta==b.meta&&a.payload==b.payload&&a.number==b.number&&a.black==b.black;}
static bool inspect(uintptr_t pool,uintptr_t node,Identity&v,bool*retry=nullptr){
 uint64_t vt;uint8_t black;
 v={pool,node,0,0,0,0,0};
 return !(pool&7)&&!(node&7)&&read(pool,&vt,8,retry)&&vt==0xdb4980&&
  read(node+0x88,&v.raw,8,retry)&&v.raw&&read(node+0x90,&v.meta,8,retry)&&v.meta&&
  read(v.meta+0x40,&v.payload,8,retry)&&v.payload&&read(v.payload+0xb8,&v.number,4,retry)&&
  read(v.payload+0x484,&v.black,4,retry)&&v.black<=4&&read(v.payload+0x490,&black,1,retry)&&!black;
}
static bool classify(uintptr_t cm,uintptr_t pool,uintptr_t node,Identity&v){uintptr_t a,p;uint8_t en,first,abort;uint32_t compare,black,number;Identity twice{};
 return read(cm+0x2090,&a,8)&&a==pool&&read(cm+0x2098,&a,8)&&a==node&&read(cm+0x80f8,&p,8)&&p&&read(p+0x1a0,&en,1)&&!en&&read(p+0x1488,&compare,4)&&!compare&&read(cm+0xc08,&abort,1)&&!abort&&read(cm+0x2708,&first,1)&&!first&&read(cm+0x26fc,&black,4)&&black<=4&&read(cm+0x2330,&number,4)&&inspect(pool,node,v)&&inspect(pool,node,twice)&&same(v,twice)&&v.number==number&&v.black==black&&read(cm+0x2090,&a,8)&&a==pool&&read(cm+0x2098,&a,8)&&a==node&&read(cm+0x80f8,&a,8)&&a==p&&read(p+0x1a0,&en,1)&&!en&&read(p+0x1488,&compare,4)&&!compare&&read(cm+0xc08,&abort,1)&&!abort&&read(cm+0x2708,&first,1)&&!first&&read(cm+0x26fc,&black,4)&&black==v.black&&read(cm+0x2330,&number,4)&&number==v.number;}
/* Native 795ab4 loads (roll,pitch), 795ab8 swaps lanes, 795abc stores
 * cm+2294 pitch/cm+2298 roll. The original 79ce78 memcpy starts at cm+2278,
 * so this photograph's payload+1c is its frozen pitch in degrees. */
static Iq4PcCapture91 perspectiveSnapshot(uintptr_t cm,const Identity&id){
 Iq4PcCapture91 out{};const unsigned config=iq4_pc_config_91();
 out.enabled=config&1;out.focal=config>>1;if(!out.enabled)return out;
 out.error=PC91_METADATA;
 unsigned char bytes[64];for(const auto&p:Pc91CapturePins)
  if(p.bytes>sizeof bytes||!read(p.va,bytes,p.bytes)||std::memcmp(bytes,p.data,p.bytes))return out;
 for(const auto&p:Pc104ReadyPins)
  if(p.bytes>sizeof bytes||!read(p.va,bytes,p.bytes)||std::memcmp(bytes,p.data,p.bytes))return out;
 float original=0;
 if(!read(id.payload+0x1c,&out.pitch,4)||!read(cm+0x2294,&original,4)||
    std::memcmp(&out.pitch,&original,4))return out;
 // Capture enqueue precedes PhotoManager's locked node+70 initialization.
 // Freeze angle/config now; defer pixel direction until catalog admission.
 out.rotation=INT32_MIN;
 if(out.focal<20||out.focal>250){out.error=PC91_LENS;return out;}
 if(!iq4_pc_valid_pitch157(out.pitch)){out.error=PC91_METADATA;return out;}
 if(!(out.pitch>=-35&&out.pitch<=35)){out.error=PC91_RANGE;return out;}
 out.error=PC91_NONE;return out;
}
static uint32_t captureSeconds(uintptr_t cm,const Identity&id){
 unsigned char data[20];for(const auto&p:Iq4JpegCapturePins97)
  if(p.bytes>sizeof data||!read(p.va,data,p.bytes)||std::memcmp(data,p.data,p.bytes))return 0;
 uint32_t seconds=0,current=0;
 // CM2350 is copied at 79ce78 to this exact photo's payload+d8. The RAW
 // writer maps that field to DateTimeOriginal/DateTimeDigitized with gmtime.
 return read(id.payload+0xd8,&seconds,4)&&seconds&&
  read(cm+0x2350,&current,4)&&current==seconds?seconds:0;
}
static bool policyValid(const Iq4NewRawPolicy55&p){return (p.format==1||p.format==2)&&(p.size==0||p.size==2)&&p.sd_mode<=5&&p.crop<=8&&p.generation&&!(p.raw_mask&~Cards)&&!(p.jpeg_mask&~Cards);}
static void releaseFile(File&f){if(f.held>=0)call(SYS_close,f.held);if(f.dir>=0)call(SYS_close,f.dir);f={};}
static Identity route_identity110(const RouteDone110&slot){
 return {__atomic_load_n(&slot.id.pool,__ATOMIC_RELAXED),
  __atomic_load_n(&slot.id.node,__ATOMIC_RELAXED),
  __atomic_load_n(&slot.id.raw,__ATOMIC_RELAXED),
  __atomic_load_n(&slot.id.meta,__ATOMIC_RELAXED),
  __atomic_load_n(&slot.id.payload,__ATOMIC_RELAXED),
  __atomic_load_n(&slot.id.number,__ATOMIC_RELAXED),
  __atomic_load_n(&slot.id.black,__ATOMIC_RELAXED)};
}
static void publish_route_identity110(unsigned index,const Admission156&e){
 auto&slot=route_done110[index];
 __atomic_store_n(&slot.token,0,__ATOMIC_RELEASE);
 __atomic_store_n(&slot.id.pool,e.id.pool,__ATOMIC_RELAXED);
 __atomic_store_n(&slot.id.node,e.id.node,__ATOMIC_RELAXED);
 __atomic_store_n(&slot.id.raw,e.id.raw,__ATOMIC_RELAXED);
 __atomic_store_n(&slot.id.meta,e.id.meta,__ATOMIC_RELAXED);
 __atomic_store_n(&slot.id.payload,e.id.payload,__ATOMIC_RELAXED);
 __atomic_store_n(&slot.id.number,e.id.number,__ATOMIC_RELAXED);
 __atomic_store_n(&slot.id.black,e.id.black,__ATOMIC_RELAXED);
 __atomic_store_n(&slot.epoch,e.epoch,__ATOMIC_RELAXED);
 __atomic_store_n(&slot.format,e.policy.format,__ATOMIC_RELAXED);
 __atomic_store_n(&slot.token,e.serial,__ATOMIC_RELEASE);
}
static void releaseEntry(Entry&e){
 const unsigned index=unsigned(&e-entries);
 __atomic_store_n(&route_done110[&e-entries].token,0,__ATOMIC_RELEASE);
 for(auto&f:e.files)releaseFile(f);
 iq4_lut_release_133(e.policy.lut);
 if(e.state)__atomic_sub_fetch(&active,1,__ATOMIC_RELEASE);e={};
 __atomic_store_n(&admissions156[index].phase,Free156,__ATOMIC_SEQ_CST);
}
static void cancel_admission156(unsigned index,uint64_t serial){
 auto&cancelled=admissions156[index].cancelled;
 uint64_t old=__atomic_load_n(&cancelled,__ATOMIC_ACQUIRE);
 while(old<serial&&!__atomic_compare_exchange_n(&cancelled,&old,serial,false,
       __ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE)){}
}
static bool preparing_admission156(){
 for(const auto&a:admissions156)if(__atomic_load_n(&a.phase,__ATOMIC_SEQ_CST)==Preparing156)return true;
 return false;
}
static uint64_t stage_admission156(const Identity&id,const Iq4NewRawPolicy55&p,
 const Iq4NewRawSnapshot114&snapshot,uint64_t generation,unsigned&index){
 if(!policyValid(p)||!current_epoch157(id.node,generation))return 0;
 for(index=0;index<Count;++index){uint32_t free=Free156;
  auto&a=admissions156[index];
  if(!__atomic_compare_exchange_n(&a.phase,&free,Preparing156,false,__ATOMIC_SEQ_CST,__ATOMIC_SEQ_CST))continue;
  bool retained=false;uint64_t serial=0;
  __atomic_add_fetch(&active,1u,__ATOMIC_RELEASE);
  try{
   retained=iq4_lut_retain_133(p.lut)!=0;
   if(retained){uint64_t old=__atomic_load_n(&nextSerial,__ATOMIC_RELAXED);
    while(old<RouteSerialMask130){
     if(__atomic_compare_exchange_n(&nextSerial,&old,old+1,false,__ATOMIC_RELAXED,__ATOMIC_RELAXED)){serial=old+1;break;}
    }
   }
  }catch(...){serial=0;}
  if(!serial){if(retained)iq4_lut_release_133(p.lut);__atomic_sub_fetch(&active,1u,__ATOMIC_RELEASE);
   __atomic_store_n(&a.phase,Free156,__ATOMIC_SEQ_CST);return 0;}
  a.serial=serial;a.epoch=generation;a.id=id;a.policy=p;a.perspective=snapshot.perspective;
  a.capture_seconds=snapshot.capture_seconds;a.status_id=snapshot.status_id;
  publish_route_identity110(index,a);
  __atomic_store_n(&a.phase,Pending156,__ATOMIC_SEQ_CST);
  // An invalidation during preparation must not be missed merely because
  // the new slot was not yet visible to the invalidation handler.
  if(!current_epoch157(id.node,generation))cancel_admission156(index,serial);
  return serial;
 }
 return 0;
}
static void drain_admissions156(){
 for(unsigned i=0;i<Count;++i){auto&a=admissions156[i];
  if(__atomic_load_n(&a.phase,__ATOMIC_SEQ_CST)!=Pending156)continue;
  auto&e=entries[i];e={};e.serial=a.serial;e.epoch=a.epoch;e.state=1;e.id=a.id;
  e.policy=a.policy;e.perspective=a.perspective;e.capture_seconds=a.capture_seconds;e.status_id=a.status_id;
  __atomic_store_n(&a.phase,Live156,__ATOMIC_SEQ_CST);
  if(!current_epoch157(e.id.node,e.epoch)||
     __atomic_load_n(&a.cancelled,__ATOMIC_ACQUIRE)==e.serial){releaseEntry(e);continue;}
  // A newer admission of the same native node supersedes only unclaimed
  // older receipts. Active consumers retain ownership but cannot delete RAW.
  for(auto&other:entries)if(&other!=&e&&other.state&&other.id.node==e.id.node){
   if(other.serial>e.serial){releaseEntry(e);break;}
   if(other.state==1)releaseEntry(other);else other.state=5;
  }
 }
}
static void drain_files130(){
 for(auto&mail:file_completions130){
  if(__atomic_load_n(&mail.state,__ATOMIC_ACQUIRE)!=2)continue;
  Entry*e=nullptr;
  for(auto&candidate:entries)if(candidate.state&&candidate.serial==mail.serial){e=&candidate;break;}
  // A producer can publish its admission and complete the file after this
  // lock owner's admission scan. Keep both successful and failed completions
  // until the next scan adopts the exact serial. A cancelled/reused slot has
  // no matching token, so its tracking descriptors can still be released.
  if(!e){
   bool pending=false;
   for(const auto&route:route_done110)
    if((__atomic_load_n(&route.token,__ATOMIC_ACQUIRE)&RouteSerialMask130)==mail.serial){
     pending=true;break;
    }
   if(pending)continue;
  }
  if(e&&e->epoch==mail.epoch&&same(e->id,mail.id)){
   if(e->state==1&&mail.ok){
    const unsigned i=mail.file.card==Xqd?0:1;
    e->index=mail.index;releaseFile(e->files[i]);e->files[i]=mail.file;mail.file={};
   }else if(e->state==1)releaseEntry(*e);
   else e->state=5;
  }
  releaseFile(mail.file);
  __atomic_store_n(&mail.state,0,__ATOMIC_RELEASE);
  __atomic_sub_fetch(&file_owners130,1u,__ATOMIC_RELEASE);
 }
}
static void drain_route_done110(){
 for(unsigned i=0;i<Count;++i){auto&e=entries[i];
  const uint64_t token=__atomic_load_n(&route_done110[i].token,__ATOMIC_ACQUIRE);
  if(e.serial!=(token&RouteSerialMask130)||
     e.state!=1||!same(e.id,route_identity110(route_done110[i])))continue;
  if(token&RouteRefsFlag130){e.expected=uint32_t(token>>59)&Cards;e.sealed=e.expected!=0;}
  if(!(token&RouteDoneFlag110))continue;
  // Initial zero card bits are not completion: a card may be added later.
  // Only the native all-destinations-done edge can set this latch.
  if(!e.expected&&!e.sealed&&!e.published&&!e.retire_started){
   bool empty=true;for(const auto&f:e.files)empty=empty&&f.held<0&&f.dir<0&&!f.closed&&!f.path[0];
   bool busy=__atomic_load_n(&file_owners130,__ATOMIC_ACQUIRE)!=0;
   for(const auto&scope:scopes)busy=busy||__atomic_load_n(&scope.owner,__ATOMIC_ACQUIRE)!=0;
   // If a writer is active, retain the latch for the next lock acquisition.
   if(empty&&!busy)releaseEntry(e);
  }
 }
}
static void drain_sd_notify_retry155(){
 if(!__atomic_exchange_n(&sd_notify_retry_pending155,0u,__ATOMIC_ACQ_REL))return;
 for(unsigned i=0;i<Count;++i){
  const uint64_t serial=__atomic_exchange_n(&sd_notify_retry155[i],0, __ATOMIC_ACQ_REL);
  auto&e=entries[i];
  if(serial&&e.state==1&&e.serial==serial)e.sd_scheduled=0;
 }
}
static void purge(){
 drain_admissions156();
 for(auto&e:entries)if(e.state&&(!current_epoch157(e.id.node,e.epoch)||
    __atomic_load_n(&admissions156[&e-entries].cancelled,__ATOMIC_ACQUIRE)==e.serial)){
  if(e.state==1)releaseEntry(e);else e.state=5;
 }
 drain_files130();drain_route_done110();drain_sd_notify_retry155();
}
static Entry* bySerial(uint64_t n){for(auto&e:entries)if(e.state&&e.serial==n)return &e;return nullptr;}
static void invalidate(uintptr_t node){
 node_epoch157(node,true);
 if(enter())leave(); // Otherwise the next lock owner observes this node's new epoch.
}
static bool pins(){unsigned char b[512];for(const auto&p:NewRawPins55)if(p.bytes>sizeof b||!read(p.va,b,p.bytes)||std::memcmp(b,p.data,p.bytes))return false;
 for(const auto&p:SdWakePins119)for(size_t off=0;off<p.bytes;off+=128){size_t n=p.bytes-off;if(n>128)n=128;if(!read(p.va+off,b,n)||std::memcmp(b,p.data+off,n))return false;}
 for(const auto&p:CardlessCompletionPins110)if(p.bytes>sizeof b||!read(p.va,b,p.bytes)||std::memcmp(b,p.data,p.bytes))return false;
#ifndef IQ4_NEW_RAW_TEST
 const uintptr_t sites[]={0x79d300,0x8c5844,0x8c5c54,0x8df038,0x8e0618,0x825fcc,0x8dd440,0x8df8e8,0x8df8f0,0x8dc634,0x49686c,0x8dc1a4,0x8dc6a4};
 const uintptr_t targets[]={(uintptr_t)iq4_new_raw_enqueue_thunk_55,(uintptr_t)iq4_new_raw_node_event_55,(uintptr_t)iq4_new_raw_node_event_55,(uintptr_t)iq4_new_raw_xqd_store_55,(uintptr_t)iq4_new_raw_sd_store_55,(uintptr_t)iq4_new_raw_open_55,(uintptr_t)iq4_new_raw_sd_close_55,(uintptr_t)iq4_new_raw_xqd_dtor_55,(uintptr_t)iq4_new_raw_xqd_dtor_55,(uintptr_t)iq4_new_raw_refs_55,(uintptr_t)iq4_new_raw_backup_enqueue_55,(uintptr_t)iq4_new_raw_route_done_110,(uintptr_t)iq4_new_raw_route_done_110};
 for(unsigned i=0;i<sizeof sites/sizeof *sites;++i){uint32_t word=0;int64_t delta=(int64_t)targets[i]-(int64_t)sites[i];if((delta&3)||delta<-(INT64_C(1)<<27)||delta>=(INT64_C(1)<<27)||!read(sites[i],&word,4)||word!=(0x94000000u|((uint32_t)(delta>>2)&0x3ffffff)))return false;}
#endif
 return true;}
static bool regular(int fd,struct stat&st){return call(SYS_fstat,fd,long(&st))==0&&S_ISREG(st.st_mode)&&st.st_nlink==1&&st.st_size>0;}
static Scope* scope(){uint64_t t=tid();if(!t)return nullptr;for(auto&s:scopes)if(__atomic_load_n(&s.owner,__ATOMIC_ACQUIRE)==t)return &s;return nullptr;}
static bool beginScope(Scope&s,uintptr_t storage,uintptr_t node,uint32_t card,uintptr_t fs){
 if((card!=Xqd&&card!=Sd)||!__atomic_load_n(&bound,__ATOMIC_ACQUIRE)||scope())return false;
 // Consume earlier completions when possible, but no one-shot writer event
 // depends on acquiring this lock. Published identities contain no borrowed FD.
 if(enter())leave();
 uint64_t serial=0,generation=0;Identity id{};uint32_t index=UINT32_MAX;
 for(auto&slot:route_done110){
  const uint64_t token=__atomic_load_n(&slot.token,__ATOMIC_ACQUIRE);
  if(!(token&RouteSerialMask130)||__atomic_load_n(&slot.format,__ATOMIC_RELAXED)!=1)continue;
  Identity candidate=route_identity110(slot),live{};
  const uint64_t candidate_epoch=__atomic_load_n(&slot.epoch,__ATOMIC_RELAXED);
  if(candidate.node==node&&current_epoch157(node,candidate_epoch)&&
     inspect(candidate.pool,node,live)&&same(live,candidate)&&
     read(node+0xd8,&index,4)&&index!=UINT32_MAX&&
     (__atomic_load_n(&slot.token,__ATOMIC_ACQUIRE)&RouteSerialMask130)==(token&RouteSerialMask130)&&
     __atomic_load_n(&slot.format,__ATOMIC_ACQUIRE)==1){
   serial=token&RouteSerialMask130;generation=candidate_epoch;id=candidate;break;
  }
 }
 uintptr_t vt=0;if(!serial||!fs||!read(fs,&vt,8)||vt!=0xd91450)return false;
 uint64_t t=tid();if(!t||__atomic_load_n(&s.owner,__ATOMIC_ACQUIRE))return false;
 unsigned completion=FileCompletionCount130;
 __atomic_add_fetch(&file_owners130,1u,__ATOMIC_ACQ_REL);
 for(unsigned i=0;i<FileCompletionCount130;++i){uint32_t empty=0;
  if(__atomic_compare_exchange_n(&file_completions130[i].state,&empty,1u,false,__ATOMIC_ACQ_REL,__ATOMIC_RELAXED)){completion=i;break;}
 }
 if(completion==FileCompletionCount130){__atomic_sub_fetch(&file_owners130,1u,__ATOMIC_RELEASE);return false;}
 auto&mail=file_completions130[completion];mail.serial=serial;mail.epoch=generation;mail.id=id;mail.index=index;mail.ok=0;mail.file={};
 s.serial=serial;s.storage=storage;s.node=node;s.fs=fs;s.card=card;s.bad=0;s.close_count=0;s.completion=completion;s.file={};s.file.card=card;
 __atomic_store_n(&s.owner,t,__ATOMIC_RELEASE);return true;}
static void finishScope(Scope&s,bool ok){
 struct stat st{};ok=ok&&!s.bad&&s.file.held>=0&&s.file.closed&&regular(s.file.held,st)&&uint64_t(st.st_dev)==s.file.dev&&uint64_t(st.st_ino)==s.file.ino;
 if(ok){s.file.size=uint64_t(st.st_size);s.file.mtime=st.st_mtim.tv_sec;s.file.mtime_ns=st.st_mtim.tv_nsec;}
 auto&mail=file_completions130[s.completion];mail.ok=ok;mail.file=s.file;s.file={};
 s.serial=0;s.completion=UINT32_MAX;
 __atomic_store_n(&mail.state,2u,__ATOMIC_RELEASE);
 __atomic_store_n(&s.owner,0,__ATOMIC_RELEASE);
 if(enter())leave();
}
static bool ownedPath(Scope&s,const char*path){size_t n=0;for(;n<255&&path[n];++n){}if(n<5||n==255||path[0]!='/'||std::strcmp(path+n-4,".IIQ"))return false;
 const char*slash=std::strrchr(path,'/');if(!slash||slash==path||!slash[1]||std::strstr(path,"/../")||std::strstr(path,"/./"))return false;
 if(s.file.path[0])return !std::strcmp(s.file.path,path);
 if(std::strlen(slash+1)>=sizeof s.file.base)return false;
 std::memcpy(s.file.path,path,n+1);std::strcpy(s.file.base,slash+1);return true;}
static bool checkCaptured(int fd,Scope&s){struct stat st{};if(call(SYS_fstat,fd,long(&st))!=0||!S_ISREG(st.st_mode)||st.st_nlink!=1||st.st_size<0)return false;
 if(s.file.held>=0)return uint64_t(st.st_dev)==s.file.dev&&uint64_t(st.st_ino)==s.file.ino;
 long dup=call(SYS_fcntl,fd,F_DUPFD_CLOEXEC,3);if(dup<0||dup>INT_MAX)return false;
 s.file.held=int(dup);s.file.dev=uint64_t(st.st_dev);s.file.ino=uint64_t(st.st_ino);
 char parent[256];std::strcpy(parent,s.file.path);char*slash=std::strrchr(parent,'/');if(!slash)return false;*slash=0;
 long d=call(SYS_openat,AT_FDCWD,long(parent),O_RDONLY|O_DIRECTORY|O_NOFOLLOW|O_CLOEXEC,0);if(d<0||d>INT_MAX)return false;s.file.dir=int(d);struct stat ds{},at{};
 return call(SYS_fstat,s.file.dir,long(&ds))==0&&uint64_t(ds.st_dev)==s.file.dev&&call(SYS_newfstatat,s.file.dir,long(s.file.base),long(&at),AT_SYMLINK_NOFOLLOW)==0&&uint64_t(at.st_dev)==s.file.dev&&uint64_t(at.st_ino)==s.file.ino&&S_ISREG(at.st_mode);}
static bool same_catalog_name157(uintptr_t node,const char*base){
 char current[18]{};
 if(!read(node+0x25,current,17)||!std::memchr(current,0,17)||!current[0])return false;
 if(char*dot=std::strrchr(current,'.'))*dot=0;
 return !std::strcmp(current,base);
}
static bool retirement_current157(const Entry&copy,unsigned slot,const char*base){
 Identity live{};uint32_t index=UINT32_MAX;
 return current_epoch157(copy.id.node,copy.epoch)&&
  inspect(copy.id.pool,copy.id.node,live)&&same(live,copy.id)&&
  read(copy.id.node+0xd8,&index,4)&&index==copy.index&&same_catalog_name157(copy.id.node,base)&&
  __atomic_load_n(&admissions156[slot].cancelled,__ATOMIC_ACQUIRE)!=copy.serial&&
  ((__atomic_load_n(&route_done110[slot].token,__ATOMIC_ACQUIRE)>>59)&Cards)==copy.expected&&
  current_epoch157(copy.id.node,copy.epoch);
}
static int cleanupFile(File&f,const Entry&copy,unsigned slot,const char*base){
 const uint64_t serial=copy.serial;
 struct stat held{},at{},dir{};if(f.held<0||!regular(f.held,held)||uint64_t(held.st_dev)!=f.dev||uint64_t(held.st_ino)!=f.ino||uint64_t(held.st_size)!=f.size||held.st_mtim.tv_sec!=f.mtime||held.st_mtim.tv_nsec!=f.mtime_ns)return 2;
 if(f.dir<0)return 2;
 if(call(SYS_fstat,f.dir,long(&dir))||uint64_t(dir.st_dev)!=f.dev||call(SYS_newfstatat,f.dir,long(f.base),long(&at),AT_SYMLINK_NOFOLLOW)||!S_ISREG(at.st_mode)||uint64_t(at.st_dev)!=f.dev||uint64_t(at.st_ino)!=f.ino||uint64_t(at.st_size)!=f.size||at.st_mtim.tv_sec!=f.mtime||at.st_mtim.tv_nsec!=f.mtime_ns)return 2;
 char hidden[80];bool moved=false;
 // A boot-local serial can repeat after restart. Never adopt or erase an old
 // quarantine entry. Retry only exact EEXIST, with the source inode and parent
 // identity rechecked, and only within this finite set of exclusive names.
 for(unsigned attempt=0;attempt<32;++attempt){
  int n=attempt?std::snprintf(hidden,sizeof hidden,".IQ4-JPEG-%016llx-%u-%02u.IIQ",(unsigned long long)serial,f.card,attempt):
    std::snprintf(hidden,sizeof hidden,".IQ4-JPEG-%016llx-%u.IIQ",(unsigned long long)serial,f.card);
  if(n<0||size_t(n)>=sizeof hidden)return 2;
  if(!retirement_current157(copy,slot,base))return IQ4_NEW_RAW_KEPT55;
  if(call(SYS_renameat2,f.dir,long(f.base),f.dir,long(hidden),1u)==0){moved=true;break;}
  int*error=iq4_new_raw_errno_55();if(!error||*error!=EEXIST||attempt==31)return 2;
  if(!regular(f.held,held)||uint64_t(held.st_dev)!=f.dev||uint64_t(held.st_ino)!=f.ino||uint64_t(held.st_size)!=f.size||held.st_mtim.tv_sec!=f.mtime||held.st_mtim.tv_nsec!=f.mtime_ns)return 2;
  if(call(SYS_fstat,f.dir,long(&dir))||uint64_t(dir.st_dev)!=f.dev||call(SYS_newfstatat,f.dir,long(f.base),long(&at),AT_SYMLINK_NOFOLLOW)||!S_ISREG(at.st_mode)||uint64_t(at.st_dev)!=f.dev||uint64_t(at.st_ino)!=f.ino||uint64_t(at.st_size)!=f.size||at.st_mtim.tv_sec!=f.mtime||at.st_mtim.tv_nsec!=f.mtime_ns)return 2;
 }
 if(!moved)return 2;
 // Atomic NOREPLACE isolates exactly the directory entry moved. Foreign
 // replacements are never deleted; restore without replacement or retain them.
 if(call(SYS_newfstatat,f.dir,long(hidden),long(&at),AT_SYMLINK_NOFOLLOW)||!S_ISREG(at.st_mode)||uint64_t(at.st_dev)!=f.dev||uint64_t(at.st_ino)!=f.ino||uint64_t(at.st_size)!=f.size||at.st_mtim.tv_sec!=f.mtime||at.st_mtim.tv_nsec!=f.mtime_ns){call(SYS_renameat2,f.dir,long(hidden),f.dir,long(f.base),1u);return -1;}
 // Cancellation or reuse during isolation must not authorize unlink. Restore
 // without replacing another directory entry. An uncertain restore is a Hold.
 bool current=false;
 try{
  current=retirement_current157(copy,slot,base)&&
          ops.catalog(ops.context,copy.id.node,copy.index,base,f.card,IQ4_NEW_RAW_CATALOG_RECHECK157)==1&&
          retirement_current157(copy,slot,base);
 }catch(...){current=false;}
 if(!current){
  if(call(SYS_renameat2,f.dir,long(hidden),f.dir,long(f.base),1u)||call(SYS_fsync,f.dir))return -1;
  return IQ4_NEW_RAW_KEPT55;
 }
 if(call(SYS_unlinkat,f.dir,long(hidden),0))return -1;
 if(call(SYS_fsync,f.dir))return -1;return 1;}
}
extern "C" int iq4_new_raw_bind_55(const Iq4NewRawOps55*p){if(!p||!p->read||!p->policy||!p->catalog||!p->removed||!p->xqd_fs||!p->sd_fs||!p->backup_quiet||!enter())return 0;
 if(__atomic_load_n(&active,__ATOMIC_ACQUIRE)||preparing_admission156()||__atomic_load_n(&file_owners130,__ATOMIC_ACQUIRE)){leave();return 0;}ops=*p;bool good=pins();__atomic_store_n(&bound,good,__ATOMIC_RELEASE);leave();return good;}
extern "C" int iq4_new_raw_settings_enter_55(){if(!__atomic_load_n(&bound,__ATOMIC_ACQUIRE)||!enter())return 0;if(__atomic_load_n(&active,__ATOMIC_ACQUIRE)||preparing_admission156()||__atomic_load_n(&file_owners130,__ATOMIC_ACQUIRE)){leave();return 0;}return 1;}
extern "C" void iq4_new_raw_settings_leave_55(){leave();}
static uint32_t receipt_work157(){
 const uint32_t count=__atomic_load_n(&active,__ATOMIC_ACQUIRE);
 return count?count:(preparing_admission156()||__atomic_load_n(&file_owners130,__ATOMIC_ACQUIRE))?1u:0u;
}
extern "C" uint32_t iq4_new_raw_active_55(){
 const unsigned reading=__atomic_load_n(&admitting157,__ATOMIC_SEQ_CST);
 const uint32_t work=receipt_work157();
 return work?work:reading?1u:0u;
}
extern "C" int iq4_de_capture_read_74(uintptr_t address,void*out,size_t bytes){
 if(!out||address<4096||!bytes||bytes>256||address>UINTPTR_MAX-bytes||
    !__atomic_load_n(&bound,__ATOMIC_ACQUIRE))return 0;
 try{return read(address,out,bytes)?1:0;}catch(...){return 0;}
}
extern "C" void iq4_new_raw_enqueue_55(void*pool,void*node,void*cm){uint64_t created=0;
 // Span the gap between reading the capture policy and staging its
 // receipt. Never wait on the settings lock from a native capture.
 struct Reading157{
  Reading157(){__atomic_add_fetch(&admitting157,1u,__ATOMIC_SEQ_CST);}
  ~Reading157(){__atomic_sub_fetch(&admitting157,1u,__ATOMIC_SEQ_CST);}
 } reading;
 unsigned admission_slot=Count;uint64_t tether_serial=0;
 const uint64_t admitted_epoch=node_epoch157(uintptr_t(node),true);
 bool de_admitted=false;uint32_t de_number=0;unsigned de_jpeg_expected=0;
 Identity admitted_id{};Iq4NewRawPolicy55 admitted_policy{};bool ordinary=false,policy_ready=false;
 Iq4NewRawSnapshot114 admitted_snapshot{};
 Iq4LutLease133 captured_lut;
 try{iq4_tether_invalidate_97(uintptr_t(node));}catch(...){}
 /* IQP admission is independent of the card receipt try-lock: card cleanup
  * contention must not change JPEG Only into native RAW transmission. Native
  * capture is already active, so output-setting writes are rejected by their
  * existing capture-idle gate. Identity is rechecked again in the IQP worker. */
 if(__atomic_load_n(&bound,__ATOMIC_ACQUIRE))try{
  ordinary=classify(uintptr_t(cm),uintptr_t(pool),uintptr_t(node),admitted_id);
  policy_ready=ordinary&&ops.policy(ops.context,&admitted_policy)==1&&
    admitted_policy.format<=2&&admitted_policy.crop<=8&&(admitted_policy.size==0||admitted_policy.size==2);
 }catch(...){policy_ready=false;}
 if(ordinary)try{
  if(policy_ready&&admitted_policy.format){captured_lut.key=iq4_lut_capture_133();admitted_policy.lut=captured_lut.key;admitted_policy.glow=iq4_glow_capture_142();admitted_policy.grain=iq4_grain_capture_143(admitted_id.number);}
  try{if(policy_ready&&(admitted_policy.format==1||admitted_policy.format==2))
    admitted_snapshot.status_id=iq4_pc_photo_admit_114();
   admitted_snapshot.perspective=perspectiveSnapshot(uintptr_t(cm),admitted_id);
   admitted_snapshot.capture_seconds=captureSeconds(uintptr_t(cm),admitted_id);}
  catch(...){policy_ready=false;admitted_snapshot={};}
  // Null policy retains a positively ordinary capture as blocked. A failed
  // card-policy read must never fall through to an unintended native IIQ.
  if(current_epoch157(uintptr_t(node),admitted_epoch))
   tether_serial=iq4_tether_admit_owned_157(admitted_id.node,admitted_id.raw,admitted_id.meta,admitted_id.payload,
    admitted_id.number,policy_ready?&admitted_policy:nullptr,&admitted_snapshot.perspective,
    admitted_snapshot.capture_seconds,admitted_snapshot.status_id,admitted_epoch);
 }catch(...){}
 if(__atomic_load_n(&bound,__ATOMIC_ACQUIRE)&&enter())leave();
 if(policy_ready&&__atomic_load_n(&bound,__ATOMIC_ACQUIRE))
  created=stage_admission156(admitted_id,admitted_policy,admitted_snapshot,
                            admitted_epoch,admission_slot);
 if(created&&enter())leave();
 if(ordinary&&current_epoch157(uintptr_t(node),admitted_epoch)){
  de_admitted=true;de_number=admitted_id.number;de_jpeg_expected=created?1u:0u;
 }
 /* No JPEG mode change: the independent observer admits ordinary RAW-only
  * captures too. Publish before enqueue because its consumer may run before
  * the outer void call returns. This is admission, never completion. */
 try{if(de_admitted)iq4_de_capture_submit_native_74(uintptr_t(node),de_number);
     else if(current_epoch157(uintptr_t(node),admitted_epoch))iq4_de_capture_invalidated_native_74(uintptr_t(node));}catch(...){}
 try{if(de_admitted)iq4_de_capture_policy_native_74(uintptr_t(node),de_number,de_jpeg_expected);}catch(...){}
 auto reject=[&](){
  if(created){cancel_admission156(admission_slot,created);if(enter())leave();}
  // A native consumer can recycle this address before enqueue returns.
  try{iq4_tether_cancel_157(uintptr_t(node),tether_serial);}catch(...){}
  if(current_epoch157(uintptr_t(node),admitted_epoch)){
   try{iq4_de_capture_invalidated_native_74(uintptr_t(node));}catch(...){}
  }
 };
 unsigned queued=0;
 try{queued=iq4_new_raw_original_enqueue_55(pool,node);}catch(...){reject();throw;}
 if(queued!=1)reject();
 /* A successful native handoff, not file/JPEG completion. This independent
  * observer must not depend on the card receipt try-lock. The consumer may
  * already have recycled the node: use only identity frozen before enqueue. */
 try{if(ordinary&&queued==1)iq4_standby_raw_queued_96(uintptr_t(cm),admitted_id.number);}catch(...){}
}
static bool final_cards157(const Identity&id,uint64_t epoch,uint32_t&cards,bool&retry){
 uintptr_t ifm=0,cat=0,vt=0,back=0;uint32_t index=UINT32_MAX,count=0;
 // The native query returns zero for an invalid index too. Validate the
 // catalog and range before treating zero card bits as a real observation.
 if(!read(id.pool+0x320,&ifm,8,&retry)||!read(ifm,&vt,8,&retry)||vt!=0xb7f960||
    !read(ifm+0xfa8,&cat,8,&retry)||!read(cat,&vt,8,&retry)||vt!=0xb7ece0||
    !read(cat+0x328,&back,8,&retry)||back!=ifm||!read(cat+0x1b8,&count,4,&retry)||
    !read(id.node+0xd8,&index,4,&retry)||index>=count||index>INT32_MAX||
    !current_epoch157(id.node,epoch))return false;
 const uint32_t flags=iq4_new_raw_original_presence_110(ifm,index);
 Identity again{};uint32_t current=UINT32_MAX;
 if(!inspect(id.pool,id.node,again,&retry)||!same(id,again)||
    !read(id.node+0xd8,&current,4,&retry)||current!=index||!current_epoch157(id.node,epoch))return false;
 cards=flags&Cards;return true;
}

/* Native 496784 publishes card presence, but only its XQD=2 branch at
 * 496820 reaches 498994 (JPEG pending256); SD=4 returns at 49684c.
 * The existing JPEG worker supplies the missing SD-only completion edge.
 * Do not manufacture XQD presence or rerun capture/RAW/Black Ref processing.
 * This bounded pass is independent of settings-idle: these receipts are the
 * very owners which keep settings busy until their JPEG finishes. */
extern "C" void iq4_new_raw_sd_pending_118(uintptr_t ifm){
 // An in-progress policy read alone excludes settings changes, but IIQ
 // and Black Ref do not need a scan of the SD JPEG receipts.
 if(!__atomic_load_n(&bound,__ATOMIC_ACQUIRE)||!receipt_work157())return;
 for(unsigned i=0;i<Count;++i){
  if(!enter())return;
  const auto&e=entries[i];Entry copy{};
  if(e.state==1&&e.sealed&&e.expected==Sd&&!e.sd_scheduled&&
     (e.policy.format==1||e.policy.format==2)&&
     (e.policy.format!=1||(e.files[1].closed&&e.files[1].held>=0&&e.files[1].size)))copy=e;
  leave();if(!copy.serial)continue;
  try{
   uintptr_t owner=0,vt=0,cat=0,back=0;uint32_t index=UINT32_MAX,count=0;Identity live{};char base[18]{};
   if(!read(copy.id.pool+0x320,&owner,8)||owner!=ifm||
      !read(ifm,&vt,8)||vt!=0xb7f960||!read(ifm+0xfa8,&cat,8)||
      !read(cat,&vt,8)||vt!=0xb7ece0||!read(cat+0x328,&back,8)||back!=ifm||
      !read(cat+0x1b8,&count,4)||!read(copy.id.node+0xd8,&index,4)||index>=count||
      !read(copy.id.node+0x25,base,17)||!std::memchr(base,0,17)||!base[0]||
      !inspect(copy.id.pool,copy.id.node,live)||!same(live,copy.id)||
      (iq4_new_raw_original_presence_110(ifm,index)&Cards)!=Sd)continue;
   if(char*dot=std::strrchr(base,'.'))*dot=0;
   // Catalog match completes under its original mutex, outside receipt lock.
   if(!base[0]||ops.catalog(ops.context,copy.id.node,index,base,Sd,0)!=1||
      (iq4_new_raw_original_presence_110(ifm,index)&Cards)!=Sd)continue;
   if(!enter())return;
   auto*current=bySerial(copy.serial);bool notify=false;uint32_t actual=UINT32_MAX;
   try{if(current&&current->state==1&&current->epoch==copy.epoch&&current->sealed&&
      current->expected==Sd&&!current->sd_scheduled&&same(current->id,copy.id)&&
      inspect(copy.id.pool,copy.id.node,live)&&same(live,copy.id)&&
      read(copy.id.node+0xd8,&actual,4)&&actual==index&&same_catalog_name157(copy.id.node,base)&&
      current_epoch157(copy.id.node,copy.epoch)){
    // Native pending setter only locks the catalog and sets bit256. It
    // owns no card or image buffer and invokes no receipt callbacks.
    iq4_new_raw_original_jpeg_pending_118(ifm,index);current->sd_scheduled=1;notify=true;
   }}catch(...){leave();return;}
   leave();
   // Match native 496888 -> 496898: pending is NOT a queue event.
   // Notify IFM+778, whose +8 event is subscribed by the JPEG worker.
   // Outside the receipt mutex: native subscribers may run synchronously.
   if(notify)try{iq4_new_raw_original_jpeg_notify_119(ifm+0x778,index);}
   catch(...){
    // Retain RAW/pending. If publication failed, allow the same identity to
    // retry; never clear another consumer's state or forge completion.
    defer_sd_notify_retry155(i,copy.serial);
    if(enter())leave();
   }
  }catch(...){/* No owner or pending flag is discarded; retry next worker tick. */}
 }
}
extern "C" unsigned iq4_new_raw_route_done_110(void*pool,void*node){
 // Observe before the original call can publish/recycle this node. No card
 // flags, files, JPEG pending bits or IQP snapshots are changed by retirement.
 try{Identity id{},again{};uint32_t cards=0;
  // This is a one-shot notification. Allow a single failed memory sample
  // across the entire observation. Never retry a mismatch or native call.
  const uint64_t epoch=node_epoch157(uintptr_t(node));
  bool retry=true;
  if(__atomic_load_n(&bound,__ATOMIC_ACQUIRE)&&epoch&&
     inspect(uintptr_t(pool),uintptr_t(node),id,&retry)&&
     inspect(uintptr_t(pool),uintptr_t(node),again,&retry)&&same(id,again)&&
     final_cards157(id,epoch,cards,retry)){
   // A required card may complete after the initial refs callback without
   // another refs event (8db968). Merge proven final bits, never subtract
   // destinations that were already required by the capture.
   for(auto&slot:route_done110){
    uint64_t token=__atomic_load_n(&slot.token,__ATOMIC_ACQUIRE);
    const uint64_t serial=token&RouteSerialMask130;
    if(!serial||!same(id,route_identity110(slot))||
       epoch!=__atomic_load_n(&slot.epoch,__ATOMIC_ACQUIRE)||!current_epoch157(id.node,epoch))continue;
    do{
     const uint64_t next=token|RouteDoneFlag110|RouteRefsFlag130|(uint64_t(cards)<<59);
     if(__atomic_compare_exchange_n(&slot.token,&token,next,false,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE))break;
    }while((token&RouteSerialMask130)==serial);
    break;
   }
   if(enter())leave();
  }
 }catch(...){/* Preserve original completion, including native exceptions. */}
 return iq4_new_raw_original_route_done_110(pool,node);
}
extern "C" void iq4_new_raw_node_event_55(void*node){
 invalidate(uintptr_t(node));
 try{iq4_tether_invalidate_97(uintptr_t(node));}catch(...){}
 try{iq4_de_capture_invalidated_native_74(uintptr_t(node));}catch(...){}
 iq4_new_raw_original_node_event_55(node);}
extern "C" void iq4_new_raw_original_refs_55(void*,void*,uint8_t);
extern "C" void iq4_new_raw_refs_55(void*pool,void*node,uint8_t flags){
 if(__atomic_load_n(&bound,__ATOMIC_ACQUIRE)){
  Identity id{};
  if(inspect(uintptr_t(pool),uintptr_t(node),id))for(auto&slot:route_done110){
   uint64_t token=__atomic_load_n(&slot.token,__ATOMIC_ACQUIRE);
   const uint64_t serial=token&RouteSerialMask130;
   if(!serial||!same(id,route_identity110(slot))||
      !current_epoch157(id.node,__atomic_load_n(&slot.epoch,__ATOMIC_ACQUIRE)))continue;
   do{
    const uint64_t next=token|RouteRefsFlag130|(uint64_t(flags&Cards)<<59);
    if(__atomic_compare_exchange_n(&slot.token,&token,next,false,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE))break;
   }while((token&RouteSerialMask130)==serial);
   break;
  }
  if(enter())leave();
 }
 iq4_new_raw_original_refs_55(pool,node,flags);
}
extern "C" bool iq4_new_raw_xqd_store_55(void*storage,void*node,const char*path){Scope&s=scopes[0];uintptr_t fs=0,vt=0;bool selected=read(uintptr_t(storage),&vt,8)&&vt==0xdbc280&&read(uintptr_t(storage)+0x2c0,&fs,8)&&fs==ops.xqd_fs&&beginScope(s,uintptr_t(storage),uintptr_t(node),Xqd,fs);try{bool ok=iq4_new_raw_original_xqd_store_55(storage,node,path);if(selected)finishScope(s,ok);return ok;}catch(...){if(selected)finishScope(s,false);throw;}}
extern "C" bool iq4_new_raw_sd_store_55(void*storage,void*node,void*a,void*b,void*c,void*d,const char*path,uintptr_t original){Scope&s=scopes[1];uintptr_t fs=0,vt=0;bool selected=(original==0x8dcf98
#ifdef IQ4_NEW_RAW_TEST
 || original==uintptr_t(iq4_new_raw_original_sd_store_55)
#endif
 )&&read(uintptr_t(storage),&vt,8)&&vt==0xdbc6b8&&read(uintptr_t(storage)+0x2c0,&fs,8)&&fs==ops.sd_fs&&uintptr_t(a)==fs&&beginScope(s,uintptr_t(storage),uintptr_t(node),Sd,fs);
 using Store=bool(*)(void*,void*,void*,void*,void*,void*,const char*);try{bool ok=reinterpret_cast<Store>(original)(storage,node,a,b,c,d,path);if(selected)finishScope(s,ok);return ok;}catch(...){if(selected)finishScope(s,false);throw;}}
extern "C" int iq4_new_raw_open_55(const char*path,int flags,unsigned mode){Scope*s=scope();bool selected=s&&!(s->bad)&&ownedPath(*s,path);if(s&&!selected)s->bad=1;
 bool create=selected&&(flags&O_CREAT);if(create){if(s->file.held>=0){s->bad=1;*iq4_new_raw_errno_55()=EEXIST;return -1;}flags|=O_EXCL|O_NOFOLLOW;}
 int fd=iq4_new_raw_original_open_55(path,flags,mode);if(selected&&fd>=0&&!checkCaptured(fd,*s))s->bad=1;return fd;}
extern "C" bool iq4_new_raw_sd_close_55(void*writer){Scope*s=scope();bool ok=iq4_new_raw_original_writer_close_55(writer);if(s){s->close_count++;if(ok)s->file.closed=1;else s->bad=1;}return ok;}
extern "C" void iq4_new_raw_xqd_dtor_55(void*file){Scope*s=scope();uint8_t isOpen=0;uintptr_t fs=0;int fd=-1;
 bool selected=s&&s->card==Xqd&&read(uintptr_t(file)+8,&fs,8)&&fs==s->fs&&read(uintptr_t(file)+0x14,&isOpen,1)&&isOpen&&read(uintptr_t(file)+0x10,&fd,4)&&fd>=0;
 if(selected){struct stat st{};selected=regular(fd,st)&&uint64_t(st.st_dev)==s->file.dev&&uint64_t(st.st_ino)==s->file.ino;}
 if(selected){bool ok=iq4_new_raw_original_file_close_55(file);s->close_count++;if(ok)s->file.closed=1;else s->bad=1;}
 iq4_new_raw_original_file_dtor_55(file);}
extern "C" int iq4_new_raw_policy_owner_157(uintptr_t node,uint32_t index,
 Iq4NewRawPolicy55*out,Iq4NewRawOwner157*owner){
 if(!out||!owner)return 0;
 *owner={};
 if(!enter())return -1;
 owner->epoch=node_epoch157(node);
 int result=0;uint32_t actual=UINT32_MAX;
 for(auto&e:entries)if(e.state==1&&e.id.node==node&&current_epoch157(node,e.epoch)){
  // A temporarily unreadable or moving index cannot turn a real ordinary
  // capture into a manual export under the current menu settings.
  if(!read(node+0xd8,&actual,4)||actual!=index){result=-1;break;}
  e.index=index;*out=e.policy;
  *owner={e.serial,e.epoch,e.id.pool,e.id.raw,e.id.meta,e.id.payload,e.id.number,e.id.black,e.expected};
  result=1;break;
 }
 leave();return result;
}
extern "C" int iq4_new_raw_policy_55(uintptr_t node,uint32_t index,Iq4NewRawPolicy55*out){
 Iq4NewRawOwner157 owner{};
 return iq4_new_raw_policy_owner_157(node,index,out,&owner);
}
extern "C" int iq4_new_raw_owner_current_157(uintptr_t node,uint32_t index,const Iq4NewRawOwner157*owner){
 if(!node||!owner||owner->epoch!=node_epoch157(node))return 0;
 if(!owner->serial)return 1; // Manual export, no ordinary capture was observed.
 Identity live{};uint32_t actual=UINT32_MAX;
 if(!inspect(owner->pool,node,live)||!read(node+0xd8,&actual,4))return -1;
 return live.raw==owner->raw&&live.meta==owner->meta&&live.payload==owner->payload&&
  live.number==owner->number&&live.black==owner->black&&actual==index&&
  current_epoch157(node,owner->epoch);
}
extern "C" int iq4_new_raw_abandon_157(const Iq4NewRawOwner157*owner,int mount_timeout){
 if(!owner||!owner->serial)return 0;
 if(!enter())return IQ4_NEW_RAW_BUSY154;
 auto*e=bySerial(owner->serial);int done=0;
 if(!e)done=1;
 else if(e->state==1&&e->epoch==owner->epoch){
  if(mount_timeout&&!e->mount_retried){e->mount_retried=1;done=IQ4_NEW_RAW_MOUNT_RETRY157;}
  else{releaseEntry(*e);done=1;}
 }
 leave();return done;
}
/* Candidate validation reads existing owners only. It does not adopt their
 * file descriptors or move the receipt until the native ready check finishes. */
static bool acquire_candidate114(const Entry&e,uintptr_t node,uint32_t index,
 const Iq4NewRawPolicy55&p,uint32_t raw,uint32_t jpeg,char base[64]){
 uint32_t actual=UINT32_MAX;
 if(e.state!=1||!current_epoch157(e.id.node,e.epoch)||e.id.node!=node||
    !e.sealed||!read(node+0xd8,&actual,4)||actual!=index||
    std::memcmp(&e.policy,&p,offsetof(Iq4NewRawPolicy55,jpeg_mask))||
    e.policy.generation!=p.generation||e.policy.crop!=p.crop||e.policy.lut!=p.lut||e.policy.glow!=p.glow||e.policy.grain!=p.grain||
    !(jpeg&Cards)||(jpeg&~Cards)||(e.required_jpeg&~jpeg)||(raw&Cards)!=e.expected)return false;
 if(e.policy.format==1){
  for(unsigned k=0;k<2;++k)if(e.expected&(k?Sd:Xqd)){
   const auto&f=e.files[k];
   if(f.held<0||!f.closed||!f.size)return false;
   if(f.base[0]){if(base[0]&&std::strcmp(base,f.base))return false;std::strcpy(base,f.base);}
  }
 }else if(!read(node+0x25,base,17)||!std::memchr(base,0,17)||!base[0])return false;
 return base[0]!=0;
}
/* Writers can complete after enter() drains its mailboxes. A final-route
 * indication proves the producer finished, not that this lock holder has
 * consumed its file yet. Only state 2 exposes immutable completion fields. */
static bool undrained157(const Entry&e,uint64_t token){
 if((token&RouteSerialMask130)!=e.serial)return false;
 if((token&RouteRefsFlag130)&&(uint32_t(token>>59)&Cards)!=e.expected)return true;
 if(e.policy.format!=1||!__atomic_load_n(&file_owners130,__ATOMIC_ACQUIRE))return false;
 for(const auto&mail:file_completions130){
  if(__atomic_load_n(&mail.state,__ATOMIC_ACQUIRE)==2&&mail.serial==e.serial&&
     mail.epoch==e.epoch&&same(mail.id,e.id)&&mail.ok&&(mail.file.card&e.expected))return true;
 }
 return false;
}
static bool waiting_for_route157(const Entry&e,const Iq4NewRawPolicy55&p,uint32_t raw,uint32_t jpeg,
                                 const Iq4NewRawOwner157&owner){
 if(!raw||!(raw&Cards)||!(jpeg&Cards)||(jpeg&~Cards)||!current_epoch157(e.id.node,e.epoch)||
    std::memcmp(&e.policy,&p,sizeof p))return false;
 const auto&slot=route_done110[&e-entries];
 const uint64_t token=__atomic_load_n(&slot.token,__ATOMIC_ACQUIRE);
 if((token&RouteSerialMask130)!=e.serial)return false;
 if(undrained157(e,token)||(e.expected!=owner.observed_cards&&(raw&Cards)!=e.expected))return true;
 if(token&RouteDoneFlag110)return false;
 if(!e.sealed||(raw&Cards)!=e.expected)return true;
 if(e.policy.format==1)for(unsigned k=0;k<2;++k)if(e.expected&(k?Sd:Xqd)){
  const auto&file=e.files[k];
  if(file.held<0||!file.closed||!file.size)return true;
 }
 return false;
}
extern "C" int iq4_new_raw_acquire_owner_157(uintptr_t node,uint32_t index,
 const Iq4NewRawPolicy55*p,uint32_t raw,uint32_t jpeg,Iq4NewRawTicket55*out,
 Iq4NewRawSnapshot114*snapshot,const Iq4NewRawOwner157*owner){
 if(out)*out={};if(snapshot)*snapshot={};
 if(!p||!out||!snapshot)return 0;
 if(!enter())return -1;
 // Plain value copy: descriptors remain owned by the state1 entry throughout
 // both phases. In particular, a busy second lock leaves no acquired ticket.
 Entry candidate{};char base[64]{};
 try{for(const auto&e:entries){
   if(e.state!=1||e.id.node!=node||(owner&&owner->serial!=e.serial))continue;
   if(acquire_candidate114(e,node,index,*p,raw,jpeg,base)){candidate=e;break;}
   if(owner&&waiting_for_route157(e,*p,raw,jpeg,*owner)&&iq4_new_raw_owner_current_157(node,index,owner)==1){
    leave();return -1;
   }
   base[0]=0;
  }
 }catch(...){leave();return 0;}
 leave();if(!candidate.serial)return 0;
 char*dot=std::strrchr(base,'.');if(dot)*dot=0;
 int matched=0;
 try{matched=ops.catalog(ops.context,node,index,base,raw&Cards,0);}catch(...){matched=0;}
 if(!enter())return -1;
 int result=0;auto*e=bySerial(candidate.serial);
 try{
  Identity live{};char again[64]{};
  const bool valid=matched==1&&e&&e->state==1&&e->epoch==candidate.epoch&&
   same(e->id,candidate.id)&&!std::memcmp(&e->policy,&candidate.policy,sizeof e->policy)&&
   acquire_candidate114(*e,node,index,*p,raw,jpeg,again)&&
   inspect(e->id.pool,node,live)&&same(live,e->id);
  if(valid){
   char*last=std::strrchr(again,'.');if(last)*last=0;
   if(!std::strcmp(base,again)&&same_catalog_name157(node,base)){
    auto pc=e->perspective;
    if(pc.enabled&&(pc.error==PC91_NONE||pc.error==PC91_RANGE)){
     int32_t degrees=0,canonical=INT32_MIN;
     if(!read(node+0x70,&degrees,4)||!pc90_rotation_101(degrees,&canonical)||
        (pc.rotation!=INT32_MIN&&pc.rotation!=canonical))pc.error=PC91_SOURCE;
     else if(pc.rotation==INT32_MIN)pc.rotation=canonical;
    }
    // Commit the final direction and all copied fields in the same lock
    // section as ownership. No render-stage receipt lookup is necessary.
    if(owner){
     const uint64_t token=__atomic_load_n(&route_done110[e-entries].token,__ATOMIC_ACQUIRE);
     /* The first refs edge names only destinations already dispatched.
      * A required peer can join without another refs call. Keep the
      * original JPEG Only snapshot and RAW handles until both cards are
      * known or the native storage route has closed for this exact shot. */
     if(undrained157(*e,token)||(e->policy.format==1&&e->expected!=Cards&&
        (!(token&RouteDoneFlag110)||(token&RouteSerialMask130)!=e->serial))){
      leave();return -1;
     }
    }
    if(current_epoch157(node,e->epoch)&&
       __atomic_load_n(&admissions156[e-entries].cancelled,__ATOMIC_ACQUIRE)!=e->serial){
     e->perspective=pc;e->index=index;e->policy.raw_mask=e->expected;
     e->required_jpeg|=jpeg;
     e->policy.jpeg_mask=jpeg;
     __atomic_store_n(&route_done110[e-entries].format,0u,__ATOMIC_RELEASE);e->state=2;
     *snapshot={pc,e->capture_seconds,e->status_id};out->serial=e->serial;result=1;
    }
   }
  }
  if(!result&&owner&&e&&e->state==1&&e->expected!=candidate.expected&&
     iq4_new_raw_owner_current_157(node,index,owner)==1)result=-1;
 }catch(...){result=0;}
 // Only retire this exact unacquired owner on a definite rejection. Another
 // caller's state2 ticket or a recycled serial is never adopted or released.
 if(!result&&e&&e->state==1)releaseEntry(*e);
 leave();return result;
}
extern "C" int iq4_new_raw_acquire_snapshot_114(uintptr_t node,uint32_t index,
 const Iq4NewRawPolicy55*p,uint32_t raw,uint32_t jpeg,Iq4NewRawTicket55*out,
 Iq4NewRawSnapshot114*snapshot){
 return iq4_new_raw_acquire_owner_157(node,index,p,raw,jpeg,out,snapshot,nullptr);
}
extern "C" int iq4_new_raw_acquire_55(uintptr_t node,uint32_t index,
 const Iq4NewRawPolicy55*p,uint32_t raw,uint32_t jpeg,Iq4NewRawTicket55*out){
 Iq4NewRawSnapshot114 snapshot{};
 return iq4_new_raw_acquire_snapshot_114(node,index,p,raw,jpeg,out,&snapshot);
}
extern "C" int iq4_new_raw_perspective_91(uint64_t serial,uintptr_t node,uint32_t index,Iq4PcCapture91*out){
 if(!out||!serial||!enter())return 0;int ok=0;Identity live{};uint32_t actual=UINT32_MAX;
 auto*e=bySerial(serial);
 if(e&&e->state==2&&current_epoch157(e->id.node,e->epoch)&&
    e->id.node==node&&e->index==index&&inspect(e->id.pool,node,live)&&same(live,e->id)&&
    read(node+0xd8,&actual,4)&&actual==index){*out=e->perspective;ok=1;}
 leave();return ok;
}
extern "C" int iq4_new_raw_capture_seconds_97(uint64_t serial,uintptr_t node,uint32_t index,uint32_t*out){
 if(!out||!serial||!enter())return 0;int ok=0;Identity live{};uint32_t actual=UINT32_MAX;
 auto*e=bySerial(serial);
 if(e&&e->state==2&&e->capture_seconds&&current_epoch157(e->id.node,e->epoch)&&
    e->id.node==node&&e->index==index&&inspect(e->id.pool,node,live)&&same(live,e->id)&&
    read(node+0xd8,&actual,4)&&actual==index){*out=e->capture_seconds;ok=1;}
 leave();return ok;
}
extern "C" void iq4_new_raw_backup_enqueue_55(void*ifm,uint32_t index){uint64_t serial=0;uintptr_t node=0;
 if(__atomic_load_n(&bound,__ATOMIC_ACQUIRE)&&enter()){for(auto&e:entries)if(e.state==1&&current_epoch157(e.id.node,e.epoch)&&e.policy.format==1&&e.policy.sd_mode==4&&e.index==index&&e.sealed&&e.expected==Xqd&&e.files[0].held>=0&&e.files[0].closed&&e.files[0].size){serial=e.serial;node=e.id.node;break;}leave();}
 int quiet=0;if(serial)try{quiet=ops.backup_quiet(ops.context,uintptr_t(ifm),node,index);}catch(...){quiet=0;}
 if(quiet==1&&enter()){
  auto*e=bySerial(serial);Identity live{};uint32_t actual=UINT32_MAX;bool confirmed=false;
  // The native quiet check runs outside the receipt lock. Preserve stock
  // backup on any change in the card route, classification or image.
  try{
   confirmed=e&&e->state==1&&e->sealed&&e->expected==Xqd&&e->id.node==node&&e->index==index&&
    e->files[0].held>=0&&e->files[0].closed&&e->files[0].size&&
    inspect(e->id.pool,node,live)&&same(live,e->id)&&read(node+0xd8,&actual,4)&&actual==index&&
    current_epoch157(node,e->epoch);
  }catch(...){confirmed=false;}
  if(confirmed)e->backup_suppressed=1;
  leave();if(confirmed)return;
 }
 iq4_new_raw_original_backup_enqueue_55(ifm,index);
}
extern "C" int iq4_new_raw_backup_suppressed_55(uintptr_t node,uint32_t index){if(!enter())return 0;int ok=0;for(const auto&e:entries)if(e.state&&current_epoch157(e.id.node,e.epoch)&&e.id.node==node&&e.index==index&&e.policy.format==1&&e.policy.sd_mode==4&&e.expected==Xqd&&e.backup_suppressed){ok=1;break;}leave();return ok;}
extern "C" int iq4_new_raw_publication_55(Iq4NewRawTicket55 t,uint32_t mask){if(!enter())return IQ4_NEW_RAW_BUSY154;int r=0;auto*e=bySerial(t.serial);if(e&&e->state==2&&!(mask&~e->policy.jpeg_mask)){e->published|=mask;r=1;}leave();return r;}
extern "C" int iq4_new_raw_retry_55(Iq4NewRawTicket55 t){
 if(!t.serial)return 0;if(!enter())return IQ4_NEW_RAW_BUSY154;
 Entry copy{};Identity current{};uint32_t index=UINT32_MAX;
 auto*e=bySerial(t.serial);
 const bool ready=e&&e->state==2&&!e->published&&!e->retire_started&&e->sealed&&
  current_epoch157(e->id.node,e->epoch)&&
  inspect(e->id.pool,e->id.node,current)&&same(current,e->id)&&
  read(e->id.node+0xd8,&index,4)&&index==e->index;
 if(ready)copy=*e;leave();if(!ready)return 0;
 char base[64]{};
 if(copy.policy.format==1){for(const auto&f:copy.files)if(f.base[0]){std::strcpy(base,f.base);break;}}
 else if(!read(copy.id.node+0x25,base,17)||!std::memchr(base,0,17))return 0;
 char*dot=std::strrchr(base,'.');if(dot)*dot=0;
 int matched=0;try{if(base[0])matched=ops.catalog(ops.context,copy.id.node,copy.index,base,copy.expected,0);}catch(...){return 0;}
 if(matched!=1)return 0;if(!enter())return IQ4_NEW_RAW_BUSY154;
 e=bySerial(t.serial);current={};index=UINT32_MAX;
 const bool unchanged=e&&e->state==2&&!e->published&&!e->retire_started&&e->sealed&&
  e->epoch==copy.epoch&&current_epoch157(e->id.node,e->epoch)&&
  e->expected==copy.expected&&same(e->id,copy.id)&&
  !std::memcmp(&e->policy,&copy.policy,sizeof copy.policy)&&
  inspect(e->id.pool,e->id.node,current)&&same(current,e->id)&&
  read(e->id.node+0xd8,&index,4)&&index==e->index&&e->index==copy.index;
 if(unchanged){e->policy.jpeg_mask=e->policy.raw_mask=0;e->state=1;
  __atomic_store_n(&route_done110[e-entries].format,e->policy.format,__ATOMIC_RELEASE);}
 leave();return unchanged?1:0;
}
extern "C" int iq4_new_raw_end_55(Iq4NewRawTicket55 t,int jobOk){if(!enter())return IQ4_NEW_RAW_BUSY154;Entry copy{};auto*e=bySerial(t.serial);if(!e||(e->state!=2&&e->state!=3&&e->state!=5)){leave();return 0;}if(__atomic_load_n(&e->retire_ready,__ATOMIC_ACQUIRE)){int r=e->retire_result;releaseEntry(*e);leave();return r;}if(e->retire_started){leave();return 0;}copy=*e;e->state=3;e->retire_started=1;leave();int result=2;
 char base[64]{};for(const auto&f:copy.files)if(f.base[0]){std::strcpy(base,f.base);break;}char*dot=std::strrchr(base,'.');if(dot)*dot=0;
 const unsigned slot=unsigned(e-entries);
 try{
  // Archive suppression belongs to this serial and was copied under the
  // receipt lock. A second lookup by node/index could return a newer photo
  // or confuse contention with lack of confirmation.
  if(copy.policy.format==1&&copy.state==2&&jobOk==1&&copy.published==copy.policy.jpeg_mask&&
     (copy.policy.sd_mode!=4||(copy.backup_suppressed&&copy.expected==Xqd))&&
     retirement_current157(copy,slot,base)&&
     ops.catalog(ops.context,copy.id.node,copy.index,base,copy.policy.raw_mask,IQ4_NEW_RAW_CATALOG_PREPARE157)==1){
   result=IQ4_NEW_RAW_OK55;
   uint32_t remaining=copy.policy.raw_mask;
   for(auto&f:copy.files)if(remaining&f.card){
    if(!retirement_current157(copy,slot,base)||
       ops.catalog(ops.context,copy.id.node,copy.index,base,remaining,IQ4_NEW_RAW_CATALOG_RECHECK157)!=1){
     result=IQ4_NEW_RAW_KEPT55;break;
    }
    const int r=cleanupFile(f,copy,slot,base);
    if(r!=IQ4_NEW_RAW_OK55){result=r;break;}
    if(ops.removed(ops.context,copy.id.node,copy.index,f.card)!=1){result=IQ4_NEW_RAW_UNKNOWN55;break;}
    remaining&=~f.card;
   }
  }
 }
 catch(...){result=-1;}
 // State3/5 retains this entry until this one synchronous I/O section ends.
 // A repeated end can only retire descriptors; it never repeats removal.
 e->retire_result=result;__atomic_store_n(&e->retire_ready,1,__ATOMIC_RELEASE);
 if(!enter())return IQ4_NEW_RAW_BUSY154; // Exact result is latched; retry only descriptor retirement.
 e=bySerial(t.serial);if(!e||(e->state!=3&&e->state!=5)){leave();return -1;}
 releaseEntry(*e);leave();return result;
}
