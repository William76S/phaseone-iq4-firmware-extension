#include "../cube_lut_133/test_support.h"
#define IQ4_NEW_RAW_TEST
#include "receipt.cpp"
#include <cassert>
#include <cstdarg>
#include <cstdlib>
#include <vector>
#include <string>
#include <atomic>
#include <thread>
#include <pthread.h>
extern "C" void iq4_new_raw_enqueue_thunk_55(){}
static std::vector<unsigned char> cm(0x8200),pool(0x400),node(0x200),meta(0x60),payload(0x2500),production(0x1500),raw(0x60),ifm110(0x1000),catalog110(0x800),xqd(0x600),sd(0x600),fsx(0x220),fss(0x220);
static unsigned pc_config=0;
static unsigned pc_config_reads=0,status_admissions=0;
static uint64_t next_status_id=0,tetherStatus=0;
static uint32_t tetherSeconds=0;
static bool flipAfterTether=false;
static bool catalogUpdatesRotation=false,catalogRecyclesPhoto=false,denyNodeRotation=false;
static bool catalogHoldsReceiptLock=false,catalogThrowsAfterLock=false;
static int32_t catalogRotation=0;
static Iq4PcCapture91 tetherPerspective{};
extern "C" unsigned iq4_pc_config_91(){++pc_config_reads;return pc_config;}
extern "C" uint64_t iq4_pc_photo_admit_114(){++status_admissions;return ++next_status_id;}
static unsigned enqueues=0,events=0,removes=0,groups=0,backupEnqueues=0;static int backupBusy=0,policyThrows=0,lockAfterCatalog=0;static uint32_t nativeflags=6,failAfterClose=0,closeFailure=0,leaseBusy=0,identityMismatch=0,raceRename=0,denyRename=0;
static unsigned de_submits=0,de_invalidations=0,de_at_enqueue=0;static uint32_t de_number=0;static bool queueThrows=false;
static unsigned queueResult=1,standbyReceipts=0;static uint32_t standbyNumber=0;
static bool queueReturned=false,queueRecycles=false,standbyThrows=false;
static bool expectReceiptLockBusy=false;
static void (*enqueueHook156)()=nullptr;
static bool invalidateDuringPolicy156=false;
static unsigned changeDuringCatalog157,changeDuringIsolation157;
static bool invalidateOtherDuringPolicy157;
static unsigned sdScheduled118=0,sdNotified119=0,sdWakeEvents119=0;
static bool notifyThrows119=false,notifyLocksOnThrow155=false;
extern "C" void iq4_new_raw_original_jpeg_pending_118(uintptr_t p,uint32_t index){
 assert(p==uintptr_t(ifm110.data())&&index==3&&(nativeflags&6)==4);++sdScheduled118;
}
extern "C" void iq4_new_raw_original_jpeg_notify_119(uintptr_t p,uint32_t index){
 assert(p==uintptr_t(ifm110.data())+0x778&&index==3);
 assert(enter());leave(); // Notification must permit reentrant observers.
 assert(sdScheduled118>sdNotified119); // Mark before wake, as in stock.
 if(notifyThrows119){if(notifyLocksOnThrow155)assert(enter());throw 119;}
 ++sdNotified119;++sdWakeEvents119;
}
static unsigned routeReturns110=1,routeCalls110=0,queryCalls110=0;static bool routeThrows110=false;
static unsigned de_policies=0,de_expected=0,policyCalls=0,policyAtEnqueue=0,tether_admits=0,tether_blocked=0;
static Iq4NewRawPolicy55 tetherPolicy{};static unsigned tetherInvalidations=0;
static int policyReturn=1;static bool policyCallbackThrows=false;
extern "C" void iq4_tether_admit_114(uintptr_t n,uintptr_t r,uintptr_t m,
 uintptr_t data,uint32_t number,const Iq4NewRawPolicy55*p,const Iq4PcCapture91*pc,
 uint32_t seconds,uint64_t status_id){
 assert(n==uintptr_t(node.data())&&r==uintptr_t(raw.data())&&m==uintptr_t(meta.data())&&data==uintptr_t(payload.data()));
 uint32_t actual=0;std::memcpy(&actual,payload.data()+0xb8,4);assert(number==actual);
 assert(pc);tetherPerspective=*pc;if(p)assert(p->format<=2&&(p->size==0||p->size==2));else ++tether_blocked;
 if(seconds){std::memcpy(&actual,payload.data()+0xd8,4);assert(seconds==actual);}
 if(p)tetherPolicy=*p;
 tetherSeconds=seconds;tetherStatus=status_id;
 assert(bool(status_id)==bool(p&&(p->format==1||p->format==2)));
 if(flipAfterTether){
  // Model UI changes after the IQP copy but before card receipt creation.
  pc_config=23u<<1;float later=-31.f;uint32_t later_seconds=951831296;
  std::memcpy(cm.data()+0x2294,&later,4);
  std::memcpy(cm.data()+0x2350,&later_seconds,4);
 }
 ++tether_admits;
}
extern "C" void iq4_tether_invalidate_97(uintptr_t n){assert(n==uintptr_t(node.data()));++tetherInvalidations;}
extern "C" uint64_t iq4_tether_admit_owned_157(uintptr_t n,uintptr_t r,uintptr_t m,
 uintptr_t data,uint32_t number,const Iq4NewRawPolicy55*p,const Iq4PcCapture91*pc,
 uint32_t seconds,uint64_t status_id,uint64_t generation){
 assert(current_epoch157(n,generation));iq4_tether_admit_114(n,r,m,data,number,p,pc,seconds,status_id);
 return tether_admits;
}
extern "C" void iq4_tether_cancel_157(uintptr_t n,uint64_t serial){
 if(serial&&serial==tether_admits)iq4_tether_invalidate_97(n);
}
extern "C" void iq4_de_capture_submit_native_74(uintptr_t n,uint32_t number){assert(n==uintptr_t(node.data()));de_submits++;de_number=number;}
extern "C" void iq4_de_capture_invalidated_native_74(uintptr_t n){assert(n==uintptr_t(node.data()));de_invalidations++;}
extern "C" void iq4_de_capture_policy_native_74(uintptr_t n,uint32_t number,unsigned expected){
 assert(n==uintptr_t(node.data())&&number==de_number&&de_submits==1&&expected<=1);
 if(expectReceiptLockBusy)assert(!enter());else{assert(enter());leave();}
 ++de_policies;de_expected=expected;if(policyCallbackThrows)throw 75;
}
extern "C" void iq4_standby_raw_queued_96(uintptr_t owner,uint32_t number){
 assert(owner==uintptr_t(cm.data())&&queueReturned&&queueResult==1);
 // This callback owns no receipt lock; another worker may still hold it.
 if(expectReceiptLockBusy)assert(!enter());else{assert(enter());leave();}
 ++standbyReceipts;standbyNumber=number;if(standbyThrows)throw 96;
}
static Iq4NewRawPolicy55 requested{1,0,0,0,0,1,0,0,0,0};static std::string rootDir,currentPath;static int nativeFd=-1;static void*currentFs=nullptr;static unsigned char fakeFile[24];static int catalog(void*,uintptr_t p,uint32_t i,const char*b,uint32_t flags,int after){
 if(after&&lockAfterCatalog){lockAfterCatalog=0;assert(enter());}
 const int matched=!(flags&~Cards)&&!identityMismatch&&p==uintptr_t(node.data())&&i==3&&!std::strcmp(b,"CAPTURE")&&(nativeflags&flags)==flags&&(!after||!leaseBusy);
 if(matched&&changeDuringCatalog157){
  if(changeDuringCatalog157==1){uint32_t later=2;std::memcpy(node.data()+0xd8,&later,4);}
  if(changeDuringCatalog157==2)std::memcpy(node.data()+0x25,"CHANGED",8);
  if(changeDuringCatalog157==3)nativeflags=Xqd;
  changeDuringCatalog157=0;
 }
 // The native catalog consumer installs the node before it writes its angle.
 // Its locked match completes after that write. Admission must not have
 // frozen this recycled node's earlier orientation before this callback.
 if(matched&&!after&&catalogUpdatesRotation){std::memcpy(node.data()+0x70,&catalogRotation,4);catalogUpdatesRotation=false;}
 if(matched&&!after&&catalogRecyclesPhoto){const uint32_t later=9;std::memcpy(payload.data()+0xb8,&later,4);catalogRecyclesPhoto=false;}
 // Deterministic handoff to another receipt owner after the catalog match.
 // The acquisition caller must retain its ticket while this lock is busy.
 if(!after&&catalogHoldsReceiptLock){catalogHoldsReceiptLock=false;assert(enter());
  if(catalogThrowsAfterLock)throw 104;
 }
 return matched;
}
static int removed(void*,uintptr_t p,uint32_t i,uint32_t mask){assert(p==uintptr_t(node.data())&&i==3);nativeflags&=~mask;removes++;return 1;}
static int policy(void*,Iq4NewRawPolicy55*p){
 ++policyCalls;if(policyThrows)throw 1;*p=requested;
 if(invalidateDuringPolicy156)iq4_new_raw_node_event_55(node.data());
 if(invalidateOtherDuringPolicy157)invalidate(uintptr_t(node.data())+8);
 return policyReturn;
}
static int backupQuiet(void*,uintptr_t ifm,uintptr_t p,uint32_t i){return ifm==0xabc000&&p==uintptr_t(node.data())&&i==3&&nativeflags==2&&!backupBusy;}
static int memory(void*,uintptr_t p,void*out,size_t n){if(denyNodeRotation&&p==uintptr_t(node.data())+0x70)return 0;for(const auto&q:Iq4JpegCapturePins97)if(p>=q.va&&p+n<=q.va+q.bytes){std::memcpy(out,q.data+(p-q.va),n);return 1;}for(const auto&q:Pc91CapturePins)if(p>=q.va&&p+n<=q.va+q.bytes){std::memcpy(out,q.data+(p-q.va),n);return 1;}for(const auto&q:Pc104ReadyPins)if(p>=q.va&&p+n<=q.va+q.bytes){std::memcpy(out,q.data+(p-q.va),n);return 1;}for(const auto&q:CardlessCompletionPins110)if(p>=q.va&&p+n<=q.va+q.bytes){std::memcpy(out,q.data+(p-q.va),n);return 1;}for(const auto&q:SdWakePins119)if(p>=q.va&&p+n<=q.va+q.bytes){std::memcpy(out,q.data+(p-q.va),n);return 1;}for(const auto&q:NewRawPins55)if(p>=q.va&&p+n<=q.va+q.bytes){std::memcpy(out,q.data+(p-q.va),n);return 1;}for(auto*v:{&cm,&pool,&node,&meta,&payload,&production,&raw,&ifm110,&catalog110,&xqd,&sd,&fsx,&fss})if(p>=uintptr_t(v->data())&&p+n<=uintptr_t(v->data())+v->size()){std::memcpy(out,(void*)p,n);return 1;}if(p>=uintptr_t(fakeFile)&&p+n<=uintptr_t(fakeFile)+sizeof fakeFile){std::memcpy(out,(void*)p,n);return 1;}return 0;}
template<class T>static void put(std::vector<unsigned char>&v,size_t off,T n){std::memcpy(v.data()+off,&n,sizeof n);}
extern "C" long iq4_new_raw_syscall_55(long n,...){va_list ap;va_start(ap,n);long a[6]{};if(n==SYS_gettid){va_end(ap);return long(pthread_self());}for(auto&i:a)i=va_arg(ap,long);va_end(ap);
 if(n==SYS_newfstatat&&changeDuringIsolation157&&
    !std::strncmp((const char*)a[1],".IQ4-JPEG-",10)){
  if(changeDuringIsolation157==1)iq4_new_raw_node_event_55(node.data());
  else{uint32_t later=77;std::memcpy(payload.data()+0xb8,&later,4);}
  changeDuringIsolation157=0;
 }
 switch(n){case SYS_close:return close(int(a[0]));case SYS_fcntl:return fcntl(int(a[0]),int(a[1]),a[2]);case SYS_fstat:return fstat(int(a[0]),(struct stat*)a[1]);case SYS_openat:return openat(int(a[0]),(const char*)a[1],int(a[2]),int(a[3]));case SYS_newfstatat:return fstatat(int(a[0]),(const char*)a[1],(struct stat*)a[2],int(a[3]));case SYS_unlinkat:return unlinkat(int(a[0]),(const char*)a[1],int(a[2]));case SYS_fsync:return fsync(int(a[0]));case SYS_renameat2:{if(denyRename){errno=ENOSYS;return -1;}if(raceRename){raceRename=0;unlinkat(int(a[0]),(const char*)a[1],0);int f=openat(int(a[0]),(const char*)a[1],O_WRONLY|O_CREAT|O_EXCL,0600);assert(f>=0&&write(f,"foreign",7)==7&&!close(f));}
#ifdef __APPLE__
 return renameatx_np(int(a[0]),(const char*)a[1],int(a[2]),(const char*)a[3],RENAME_EXCL);
#else
 return syscall(SYS_renameat2,a[0],a[1],a[2],a[3],a[4]);
#endif
 }default:assert(false);return -1;}}
extern "C" int*iq4_new_raw_errno_55(){return &errno;}
extern "C" int iq4_new_raw_original_open_55(const char*p,int flags,unsigned mode){return open(p,flags,mode);}
extern "C" unsigned iq4_new_raw_original_enqueue_55(void*,void*){
 enqueues++;de_at_enqueue=de_submits;policyAtEnqueue=de_policies;
 if(enqueueHook156)enqueueHook156();if(queueThrows)throw 74;
 if(queueRecycles){put(cm,0x2330,uint32_t(88));put(payload,0xb8,uint32_t(88));put(node,0x90,uintptr_t(0));}
 queueReturned=true;return queueResult;
}
extern "C" void iq4_new_raw_original_node_event_55(void*){events++;}
extern "C" void iq4_new_raw_original_refs_55(void*,void*,uint8_t){}
extern "C" unsigned iq4_new_raw_original_route_done_110(void*p,void*n){
 assert(p==pool.data()&&n==node.data());++routeCalls110;if(routeThrows110)throw 110;return routeReturns110;
}
extern "C" uint32_t iq4_new_raw_original_presence_110(uintptr_t p,uint32_t index){
 assert(p==uintptr_t(ifm110.data())&&index==3);++queryCalls110;return nativeflags;
}
extern "C" void iq4_new_raw_original_backup_enqueue_55(void*,uint32_t){backupEnqueues++;}
extern "C" bool iq4_new_raw_original_writer_close_55(void*){bool r=close(nativeFd)==0;nativeFd=-1;return r&&!closeFailure;}
extern "C" bool iq4_new_raw_original_file_close_55(void*f){int fd;std::memcpy(&fd,(unsigned char*)f+16,4);((unsigned char*)f)[20]=0;return close(fd)==0&&!closeFailure;}
extern "C" void iq4_new_raw_original_file_dtor_55(void*f){if(((unsigned char*)f)[20])iq4_new_raw_original_file_close_55(f);}
static bool create(const char*path,bool isXqd){nativeFd=iq4_new_raw_open_55(path,O_WRONLY|O_CREAT|O_TRUNC|O_CLOEXEC,0600);if(nativeFd<0)return false;char data[1024]{};data[0]='I';data[1]='I';data[2]='Q';assert(write(nativeFd,data,sizeof data)==sizeof data);
 if(isXqd){assert(!close(nativeFd));nativeFd=iq4_new_raw_open_55(path,O_RDWR|O_CLOEXEC,0);if(nativeFd<0)return false;assert(pwrite(nativeFd,"IIQfull",7,0)==7);std::memset(fakeFile,0,sizeof fakeFile);std::memcpy(fakeFile+8,&currentFs,8);std::memcpy(fakeFile+16,&nativeFd,4);fakeFile[20]=1;iq4_new_raw_xqd_dtor_55(fakeFile);nativeFd=-1;}else iq4_new_raw_sd_close_55(nullptr);return !failAfterClose;}
extern "C" bool iq4_new_raw_original_xqd_store_55(void*,void*,const char*p){currentFs=fsx.data();return create(p,true);}
extern "C" bool iq4_new_raw_original_sd_store_55(void*,void*,void*,void*,void*,void*,const char*p){currentFs=fss.data();return create(p,false);}
static void init(){assert(!iq4_new_raw_active_55());enqueueHook156=nullptr;pc_config=0;pc_config_reads=status_admissions=0;tetherStatus=0;tetherSeconds=0;flipAfterTether=false;catalogUpdatesRotation=catalogRecyclesPhoto=denyNodeRotation=false;catalogHoldsReceiptLock=catalogThrowsAfterLock=false;catalogRotation=0;de_submits=de_invalidations=de_at_enqueue=0;de_policies=de_expected=policyCalls=policyAtEnqueue=0;policyReturn=1;policyCallbackThrows=false;queueThrows=false;queueResult=1;standbyReceipts=standbyNumber=0;queueReturned=queueRecycles=standbyThrows=false;for(auto*v:{&cm,&pool,&node,&meta,&payload,&production,&raw,&ifm110,&catalog110,&xqd,&sd,&fsx,&fss})std::fill(v->begin(),v->end(),0);requested={1,0,0,0,0,1,0,0,0,0};nativeflags=6;failAfterClose=closeFailure=leaseBusy=identityMismatch=raceRename=denyRename=backupBusy=policyThrows=lockAfterCatalog=0;
 put(pool,0,uint64_t(0xdb4980));put(pool,0x320,uintptr_t(ifm110.data()));
 put(ifm110,0,uintptr_t(0xb7f960));put(ifm110,0xfa8,uintptr_t(catalog110.data()));
 put(catalog110,0,uintptr_t(0xb7ece0));put(catalog110,0x328,uintptr_t(ifm110.data()));put(catalog110,0x1b8,uint32_t(4));put(cm,0x2090,uintptr_t(pool.data()));put(cm,0x2098,uintptr_t(node.data()));put(cm,0x80f8,uintptr_t(production.data()));put(cm,0x2330,uint32_t(0));put(node,0x88,uintptr_t(raw.data()));put(node,0x90,uintptr_t(meta.data()));put(node,0xd8,uint32_t(3));put(meta,0x40,uintptr_t(payload.data()));put(payload,0xb8,uint32_t(0));put(xqd,0,uint64_t(0xdbc280));put(xqd,0x2c0,uintptr_t(fsx.data()));put(sd,0,uint64_t(0xdbc6b8));put(sd,0x2c0,uintptr_t(fss.data()));put(fsx,0,uint64_t(0xd91450));put(fss,0,uint64_t(0xd91450));Iq4NewRawOps55 a{nullptr,memory,policy,catalog,removed,uintptr_t(fsx.data()),uintptr_t(fss.data()),backupQuiet};assert(iq4_new_raw_bind_55(&a));char t[]="/tmp/IQ4-owned55-XXXXXX";assert(mkdtemp(t));rootDir=t;assert(!mkdir((rootDir+"/xqd").c_str(),0700)&&!mkdir((rootDir+"/sd").c_str(),0700));}
static void capture(uint32_t mask){nativeflags=mask;std::memcpy(node.data()+0x25,"CAPTURE",8);iq4_new_raw_enqueue_55(pool.data(),node.data(),cm.data());iq4_new_raw_refs_55(pool.data(),node.data(),uint8_t(mask));}
static bool store(uint32_t card){currentPath=rootDir+(card==2?"/xqd/":"/sd/")+"CAPTURE.IIQ";if(card==2)return iq4_new_raw_xqd_store_55(xqd.data(),node.data(),currentPath.c_str());return iq4_new_raw_sd_store_55(sd.data(),node.data(),fss.data(),nullptr,nullptr,nullptr,currentPath.c_str(),uintptr_t(iq4_new_raw_original_sd_store_55));}
static Iq4NewRawTicket55 acquire(uint32_t mask,uint32_t jpg=2){Iq4NewRawTicket55 t{};assert(iq4_new_raw_acquire_55(uintptr_t(node.data()),3,&requested,mask,jpg,&t)==1&&t.serial);return t;}
static void cleanup(){if(iq4_new_raw_active_55())iq4_new_raw_node_event_55(node.data());for(auto&e:entries)if(e.state)releaseEntry(e);for(auto c:{"xqd","sd"}){std::string p=rootDir+"/"+c;unlink((p+"/CAPTURE.IIQ").c_str());for(uint64_t n=1;n<=nextSerial;n++){char name[80];std::snprintf(name,sizeof name,".IQ4-JPEG-%016llx-%u.IIQ",(unsigned long long)n,c[0]=='x'?2:4);unlink((p+"/"+name).c_str());}assert(!rmdir(p.c_str()));}assert(!rmdir(rootDir.c_str()));groups++;}
static void perspective_tests(){
 for(unsigned format:{1u,2u})for(int32_t rotation:{0,90,180,270,-90})for(int32_t old:{0,90,0x5a5a5a5a}){
  init();requested.format=format;pc_config=(105u<<1)|1;
  put(cm,0x2294,12.5f);put(payload,0x1c,12.5f);put(payload,0x20,-25.0f);
  // RAW admission precedes the catalog consumer's node angle write. A node
  // reused from either orientation, or uninitialized garbage, is not the new
  // photograph's orientation. Model the native locked consumer publication.
  put(node,0x70,old);catalogRotation=rotation;catalogUpdatesRotation=true;
  capture(2);assert(tetherPerspective.enabled&&tetherPerspective.pitch==12.5f&&
         tetherPerspective.rotation==INT32_MIN&&!tetherPerspective.error);
  assert(store(2));auto t=acquire(2);Iq4PcCapture91 shot{};
  const int32_t canonical=rotation==-90?270:rotation;
  int32_t native_rotation=0;std::memcpy(&native_rotation,node.data()+0x70,4);
  assert(!catalogUpdatesRotation&&native_rotation==rotation);
  // UI/live pitch and focal may change while this exact capture waits in
  // Replay. Neither retry nor reacquisition uses those later camera values.
  pc_config=(23u<<1);put(cm,0x2294,-31.0f);
  for(unsigned attempt=0;attempt<3;++attempt){
   assert(iq4_new_raw_perspective_91(t.serial,uintptr_t(node.data()),3,&shot));
   assert(shot.enabled&&shot.focal==105&&shot.pitch==12.5f&&shot.rotation==canonical&&!shot.error);
   assert(!iq4_new_raw_perspective_91(t.serial,uintptr_t(node.data()),4,&shot));
   assert(!iq4_new_raw_perspective_91(t.serial+1,uintptr_t(node.data()),3,&shot));
   assert(iq4_new_raw_retry_55(t));t=acquire(2);
  }
  // A later native orientation mismatch cannot silently re-freeze this photo
  // with new axes. This is a failed JPEG source, with the original RAW kept.
  put(node,0x70,int32_t(canonical==90?270:90));
  assert(iq4_new_raw_retry_55(t));t=acquire(2);
  assert(iq4_new_raw_perspective_91(t.serial,uintptr_t(node.data()),3,&shot));
  assert(shot.rotation==canonical&&shot.error==PC91_SOURCE);
  // Changed capture identity can never acquire an earlier photo's angle.
  put(payload,0xb8,uint32_t(9));assert(!iq4_new_raw_perspective_91(t.serial,uintptr_t(node.data()),3,&shot));
  assert(iq4_new_raw_end_55(t,0)==IQ4_NEW_RAW_KEPT55&&!access(currentPath.c_str(),F_OK)&&!iq4_new_raw_active_55());cleanup();
 }
 for(unsigned invalid=0;invalid<5;++invalid){
  init();pc_config=(105u<<1)|1;put(cm,0x2294,12.f);put(payload,0x1c,12.f);
  if(invalid==0)put(payload,0x1c,11.f);
  if(invalid==1){put(payload,0x1c,45.f);put(cm,0x2294,45.f);}
  if(invalid==2)pc_config=1;
  if(invalid==3)pc_config=0;
  if(invalid==4)put(node,0x70,int32_t(45));
  capture(2);assert(store(2));auto t=acquire(2);Iq4PcCapture91 shot{};
  assert(iq4_new_raw_perspective_91(t.serial,uintptr_t(node.data()),3,&shot));
  assert(shot.error==(invalid==0?PC91_METADATA:invalid==1?PC91_RANGE:invalid==2?PC91_LENS:invalid==4?PC91_SOURCE:PC91_NONE));
  assert(iq4_new_raw_end_55(t,0)==IQ4_NEW_RAW_KEPT55&&!access(currentPath.c_str(),F_OK)&&!iq4_new_raw_active_55());cleanup();
 }
 // Unavailable late angle, catalog rejection and recycled metadata fail
 // closed. Their ticket/descriptor ownership retires without RAW deletion.
 for(unsigned failure=0;failure<3;++failure){
  init();pc_config=(105u<<1)|1;put(cm,0x2294,12.f);put(payload,0x1c,12.f);
  const unsigned removed_before=removes;
  put(node,0x70,int32_t(0x5a5a5a5a));capture(2);assert(store(2));
  assert(tetherPerspective.rotation==INT32_MIN&&!tetherPerspective.error);
  if(failure==0)denyNodeRotation=true;
  if(failure==1)identityMismatch=1;
  if(failure==2)catalogRecyclesPhoto=true;
  Iq4NewRawTicket55 t{};
  const int acquired=iq4_new_raw_acquire_55(uintptr_t(node.data()),3,&requested,2,2,&t);
  if(failure==0){
   assert(acquired==1&&t.serial);Iq4PcCapture91 shot{};
   assert(iq4_new_raw_perspective_91(t.serial,uintptr_t(node.data()),3,&shot)&&shot.error==PC91_SOURCE);
   assert(iq4_new_raw_end_55(t,0)==IQ4_NEW_RAW_KEPT55);
  }else assert(!acquired&&!t.serial);
  assert(!iq4_new_raw_active_55()&&!access(currentPath.c_str(),F_OK)&&removes==removed_before);
  cleanup();
 }
 // A catalog success, refusal or exception can return while an independent
 // receipt owner holds the mutex. Keep state1, return BUSY with empty outputs,
 // and let a later call repeat the complete ready check before any ownership.
 for(unsigned result=0;result<3;++result){
  init();pc_config=(105u<<1)|1;put(cm,0x2294,12.f);put(payload,0x1c,12.f);
  put(node,0x70,int32_t(0x5a5a5a5a));capture(2);assert(store(2));
  const unsigned removed_before=removes;const uint64_t epoch_before=node_epoch157(uintptr_t(node.data()));
  catalogRotation=90;catalogUpdatesRotation=true;catalogHoldsReceiptLock=true;
  if(result==1)identityMismatch=1;
  if(result==2)catalogThrowsAfterLock=true;
  Iq4NewRawTicket55 t{777};Iq4NewRawSnapshot114 snapshot{};snapshot.status_id=777;
  assert(iq4_new_raw_acquire_snapshot_114(uintptr_t(node.data()),3,&requested,2,2,&t,&snapshot)==-1);
  assert(!t.serial&&!snapshot.status_id&&!enter()&&node_epoch157(uintptr_t(node.data()))==epoch_before&&
         iq4_new_raw_active_55()==1&&!access(currentPath.c_str(),F_OK));
  leave(); // Only the modeled competing mutex owner releases its lock.
  assert(entries[0].state==1);
  int acquired=iq4_new_raw_acquire_snapshot_114(uintptr_t(node.data()),3,&requested,2,2,&t,&snapshot);
  if(result==1)assert(acquired==0&&!t.serial&&!snapshot.status_id);
  else{
   assert(acquired==1&&t.serial&&snapshot.status_id==tetherStatus&&
          snapshot.perspective.rotation==90&&snapshot.perspective.pitch==12.f);
   assert(iq4_new_raw_end_55(t,0)==IQ4_NEW_RAW_KEPT55);
  }
  assert(!iq4_new_raw_active_55()&&!access(currentPath.c_str(),F_OK)&&removes==removed_before);
  cleanup();
 }
 init();pc_config=(105u<<1)|1;put(cm,0x2708,uint8_t(1));capture(2);
 assert(!iq4_new_raw_active_55());cleanup();
 puts("PASS perspective receipt: late native catalog orientation, recycled nodes, frozen retry pose and failed-source RAW preservation");
}
static void standby_receipt_tests(){
 // RAW-only remains eligible. Freeze the ordinary number before the consumer
 // can mutate the metadata or recycle the node, then observe successful push.
 init();requested.format=0;put(cm,0x2330,uint32_t(42));put(payload,0xb8,uint32_t(42));queueRecycles=true;
 unsigned before=enqueues;capture(2);
 assert(enqueues==before+1&&de_at_enqueue==1&&standbyReceipts==1&&standbyNumber==42&&!iq4_new_raw_active_55());cleanup();
 // Native rejection does not publish standby success or alter existing DE /
 // JPEG admission semantics. Unexpected nonboolean results also fail closed.
 for(unsigned result:{0u,2u,257u}){
  init();queueResult=result;before=enqueues;capture(2);
  assert(enqueues==before+1&&de_at_enqueue==1&&policyAtEnqueue==1&&!standbyReceipts&&!iq4_new_raw_active_55());cleanup();
 }
 init();queueThrows=true;bool thrown=false;try{capture(2);}catch(int e){thrown=e==74;}
 assert(thrown&&!queueReturned&&!standbyReceipts&&de_invalidations==1&&!iq4_new_raw_active_55());cleanup();
 // An additive observer failure cannot become a native queue failure.
 init();standbyThrows=true;before=enqueues;capture(2);
 assert(enqueues==before+1&&standbyReceipts==1&&!de_invalidations&&iq4_new_raw_active_55()==1);cleanup();
 for(unsigned flag=0;flag<6;++flag){
  init();
  if(flag==0)put(cm,0x2708,uint8_t(1));
  if(flag==1)put(production,0x1a0,uint8_t(1));
  if(flag==2)put(production,0x1488,uint32_t(1));
  if(flag==3)put(cm,0xc08,uint8_t(1));
  if(flag==4){put(cm,0x26fc,uint32_t(5));put(payload,0x484,uint32_t(5));}
  if(flag==5)put(payload,0xb8,uint32_t(1));
  before=enqueues;capture(2);
  assert(enqueues==before+1&&queueReturned&&!standbyReceipts&&!de_submits&&de_invalidations==1&&!iq4_new_raw_active_55());cleanup();
 }
}
static void standby_contention_tests(){
 // A real competing owner holds the card receipt lock through native queue
 // completion. Only ordinary successful pushes report standby admission;
 // DE/card admission keeps its existing nonblocking behavior.
 for(unsigned outcome=0;outcome<5;++outcome){
  init();put(cm,0x2330,uint32_t(42));put(payload,0xb8,uint32_t(42));
  if(outcome==0){requested.format=0;queueRecycles=true;}
  if(outcome==1)queueResult=0;
  if(outcome==2)queueResult=2;
  if(outcome==3)queueThrows=true;
  if(outcome==4){put(cm,0x26fc,uint32_t(5));put(payload,0x484,uint32_t(5));}
  std::atomic<unsigned> state{0};expectReceiptLockBusy=true;
  std::thread holder([&]{assert(enter());state.store(1);while(state.load()==1)std::this_thread::yield();leave();});
  while(!state.load())std::this_thread::yield();
  const unsigned before=enqueues;bool threw=false;
  try{capture(2);}catch(int e){assert(e==74);threw=true;}
  assert(!enter()); // The observer did not release the competing owner's lock.
  state.store(2);holder.join();expectReceiptLockBusy=false;
  assert(enqueues==before+1&&threw==(outcome==3)&&queueReturned==(outcome!=3));
  assert(standbyReceipts==(outcome==0?1u:0u));
  if(outcome==0)assert(standbyNumber==42); // Native consumer already recycled it.
  assert(de_submits==(outcome==4?0u:1u)&&de_at_enqueue==de_submits);
  assert(de_policies==de_submits&&policyAtEnqueue==de_policies);
  assert(enter());leave(); // Reconcile a rejected pending admission after unlock.
  assert(de_invalidations==(outcome==0?0u:1u)&&!iq4_new_raw_active_55());cleanup();
 }
}
static void capture_date_tests(){
 for(unsigned format:{1u,2u})for(unsigned bad:{0u,1u,2u}){
  init();requested.format=format;const uint32_t stamp=951827696;
  put(cm,0x2350,stamp);put(payload,0xd8,bad==1?stamp+1:bad==2?0u:stamp);
  capture(2);assert(store(2));auto t=acquire(2);uint32_t got=0;
  put(cm,0x2350,stamp+3600); // Later camera time cannot change this receipt.
  assert(iq4_new_raw_capture_seconds_97(t.serial,uintptr_t(node.data()),3,&got)==!bad);
  if(!bad){assert(got==stamp);assert(iq4_new_raw_retry_55(t));t=acquire(2);
   assert(iq4_new_raw_capture_seconds_97(t.serial,uintptr_t(node.data()),3,&got)&&got==stamp);}
  assert(!iq4_new_raw_capture_seconds_97(t.serial,uintptr_t(node.data()),4,&got));
  assert(!iq4_new_raw_capture_seconds_97(t.serial+1,uintptr_t(node.data()),3,&got));
  put(payload,0xb8,uint32_t(9));assert(!iq4_new_raw_capture_seconds_97(t.serial,uintptr_t(node.data()),3,&got));
  assert(iq4_new_raw_end_55(t,0)==IQ4_NEW_RAW_KEPT55&&!access(currentPath.c_str(),F_OK));cleanup();
 }
}
static void cardless_settings_tests110(){
 // Initial no-card refs are not terminal. Native completion is, provided the
 // final catalog still has no card bits. IQP keeps its frozen format.
 for(unsigned fmt:{0u,1u,2u})for(unsigned flags:{0u,1u,8u,9u,17u,25u}){
  init();requested.format=fmt;capture(flags);
  const auto frozen=tetherPolicy;const unsigned invalidations=tetherInvalidations,calls=routeCalls110;
  if(fmt)assert(iq4_new_raw_active_55()==1&&!iq4_new_raw_settings_enter_55());
  assert(iq4_new_raw_route_done_110(pool.data(),node.data())==routeReturns110&&routeCalls110==calls+1);
  assert(!iq4_new_raw_active_55()&&iq4_new_raw_settings_enter_55());
  requested.format=(fmt+1)%3;++requested.generation;iq4_new_raw_settings_leave_55();
  assert(tetherInvalidations==invalidations&&frozen.format==fmt&&
   !std::memcmp(&tetherPolicy,&frozen,sizeof frozen));cleanup();
 }
 // Card routing completed != JPEG publication completed. Keep real card
 // receipts, including late-card routes which had zero initial card bits.
 for(unsigned fmt:{1u,2u})for(unsigned flags:{2u,4u,6u,11u,13u,15u})for(unsigned late:{0u,1u}){
  init();requested.format=fmt;capture(late?8u:flags);nativeflags=flags;
  iq4_new_raw_route_done_110(pool.data(),node.data());
  assert(iq4_new_raw_active_55()==1&&!iq4_new_raw_settings_enter_55());cleanup();
 }
 // Completion while another receipt owner holds the lock is drained at the
 // next lock acquisition, without invalidating the tether transfer.
 init();capture(8);const unsigned invalidations=tetherInvalidations;assert(enter());
 iq4_new_raw_route_done_110(pool.data(),node.data());assert(iq4_new_raw_active_55()==1);leave();
 assert(iq4_new_raw_settings_enter_55());iq4_new_raw_settings_leave_55();
 assert(!iq4_new_raw_active_55()&&tetherInvalidations==invalidations);cleanup();
 // Invalid catalog index must not turn the original query's zero into proof.
 for(unsigned bad:{0u,1u,2u,3u}){
  init();capture(8);const unsigned q=queryCalls110;
  if(bad==0)put(node,0xd8,UINT32_MAX);if(bad==1)put(catalog110,0x1b8,uint32_t(3));
  if(bad==2)put(catalog110,0x328,uintptr_t(0));if(bad==3)put(ifm110,0,uintptr_t(0));
  iq4_new_raw_route_done_110(pool.data(),node.data());
  assert(queryCalls110==q&&iq4_new_raw_active_55()==1);cleanup();
 }
 // A completed receipt released/reused before its latch drains cannot
 // carry the old completion into the next photograph, even with same pointers.
 init();capture(8);assert(enter());iq4_new_raw_route_done_110(pool.data(),node.data());
 const uint64_t oldSerial=entries[0].serial;
 releaseEntry(entries[0]);leave();
 put(payload,0xb8,uint32_t(77));put(cm,0x2330,uint32_t(77));
 de_submits=de_policies=0;capture(8);
 assert(entries[0].serial>oldSerial&&!iq4_new_raw_settings_enter_55()&&iq4_new_raw_active_55()==1);
 // A callback which observed the old token before slot reuse cannot mark it.
 uint64_t stale=oldSerial;
 assert(!__atomic_compare_exchange_n(&route_done110[0].token,&stale,oldSerial|RouteDoneFlag110,
  false,__ATOMIC_ACQ_REL,__ATOMIC_RELAXED));
 iq4_new_raw_route_done_110(pool.data(),node.data());assert(!iq4_new_raw_active_55());cleanup();
 // RAW-only completions have no receipt and cannot fill a notification queue.
 // Repeated callbacks under contention also occupy only this receipt's latch.
 init();requested.format=0;capture(8);assert(enter());
 for(unsigned i=0;i<Count*4;++i)iq4_new_raw_route_done_110(pool.data(),node.data());
 leave();requested.format=2;de_submits=de_policies=0;capture(8);assert(enter());
 for(unsigned i=0;i<Count*4;++i)iq4_new_raw_route_done_110(pool.data(),node.data());
 assert(iq4_new_raw_active_55()==1);leave();
 assert(iq4_new_raw_settings_enter_55());iq4_new_raw_settings_leave_55();cleanup();
 // A live writer defers cleanup without consuming the completion latch.
 init();capture(8);__atomic_store_n(&scopes[1].owner,123,__ATOMIC_RELEASE);
 iq4_new_raw_route_done_110(pool.data(),node.data());
 assert(!iq4_new_raw_settings_enter_55()&&iq4_new_raw_active_55()==1);
 __atomic_store_n(&scopes[1].owner,0,__ATOMIC_RELEASE);
 assert(iq4_new_raw_settings_enter_55());iq4_new_raw_settings_leave_55();cleanup();
 // Any retained RAW inode keeps its normal JPEG retirement owner, even if
 // a later inconsistent catalog observation has no card presence bits.
 init();capture(8);assert(store(2));nativeflags=8;
 iq4_new_raw_route_done_110(pool.data(),node.data());
 assert(iq4_new_raw_active_55()==1&&!access(currentPath.c_str(),F_OK));cleanup();
 // Native completion exceptions and the actual return are preserved.
 init();capture(8);routeThrows110=true;bool caught=false;
 try{iq4_new_raw_route_done_110(pool.data(),node.data());}catch(int e){caught=e==110;}
 routeThrows110=false;assert(caught&&!iq4_new_raw_active_55());cleanup();
 init();capture(8);routeReturns110=0;assert(iq4_new_raw_route_done_110(pool.data(),node.data())==0);
 routeReturns110=1;assert(!iq4_new_raw_active_55());cleanup();
}
static void crop_policy_tests112(){
 for(unsigned format:{1u,2u})for(unsigned crop=0;crop<=8;++crop){
  init();requested.format=format;requested.crop=crop;capture(2);
  Iq4NewRawPolicy55 busy{};busy.crop=77;assert(enter());
  assert(iq4_new_raw_policy_55(uintptr_t(node.data()),3,&busy)==-1&&busy.crop==77);
  leave();
  Iq4NewRawPolicy55 frozen{};assert(iq4_new_raw_policy_55(uintptr_t(node.data()),3,&frozen));
  assert(frozen.crop==crop&&tetherPolicy.crop==crop);
  assert(store(2));const uint32_t other=(crop+1)%9;
  requested.crop=other;Iq4NewRawTicket55 wrong{};
  assert(!iq4_new_raw_acquire_55(uintptr_t(node.data()),3,&requested,2,2,&wrong)&&!wrong.serial);
  requested=frozen;auto t=acquire(2);assert(iq4_new_raw_retry_55(t));
  requested.crop=other;Iq4NewRawPolicy55 after{};
  assert(iq4_new_raw_policy_55(uintptr_t(node.data()),3,&after)&&after.crop==crop);
  requested=after;t=acquire(2);
  assert(iq4_new_raw_end_55(t,0)==IQ4_NEW_RAW_KEPT55&&!access(currentPath.c_str(),F_OK));cleanup();
 }
 init();requested.crop=9;capture(2);assert(!iq4_new_raw_active_55());cleanup();
}
static void snapshot_tests114(){
 // A change between the IQP admission and card entry must not resample PC
 // configuration or time. Both destinations retain one status identity too.
 for(unsigned format:{1u,2u})for(int32_t rotation:{0,90,180,270}){
  init();requested.format=format;requested.crop=8;pc_config=(105u<<1)|1;
  const uint32_t stamp=951827696;put(cm,0x2350,stamp);put(payload,0xd8,stamp);
  put(cm,0x2294,12.f);put(payload,0x1c,12.f);flipAfterTether=true;
  catalogRotation=rotation;catalogUpdatesRotation=true;
  capture(2);assert(store(2));
  assert(pc_config_reads==1&&status_admissions==1&&tetherStatus&&
         tetherSeconds==stamp&&tetherPerspective.focal==105&&tetherPerspective.pitch==12.f);
  Iq4NewRawTicket55 ticket{};Iq4NewRawSnapshot114 snapshot{};
  assert(iq4_new_raw_acquire_snapshot_114(uintptr_t(node.data()),3,&requested,2,2,&ticket,&snapshot)==1);
  assert(ticket.serial&&snapshot.status_id==tetherStatus&&snapshot.capture_seconds==stamp&&
         snapshot.perspective.enabled&&snapshot.perspective.focal==105&&
         snapshot.perspective.pitch==12.f&&snapshot.perspective.rotation==rotation&&!snapshot.perspective.error);
  const auto frozen=snapshot;
  // The acquired copy remains usable even when later receipt queries cannot
  // get the lock. Rendering now consumes this copy, not the failing getter.
  assert(enter());Iq4PcCapture91 oldGetter{};
  assert(!iq4_new_raw_perspective_91(ticket.serial,uintptr_t(node.data()),3,&oldGetter));
  assert(!std::memcmp(&snapshot,&frozen,sizeof snapshot));leave();
  assert(iq4_new_raw_retry_55(ticket)==1);
  assert(iq4_new_raw_acquire_snapshot_114(uintptr_t(node.data()),3,&requested,2,2,&ticket,&snapshot)==1);
  assert(!std::memcmp(&snapshot,&frozen,sizeof snapshot)&&pc_config_reads==1&&status_admissions==1);
  assert(iq4_new_raw_end_55(ticket,0)==IQ4_NEW_RAW_KEPT55&&!access(currentPath.c_str(),F_OK));cleanup();
 }
 // First-phase contention returns the same explicit BUSY through both APIs,
 // and neither outputs nor state may pretend that acquisition has happened.
 for(unsigned format:{1u,2u}){
  init();requested.format=format;pc_config=(105u<<1)|1;
  put(cm,0x2294,12.f);put(payload,0x1c,12.f);capture(2);assert(store(2));
  Iq4NewRawTicket55 ticket{777};Iq4NewRawSnapshot114 snapshot{};snapshot.status_id=777;
  const uint64_t serial=entries[0].serial,old_epoch=node_epoch157(uintptr_t(node.data()));
  assert(enter());
  assert(iq4_new_raw_acquire_snapshot_114(uintptr_t(node.data()),3,&requested,2,2,&ticket,&snapshot)==-1);
  assert(!ticket.serial&&!snapshot.status_id&&!snapshot.perspective.enabled&&!snapshot.capture_seconds);
  ticket.serial=777;
  assert(iq4_new_raw_acquire_55(uintptr_t(node.data()),3,&requested,2,2,&ticket)==-1&&!ticket.serial);
  leave();assert(entries[0].state==1&&entries[0].serial==serial&&node_epoch157(uintptr_t(node.data()))==old_epoch);
  assert(iq4_new_raw_acquire_snapshot_114(uintptr_t(node.data()),3,&requested,2,2,&ticket,&snapshot)==1);
  assert(ticket.serial==serial&&snapshot.perspective.enabled&&snapshot.status_id==tetherStatus);
  assert(iq4_new_raw_end_55(ticket,0)==IQ4_NEW_RAW_KEPT55&&!access(currentPath.c_str(),F_OK));cleanup();
 }
 // Black reference and other nonordinary captures never allocate a PC status
 // identity or a card/IQP JPEG receipt. RAW-only still follows native capture.
 for(unsigned kind=0;kind<6;++kind){
  init();pc_config=(105u<<1)|1;
  if(kind==0)requested.format=0;
  if(kind==1)put(cm,0x2708,uint8_t(1));
  if(kind==2)put(payload,0x490,uint8_t(1));
  if(kind==3)put(production,0x1a0,uint8_t(1));
  if(kind==4)put(production,0x1488,uint32_t(1));
  if(kind==5){put(cm,0x26fc,uint32_t(6));put(payload,0x484,uint32_t(6));}
  const unsigned native_before=enqueues,iqp_before=tether_admits;
  capture(2);
  assert(!status_admissions&&!tetherStatus&&!iq4_new_raw_active_55()&&enqueues==native_before+1);
  assert(tether_admits==iqp_before+(kind==0));cleanup();
 }
 puts("PASS snapshot114: one PC/time/status admission, atomic ready handoff, initial/final lock retry, frozen rotation and native RAW/BlackRef exclusions");
}
static void retry_contention_tests155(){
 for(unsigned card:{2u,4u})for(unsigned format:{1u,2u})for(unsigned size:{0u,2u})for(unsigned phase:{0u,1u}){
  init();requested.format=format;requested.size=size;requested.sd_mode=card==4?5:0;
  capture(card);assert(store(card));auto t=acquire(card,card);
  const uint64_t serial=t.serial;const unsigned removed_before=removes;
  struct stat before{},after{};assert(!stat(currentPath.c_str(),&before));
  if(phase==0)assert(enter());else catalogHoldsReceiptLock=true;
  assert(iq4_new_raw_retry_55(t)==IQ4_NEW_RAW_BUSY154);leave();
  assert(iq4_new_raw_active_55()==1&&bySerial(serial)->state==2&&removes==removed_before);
  assert(!stat(currentPath.c_str(),&after)&&after.st_ino==before.st_ino&&after.st_size==before.st_size);
  assert(iq4_new_raw_retry_55(t)==1);t=acquire(card,card);assert(t.serial==serial);
  assert(iq4_new_raw_publication_55(t,card)==1);
  assert(iq4_new_raw_end_55(t,1)==(format==1?IQ4_NEW_RAW_OK55:IQ4_NEW_RAW_KEPT55));
  assert(!iq4_new_raw_active_55()&&removes==removed_before+(format==1?1u:0u));cleanup();
 }
 puts("PASS retry155: both receipt-lock boundaries retain exact unpublished SD/XQD ticket for retry, 4K/24MP Both/Only");
}
static void sd_notify_contention_tests155(){
 for(unsigned format:{1u,2u})for(unsigned size:{0u,2u}){
  init();requested.format=format;requested.size=size;requested.sd_mode=5;
  capture(4);assert(store(4));const uint64_t serial=entries[0].serial;
  const unsigned wake_before=sdWakeEvents119;
  notifyThrows119=notifyLocksOnThrow155=true;
  iq4_new_raw_sd_pending_118(uintptr_t(ifm110.data()));
  assert(!enter()&&entries[0].sd_scheduled&&entries[0].serial==serial);leave();
  notifyThrows119=notifyLocksOnThrow155=false;
  assert(!access(currentPath.c_str(),F_OK)&&sdWakeEvents119==wake_before);
  iq4_new_raw_sd_pending_118(uintptr_t(ifm110.data()));
  assert(sdWakeEvents119==wake_before+1&&entries[0].sd_scheduled&&entries[0].serial==serial);
  iq4_new_raw_sd_pending_118(uintptr_t(ifm110.data()));assert(sdWakeEvents119==wake_before+1);
  auto t=acquire(4,4);assert(iq4_new_raw_publication_55(t,4)==1);
  assert(iq4_new_raw_end_55(t,1)==(format==1?IQ4_NEW_RAW_OK55:IQ4_NEW_RAW_KEPT55));
  assert(!iq4_new_raw_active_55());cleanup();
 }
 // A late failed callback must not un-schedule the newer photo in its slot.
 init();requested.format=2;requested.sd_mode=5;capture(4);assert(store(4));
 const uint64_t old=entries[0].serial;iq4_new_raw_node_event_55(node.data());
 put(cm,0x2330,uint32_t(77));put(payload,0xb8,uint32_t(77));de_submits=de_policies=0;
 capture(4);assert(store(4));iq4_new_raw_sd_pending_118(uintptr_t(ifm110.data()));
 assert(entries[0].serial!=old&&entries[0].sd_scheduled);
 const unsigned wake_before=sdWakeEvents119;
 defer_sd_notify_retry155(0,old);iq4_new_raw_sd_pending_118(uintptr_t(ifm110.data()));
 assert(entries[0].sd_scheduled&&sdWakeEvents119==wake_before);cleanup();
 puts("PASS sd_notify155: failed wake plus receipt contention retries after unlock; recycled slot ignores stale failure");
}
static void sd_pending_tests118(){
 // Publication of the SD RAW must schedule the same JPEG task for both
 // sizes/formats. Before publication, contention, a wrong catalog or a
 // foreign node must not queue or discard anything. Native XQD already
 // has this event and must never be double scheduled.
 for(unsigned format:{1u,2u})for(unsigned size:{0u,2u}){
  init();requested.format=format;requested.size=size;requested.sd_mode=5;
  capture(4);nativeflags=0;const unsigned before=sdScheduled118;
  const auto owner=uintptr_t(ifm110.data());
  iq4_new_raw_sd_pending_118(owner);assert(sdScheduled118==before);
  assert(store(4));nativeflags=4;
  assert(enter());iq4_new_raw_sd_pending_118(owner);leave();assert(sdScheduled118==before);
  iq4_new_raw_sd_pending_118(owner+8);assert(sdScheduled118==before);
  identityMismatch=1;iq4_new_raw_sd_pending_118(owner);assert(sdScheduled118==before);identityMismatch=0;
  const unsigned notifications=sdNotified119,wakes=sdWakeEvents119;
  iq4_new_raw_sd_pending_118(owner);assert(sdScheduled118==before+1);
  assert(sdNotified119==notifications+1&&sdWakeEvents119==wakes+1);
  iq4_new_raw_sd_pending_118(owner);assert(sdScheduled118==before+1&&sdWakeEvents119==wakes+1);
  // A pending bit alone must not let the sleeping native worker progress.
  assert(sdWakeEvents119);--sdWakeEvents119;
  auto t=acquire(4,4);assert(iq4_new_raw_publication_55(t,4));
  assert(iq4_new_raw_end_55(t,1)==(format==1?IQ4_NEW_RAW_OK55:IQ4_NEW_RAW_KEPT55));
  assert(!iq4_new_raw_active_55()&&iq4_new_raw_settings_enter_55());iq4_new_raw_settings_leave_55();
  assert((access(currentPath.c_str(),F_OK)==0)==(format==2));cleanup();
 }
 // Failed notification retains the exact RAW/receipt and retries next tick.
 init();requested.format=2;capture(4);assert(store(4));
 const unsigned wake_before=sdWakeEvents119;
 notifyThrows119=true;iq4_new_raw_sd_pending_118(uintptr_t(ifm110.data()));
 assert(sdWakeEvents119==wake_before&&!entries[0].sd_scheduled&&iq4_new_raw_active_55());
 assert(!access(currentPath.c_str(),F_OK));
 notifyThrows119=false;iq4_new_raw_sd_pending_118(uintptr_t(ifm110.data()));
 assert(sdWakeEvents119==wake_before+1&&entries[0].sd_scheduled);cleanup();
 for(unsigned mask:{0u,2u,6u}){
  init();requested.format=2;capture(mask);nativeflags=4;
  const unsigned before=sdScheduled118;iq4_new_raw_sd_pending_118(uintptr_t(ifm110.data()));
  assert(sdScheduled118==before);cleanup();
 }
 init();requested.format=0;capture(4);const unsigned before=sdScheduled118;
 iq4_new_raw_sd_pending_118(uintptr_t(ifm110.data()));assert(sdScheduled118==before);cleanup();
 init();requested.format=2;capture(4);put(payload,0xb8,uint32_t(99));
 iq4_new_raw_sd_pending_118(uintptr_t(ifm110.data()));assert(sdScheduled118==before);cleanup();
 init();requested.format=1;capture(4); // JPEG-only waits for exact closed RAW owner.
 iq4_new_raw_sd_pending_118(uintptr_t(ifm110.data()));assert(sdScheduled118==before);cleanup();
}
class ReceiptOwner130 {
 std::atomic<bool> ready{false},done{false};std::thread worker;
public:
 ReceiptOwner130():worker([this]{assert(enter());ready.store(true);
  while(!done.load())std::this_thread::yield();leave();}){
  while(!ready.load())std::this_thread::yield();
 }
 ~ReceiptOwner130(){done.store(true);worker.join();}
};
static void admission_contention_tests156(){
 // Route and file completions can arrive before native enqueue returns,
 // while either this thread or a real competing worker owns the mutex.
 for(unsigned mask:{2u,4u,6u})for(unsigned format:{1u,2u})for(unsigned size:{0u,2u})
 for(bool early:{false,true})for(bool sameThread:{false,true}){
  init();requested.format=format;requested.size=size;requested.sd_mode=mask==6?2:0;
  const unsigned before=enqueues,wakes=sdWakeEvents119,deleted=removes;
  expectReceiptLockBusy=true;
  auto run=[&]{
   if(early)enqueueHook156=[] {
    assert(!queueReturned);
    iq4_new_raw_refs_55(pool.data(),node.data(),uint8_t(nativeflags));
    for(unsigned card:{2u,4u})if(nativeflags&card)assert(store(card));
   };
   capture(mask);
   if(!early)for(unsigned card:{2u,4u})if(mask&card)assert(store(card));
   assert(!enter()&&iq4_new_raw_active_55()==1&&enqueues==before+1);
   assert(!iq4_new_raw_settings_enter_55());
   Iq4NewRawPolicy55 unavailable{};
   assert(iq4_new_raw_policy_55(uintptr_t(node.data()),3,&unavailable)==-1);
  };
  if(sameThread){assert(enter());run();leave();}else{ReceiptOwner130 held;run();}
  expectReceiptLockBusy=false;enqueueHook156=nullptr;
  Iq4NewRawPolicy55 frozen{};
  assert(iq4_new_raw_policy_55(uintptr_t(node.data()),3,&frozen)==1);
  assert(frozen.format==format&&frozen.size==size);
  iq4_new_raw_sd_pending_118(uintptr_t(ifm110.data()));
  assert(sdWakeEvents119==wakes+(mask==4?1u:0u));
  auto t=acquire(mask,mask);assert(iq4_new_raw_publication_55(t,mask)==1);
  assert(iq4_new_raw_end_55(t,1)==(format==1?IQ4_NEW_RAW_OK55:IQ4_NEW_RAW_KEPT55));
  assert(removes==deleted+(format==1?(mask==6?2u:1u):0u));
  for(unsigned card:{2u,4u})if(mask&card){
   const std::string path=rootDir+(card==2?"/xqd/":"/sd/")+"CAPTURE.IIQ";
   assert((access(path.c_str(),F_OK)==0)==(format==2));
  }
  assert(!iq4_new_raw_active_55()&&iq4_new_raw_settings_enter_55());iq4_new_raw_settings_leave_55();cleanup();
 }
 // Rejected/throwing native handoffs can have already produced files. Their
 // pending owner is cancelled by serial, never by reusing a node address.
 for(unsigned result:{0u,2u,257u,1u})for(bool invalidatePending:{false,true}){
  init();requested.sd_mode=0;queueResult=result;queueThrows=result==1;
  expectReceiptLockBusy=true;unsigned deleted=removes;bool threw=false;
  enqueueHook156=[] {
   iq4_new_raw_refs_55(pool.data(),node.data(),4);assert(store(4));
  };
  {ReceiptOwner130 held;
   try{capture(4);}catch(int e){assert(e==74);threw=true;}
   assert(threw==(result==1));
   if(invalidatePending)iq4_new_raw_node_event_55(node.data());
  }
  expectReceiptLockBusy=false;enqueueHook156=nullptr;
  iq4_new_raw_sd_pending_118(uintptr_t(ifm110.data()));
  assert(!iq4_new_raw_active_55()&&removes==deleted&&!access(currentPath.c_str(),F_OK));cleanup();
 }
 // Exact file ownership and frozen LUT survive the contended handoff and
 // later menu changes. The final incomplete publication keeps its RAW.
 init();requested.sd_mode=0;unsigned error=0;
 auto*m=iq4_cube_parse_133(lut_invert133,sizeof lut_invert133-1,&error);
 assert(m&&!error&&iq4_lut_install_133(m));
 pc_config=(105u<<1)|1;put(cm,0x2294,12.f);put(payload,0x1c,12.f);
 put(cm,0x2350,uint32_t(951827696));put(payload,0xd8,uint32_t(951827696));
 const unsigned deleted=removes;expectReceiptLockBusy=true;
 {ReceiptOwner130 held;
  capture(4);assert(store(4));
  m=iq4_cube_parse_133(lut_identity133,sizeof lut_identity133-1,&error);assert(m&&iq4_lut_install_133(m));
  pc_config=0;put(cm,0x2294,-30.f);put(cm,0x2350,uint32_t(951899999));
 }
 expectReceiptLockBusy=false;Iq4NewRawPolicy55 frozen{};
 assert(iq4_new_raw_policy_55(uintptr_t(node.data()),3,&frozen)==1&&frozen.lut==tetherPolicy.lut);
 uint8_t in[3]={3,85,197},out[3];assert(iq4_lut_rgb_133(frozen.lut,in,out,1,1,nullptr)&&out[0]==252);
 requested=frozen;Iq4NewRawTicket55 t{};Iq4NewRawSnapshot114 snapshot{};
 assert(iq4_new_raw_acquire_snapshot_114(uintptr_t(node.data()),3,&requested,4,4,&t,&snapshot)==1);
 assert(snapshot.capture_seconds==951827696&&snapshot.perspective.pitch==12.f&&snapshot.status_id==tetherStatus);
 assert(iq4_new_raw_end_55(t,1)==IQ4_NEW_RAW_KEPT55&&removes==deleted&&!access(currentPath.c_str(),F_OK));
 assert(!iq4_lut_retain_133(frozen.lut));iq4_lut_set_mode_133(0);cleanup();
 // Cancellation must release the pending slot's retained LUT even if no
 // Entry existed when native enqueue threw.
 init();requested.sd_mode=0;queueThrows=true;
 m=iq4_cube_parse_133(lut_invert133,sizeof lut_invert133-1,&error);assert(m&&iq4_lut_install_133(m));
 expectReceiptLockBusy=true;uint64_t cancelledKey=0;
 {ReceiptOwner130 held;
  bool threw=false;try{capture(4);}catch(int e){assert(e==74);threw=true;}assert(threw);
  cancelledKey=tetherPolicy.lut;assert(cancelledKey);
  m=iq4_cube_parse_133(lut_identity133,sizeof lut_identity133-1,&error);assert(m&&iq4_lut_install_133(m));
  assert(iq4_lut_retain_133(cancelledKey));iq4_lut_release_133(cancelledKey);
 }
 expectReceiptLockBusy=false;assert(enter());leave();
 assert(!iq4_new_raw_active_55()&&!iq4_lut_retain_133(cancelledKey));iq4_lut_set_mode_133(0);cleanup();
 puts("PASS admission156: frozen admission survives same/other-thread contention, early route/file callbacks and cancellation; incomplete publication retains RAW");
}
static bool inject_writer157,fail_writer157,finish_route157;
static int concurrent_read157(void*ctx,uintptr_t p,void*out,size_t n){
 if(inject_writer157&&p==uintptr_t(node.data())+0xd8&&n==4){
  inject_writer157=false;
  std::thread writer([]{
   assert(!enter()); // The acquiring owner already passed its drain.
   failAfterClose=fail_writer157;
   assert(store(Sd)==!fail_writer157);
   if(finish_route157)assert(iq4_new_raw_route_done_110(pool.data(),node.data())==1);
  });
  writer.join();
 }
 return memory(ctx,p,out,n);
}
static void acquire_race157(){
 for(unsigned size:{0u,2u})for(unsigned phase:{0u,1u,2u,3u,4u}){
  init();requested.size=size;requested.sd_mode=3;
  capture(phase==4?Xqd:Cards);assert(store(Xqd));
  Iq4NewRawPolicy55 frozen{};Iq4NewRawOwner157 owner{};
  assert(iq4_new_raw_policy_owner_157(uintptr_t(node.data()),3,&frozen,&owner)==1);
  Iq4NewRawTicket55 ticket{};Iq4NewRawSnapshot114 snap{};
  auto take=[&](unsigned raw){return iq4_new_raw_acquire_owner_157(uintptr_t(node.data()),3,
    &frozen,raw,Cards,&ticket,&snap,&owner);};
  fail_writer157=phase==3;finish_route157=phase!=1;
  if(phase==0||phase==4){
   assert(store(Sd));nativeflags=Cards;
   assert(iq4_new_raw_route_done_110(pool.data(),node.data())==1);
  }else{ops.read=concurrent_read157;inject_writer157=true;}
  int first=take(phase==4?Xqd:Cards);assert(!inject_writer157);ops.read=memory;
  assert(first==(phase==0?1:fail_writer157?0:-1));
  if(phase==1)assert(iq4_new_raw_route_done_110(pool.data(),node.data())==1);
  if(first!=1){
   assert(!ticket.serial);
   assert(take(Cards)==int(!fail_writer157));
  }
  if(!fail_writer157){
   assert(ticket.serial==owner.serial);
   assert(iq4_new_raw_end_55(ticket,0)==IQ4_NEW_RAW_KEPT55);
  }
  assert(!iq4_new_raw_active_55()&&!file_owners130);
  assert(!access((rootDir+"/xqd/CAPTURE.IIQ").c_str(),F_OK));
  assert(!access((rootDir+"/sd/CAPTURE.IIQ").c_str(),F_OK));cleanup();
 }
 // A card added after acquisition can never authorize a partial retirement.
 init();capture(Xqd);assert(store(Xqd));auto t=acquire(Xqd);
 nativeflags=Cards;assert(iq4_new_raw_route_done_110(pool.data(),node.data())==1);
 assert(iq4_new_raw_publication_55(t,Xqd)==1);
 assert(iq4_new_raw_end_55(t,1)==IQ4_NEW_RAW_KEPT55&&!access(currentPath.c_str(),F_OK));cleanup();
 puts("PASS dual-card receipt: late completion during acquisition, route change, rejection and exact-owner retry");
}
static unsigned routeFault157,routeHits157,routeQueries157;
static uintptr_t routeField157;
static int route_read157(void*ctx,uintptr_t p,void*out,size_t n){
 if(p!=routeField157||(p==uintptr_t(node.data())+0xd8&&queryCalls110==routeQueries157))
  return memory(ctx,p,out,n);
 ++routeHits157;
 if(routeFault157==1||routeHits157==1){
  if(routeFault157==2){
   assert(memory(ctx,p,out,n)==1);static_cast<unsigned char*>(out)[0]^=1;return 1;
  }
  if(routeFault157==3){
   // Re-admit at the same address with matching fields during a short read.
   iq4_new_raw_node_event_55(node.data());ops.read=memory;
   de_submits=de_policies=0;capture(8);ops.read=route_read157;
  }
  return 0;
 }
 return memory(ctx,p,out,n);
}
static void route_tests157(){
 for(unsigned first:{8u,Sd,Xqd})for(unsigned fault:{0u,1u,2u,3u})
 for(uintptr_t field:{uintptr_t(pool.data()),uintptr_t(ifm110.data())+0xfa8,uintptr_t(node.data())+0xd8}){
  init();requested.format=1;requested.sd_mode=3;capture(first);
  if(first!=8)assert(store(first));
  const auto calls=routeCalls110;
  routeFault157=fault;routeField157=field;routeHits157=0;routeQueries157=queryCalls110;
  ops.read=route_read157;
  assert(iq4_new_raw_route_done_110(pool.data(),node.data())==1);ops.read=memory;
  assert(routeHits157&&routeCalls110==calls+1&&queryCalls110<=routeQueries157+1);
  if(first==8||fault==3)assert(iq4_new_raw_active_55()==(fault!=0));
  else assert(!!(route_done110[0].token&RouteDoneFlag110)==(fault==0));
  if(first!=8)assert(!access(currentPath.c_str(),F_OK));
  cleanup();
 }
 // Either card can be first. Native refs are not repeated for a late
 // required destination, so retain the exact snapshot through retries.
 for(unsigned first:{Sd,Xqd})for(unsigned size:{0u,2u})for(unsigned late:{0u,1u,2u}){
  init();requested.format=1;requested.size=size;requested.crop=7;requested.sd_mode=3;
  capture(first);assert(store(first));const auto firstPath=currentPath;
  Iq4NewRawPolicy55 frozen{};Iq4NewRawOwner157 owner{};
  assert(iq4_new_raw_policy_owner_157(uintptr_t(node.data()),3,&frozen,&owner)==1);
  const auto serial=owner.serial;Iq4NewRawTicket55 t{};Iq4NewRawSnapshot114 snap{};
  auto take=[&](unsigned cards){return iq4_new_raw_acquire_owner_157(
   uintptr_t(node.data()),3,&frozen,cards,cards,&t,&snap,&owner);};
  for(int i=0;i<3;++i){
   assert(take(first)==-1&&!t.serial&&!iq4_new_raw_settings_enter_55());
   assert(!access(firstPath.c_str(),F_OK));
  }
  const unsigned mask=late?Cards:first;
  if(late){assert(store(Cards^first));nativeflags=Cards;}
  assert(iq4_new_raw_route_done_110(pool.data(),node.data())==1);
  assert(iq4_new_raw_policy_owner_157(uintptr_t(node.data()),3,&frozen,&owner)==1);
  assert(frozen.crop==7&&frozen.size==size&&serial==owner.serial&&take(mask)==1);
  assert(iq4_new_raw_publication_55(t,late==2?first:mask)==1);
  assert(iq4_new_raw_end_55(t,1)==(late==2?IQ4_NEW_RAW_KEPT55:IQ4_NEW_RAW_OK55));
  if(late==2)assert(!access(firstPath.c_str(),F_OK)&&!access(currentPath.c_str(),F_OK));
  assert(!iq4_new_raw_active_55());cleanup();
 }
 for(unsigned mask:{2u,4u,6u})for(unsigned format:{1u,2u})for(unsigned size:{0u,2u}){
  init();requested.format=format;requested.size=size;requested.sd_mode=mask==6?3:0;
  const auto wakes=sdWakeEvents119;
  capture(8); // Host is ready. A required card joins without a second refs.
  for(unsigned card:{2u,4u})if(mask&card)assert(store(card));
  nativeflags=8|mask;
  Iq4NewRawPolicy55 frozen{};Iq4NewRawOwner157 owner{};
  assert(iq4_new_raw_policy_owner_157(uintptr_t(node.data()),3,&frozen,&owner)==1);
  Iq4NewRawTicket55 t{};Iq4NewRawSnapshot114 snap{};
  auto take=[&]{return iq4_new_raw_acquire_owner_157(uintptr_t(node.data()),3,&frozen,
    nativeflags,mask,&t,&snap,&owner);};
  assert(take()==-1&&!t.serial); // XQD pending may precede final route completion.
  {ReceiptOwner130 held;assert(iq4_new_raw_route_done_110(pool.data(),node.data())==1);}
  iq4_new_raw_sd_pending_118(uintptr_t(ifm110.data()));
  assert(sdWakeEvents119==wakes+(mask==Sd?1u:0u));
  assert(take()==1&&t.serial==owner.serial);
  assert(iq4_new_raw_publication_55(t,mask)==1);
  assert(iq4_new_raw_end_55(t,1)==(format==1?IQ4_NEW_RAW_OK55:IQ4_NEW_RAW_KEPT55));
  assert(!iq4_new_raw_active_55()&&iq4_new_raw_settings_enter_55());iq4_new_raw_settings_leave_55();cleanup();
 }
 for(bool fail:{false,true})for(unsigned size:{0u,2u}){
  init();requested.size=size;requested.sd_mode=3;capture(6);assert(store(Xqd));
  Iq4NewRawPolicy55 frozen{};Iq4NewRawOwner157 owner{};
  assert(iq4_new_raw_policy_owner_157(uintptr_t(node.data()),3,&frozen,&owner)==1);
  auto&s=scopes[1];assert(beginScope(s,uintptr_t(sd.data()),uintptr_t(node.data()),Sd,uintptr_t(fss.data())));
  Iq4NewRawTicket55 t{};Iq4NewRawSnapshot114 snap{};
  auto take=[&]{return iq4_new_raw_acquire_owner_157(uintptr_t(node.data()),3,&frozen,6,6,&t,&snap,&owner);};
  assert(take()==-1&&!t.serial&&iq4_new_raw_active_55());
  currentPath=rootDir+"/sd/CAPTURE.IIQ";failAfterClose=fail;
  bool ok=iq4_new_raw_original_sd_store_55(sd.data(),node.data(),fss.data(),nullptr,nullptr,nullptr,currentPath.c_str());
  assert(ok==!fail);finishScope(s,ok);
  assert(take()==int(!fail)&&t.serial==(fail?0:owner.serial));
  if(!fail)assert(iq4_new_raw_end_55(t,0)==IQ4_NEW_RAW_KEPT55);
  assert(!iq4_new_raw_active_55()&&!access(currentPath.c_str(),F_OK));cleanup();
 }
 for(unsigned phase=0;phase<3;++phase)for(unsigned format:{1u,2u}){
  init();requested.format=format;requested.sd_mode=5;const auto before=sdWakeEvents119;
  if(phase==0)invalidateOtherDuringPolicy157=true;
  if(phase==1){expectReceiptLockBusy=true;assert(enter());}
  capture(Sd);assert(store(Sd));invalidateOtherDuringPolicy157=false;
  if(phase==2)assert(enter());
  if(phase){invalidate(uintptr_t(node.data())+8);leave();expectReceiptLockBusy=false;}
  iq4_new_raw_sd_pending_118(uintptr_t(ifm110.data()));assert(sdWakeEvents119==before+1);
  const auto t=acquire(Sd,Sd);assert(iq4_new_raw_end_55(t,0)==IQ4_NEW_RAW_KEPT55);cleanup();
 }
 for(unsigned change:{1u,2u,3u})for(unsigned format:{1u,2u}){
  init();requested.format=format;capture(Sd);assert(store(Sd));const auto before=sdWakeEvents119;
  changeDuringCatalog157=change;iq4_new_raw_sd_pending_118(uintptr_t(ifm110.data()));
  assert(!changeDuringCatalog157&&sdWakeEvents119==before);
  put(node,0xd8,3u);std::memcpy(node.data()+0x25,"CAPTURE",8);nativeflags=Sd;
  iq4_new_raw_sd_pending_118(uintptr_t(ifm110.data()));assert(sdWakeEvents119==before+1);cleanup();
 }
 for(unsigned change:{1u,2u}){
  init();capture(Xqd);assert(store(Xqd));const auto t=acquire(Xqd);
  assert(iq4_new_raw_publication_55(t,Xqd));const auto before=removes;
  changeDuringIsolation157=change;
  assert(iq4_new_raw_end_55(t,1)==IQ4_NEW_RAW_KEPT55&&!changeDuringIsolation157);
  assert(removes==before&&!access(currentPath.c_str(),F_OK)&&!iq4_new_raw_active_55());cleanup();
 }
 for(float angle:{-91.f,-90.f,90.f,91.f}){
  init();pc_config=(105u<<1)|1;put(cm,0x2294,angle);put(payload,0x1c,angle);capture(Xqd);
  assert(tetherPerspective.error==((angle>=-90.f&&angle<=90.f)?PC91_RANGE:PC91_METADATA));cleanup();
 }
}
static void late_writer_tests157(){
 // The lock owner has scanned admissions. A new capture and its writer
 // finish before that owner reaches the completion scan in the same purge.
 for(unsigned mask:{2u,4u,6u})for(bool fail:{false,true}){
  init();requested.sd_mode=mask==6?2:0;
  const unsigned wakes=sdWakeEvents119,deleted=removes;
  expectReceiptLockBusy=true;assert(enter());
  capture(mask);failAfterClose=fail;
  for(unsigned card:{2u,4u})if(mask&card)assert(store(card)==!fail);
  drain_files130();leave();expectReceiptLockBusy=false;
  iq4_new_raw_sd_pending_118(uintptr_t(ifm110.data()));
  assert(sdWakeEvents119==wakes+(!fail&&mask==Sd?1u:0u));
  if(!fail){
   const auto t=acquire(mask,mask);
   assert(iq4_new_raw_end_55(t,0)==IQ4_NEW_RAW_KEPT55);
  }
  assert(!iq4_new_raw_active_55()&&removes==deleted);
  for(unsigned card:{2u,4u})if(mask&card)
   assert(!access((rootDir+(card==Xqd?"/xqd/":"/sd/")+"CAPTURE.IIQ").c_str(),F_OK));
  assert(iq4_new_raw_settings_enter_55());iq4_new_raw_settings_leave_55();cleanup();
 }
}
static void admission_lifecycle_tests156(){
 // Competing producers reserve different bounded slots. The 33rd admission
 // must leave existing records untouched and still call native RAW enqueue.
 init();requested.format=2;Identity id{};assert(inspect(uintptr_t(pool.data()),uintptr_t(node.data()),id));
 Iq4NewRawSnapshot114 snap{};uint64_t serials[Count]{};unsigned slots[Count]{};

 assert(enter());std::atomic<bool> start{false};std::vector<std::thread> producers;
 for(unsigned thread=0;thread<8;++thread)producers.emplace_back([&,thread]{
  while(!start.load())std::this_thread::yield();
  for(unsigned k=0;k<4;++k){unsigned n=thread*4+k;Identity item=id;item.node+=8u*(n+1);item.number=n+1;
   serials[n]=stage_admission156(item,requested,snap,node_epoch157(item.node,true),slots[n]);assert(serials[n]);
  }
 });
 start.store(true);for(auto&t:producers)t.join();
 assert(iq4_new_raw_active_55()==Count);
 for(unsigned i=0;i<Count;++i)for(unsigned j=i+1;j<Count;++j)assert(serials[i]!=serials[j]&&slots[i]!=slots[j]);
 expectReceiptLockBusy=true;unsigned native_before=enqueues;capture(4);expectReceiptLockBusy=false;
 assert(enqueues==native_before+1&&!de_expected&&iq4_new_raw_active_55()==Count);leave();
 assert(enter());
 for(unsigned i=0;i<Count;++i){const auto&e=entries[slots[i]];assert(e.state==1&&e.serial==serials[i]&&e.id.number==i+1);}
 leave();cleanup();
 // Slot order is not admission order: a newer serial in an earlier freed
 // slot must win over an older pending admission of the same native node.
 init();requested.format=2;assert(inspect(uintptr_t(pool.data()),uintptr_t(node.data()),id));
 assert(enter());Identity filler=id;filler.node+=8;unsigned fill=Count,older=Count,newer=Count;
 assert(stage_admission156(filler,requested,snap,node_epoch157(filler.node,true),fill));
 drain_admissions156();assert(entries[fill].state==1);
 const uint64_t generation=node_epoch157(id.node,true);
 const uint64_t olderSerial=stage_admission156(id,requested,snap,generation,older);
 assert(olderSerial);releaseEntry(entries[fill]);
 const uint64_t newerSerial=stage_admission156(id,requested,snap,generation,newer);
 assert(newerSerial>olderSerial&&newer<older);leave();
 assert(enter());assert(entries[newer].serial==newerSerial&&!entries[older].state&&iq4_new_raw_active_55()==1);leave();cleanup();
 // Invalidation while pending releases owned metadata and file tracking,
 // not the original RAW. Neither a stale completion nor cancellation can
 // mutate the newer capture that later occupies this slot.
 init();requested.sd_mode=0;expectReceiptLockBusy=true;uint64_t old=0;int heldFd=-1;
 {ReceiptOwner130 holder;
  capture(4);old=admissions156[0].serial;
  assert(beginScope(scopes[1],uintptr_t(sd.data()),uintptr_t(node.data()),Sd,uintptr_t(fss.data())));
  currentPath=rootDir+"/sd/CAPTURE.IIQ";
  assert(iq4_new_raw_original_sd_store_55(sd.data(),node.data(),fss.data(),nullptr,nullptr,nullptr,currentPath.c_str()));
  heldFd=scopes[1].file.held;assert(heldFd>=0);
  iq4_new_raw_node_event_55(node.data());
 }
 expectReceiptLockBusy=false;assert(enter());leave();
 assert(iq4_new_raw_active_55()&&fcntl(heldFd,F_GETFD)>=0);
 requested.format=2;put(cm,0x2330,uint32_t(77));put(payload,0xb8,uint32_t(77));de_submits=de_policies=0;
 capture(4);const uint64_t fresh=entries[0].serial;assert(fresh>old);
 finishScope(scopes[1],true);cancel_admission156(0,old);
 assert(enter());assert(entries[0].serial==fresh&&entries[0].state==1&&entries[0].files[1].held<0);leave();
 assert(fcntl(heldFd,F_GETFD)<0&&errno==EBADF&&!access(currentPath.c_str(),F_OK));cleanup();
 // Native rejection after a consumer acquired the ticket may invalidate it,
 // but must not close that consumer's owned descriptors underneath it.
 init();requested.sd_mode=0;queueThrows=true;static Iq4NewRawTicket55 owned{};
 enqueueHook156=[] {iq4_new_raw_refs_55(pool.data(),node.data(),4);assert(store(4));owned=acquire(4,4);};
 bool threw=false;try{capture(4);}catch(int e){assert(e==74);threw=true;}
 enqueueHook156=nullptr;assert(threw&&owned.serial&&iq4_new_raw_active_55()==1);
 assert(bySerial(owned.serial)->state==5&&bySerial(owned.serial)->files[1].held>=0);
 unsigned deleted=removes;assert(iq4_new_raw_end_55(owned,1)==IQ4_NEW_RAW_KEPT55&&removes==deleted&&!access(currentPath.c_str(),F_OK));cleanup();
 // A stale pre-enqueue epoch/barrier cannot reserve or publish a new slot.
 init();unsigned slot=Count;assert(inspect(uintptr_t(pool.data()),uintptr_t(node.data()),id));
 const uint64_t stale=node_epoch157(id.node,true);invalidate(id.node);
 assert(!stage_admission156(id,requested,snap,stale,slot));
 assert(!stage_admission156(id,requested,snap,0,slot));
 assert(!iq4_new_raw_active_55());cleanup();
 init();invalidateDuringPolicy156=true;unsigned native_before_invalid=enqueues;
 capture(4);invalidateDuringPolicy156=false;
 assert(enqueues==native_before_invalid+1&&!iq4_new_raw_active_55()&&!de_submits&&!de_policies);cleanup();
 puts("PASS admission156 lifecycle: bounded concurrent reservation, overflow, pending invalidation, stale completion/cancel and owned-ticket rejection");
}
static void completion_tests130(){
 // A one-shot route callback must survive a real competing receipt owner.
 // Cover both formats and all card combinations, then perform real file
 // retirement only after every required publication is acknowledged.
 for(unsigned format:{1u,2u})for(unsigned mask:{2u,4u,6u}){
  init();requested.format=format;requested.sd_mode=0;nativeflags=mask;
  std::memcpy(node.data()+0x25,"CAPTURE",8);
  iq4_new_raw_enqueue_55(pool.data(),node.data(),cm.data());
  {ReceiptOwner130 other;iq4_new_raw_refs_55(pool.data(),node.data(),uint8_t(mask));}
  for(unsigned card:{2u,4u})if(mask&card)assert(store(card));
  auto t=acquire(mask,mask);assert(iq4_new_raw_publication_55(t,mask));
  assert(iq4_new_raw_end_55(t,1)==(format==1?IQ4_NEW_RAW_OK55:IQ4_NEW_RAW_KEPT55));
  assert(!iq4_new_raw_active_55()&&iq4_new_raw_settings_enter_55());iq4_new_raw_settings_leave_55();
  for(unsigned card:{2u,4u})if(mask&card){std::string p=rootDir+(card==2?"/xqd/":"/sd/")+"CAPTURE.IIQ";
   assert((access(p.c_str(),F_OK)==0)==(format==2));}
  cleanup();
 }
 // Hold the receipt lock through the complete native write. Both writer
 // admission and its file-completion handoff must remain nonblocking/lossless.
 for(unsigned mask:{2u,4u,6u}){
  init();requested.sd_mode=0;capture(mask);
  {ReceiptOwner130 other;for(unsigned card:{2u,4u})if(mask&card)assert(store(card));}
  auto t=acquire(mask,mask);assert(iq4_new_raw_publication_55(t,mask));
  assert(iq4_new_raw_end_55(t,1)==IQ4_NEW_RAW_OK55&&!iq4_new_raw_active_55());cleanup();
 }
 // Delayed completion after a definite native failure retires only tracking
 // descriptors; RAW remains and settings are no longer blocked.
 for(unsigned card:{2u,4u}){
  init();requested.sd_mode=0;capture(card);failAfterClose=1;
  {ReceiptOwner130 other;assert(!store(card));}
  assert(iq4_new_raw_settings_enter_55());iq4_new_raw_settings_leave_55();
  assert(!iq4_new_raw_active_55()&&!access(currentPath.c_str(),F_OK));cleanup();
 }
 // Reusing the same native node cannot attach an old completed file to the
 // next photo, nor clear its new receipt. The original file is still present.
 init();requested.sd_mode=0;capture(2);Scope&s=scopes[0];
 assert(beginScope(s,uintptr_t(xqd.data()),uintptr_t(node.data()),Xqd,uintptr_t(fsx.data())));
 currentPath=rootDir+"/xqd/CAPTURE.IIQ";
 assert(iq4_new_raw_original_xqd_store_55(xqd.data(),node.data(),currentPath.c_str()));
 const int oldfd=s.file.held;
 iq4_new_raw_node_event_55(node.data());
 assert(iq4_new_raw_active_55()); // The actual in-flight file owner still counts.
 put(cm,0x2330,uint32_t(77));put(payload,0xb8,uint32_t(77));
 requested.format=2;de_submits=de_policies=0;capture(2);
 {ReceiptOwner130 other;finishScope(s,true);assert(fcntl(oldfd,F_GETFD)>=0);}
 auto t=acquire(2);assert(fcntl(oldfd,F_GETFD)<0&&errno==EBADF);
 assert(iq4_new_raw_publication_55(t,2)&&iq4_new_raw_end_55(t,1)==IQ4_NEW_RAW_KEPT55);
 assert(!iq4_new_raw_active_55()&&!access(currentPath.c_str(),F_OK));cleanup();
 // No live Entry remains after invalidation, but the existing JPEG worker
 // must still drain a completed file mailbox and release its descriptors.
 init();requested.sd_mode=0;capture(4);Scope&ss=scopes[1];
 assert(beginScope(ss,uintptr_t(sd.data()),uintptr_t(node.data()),Sd,uintptr_t(fss.data())));
 currentPath=rootDir+"/sd/CAPTURE.IIQ";
 assert(iq4_new_raw_original_sd_store_55(sd.data(),node.data(),fss.data(),nullptr,nullptr,nullptr,currentPath.c_str()));
 const int sdFd=ss.file.held;iq4_new_raw_node_event_55(node.data());
 {ReceiptOwner130 other;finishScope(ss,true);}
 assert(iq4_new_raw_active_55());iq4_new_raw_sd_pending_118(uintptr_t(ifm110.data()));
 assert(!iq4_new_raw_active_55()&&fcntl(sdFd,F_GETFD)<0&&errno==EBADF);
 assert(!access(currentPath.c_str(),F_OK));cleanup();
 puts("PASS completion130: contended route and write callbacks, two cards, complete publication, failed writes, node reuse and deferred FD cleanup");
}
static void lut_snapshot_tests133(){
 init();unsigned error=0;auto*m=iq4_cube_parse_133(lut_invert133,sizeof lut_invert133-1,&error);assert(m&&!error&&iq4_lut_install_133(m));
 capture(2);Iq4NewRawPolicy55 frozen{};assert(iq4_new_raw_policy_55(uintptr_t(node.data()),3,&frozen)&&frozen.lut&&tetherPolicy.lut==frozen.lut);
 m=iq4_cube_parse_133(lut_identity133,sizeof lut_identity133-1,&error);assert(m&&iq4_lut_install_133(m));
 iq4_lut_set_mode_133(0);uint8_t in[3]={3,85,197},out[3];assert(iq4_lut_rgb_133(frozen.lut,in,out,1,1,nullptr)&&out[0]==252);
 assert(store(2));requested=frozen;auto ticket=acquire(2);assert(ticket.serial);assert(iq4_new_raw_end_55(ticket,0)==IQ4_NEW_RAW_KEPT55);
 assert(!iq4_lut_retain_133(frozen.lut));cleanup();
 puts("PASS capture LUT: same card/tether snapshot, survives replacement, released on exact receipt retirement");
}
static void grain_snapshot_tests143(){
 init();assert(iq4_grain_set_143(0,2));capture(2);
 Iq4NewRawPolicy55 frozen{};assert(iq4_new_raw_policy_55(uintptr_t(node.data()),3,&frozen));
 assert((frozen.grain&3)==2&&tetherPolicy.grain==frozen.grain);
 assert(iq4_grain_set_143(0,3)&&store(2));requested=frozen;
 auto wrong=frozen;wrong.grain^=uint64_t(1)<<32;Iq4NewRawTicket55 bad{};
 assert(!iq4_new_raw_acquire_55(uintptr_t(node.data()),3,&wrong,2,2,&bad));
 auto ticket=acquire(2);assert(ticket.serial&&iq4_new_raw_publication_55(ticket,2)&&iq4_new_raw_end_55(ticket,1)==1);
 assert(iq4_grain_set_143(0,0));cleanup();
 puts("PASS grain receipt: captured seed/settings shared with tether; later menu and mismatched seed excluded");
}
static void glow_snapshot_tests142(){
 init();iq4_glow_set_142(0,1);const auto config=iq4_glow_capture_142();capture(2);
 Iq4NewRawPolicy55 frozen{};assert(iq4_new_raw_policy_55(uintptr_t(node.data()),3,&frozen));
 assert(frozen.glow==config&&tetherPolicy.glow==config);
 iq4_glow_set_142(0,2);assert(store(2));requested=frozen;
 auto ticket=acquire(2);assert(ticket.serial);assert(iq4_new_raw_end_55(ticket,0)==IQ4_NEW_RAW_KEPT55);
 iq4_glow_set_142(0,0);cleanup();
 puts("PASS glow snapshot: card/tether share captured word despite later mode change");
}
int main(int argc,char**argv){
 if(argc==2){if(!std::strcmp(argv[1],"admission_contention156")){admission_contention_tests156();return 0;}
  if(!std::strcmp(argv[1],"admission_lifecycle156")){admission_lifecycle_tests156();return 0;}
  if(!std::strcmp(argv[1],"retry_contention155")){retry_contention_tests155();return 0;}
  if(!std::strcmp(argv[1],"sd_notify_contention155")){sd_notify_contention_tests155();return 0;}return 2;}
 late_writer_tests157();route_tests157();acquire_race157();
 admission_contention_tests156();admission_lifecycle_tests156();retry_contention_tests155();sd_notify_contention_tests155();grain_snapshot_tests143();glow_snapshot_tests142();lut_snapshot_tests133();completion_tests130();sd_pending_tests118();snapshot_tests114();crop_policy_tests112();cardless_settings_tests110();capture_date_tests();standby_receipt_tests();standby_contention_tests();perspective_tests();
 // The card retirement mutex may be held by its worker when an ordinary
 // capture is queued. It must not suppress the independent tether policy.
 for(unsigned fmt:{1u,2u}){
  init();requested.format=fmt;const unsigned sent=tether_admits,before=enqueues;
  expectReceiptLockBusy=true;assert(enter());capture(2);leave();expectReceiptLockBusy=false;
  assert(tether_admits==sent+1&&enqueues==before+1&&policyCalls==1);
  assert(standbyReceipts==1&&iq4_new_raw_active_55()==1&&de_submits==1);cleanup();
 }

 // Positively ordinary photographs with unavailable/throwing policy remain
 // classified and blocked, rather than accidentally transmitting native RAW.
 for(unsigned failed=0;failed<3;++failed){
  init();if(failed==0)policyReturn=0;else if(failed==1)policyThrows=1;else requested.size=3;
  const unsigned blocked=tether_blocked;capture(2);
  assert(tether_blocked==blocked+1&&!iq4_new_raw_active_55());cleanup();
 }
 // Additive policy notification: exact original policy call once, after submit,
 // before original enqueue; no new acquisition, format change or deletion.
 for(unsigned fmt=0;fmt<3;++fmt){init();requested.format=fmt;requested.size=0;unsigned before=enqueues;capture(2);
  assert(enqueues==before+1&&de_submits==1&&de_policies==1&&policyAtEnqueue==1&&policyCalls==1&&de_expected==(fmt?1u:0u));cleanup();}
 init();requested.format=2;requested.size=1;capture(2);assert(de_policies==1&&!de_expected&&policyCalls==1&&!iq4_new_raw_active_55());cleanup();
 init();requested.format=2;requested.size=2;capture(2);assert(de_policies==1&&de_expected&&policyCalls==1&&iq4_new_raw_active_55()==1);cleanup();
 init();requested.format=2;requested.size=3;capture(2);assert(de_policies==1&&!de_expected&&policyCalls==1&&!iq4_new_raw_active_55());cleanup();
 init();requested.size=0;policyReturn=0;capture(2);assert(de_policies==1&&!de_expected&&policyCalls==1&&!iq4_new_raw_active_55());cleanup();
 init();requested.size=0;policyThrows=1;capture(2);assert(de_policies==1&&!de_expected&&policyCalls==1&&!iq4_new_raw_active_55());cleanup();
 init();requested.size=0;requested.generation=0;capture(2);assert(de_policies==1&&!de_expected&&policyCalls==1&&!iq4_new_raw_active_55());cleanup();
 init();requested.size=0;uint64_t serialBefore=nextSerial;nextSerial=UINT64_MAX;capture(2);
 assert(de_policies==1&&!de_expected&&policyCalls==1&&!iq4_new_raw_active_55());nextSerial=serialBefore;cleanup();
 init();requested.size=0;const auto occupied=node_epoch157(uintptr_t(node.data())+8,true);for(auto&e:entries){e.state=2;e.epoch=occupied;e.serial=++nextSerial;e.id.node=uintptr_t(node.data())+8;__atomic_add_fetch(&active,1,__ATOMIC_RELEASE);__atomic_store_n(&admissions156[&e-entries].phase,Live156,__ATOMIC_SEQ_CST);}
 capture(2);assert(de_policies==1&&!de_expected&&policyCalls==1&&iq4_new_raw_active_55()==Count);cleanup();
 init();requested.size=0;policyCallbackThrows=true;unsigned enqueueBefore=enqueues;capture(2);
 assert(enqueues==enqueueBefore+1&&policyAtEnqueue==1&&de_expected==1&&policyCalls==1&&iq4_new_raw_active_55()==1);cleanup();
 init();requested.size=0;queueThrows=true;bool thrownPolicy=false;try{capture(2);}catch(int e){thrownPolicy=e==74;}
 assert(thrownPolicy&&policyAtEnqueue==1&&de_expected==1&&policyCalls==1&&de_invalidations==1&&!iq4_new_raw_active_55());cleanup();
 init();requested.size=0;put(cm,0x2708,uint8_t(1));capture(2);assert(!de_policies&&!policyCalls&&de_invalidations==1);cleanup();
 init();uint32_t observed=99;assert(iq4_de_capture_read_74(uintptr_t(cm.data())+0x2330,&observed,4)==1&&observed==0);assert(!iq4_de_capture_read_74(0,&observed,4)&&!iq4_de_capture_read_74(uintptr_t(cm.data()),&observed,0)&&!iq4_de_capture_read_74(uintptr_t(cm.data()),&observed,257)&&!iq4_de_capture_read_74(UINTPTR_MAX-2,&observed,4)&&!iq4_de_capture_read_74(uintptr_t(cm.data()),nullptr,4));cleanup();
 init();requested.format=0;capture(2);assert(de_submits==1&&de_at_enqueue==1&&de_number==0&&!iq4_new_raw_active_55());cleanup();
 init();requested.format=0;put(cm,0x2330,uint32_t(UINT32_MAX));put(payload,0xb8,uint32_t(UINT32_MAX));capture(2);assert(de_submits==1&&de_number==UINT32_MAX&&!iq4_new_raw_active_55());cleanup();
 init();requested.format=0;queueThrows=true;bool thrown=false;try{capture(2);}catch(int e){thrown=e==74;}assert(thrown&&de_submits==1&&de_at_enqueue==1&&de_invalidations==1&&!iq4_new_raw_active_55());cleanup();
 init();capture(4);assert(store(4));auto t=acquire(4,4);assert(iq4_new_raw_publication_55(t,4)&&iq4_new_raw_end_55(t,1)==1&&access(currentPath.c_str(),F_OK));cleanup();
 init();capture(6);assert(store(2)&&store(4));t=acquire(6,6);assert(iq4_new_raw_publication_55(t,2)&&iq4_new_raw_end_55(t,1)==2&&!access(currentPath.c_str(),F_OK));cleanup();
 init();capture(6);assert(store(2)&&store(4));t=acquire(6,6);assert(iq4_new_raw_publication_55(t,6)&&iq4_new_raw_end_55(t,1)==1);cleanup();
 init();capture(2);assert(store(2));t=acquire(2);assert(!iq4_new_raw_publication_55(t,4));assert(iq4_new_raw_publication_55(t,2));leaseBusy=1;assert(iq4_new_raw_end_55(t,1)==2&&!access(currentPath.c_str(),F_OK));cleanup();
 init();capture(2);assert(store(2));t=acquire(2);assert(iq4_new_raw_publication_55(t,2));assert(iq4_new_raw_end_55(t,0)==2&&!access(currentPath.c_str(),F_OK));cleanup();
 init();capture(2);assert(store(2));t=acquire(2);assert(iq4_new_raw_publication_55(t,2));denyRename=1;assert(iq4_new_raw_end_55(t,1)==2&&!access(currentPath.c_str(),F_OK));cleanup();
 init();capture(2);assert(store(2));t=acquire(2);assert(iq4_new_raw_publication_55(t,2));raceRename=1;assert(iq4_new_raw_end_55(t,1)==-1);int f=open(currentPath.c_str(),O_RDONLY);char foreign[7];assert(f>=0&&read(f,foreign,7)==7&&!std::memcmp(foreign,"foreign",7)&&!close(f));cleanup();
 init();capture(2);assert(store(2));t=acquire(2);iq4_new_raw_node_event_55(node.data());assert(!iq4_new_raw_publication_55(t,2)&&iq4_new_raw_end_55(t,1)==2);cleanup();
 init();capture(2);assert(store(2));Iq4NewRawTicket55 no{};Iq4NewRawPolicy55 other=requested;other.generation++;assert(!iq4_new_raw_acquire_55(uintptr_t(node.data()),3,&other,2,2,&no)&&!no.serial);cleanup();
 init();capture(2);currentPath=rootDir+"/xqd/CAPTURE.IIQ";f=open(currentPath.c_str(),O_WRONLY|O_CREAT|O_EXCL,0600);assert(f>=0&&write(f,"oldraw",6)==6&&!close(f));assert(!store(2));f=open(currentPath.c_str(),O_RDONLY);assert(read(f,foreign,6)==6&&!std::memcmp(foreign,"oldraw",6)&&!close(f));assert(!iq4_new_raw_active_55());cleanup();
 init();capture(2);assert(store(2));t=acquire(2);assert(iq4_new_raw_publication_55(t,2));lockAfterCatalog=1;unsigned oldRemoves=removes;assert(iq4_new_raw_end_55(t,1)==IQ4_NEW_RAW_BUSY154&&iq4_new_raw_active_55()==1&&removes==oldRemoves+1);leave();assert(iq4_new_raw_end_55(t,1)==1&&!iq4_new_raw_active_55()&&removes==oldRemoves+1);cleanup();
 init();capture(2);closeFailure=1;assert(store(2));assert(!iq4_new_raw_active_55());cleanup();
 init();capture(2);failAfterClose=1;assert(!store(2)&&!iq4_new_raw_active_55());cleanup();
 for(unsigned flag=0;flag<5;++flag){init();if(flag==0)put(cm,0x2708,uint8_t(1));if(flag==1)put(production,0x1a0,uint8_t(1));if(flag==2)put(production,0x1488,uint32_t(1));if(flag==3)put(cm,0xc08,uint8_t(1));if(flag==4){put(cm,0x26fc,uint32_t(6));put(payload,0x484,uint32_t(6));}unsigned before=enqueues;capture(2);assert(enqueues==before+1&&!iq4_new_raw_active_55()&&!de_submits&&de_invalidations==1);cleanup();}
 // A concurrent capture can own the receipt mutex at each finalization boundary.
 init();requested.format=2;capture(2);assert(store(2));t=acquire(2);assert(enter());
 assert(iq4_new_raw_publication_55(t,2)==IQ4_NEW_RAW_BUSY154);
 assert(iq4_new_raw_end_55(t,1)==IQ4_NEW_RAW_BUSY154);leave();
 assert(iq4_new_raw_active_55()==1&&iq4_new_raw_publication_55(t,2)==1);
 assert(iq4_new_raw_end_55(t,1)==IQ4_NEW_RAW_KEPT55&&!iq4_new_raw_active_55());cleanup();
 init();requested.format=2;capture(2);assert(iq4_new_raw_active_55()==1);assert(store(2));Iq4NewRawPolicy55 captured{};assert(iq4_new_raw_policy_55(uintptr_t(node.data()),3,&captured)==1&&captured.format==2);t=acquire(2);assert(iq4_new_raw_publication_55(t,2)&&iq4_new_raw_end_55(t,1)==2&&!access(currentPath.c_str(),F_OK)&&!iq4_new_raw_active_55());cleanup();
 // Generic captures use normal mode. Archive needs its own per-serial
 // acknowledgement before cleanup, even if both destinations published.
 init();requested.sd_mode=4;capture(2);assert(store(2));t=acquire(2,6);
 assert(iq4_new_raw_publication_55(t,6)&&iq4_new_raw_end_55(t,1)==IQ4_NEW_RAW_KEPT55);
 assert(!access(currentPath.c_str(),F_OK));cleanup();
 init();requested.sd_mode=4;capture(2);assert(store(2));unsigned beforeBackup=backupEnqueues;iq4_new_raw_backup_enqueue_55((void*)0xabc000,3);assert(backupEnqueues==beforeBackup&&iq4_new_raw_backup_suppressed_55(uintptr_t(node.data()),3)==1);t=acquire(2,6);assert(iq4_new_raw_publication_55(t,6)&&iq4_new_raw_end_55(t,1)==1);cleanup();
 for(unsigned change=0;change<4;++change){
  init();requested.sd_mode=4;capture(2);assert(store(2));beforeBackup=backupEnqueues;
  if(change==0)put(payload,0x490,uint8_t(1));
  if(change==1)put(payload,0x484,uint32_t(5));
  if(change==2)put(payload,0xb8,uint32_t(7));
  if(change==3)put(node,0xd8,uint32_t(4));
  iq4_new_raw_backup_enqueue_55((void*)0xabc000,3);
  assert(backupEnqueues==beforeBackup+1&&!iq4_new_raw_backup_suppressed_55(uintptr_t(node.data()),3));
  assert(!access(currentPath.c_str(),F_OK));cleanup();
 }
 init();requested.sd_mode=4;capture(2);assert(store(2));backupBusy=1;beforeBackup=backupEnqueues;iq4_new_raw_backup_enqueue_55((void*)0xabc000,3);assert(backupEnqueues==beforeBackup+1&&!iq4_new_raw_backup_suppressed_55(uintptr_t(node.data()),3));cleanup();
 init();requested.sd_mode=4;capture(2);assert(store(2));beforeBackup=backupEnqueues;iq4_new_raw_backup_enqueue_55((void*)0xdef000,3);assert(backupEnqueues==beforeBackup+1);cleanup();
 init();requested.sd_mode=4;capture(2);assert(store(2));nativeflags=6;beforeBackup=backupEnqueues;iq4_new_raw_backup_enqueue_55((void*)0xabc000,3);assert(backupEnqueues==beforeBackup+1&&!iq4_new_raw_acquire_55(uintptr_t(node.data()),3,&requested,6,6,&no));cleanup();
 init();requested.sd_mode=4;requested.format=2;capture(2);beforeBackup=backupEnqueues;iq4_new_raw_backup_enqueue_55((void*)0xabc000,3);assert(backupEnqueues==beforeBackup+1);cleanup();
 init();policyThrows=1;unsigned beforeQueue=enqueues;capture(2);assert(enqueues==beforeQueue+1&&!iq4_new_raw_active_55()&&de_submits==1);cleanup();
 init();assert(iq4_new_raw_settings_enter_55());assert(!iq4_new_raw_settings_enter_55());iq4_new_raw_settings_leave_55();capture(2);assert(iq4_new_raw_active_55()==1&&!iq4_new_raw_settings_enter_55());iq4_new_raw_node_event_55(node.data());assert(iq4_new_raw_settings_enter_55());iq4_new_raw_settings_leave_55();cleanup();
 // Immediate Replay can hold the original IFM render mutex across more
 // than one stock 15-attempt pass. An unpublished ticket remains retryable
 // without losing the exact open inode needed for JPEG-only retirement.
 for(unsigned fmt:{1u,2u}){init();requested.format=fmt;requested.size=0;capture(2);assert(store(2));
  t=acquire(2);const uint64_t serial=t.serial;const unsigned before=removes;struct stat original{};assert(!stat(currentPath.c_str(),&original));
  for(unsigned attempt=0;attempt<20;++attempt){assert(iq4_new_raw_retry_55(t)==1&&iq4_new_raw_active_55()==1&&removes==before);
   Iq4NewRawPolicy55 saved{};assert(iq4_new_raw_policy_55(uintptr_t(node.data()),3,&saved)==1&&saved.format==fmt&&!saved.jpeg_mask&&!saved.raw_mask);
   assert(!iq4_new_raw_publication_55(t,2));struct stat still{};assert(!stat(currentPath.c_str(),&still)&&still.st_ino==original.st_ino&&still.st_size==original.st_size);
   t=acquire(2);assert(t.serial==serial);
  }
  assert(iq4_new_raw_publication_55(t,2)&&!iq4_new_raw_retry_55(t));
  assert(iq4_new_raw_end_55(t,1)==(fmt==1?IQ4_NEW_RAW_OK55:IQ4_NEW_RAW_KEPT55));
  assert((access(currentPath.c_str(),F_OK)!=0)==(fmt==1));cleanup();
 }
 // Replay busy can straddle a card-presence change. A later card may join,
 // but no retry may lose a destination already promised for this serial.
 for(unsigned fmt:{1u,2u})for(unsigned first:{2u,4u,6u})for(unsigned missing:{2u,4u}){
  init();requested.format=fmt;requested.sd_mode=2;capture(2);assert(store(2));
  t=acquire(2,first);const uint64_t serial=t.serial;const unsigned before=removes;
  assert(iq4_new_raw_retry_55(t)==1);
  t=acquire(2,6);assert(t.serial==serial&&iq4_new_raw_retry_55(t)==1);
  Iq4NewRawTicket55 refused{};
  assert(!iq4_new_raw_acquire_55(uintptr_t(node.data()),3,&requested,2,6u^missing,&refused));
  assert(!refused.serial&&removes==before&&!access(currentPath.c_str(),F_OK));
  t=acquire(2,6);assert(t.serial==serial&&iq4_new_raw_publication_55(t,6));
  assert(iq4_new_raw_end_55(t,1)==(fmt==1?IQ4_NEW_RAW_OK55:IQ4_NEW_RAW_KEPT55));
  assert(removes==before+(fmt==1));cleanup();
 }
 init();requested.size=0;capture(6);assert(store(2)&&store(4));t=acquire(6,6);const unsigned beforePartial=removes;
 assert(iq4_new_raw_publication_55(t,2)&&!iq4_new_raw_retry_55(t)&&iq4_new_raw_end_55(t,0)==IQ4_NEW_RAW_KEPT55);
 assert(removes==beforePartial&&!access((rootDir+"/xqd/CAPTURE.IIQ").c_str(),F_OK)&&!access((rootDir+"/sd/CAPTURE.IIQ").c_str(),F_OK));cleanup();
 for(unsigned conflict=0;conflict<6;++conflict){init();requested.size=0;capture(2);assert(store(2));t=acquire(2);const unsigned before=removes;
  if(conflict==0)identityMismatch=1;
  if(conflict==1)put(node,0xd8,uint32_t(4));
  if(conflict==2)put(payload,0xb8,uint32_t(1));
  if(conflict==3)nativeflags=0;
  if(conflict==4)iq4_new_raw_node_event_55(node.data());
  if(conflict==5)assert(enter());
  assert(iq4_new_raw_retry_55(t)==(conflict==5?IQ4_NEW_RAW_BUSY154:0)&&removes==before&&!access(currentPath.c_str(),F_OK));
  if(conflict==5)leave();assert(iq4_new_raw_end_55(t,0)==IQ4_NEW_RAW_KEPT55&&removes==before);cleanup();
 }
 // Native 24MP changes only the frozen render choice. JPEG-only still needs
 // the exact successful RAW writes and the complete planned publication.
 for(unsigned fmt:{1u,2u})for(unsigned outcome=0;outcome<3;++outcome){
  init();requested.format=fmt;requested.size=2;capture(6);assert(store(2)&&store(4));
  Iq4NewRawPolicy55 saved{};assert(iq4_new_raw_policy_55(uintptr_t(node.data()),3,&saved)==1&&saved.size==2);
  Iq4NewRawPolicy55 wrong=saved;wrong.size=1;Iq4NewRawTicket55 refused{};
  assert(!iq4_new_raw_acquire_55(uintptr_t(node.data()),3,&wrong,6,6,&refused)&&!refused.serial);
  t=acquire(6,6);const unsigned before=removes;
  assert(iq4_new_raw_publication_55(t,outcome==1?2:6));
  assert(iq4_new_raw_end_55(t,outcome==2?0:1)==
         (fmt==1&&outcome==0?IQ4_NEW_RAW_OK55:IQ4_NEW_RAW_KEPT55));
  const bool deleted=fmt==1&&outcome==0;
  assert(removes==before+(deleted?2u:0u));
  assert((access((rootDir+"/xqd/CAPTURE.IIQ").c_str(),F_OK)!=0)==deleted);
  assert((access((rootDir+"/sd/CAPTURE.IIQ").c_str(),F_OK)!=0)==deleted);cleanup();
 }
 std::printf("PASS %u focused groups; actual host inode/files, native objects/ABI/pixel/JPEG data are fixtures; camera not accessed\n",groups);
}
