/* 74: exact 61 ordinary JPEG/storage owner plus an isolated two-shot observer.
 * Extra JPEG writes borrow each ordinary output lease; they never own another
 * card request or contribute to the original receipt publication mask. */
#include "../f3_stock_jpeg_xqd_01/stock.h"
#include "../jpeg_pair_delete_61/pair.h"
#include "../f3_stock_jpeg_xqd_01/settings.h"
#include "../jpeg_binding_fix_57/stock_pins_57.h"
#include "../power_policy_117/native.h"
#include "../jpeg_4k_rollback_61/size.h"
#include "../double_exposure_74/core.h"
#include "../double_exposure_gallery_77/gallery.h"
#include "replay_pins.h"
#include "../f3_stock_half_export_01/quality.h"
#include "../native_runtime_01/self_read.h"
#include "../stock_storage_router_55/router.h"
#include "../stock_storage_router_55/settings.h"
#include "../stock_storage_router_55/plan.h"
#include "../stock_storage_router_55/backend.h"
#include "../stock_storage_router_55/gallery_lease.h"
#include "../stock_storage_router_55/status.h"
#include "../power_diagnostics_116/activity.h"
#include "../power_policy_117/runtime.h"
#include "../f4_native_source_02/native_calls.h"
#include "../stock_storage_router_55/router_pins_55.h"
#include "../stock_jpeg_gallery_55/gallery.h"
#include "../stock_new_raw_receipt_55/receipt.h"
#include "../capture_mode_coupling_79/policy.h"
#include <string.h>
#include "capacity.h"
#include "../jpeg_8k_80/size_settings.h"
#include "../double_exposure_mix_74/mix.h"
#include "../jpeg_8k_80/render.h"
#include "../tether_jpeg_97/share146.h"
#include <stdlib.h>
#include "../perspective_90/capture.h"
#include "../perspective_90/resample.h"
#include "../jpeg_metadata_97/metadata.h"
#include "../jpeg_crop_112/settings.h"
#include "../jpeg_crop_112/crop.h"
#include "../cube_lut_133/lut.h"
#include "../halation_142/glow.h"
#include "../film_grain_143/grain.h"
#include "../../../src/display/ratio_mask_menu.h"
struct Binding {uintptr_t task,group[2],fs[2],power[2],ifm;uint32_t native_out,source,extra_out,sd_source;uintptr_t viewmodel;};
static Binding binding;
static uint32_t bound,destination=10,active,job_destination=10,held,catalog_epoch;
/* DVFS startup belongs to the original JPEG thread, independently of whether
 * the optional card/gallery/settings extension binds successfully. The native
 * constructor publishes this task identity only after normal completion. */
static uintptr_t dvfs_task117;
static uint32_t dvfs_startup_dispatched117;
extern "C" int iq4_capacity_storage_binding_70(uintptr_t*vm,uintptr_t*sd,uintptr_t*xqd){
 if(!vm||!sd||!xqd||!__atomic_load_n(&bound,__ATOMIC_ACQUIRE))return 0;
 *vm=binding.viewmodel;*sd=binding.group[0];*xqd=binding.group[1];return 1;
}
/* Published only around an admitted card JPEG render. Replay's two UI cancel
 * sites may observe this scalar; they never inspect worker-owned snapshots. */
static uintptr_t replay_protected_ifm120;
static unsigned replay_admission_lock120;
static uint64_t job_thread;
static uint32_t source_card=11,format_choice,size_choice,crop_choice,policy_generation=1,receipt_bound;
static uint32_t format_uncertain157;
static uintptr_t native_sequence;
static Iq4NewRawTicket55 raw_ticket;
static uint64_t gallery_reservation157;
static Iq4NewRawOwner157 job_owner157;
static char job_base157[33];
static Iq4NewRawPolicy55 job_policy;
static Iq4NewRawSnapshot114 job_snapshot;
static void pc_job_report114(unsigned value){
 if(job_snapshot.status_id)iq4_pc_photo_report_114(job_snapshot.status_id,value);
}
static uintptr_t job_node;static uint32_t job_index;
static uint64_t last_failure;
static int own_job();
static struct PendingScope55 {uintptr_t node;uint32_t index,active,applied;uint64_t tid;uintptr_t catalog;} pending_scope;
static void failure(uint32_t stage,uint32_t detail){uint64_t empty=0;
 const uint32_t mode=stage>=IQ4_JPEG_FAILURE_8K_SOURCE55&&stage<=IQ4_JPEG_FAILURE_8K_RENDER55&&
  job_policy.size==2&&own_job()?job_policy.size:0;
 (void)__atomic_compare_exchange_n(&last_failure,&empty,((uint64_t)mode<<56)|((uint64_t)stage<<32)|detail,0,__ATOMIC_RELEASE,__ATOMIC_RELAXED);}
extern "C" int iq4_stock_jpeg_last_failure_mode_80(uint32_t*stage,uint32_t*detail,uint32_t*mode){
 if(!stage||!detail||!mode||!__atomic_load_n(&bound,__ATOMIC_ACQUIRE))return 0;
 const uint64_t value=__atomic_load_n(&last_failure,__ATOMIC_ACQUIRE);
 *stage=(uint32_t)(value>>32)&0xffffffu;*detail=(uint32_t)value;*mode=(uint32_t)(value>>56);return 1;
}
extern "C" int iq4_stock_jpeg_last_failure_55(uint32_t*stage,uint32_t*detail){
 uint32_t mode;return iq4_stock_jpeg_last_failure_mode_80(stage,detail,&mode);
}
static struct DeleteScope55 {uintptr_t node;uint32_t index,active,applied;uint64_t tid;} deleting;
static Iq4StoragePlan55 job_plan;
static uint32_t publishing_card,jpeg_published_mask,job_rgb_seen;
static struct DerivedJob74 {
 Iq4DeCapture74 capture;Iq4DeOutcome74 outcome;
 unsigned ready,active,observed;uint8_t*jpeg;uint32_t bytes;char base[9];
} derived74;
/* An uncertain extra file affects only future extra publication, not a
 * known successful ordinary photo. No extra card lease can escape this owner. */
static uint32_t derived_hold74;
#ifdef IQ4_STOCK_JPEG_TEST
extern "C" void*iq4_de_test_allocate_74(size_t);
#endif
static void*derived_allocate74(size_t bytes){
#ifdef IQ4_STOCK_JPEG_TEST
 return iq4_de_test_allocate_74(bytes);
#else
 return malloc(bytes);
#endif
}
static bool failure_pending157;
static void derived_failed157(int verified=-2){
 if(!job_owner157.serial||!job_node)return;
 try{
  const int owner=verified==-2?iq4_new_raw_owner_current_157(job_node,job_index,&job_owner157):verified;
  // Keep a failed admission with this serial until the normal terminal
  // path can recheck it. Never cancel a later photo that reused the node.
  failure_pending157=owner<0;
  if(owner==1)
   iq4_de_capture_failed_157(job_node,job_index,job_owner157.number);
 }catch(...){__atomic_store_n(&derived_hold74,1,__ATOMIC_RELEASE);}
}
static void derived_finish74(int original_ok){
 if(derived74.ready&&!original_ok)derived_failed157();
 derived74.ready=0;
 if(!derived74.active)return;
 derived74.active=0;
 free(derived74.jpeg);derived74.jpeg=nullptr;derived74.bytes=0;
 try{iq4_de_capture_end_worker_74(&derived74.capture,original_ok,&derived74.outcome);}
 catch(...){__atomic_store_n(&derived_hold74,1,__ATOMIC_RELEASE);}
}
static struct GalleryLease55 {uint32_t state,card,owned,exclusive;uint64_t tid;} gallery_lease;
static uint32_t maintenance_cards100,rescan_cards100;
static uint32_t frozen_card100; /* active==3 is held only by this formatter */
static uint64_t gallery_worker100;
static uint32_t card_bit100(uint32_t card){return card==10?1u:card==11?2u:0u;}
static int maintenance100(uint32_t card){return (__atomic_load_n(&maintenance_cards100,__ATOMIC_ACQUIRE)&card_bit100(card))!=0;}
static int own_job();
static int capture_idle();
static int bind_receipt();
static int receipt_backup_quiet(void*,uintptr_t,uintptr_t,uint32_t);
extern "C" int iq4_new_raw_open_55(const char*,int,unsigned);
extern "C" uintptr_t iq4_stock_delete_lookup_wrapper_55(uintptr_t,uint32_t);
extern "C" int iq4_stock_jpeg_only_gallery_bound_55(void);
extern "C" int iq4_stock_jpeg_probe_mount_01(const char*,int(*)(void));
static uint32_t probe_card;
static const char client_name[]="Iq4StockJpegXQD01";
static const char sd_source_name[]="Iq4StorageSourceSD55";
#ifdef IQ4_STOCK_JPEG_TEST
extern "C" uintptr_t iq4_stock_jpeg_test_call(uintptr_t,uintptr_t,uintptr_t,uintptr_t,uintptr_t,uintptr_t,uintptr_t,uintptr_t);
#endif
static uintptr_t call(uintptr_t p,uintptr_t a=0,uintptr_t b=0,uintptr_t c=0,uintptr_t d=0,uintptr_t e=0,uintptr_t f=0,uintptr_t g=0){
#ifdef IQ4_STOCK_JPEG_TEST
 return iq4_stock_jpeg_test_call(p,a,b,c,d,e,f,g);
#else
 return ((uintptr_t(*)(uintptr_t,uintptr_t,uintptr_t,uintptr_t,uintptr_t,uintptr_t,uintptr_t))p)(a,b,c,d,e,f,g);
#endif
}
/* Only the thumbnail selection and zoom UI BL sites use this entry. Leave
 * the IFM command dispatcher, shutdown and original renderer timeouts intact.
 * Native replay requests still run; they wait for the shared renderer instead
 * of aborting a save already in progress. Serialize only the nonwaiting cancel
 * call (4969ec passes wait=0) against admission; never hold this lock while
 * rendering, waiting on a consumer, doing card I/O or running the UI. */
class ReplayAdmissionLock120 {
public:
 ReplayAdmissionLock120(){while(__atomic_exchange_n(&replay_admission_lock120,1,__ATOMIC_ACQUIRE)){} }
 ~ReplayAdmissionLock120(){__atomic_store_n(&replay_admission_lock120,0,__ATOMIC_RELEASE);}
};
extern "C" void iq4_jpeg_replay_cancel_120(uintptr_t ifm){
 ReplayAdmissionLock120 admission;
 if(ifm&&__atomic_load_n(&replay_protected_ifm120,__ATOMIC_ACQUIRE)==ifm)return;
 (void)call(0x4969d4,ifm);
}
class ReplaySaveScope120 {
public:
 explicit ReplaySaveScope120(uintptr_t ifm){ReplayAdmissionLock120 admission;__atomic_store_n(&replay_protected_ifm120,ifm,__ATOMIC_RELEASE);}
 ~ReplaySaveScope120(){ReplayAdmissionLock120 admission;__atomic_store_n(&replay_protected_ifm120,0,__ATOMIC_RELEASE);}
};
static int rd(uintptr_t p,void*out,size_t n){return p>=4096&&n&&p<=UINTPTR_MAX-n&&iq4_native_self_read_01(nullptr,p,out,n)==1;}
static int word(uintptr_t p,uintptr_t*out){uintptr_t q;return rd(p,out,8)&&rd(p,&q,8)&&q==*out;}
static int scalar(uintptr_t p,uint32_t*out){uint32_t q;return rd(p,out,4)&&rd(p,&q,4)&&q==*out;}
static void put(uintptr_t p,uintptr_t v){memcpy((void*)p,&v,8);}
static void put32(uintptr_t p,uint32_t v){memcpy((void*)p,&v,4);}
static int replay_pins77();
static int resource_pins_equal117(uintptr_t va,const void*got,const void*expected,size_t n){
#ifdef IQ4_STOCK_JPEG_TEST
 (void)va;return !memcmp(got,expected,n);
#else
 return iq4_dvfs_native_pin_117(va,got,expected,n);
#endif
}
static int pins(){if(!replay_pins77())return 0;unsigned char data[64];for(const auto&p:StorageRouterPins55)for(size_t off=0;off<p.bytes;off+=sizeof data){size_t n=p.bytes-off;if(n>sizeof data)n=sizeof data;if(!rd(p.va+off,data,n)||!iq4_jpeg8k_normalize_pins_80(p.va+off,data,n)||memcmp(data,p.data+off,n))return 0;}for(const auto&p:StockHalfStockPins57)for(size_t off=0;off<p.bytes;off+=sizeof data){size_t n=p.bytes-off;if(n>sizeof data)n=sizeof data;if(!rd(p.va+off,data,n)||!iq4_jpeg8k_normalize_pins_80(p.va+off,data,n)||!resource_pins_equal117(p.va+off,data,p.data+off,n))return 0;}

#ifndef IQ4_STOCK_JPEG_TEST
 uint32_t opcode;
 const int64_t raw_open_delta=(int64_t)(uintptr_t)iq4_new_raw_open_55-INT64_C(0x825fcc);
 if((raw_open_delta&3)||raw_open_delta<-(INT64_C(1)<<27)||raw_open_delta>=(INT64_C(1)<<27)||!scalar(0x825fcc,&opcode)||
  opcode!=(UINT32_C(0x94000000)|((uint32_t)(raw_open_delta>>2)&0x3ffffff)))return 0;
 const int64_t pending_delta=(int64_t)(uintptr_t)iq4_stock_jpeg_pending_clear_guard_55-INT64_C(0x497630);
 if((pending_delta&3)||pending_delta<-(INT64_C(1)<<27)||pending_delta>=(INT64_C(1)<<27)||!scalar(0x497630,&opcode)||
  opcode!=(UINT32_C(0x94000000)|((uint32_t)(pending_delta>>2)&0x3ffffff)))return 0;
 const int64_t remove_delta=(int64_t)(uintptr_t)iq4_stock_delete_lookup_wrapper_55-INT64_C(0x496f28);
 if((remove_delta&3)||remove_delta<-(INT64_C(1)<<27)||remove_delta>=(INT64_C(1)<<27)||!scalar(0x496f28,&opcode)||
  opcode!=(UINT32_C(0x94000000)|((uint32_t)(remove_delta>>2)&0x3ffffff)))return 0;
#endif
 return 1;
}
static int group_shape(uintptr_t p,uint8_t flag){uintptr_t vt;uint8_t a,b;return word(p,&vt)&&vt==0xbca228&&rd(p+0x13f3,&a,1)&&rd(p+0x13f3,&b,1)&&a==b&&a==flag;}
static int fs_shape(unsigned i,uintptr_t expected){uint8_t row[32];uintptr_t p,vt;uint32_t id,flag;char a[256],b[256];
 if(!rd(0xf55e18+32*i,row,sizeof row))return 0;memcpy(&id,row,4);memcpy(&p,row+16,8);memcpy(&flag,row+24,4);
 const char*root=i?"/run/media/xqdcard/":"/run/media/sdcard/";
 return id==10+i&&flag==2&&p==expected&&word(p,&vt)&&vt==0xd91450&&rd(p+0x15,a,256)&&rd(p+0x15,b,256)&&!memcmp(a,b,256)&&!memcmp(a,root,strlen(root)+1);
}
static int power_shape(unsigned i,uint32_t client,const char*name,int required){uintptr_t v,n,c;uint8_t disabled;uint32_t mask,ready;
 if(client>=32||!word(binding.power[i],&v)||v!=0xdb6628||!word(binding.power[i]+0x68,&n)||n!=(i?0x9f3fe8:0x9f4000)||!word(binding.power[i]+0x70+8*client,&c)||c!=(uintptr_t)name||!rd(binding.power[i]+0x178,&disabled,1)||(required&&disabled)||!scalar(binding.power[i]+0x17c,&mask)||!scalar(binding.power[i]+0x320,&ready))return 0;
 return !required||((mask&(1u<<client))&&ready==1);
}
static int identities(){uintptr_t v,p;uint32_t a,b;
 if(!__atomic_load_n(&bound,__ATOMIC_ACQUIRE))return 0;
 const uint32_t source=__atomic_load_n(&source_card,__ATOMIC_ACQUIRE);
 return word(binding.task,&v)&&v==0xdbce40&&word(binding.task+0x1c8,&p)&&p==binding.group[0]&&word(binding.task+0x1d0,&p)&&p==binding.ifm&&word(binding.task+0x1e0,&p)&&p==binding.power[source==11]&&scalar(binding.task+0x1ec,&a)&&a==(source==11?binding.source:binding.sd_source)&&group_shape(binding.group[0],4)&&group_shape(binding.group[1],2)&&fs_shape(0,binding.fs[0])&&fs_shape(1,binding.fs[1])&&power_shape(0,binding.native_out,(const char*)0xdbc878,0)&&power_shape(1,binding.source,(const char*)0xdbc878,0)&&power_shape(1,binding.extra_out,client_name,0)&&power_shape(0,binding.sd_source,sd_source_name,0)&&scalar(binding.task+0x1b8,&b)&&b==16&&
  source==__atomic_load_n(&source_card,__ATOMIC_ACQUIRE);
}
/* IsAvailable is group+468; IsPresent is group+540. The stock formatter
 * clears the latter before unmounting (exact App/constructor argument chain).
 * Read both before requesting a cold/replay client, not after its 6s wait.
 * Already admitted ordinary JPEG writes retain their old owner contract. */
static int gallery_card_available100(uint32_t card){
 const unsigned i=card==11;uint8_t disabled,again;uintptr_t vt;
 if(!card_bit100(card)||!rd(binding.power[i]+0x178,&disabled,1)||disabled||
    !word(binding.group[i]+0x468,&vt)||vt!=0x9f18e0||
    !word(binding.group[i]+0x540,&vt)||vt!=0x9f18e0)return 0;
 const uintptr_t available=call(0x41497c,binding.group[i]+0x468);
 const uintptr_t present=call(0x41497c,binding.group[i]+0x540);
 return present==1&&available==1&&!maintenance100(card)&&
  call(0x41497c,binding.group[i]+0x468)==available&&
  call(0x41497c,binding.group[i]+0x540)==present&&
  rd(binding.power[i]+0x178,&again,1)&&again==disabled&&!maintenance100(card);
}
static int leases_clear(){uint32_t sd,xqd;if(!scalar(binding.power[0]+0x17c,&sd)||!scalar(binding.power[1]+0x17c,&xqd))return 0;return !(sd&((1u<<binding.native_out)|(1u<<binding.sd_source)))&&!(xqd&((1u<<binding.source)|(1u<<binding.extra_out)));}
static void route(uint32_t card){unsigned i=card==11;put(binding.task+0x1b0,binding.fs[i]);put(binding.task+0x1d8,binding.power[i]);put32(binding.task+0x1e8,i?binding.extra_out:binding.native_out);}
static void source_route(uint32_t card){const unsigned i=card==11;put(binding.task+0x1e0,binding.power[i]);put32(binding.task+0x1ec,i?binding.source:binding.sd_source);__atomic_store_n(&source_card,card,__ATOMIC_RELEASE);}
static int viewmodel_shape(){uintptr_t vt,event;return word(binding.viewmodel,&vt)&&vt==0xbbd068&&word(binding.viewmodel+0x1c8,&event)&&event==binding.group[0]+8&&word(binding.viewmodel+0x2b8,&event)&&event==binding.group[0]+0xe8&&word(binding.viewmodel+0x2c8,&event)&&event==binding.group[0]+0x1c8;}
extern "C" int iq4_stock_jpeg_bound_01(void){return !__atomic_load_n(&held,__ATOMIC_ACQUIRE)&&identities();}
extern "C" uint32_t iq4_stock_jpeg_destination_get_01(void){return __atomic_load_n(&destination,__ATOMIC_ACQUIRE);}
static int rescan_guard(){try{unsigned i=probe_card==11;uint32_t token=i?binding.extra_out:binding.native_out;return !held&&identities()&&power_shape(i,token,i?client_name:(const char*)0xdbc878,1)&&call(0x41497c,binding.group[i]+0x468)==1;}catch(...){__atomic_store_n(&held,1,__ATOMIC_RELEASE);return 0;}}
class CatalogLock {alignas(8) unsigned char storage[32];bool locked;public:
 CatalogLock(uintptr_t p):storage{},locked(false){call(0x411bc0,(uintptr_t)storage,p);locked=true;}
 ~CatalogLock(){if(locked)try{call(0x411bf4,(uintptr_t)storage);}catch(...){__atomic_store_n(&held,1,__ATOMIC_RELEASE);}}
};
static int selected_catalog(uintptr_t*out){uintptr_t cat,vt,back,fs0,fs1;char path[256];
 if(!word(binding.ifm,&vt)||vt!=0xb7f960||!word(binding.ifm+0xfa8,&cat)||!word(cat,&vt)||vt!=0xb7ece0||!word(cat+0x328,&back)||back!=binding.ifm||!word(cat+0x7a0,&fs0)||!word(cat+0x7d0,&fs1))return 0;
 for(unsigned i=0;i<2;++i){uintptr_t fs_=i?fs1:fs0;const char*expected=i?"/run/media/xqdcard/":"/run/media/sdcard/";if(!word(fs_,&vt)||vt!=0xd91450||!rd(fs_+0x15,path,sizeof path)||memcmp(path,expected,strlen(expected)+1))return 0;}
 *out=cat;return 1;
}
/* This uses the exact original index mapping without its retain wrapper.
 * The queue owns the node when acquire runs. Before that we retain only an
 * identity value plus a copied basename, never dereference an unheld node. */
static int catalog_basename157(uintptr_t node,char base[33]){
 unsigned char name[32];if(!rd(node+0x25,name,sizeof name))return 0;
 unsigned n=0;while(n<32&&name[n]&&name[n]!='.'){
  if(name[n]<' '||name[n]=='/'||name[n]=='\\')return 0;base[n]=(char)name[n];++n;
 }
 if(!n||n==32)return 0;base[n]=0;return 1;
}
static int catalog_photo(int index,uintptr_t*out,char base[33]){
 uintptr_t cat,map,entry,node;uint32_t count;if(index<0||!selected_catalog(&cat))return 0;
 CatalogLock lock(cat+0x1c0);
 if(!scalar(cat+0x1b8,&count)||(uint32_t)index>=count||!word(cat+0x1b0,&map))return 0;
 entry=call(0x48f4f0,map,(uint32_t)index);if(!entry||!word(entry+0x20,&node)||!node)return 0;
 if(!catalog_basename157(node,base))return 0;
 *out=node;return 1;
}
static int release_probe(unsigned i,uint32_t token){uint32_t mask;if(!scalar(binding.power[i]+0x17c,&mask))return 0;if(!(mask&(1u<<token)))return 1;call(0x8ca708,binding.power[i],token);return scalar(binding.power[i]+0x17c,&mask)&&!(mask&(1u<<token));}
/* Native success can retain JPEG clients while another pending photo exists.
 * Neither that success nor a following null-buffer return7 releases them.
 * Drop only this serial worker's proven source/output clients before ending
 * a successful receipt or returning a busy receipt to the queue. Replay,
 * Backup, formatter clients and all IFM leases are untouched. */
static int retry_clients_clear120(){
 if(leases_clear())return 1;
 if(!own_job()||held||!identities())return 0;
 uintptr_t power;uint32_t token;
 const unsigned out=job_destination==11,source=__atomic_load_n(&source_card,__ATOMIC_ACQUIRE)==11;
 const uint32_t out_token=out?binding.extra_out:binding.native_out;
 const uint32_t source_token=source?binding.source:binding.sd_source;
 if(!word(binding.task+0x1d8,&power)||power!=binding.power[out]||
    !scalar(binding.task+0x1e8,&token)||token!=out_token)return 0;
 if(!release_probe(out,out_token)||!release_probe(source,source_token)){
  __atomic_store_n(&held,1,__ATOMIC_RELEASE);return 0;
 }
 return leases_clear();
}
/* Internal single-job route preparation, not a product Destination setting. */
static int prepare_route(uint32_t card,uint32_t source,bool&mount_timeout){
 if((card!=10&&card!=11)||(source!=10&&source!=11)||!own_job()||!iq4_stock_jpeg_bound_01())return 0;
 const uint32_t before=iq4_stock_jpeg_destination_get_01();
 if(card==before&&source==__atomic_load_n(&source_card,__ATOMIC_ACQUIRE)&&__atomic_load_n(&catalog_epoch,__ATOMIC_ACQUIRE)==card)return 1;
 if(!leases_clear())return 0;unsigned i=card==11;uint32_t token=i?binding.extra_out:binding.native_out;uintptr_t catalog;
 int ok=0,mutated=0;try{if(selected_catalog(&catalog)){
  uint32_t result=(uint32_t)call(0x8ca888,binding.power[i],token,6000);probe_card=card;
  if(result==0&&rescan_guard()&&iq4_stock_jpeg_probe_mount_01(i?"/run/media/xqdcard/":"/run/media/sdcard/",rescan_guard)==1){
   route(card);source_route(source);__atomic_store_n(&destination,card,__ATOMIC_RELEASE);mutated=1;
   {CatalogLock lock(catalog+0x1c0);call(0x493994,catalog,16);}
   if(!held&&rescan_guard()){call(0x493598,catalog,0xb7e920,1024,16);ok=!held&&rescan_guard();}
  }
  if(!release_probe(i,token))__atomic_store_n(&held,1,__ATOMIC_RELEASE);
  mount_timeout=result==1&&!held&&leases_clear();
  if(ok&&!held){__atomic_store_n(&catalog_epoch,card,__ATOMIC_RELEASE);
   /* 493994 cleared bit16 even on standalone JPEG records. Do not scan or
    * sort while the ordinary capture still holds its photo index. */
   iq4_stock_jpeg_gallery_cold_dirty_55(catalog);
  }
 }}catch(...){__atomic_store_n(&held,1,__ATOMIC_RELEASE);}
 if(mutated&&!ok)__atomic_store_n(&held,1,__ATOMIC_RELEASE);probe_card=0;return ok&&!held;
}
static int backup_clients_quiet(){
 for(unsigned i=0;i<2;++i){uintptr_t vt,name;uint32_t mask;unsigned matched=0;
  if(!word(binding.power[i],&vt)||vt!=0xdb6628||!scalar(binding.power[i]+0x17c,&mask))return 0;
  for(unsigned client=0;client<32;++client){if(!word(binding.power[i]+0x70+8*client,&name))return 0;
   if(name==0xdbcf98){++matched;if(mask&(1u<<client))return 0;}
  }
  if(matched!=1)return 0;
 }
 return 1;
}
static int backup_mode_read(uint32_t*out){uintptr_t vt,getter,setter;
 if(!out||!word(binding.group[0]+0x1c8,&vt)||vt!=0xbca8c8||
  !word(vt+0x40,&getter)||getter!=0x5e7fb8||!word(vt+0x48,&setter)||setter!=0x5e7fec)return 0;
 const uint32_t mode=(uint32_t)call(getter,binding.group[0]+0x1c8);if(mode>2)return 0;*out=mode;return 1;
}
static int backup_restore(uint32_t mode){call(0x5e7fec,binding.group[0]+0x1c8,mode);uint32_t observed;return backup_mode_read(&observed)&&observed==mode;}
static int archive_prepare_only(uint32_t*changed){
 *changed=0;const uint32_t storage=(uint32_t)call(0x495448,binding.viewmodel+0x1d8);
 if(storage>5)return 0;if(storage!=4)return 1;uint32_t mode;if(!backup_mode_read(&mode))return 0;
 if(mode<=1)return 1;
 /* Original All -> New is a reversible native setting change, admitted only
  * under the format/capture lock with no pending copy and no source/output
  * BackupStorage token. Neither pending bits nor old pictures are erased. */
 if(!capture_idle()||iq4_new_raw_active_55()||call(0x8e3d38,binding.ifm)||!backup_clients_quiet())return 0;
 *changed=2;if(!backup_restore(1)||call(0x8e3d38,binding.ifm)||!backup_clients_quiet()||!capture_idle())return 0;
 return 1;
}
static int archive_allows_only(){
 if(!viewmodel_shape())return 0;const uint32_t storage=(uint32_t)call(0x495448,binding.viewmodel+0x1d8);
 if(storage>5)return 0;if(storage!=4)return 1;
 uintptr_t vt,getter;if(!word(binding.group[0]+0x1c8,&vt)||vt!=0xbca8c8||
  !word(vt+0x40,&getter)||getter!=0x5e7fb8)return 0;
 const uint32_t backup=(uint32_t)call(getter,binding.group[0]+0x1c8);return backup<=1?1:0;
}
/* Off remains the public choice until the native gate and durable selection
 * are both ready. An ordinary exposure may withdraw this transition without
 * blocking on the settings owner. No receipt is allocated for IIQ alone. */
static constexpr uint32_t EnablingBoth157=3;
static uint32_t capture_format157(bool admission){
 uint32_t choice=__atomic_load_n(&format_choice,__ATOMIC_SEQ_CST);
 if(choice!=EnablingBoth157)return choice;
 if(!admission)return 0;
 if(__atomic_compare_exchange_n(&format_choice,&choice,0u,false,__ATOMIC_SEQ_CST,__ATOMIC_SEQ_CST))return 0;
 return choice;
}
static int enable_both_after_save157(){
 const Iq4Storage55Settings both={2,65,1},off={0,65,1};
 __atomic_store_n(&format_choice,EnablingBoth157,__ATOMIC_SEQ_CST);
 bool saved=false,touched=false;
 try{
  const auto result=iq4_storage55_settings_save_01(&both);
  saved=result==IQ4_STORAGE55_SETTINGS_OK;
  if(result==IQ4_STORAGE55_SETTINGS_UNCERTAIN157)__atomic_store_n(&format_uncertain157,1u,__ATOMIC_RELEASE);
  if(saved&&capture_idle()&&leases_clear()&&!iq4_new_raw_active_55()&&
     call(0x8e2590,binding.ifm)==0&&__atomic_load_n(&format_choice,__ATOMIC_SEQ_CST)==EnablingBoth157){
   touched=true;
   call(0x5e8c54,binding.group[0]+0xe8,1);
   uint32_t expected=EnablingBoth157;
   if(call(0x5e8c20,binding.group[0]+0xe8)==1&&
      __atomic_compare_exchange_n(&format_choice,&expected,2u,false,__ATOMIC_SEQ_CST,__ATOMIC_SEQ_CST)){
    __atomic_add_fetch(&policy_generation,1,__ATOMIC_RELEASE);
    __atomic_store_n(&format_uncertain157,0u,__ATOMIC_RELEASE);
    return 1;
   }
  }
 }catch(...){__atomic_store_n(&held,1u,__ATOMIC_RELEASE);}
 __atomic_store_n(&format_choice,0u,__ATOMIC_SEQ_CST);
 if(touched&&!__atomic_load_n(&held,__ATOMIC_ACQUIRE))try{
  call(0x5e8c54,binding.group[0]+0xe8,0);
  if(call(0x5e8c20,binding.group[0]+0xe8)!=0)__atomic_store_n(&held,1u,__ATOMIC_RELEASE);
 }catch(...){__atomic_store_n(&held,1u,__ATOMIC_RELEASE);}
 if(saved&&iq4_storage55_settings_save_01(&off)!=IQ4_STORAGE55_SETTINGS_OK)
  __atomic_store_n(&format_uncertain157,1u,__ATOMIC_RELEASE);
 return 0;
}
extern "C" int iq4_stock_storage_capture_format_55(uint32_t*out){
 if(!out||!__atomic_load_n(&bound,__ATOMIC_ACQUIRE))return 0;
 const uint32_t value=capture_format157(false);if(value>2)return 0;*out=value;return 1;
}
extern "C" int iq4_stock_xqd_format_get_55(uint32_t*out){
 if(!out||!iq4_stock_jpeg_bound_01()||!receipt_bound||!viewmodel_shape()||!iq4_stock_storage_capture_format_55(out))return 0;
 try{
  if(*out){
   const uintptr_t mode=call(0x5e8c20,binding.group[0]+0xe8);
   if(!mode||mode>2)return 0;
  }
  return *out!=1||archive_allows_only();
 }catch(...){__atomic_store_n(&held,1,__ATOMIC_RELEASE);return 0;}
}
extern "C" int iq4_storage_format_uncertain_157(){
 return __atomic_load_n(&format_uncertain157,__ATOMIC_ACQUIRE)!=0;
}
/* An Off notification can discard every native JPEG pending flag. Keep
 * the old route active throughout storage I/O, including synchronous UI
 * callbacks. If another exposure starts, let its existing snapshot win. */
static int disable_after_save157(uint32_t old){
 const Iq4Storage55Settings off={0,65,1},previous={old,65,1};
 const auto saved=iq4_storage55_settings_save_01(&off);
 if(saved!=IQ4_STORAGE55_SETTINGS_OK){
  if(saved==IQ4_STORAGE55_SETTINGS_UNCERTAIN157)
   __atomic_store_n(&format_uncertain157,1u,__ATOMIC_RELEASE);
  return 0;
 }
 bool changed=false;
 try{
  if(capture_idle()&&leases_clear()&&call(0x8e2590,binding.ifm)==0&&!iq4_new_raw_active_55()){
   // Close the old policy before changing the native gate. A producer
   // that already read it is counted until its receipt is published.
   __atomic_store_n(&format_choice,0u,__ATOMIC_SEQ_CST);
   if(!iq4_new_raw_active_55()){
    changed=true;call(0x5e8c54,binding.group[0]+0xe8,0);
    if(call(0x5e8c20,binding.group[0]+0xe8)==0){
     __atomic_add_fetch(&policy_generation,1,__ATOMIC_RELEASE);
     __atomic_store_n(&format_uncertain157,0u,__ATOMIC_RELEASE);
     return 1;
    }
   }
  }
 }catch(...){__atomic_store_n(&held,1,__ATOMIC_RELEASE);}
 __atomic_store_n(&format_choice,old,__ATOMIC_SEQ_CST);
 if(iq4_storage55_settings_save_01(&previous)!=IQ4_STORAGE55_SETTINGS_OK)
  __atomic_store_n(&format_uncertain157,1u,__ATOMIC_RELEASE);
 if(changed&&!__atomic_load_n(&held,__ATOMIC_ACQUIRE)){
  const auto actual=call(0x5e8c20,binding.group[0]+0xe8);
  if(actual!=1&&actual!=2)__atomic_store_n(&held,1,__ATOMIC_RELEASE);
 }
 return 0;
}
extern "C" int iq4_stock_xqd_format_set_55(uint32_t value){
 if(value>2||!iq4_stock_jpeg_bound_01()||!viewmodel_shape()||!receipt_bound||
    (value==1&&!iq4_stock_jpeg_only_gallery_bound_55())||!capture_idle()||
    !iq4_capture_format_allowed_79(value)||!iq4_new_raw_settings_enter_55())return 0;
 /* Exact pending-256 count is the original 8e2590/49746c query. An Off
  * notification clears pending JPEG work, so a nonempty queue is busy. */
 uint32_t zero=0;if(!__atomic_compare_exchange_n(&active,&zero,2,0,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE)){iq4_new_raw_settings_leave_55();return 0;}
 int ok=0;uint32_t backup_changed=0;uint32_t old=__atomic_load_n(&format_choice,__ATOMIC_ACQUIRE);
 try{if(capture_idle()&&!iq4_new_raw_active_55()&&leases_clear()&&call(0x8e2590,binding.ifm)==0){
  const uint32_t target=value?1u:0u;
  const bool normalized=iq4_stock_storage_normalize_sd_55(binding.viewmodel,binding.group[0],binding.group[1])==1;
  if(normalized&&!value&&old)ok=disable_after_save157(old);
  else if(normalized&&!old&&value==2)ok=enable_both_after_save157();
  else if(normalized&&(value!=1||archive_prepare_only(&backup_changed))){
  call(0x5e8c54,binding.group[0]+0xe8,target);
  if(call(0x5e8c20,binding.group[0]+0xe8)==target){
   Iq4Storage55Settings setting={value,65,1};
   const auto saved=iq4_storage55_settings_save_01(&setting);
   ok=saved==IQ4_STORAGE55_SETTINGS_OK;
   if(ok||saved==IQ4_STORAGE55_SETTINGS_UNCERTAIN157)
    __atomic_store_n(&format_uncertain157,ok?0u:1u,__ATOMIC_RELEASE);
   if(ok){__atomic_store_n(&format_choice,value,__ATOMIC_RELEASE);__atomic_add_fetch(&policy_generation,1,__ATOMIC_RELEASE);}
   else{call(0x5e8c54,binding.group[0]+0xe8,old?1u:0u);
    if(call(0x5e8c20,binding.group[0]+0xe8)!=(old?1u:0u))__atomic_store_n(&held,1,__ATOMIC_RELEASE);}
  }
  }else if(normalized&&value==1)__atomic_store_n(&last_failure,((uint64_t)IQ4_JPEG_FAILURE_ARCHIVE55<<32)|2u,__ATOMIC_RELEASE);
  if(!ok&&backup_changed&&!backup_restore(backup_changed))__atomic_store_n(&held,1,__ATOMIC_RELEASE);
 }}catch(...){__atomic_store_n(&held,1,__ATOMIC_RELEASE);}
 __atomic_store_n(&active,0,__ATOMIC_RELEASE);iq4_new_raw_settings_leave_55();return ok;
}
extern "C" int iq4_stock_jpeg_mode_get_01(uint32_t*out){if(!out||!iq4_stock_jpeg_bound_01())return 0;try{uint32_t v=(uint32_t)call(0x5e8c20,binding.group[0]+0xe8);if(v>2)return 0;*out=v;return 1;}catch(...){__atomic_store_n(&held,1,__ATOMIC_RELEASE);return 0;}}
extern "C" int iq4_de_storage_eligible_on_ui_74(void){
 /* Presence is read, never synthesized into RAW flags. Final route and
  * writeability are established only by the existing owning capture job. */
 if(__atomic_load_n(&derived_hold74,__ATOMIC_ACQUIRE)||
    !__atomic_load_n(&bound,__ATOMIC_ACQUIRE)||!receipt_bound||
    __atomic_load_n(&held,__ATOMIC_ACQUIRE))return -1;
 try{uint32_t format;
  if(!identities()||!viewmodel_shape()||!iq4_stock_storage_capture_format_55(&format))return -1;
  if(format==0)return 0;
  if(format==1&&!archive_allows_only())return -1;
  const uintptr_t mode=call(0x5e8c20,binding.group[0]+0xe8);
  if(mode>2)return -1;if(mode==0)return 0;
  if(call(0x5e7350,binding.group[0]+0x2a8)!=1)return -1;
  uint32_t present=0;for(unsigned i=0;i<2;++i){const uintptr_t p=call(0x41497c,binding.group[i]+0x468);
   if(p>1)return -1;present|=(uint32_t)p<<i;
  }
  return present?1:-1;
 }catch(...){return -1;}
}
extern "C" int iq4_stock_jpeg_size_get_01(uint32_t*out){if(!out||!iq4_stock_jpeg_bound_01())return 0;try{uint32_t v=(uint32_t)call(0x5e7350,binding.group[0]+0x2a8);if(v!=1)return 0;*out=v;return 1;}catch(...){__atomic_store_n(&held,1,__ATOMIC_RELEASE);return 0;}}
static int set_native(uintptr_t event,uintptr_t getter,uintptr_t setter,uint32_t value){if(!iq4_stock_jpeg_bound_01())return 0;uint32_t zero=0;if(!__atomic_compare_exchange_n(&active,&zero,2,0,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE))return 0;int ok=0;if(!leases_clear()){__atomic_store_n(&active,0,__ATOMIC_RELEASE);return 0;}try{call(setter,event,value);ok=call(getter,event)==value;}catch(...){__atomic_store_n(&held,1,__ATOMIC_RELEASE);}__atomic_store_n(&active,0,__ATOMIC_RELEASE);return ok;}
extern "C" int iq4_stock_jpeg_mode_set_01(uint32_t v){
 if(v>2||!iq4_stock_jpeg_bound_01()||!receipt_bound||!capture_idle()||
    !iq4_new_raw_settings_enter_55())return 0;
 uint32_t zero=0;if(!__atomic_compare_exchange_n(&active,&zero,2,0,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE)){
  iq4_new_raw_settings_leave_55();return 0;
 }
 int ok=0;try{
  /* Off clears the original pending256 queue. Only the shared format
   * setter may select Off while JPEG output is part of the capture plan. */
  if((v||__atomic_load_n(&format_choice,__ATOMIC_ACQUIRE)==0)&&capture_idle()&&
     !iq4_new_raw_active_55()&&leases_clear()&&call(0x8e2590,binding.ifm)==0){
   call(0x5e8c54,binding.group[0]+0xe8,v);ok=call(0x5e8c20,binding.group[0]+0xe8)==v;
  }
 }catch(...){__atomic_store_n(&held,1,__ATOMIC_RELEASE);}
 __atomic_store_n(&active,0,__ATOMIC_RELEASE);iq4_new_raw_settings_leave_55();return ok;
}
extern "C" int iq4_stock_jpeg_size_set_01(uint32_t v){return v==1&&set_native(binding.group[0]+0x2a8,0x5e7350,0x5e7384,v);}
extern "C" int iq4_stock_jpeg_extended_size_get_02(uint32_t*out){
 if(!out||!iq4_stock_jpeg_bound_01())return 0;uint32_t native;
 if(!iq4_stock_jpeg_size_get_01(&native)||native!=1)return 0;
 *out=__atomic_load_n(&size_choice,__ATOMIC_ACQUIRE);return *out==0||*out==2;
}
extern "C" int iq4_stock_jpeg_extended_size_set_02(uint32_t choice){
 if((choice!=0&&choice!=2)||!iq4_stock_jpeg_bound_01()||!receipt_bound||
    !capture_idle()||!iq4_new_raw_settings_enter_55())return 0;
 uint32_t zero=0;if(!__atomic_compare_exchange_n(&active,&zero,2,0,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE)){iq4_new_raw_settings_leave_55();return 0;}
 int ok=0;try{if(capture_idle()&&!iq4_new_raw_active_55()&&leases_clear()&&call(0x8e2590,binding.ifm)==0){
  call(0x5e7384,binding.group[0]+0x2a8,1);
  const Iq4Jpeg8k80Settings setting={choice};
  ok=call(0x5e7350,binding.group[0]+0x2a8)==1&&
     iq4_jpeg8k80_settings_save_80(&setting)==IQ4_JPEG8K80_SETTINGS_OK;
  if(ok){__atomic_store_n(&size_choice,choice,__ATOMIC_RELEASE);
   __atomic_add_fetch(&policy_generation,1,__ATOMIC_RELEASE);}
 }}catch(...){__atomic_store_n(&held,1,__ATOMIC_RELEASE);}
 __atomic_store_n(&active,0,__ATOMIC_RELEASE);iq4_new_raw_settings_leave_55();
 if(ok)iq4_capacity_ui_refresh_70();return ok;
}

extern "C" int iq4_jpeg_crop_get_112(uint32_t*out){
 if(!out||!iq4_stock_jpeg_bound_01())return 0;
 const uint32_t value=__atomic_load_n(&crop_choice,__ATOMIC_ACQUIRE);
 if(value>=IQ4_JPEG_CROP_CHOICES112)return 0;*out=value;return 1;
}
static uint32_t crop_uncertain157;
extern "C" int iq4_jpeg_crop_uncertain_157(){
 return __atomic_load_n(&crop_uncertain157,__ATOMIC_ACQUIRE)!=0;
}
extern "C" int iq4_jpeg_crop_set_112(uint32_t value){
 if(value>=IQ4_JPEG_CROP_CHOICES112||!iq4_stock_jpeg_bound_01()||!receipt_bound||!capture_idle()||
    !iq4_new_raw_settings_enter_55())return 0;
 uint32_t zero=0;
 if(!__atomic_compare_exchange_n(&active,&zero,2,0,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE)){
  iq4_new_raw_settings_leave_55();return 0;
 }
 int ok=0;
 try{if(capture_idle()&&!iq4_new_raw_active_55()&&leases_clear()&&call(0x8e2590,binding.ifm)==0){
  const int saved=iq4_jpeg_crop_settings_save_112(value);
  ok=saved==IQ4_JPEG_CROP_SETTINGS_OK112;
  if(ok||saved==IQ4_JPEG_CROP_SETTINGS_UNCERTAIN157)
   __atomic_store_n(&crop_uncertain157,ok?0u:1u,__ATOMIC_RELEASE);
  if(ok){__atomic_store_n(&crop_choice,value,__ATOMIC_RELEASE);
   __atomic_add_fetch(&policy_generation,1,__ATOMIC_RELEASE);}
 }}catch(...){__atomic_store_n(&held,1,__ATOMIC_RELEASE);}
 __atomic_store_n(&active,0,__ATOMIC_RELEASE);iq4_new_raw_settings_leave_55();
 if(ok)iq4_capacity_ui_refresh_70();return ok;
}

extern "C" int iq4_stock_jpeg_quality_get_02(uint32_t*out){
 uintptr_t encoder,vt,fn;if(!out||!iq4_stock_jpeg_bound_01()||
  !word(binding.task+0x1f0,&encoder)||!word(encoder,&vt)||vt!=0xdce100||
  !word(vt+0x20,&fn)||fn!=0x98d8a8)return 0;
 *out=100;return 1;
}
static int capture_idle(){uintptr_t vt,fn;
 return word(native_sequence,&vt)&&vt==0xbd0a38&&word(native_sequence+0x298,&vt)&&
  vt==0x9f18e0&&word(vt+0x40,&fn)&&fn==0x41497c&&call(fn,native_sequence+0x298)==0;
}
extern "C" int iq4_power_card_observe_116(Iq4PowerCard116 *out){
 if(!out)return 0;
 /* Individual own atomic words only. Do not call identities/leases_clear,
  * normalize_idle or native IFM/card getters from a diagnostic worker. */
 *out={__atomic_load_n(&bound,__ATOMIC_ACQUIRE),
       __atomic_load_n(&active,__ATOMIC_ACQUIRE),
       __atomic_load_n(&held,__ATOMIC_ACQUIRE),
       __atomic_load_n(&derived_hold74,__ATOMIC_ACQUIRE),
       __atomic_load_n(&gallery_lease.state,__ATOMIC_ACQUIRE),
       __atomic_load_n(&maintenance_cards100,__ATOMIC_ACQUIRE),
       iq4_new_raw_active_55()};
 return 1;
}
extern "C" int iq4_stock_storage_normalize_idle_55(void){
 try{return !__atomic_load_n(&held,__ATOMIC_ACQUIRE)&&identities()&&viewmodel_shape()&&
  receipt_bound&&capture_idle()&&__atomic_load_n(&active,__ATOMIC_ACQUIRE)==0&&
  iq4_new_raw_active_55()==0&&leases_clear()&&call(0x8e2590,binding.ifm)==0&&
  capture_idle();
 }catch(...){__atomic_store_n(&held,1,__ATOMIC_RELEASE);return 0;}
}
extern "C" int iq4_stock_jpeg_gallery_card_present_55(uint32_t card){
 if((card!=10&&card!=11)||!iq4_stock_jpeg_bound_01())return -1;
 try{const uintptr_t present=call(0x41497c,binding.group[card==11]+0x468);
  return present<=1?(int)present:-1;
 }catch(...){__atomic_store_n(&held,1,__ATOMIC_RELEASE);return -1;}
}
extern "C" int iq4_stock_jpeg_gallery_card_guard_55(uint32_t card){
 try{if(__atomic_load_n(&gallery_lease.state,__ATOMIC_ACQUIRE)!=2||gallery_lease.card!=card||
   !gallery_lease.tid||gallery_lease.tid!=iq4_native_current_tid_01()||held||!identities())return 0;
  const unsigned i=card==11;const uint32_t token=i?binding.extra_out:binding.native_out;
  return (card==10||card==11)&&(own_job()||gallery_card_available100(card))&&power_shape(i,token,i?client_name:(const char*)0xdbc878,1)&&
   call(0x41497c,binding.group[i]+0x468)==1;
 }catch(...){__atomic_store_n(&held,1,__ATOMIC_RELEASE);return 0;}
}
static int gallery_probe_guard(){return iq4_stock_jpeg_gallery_card_guard_55(gallery_lease.card);}
extern "C" int iq4_stock_jpeg_gallery_card_leave_55(uint32_t card){
 if(__atomic_load_n(&gallery_lease.state,__ATOMIC_ACQUIRE)!=2||gallery_lease.card!=card||
  gallery_lease.tid!=iq4_native_current_tid_01())return 0;
 int ok=1;const unsigned i=card==11;const uint32_t token=i?binding.extra_out:binding.native_out;
 try{if(gallery_lease.owned&&!release_probe(i,token))ok=-1;}catch(...){ok=-1;}
 if(ok<0)__atomic_store_n(&held,1,__ATOMIC_RELEASE);
 const unsigned exclusive=gallery_lease.exclusive;__atomic_store_n(&gallery_lease.state,0,__ATOMIC_RELEASE);
 if(exclusive)__atomic_store_n(&active,0,__ATOMIC_RELEASE);return ok;
}
extern "C" int iq4_stock_jpeg_gallery_card_enter_55(uint32_t card){
 if((card!=10&&card!=11)||!iq4_stock_jpeg_bound_01())return 0;
 const bool own=own_job();
 try{if(!own&&!gallery_card_available100(card))return 0;}
 catch(...){__atomic_store_n(&held,1,__ATOMIC_RELEASE);return -1;}
 uint32_t zero=0;if(!__atomic_compare_exchange_n(&gallery_lease.state,&zero,1,0,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE))return 0;
 gallery_lease.exclusive=0;gallery_lease.owned=0;
 if(!own){zero=0;if(!__atomic_compare_exchange_n(&active,&zero,2,0,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE)){
   __atomic_store_n(&gallery_lease.state,0,__ATOMIC_RELEASE);return 0;}
  gallery_lease.exclusive=1;
 }
 gallery_lease.card=card;gallery_lease.tid=iq4_native_current_tid_01();
 __atomic_store_n(&gallery_lease.state,2,__ATOMIC_RELEASE);
 int result=0;try{const unsigned i=card==11;const uint32_t token=i?binding.extra_out:binding.native_out;uint32_t mask;
  /* State is published before this second admission test. A formatter that
   * wins after it sees this borrower and waits for leave; if it wins earlier,
   * no new card request or filesystem probe occurs. */
  if(gallery_lease.tid&&(own||(gallery_card_available100(card)&&capture_idle()&&iq4_new_raw_active_55()==0&&call(0x8e2590,binding.ifm)==0))&&
   scalar(binding.power[i]+0x17c,&mask)){
   if(mask&(1u<<token)){
    /* A foreign card-owner token is never adopted. Only the active writer's
     * own output token can be borrowed. Source uses a different native bit. */
    if(own&&card==job_destination)result=gallery_probe_guard();
   }else{
    gallery_lease.owned=1;
    if(call(0x8ca888,binding.power[i],token,6000)==0&&gallery_probe_guard()&&
     iq4_stock_jpeg_probe_mount_01(i?"/run/media/xqdcard/":"/run/media/sdcard/",gallery_probe_guard)==1)
     result=gallery_probe_guard();
   }
  }
 }catch(...){__atomic_store_n(&held,1,__ATOMIC_RELEASE);result=-1;}
 if(result==1)return 1;const int retired=iq4_stock_jpeg_gallery_card_leave_55(card);
 return result<0||retired<0?-1:0;
}
extern "C" int iq4_stock_card_maintenance_begin_100(uint32_t card){
 const uint32_t bit=card_bit100(card);if(!bit)return 0;
 uint32_t before=__atomic_load_n(&maintenance_cards100,__ATOMIC_ACQUIRE);
 for(;;){if(before&bit)return 0;
  if(__atomic_compare_exchange_n(&maintenance_cards100,&before,before|bit,0,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE))return 1;
 }
}
extern "C" int iq4_stock_card_maintenance_ready_100(uint32_t card){
 if(!card_bit100(card)||!maintenance100(card))return -1;
 if(__atomic_load_n(&held,__ATOMIC_ACQUIRE))return -1;
 /* A preparing gallery entry publishes state before its card/TID fields.
  * Waiting on all active states avoids reading incomplete owner fields. */
 const auto actor_clear=[card](){const uint32_t actor=__atomic_load_n(&active,__ATOMIC_ACQUIRE);
  return actor==0||(actor==3&&__atomic_load_n(&frozen_card100,__ATOMIC_ACQUIRE)==card);};
 if(__atomic_load_n(&gallery_lease.state,__ATOMIC_ACQUIRE)||!actor_clear()||iq4_new_raw_active_55())return 0;
 if(!__atomic_load_n(&bound,__ATOMIC_ACQUIRE))return 1;
 try{if(!identities())return -1;
  if(call(0x8e2590,binding.ifm)!=0)return 0;
  uint32_t mask;const unsigned i=card==11;
  if(!scalar(binding.power[i]+0x17c,&mask))return -1;
  const uint32_t ours=i?((1u<<binding.source)|(1u<<binding.extra_out)):
                       ((1u<<binding.native_out)|(1u<<binding.sd_source));
  if(mask&ours)return 0;
  return !__atomic_load_n(&gallery_lease.state,__ATOMIC_ACQUIRE)&&
   actor_clear()&&!iq4_new_raw_active_55()?1:0;
 }catch(...){return -1;}
}
extern "C" int iq4_stock_card_maintenance_commit_100(uint32_t card){
 const int ready=iq4_stock_card_maintenance_ready_100(card);if(ready!=1)return ready;
 if(__atomic_load_n(&active,__ATOMIC_ACQUIRE)==3)
  return __atomic_load_n(&frozen_card100,__ATOMIC_ACQUIRE)==card?1:0;
 uint32_t idle=0;if(!__atomic_compare_exchange_n(&active,&idle,3,0,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE))return 0;
 __atomic_store_n(&frozen_card100,card,__ATOMIC_RELEASE);
 /* Reserving active closes the last ready-to-start race with both ordinary
  * JPEG CAS and gallery admission. Any pending receipt observed now must be
  * allowed to drain: release only this reservation and retain the gate. */
 const int checked=iq4_stock_card_maintenance_ready_100(card);
 if(checked==1)return 1;
 __atomic_store_n(&frozen_card100,0,__ATOMIC_RELEASE);
 uint32_t ours=3;if(!__atomic_compare_exchange_n(&active,&ours,0,0,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE)){
  __atomic_store_n(&held,1,__ATOMIC_RELEASE);return -1;
 }
 return checked;
}
extern "C" void iq4_stock_card_maintenance_end_100(uint32_t card,unsigned success){
 const uint32_t bit=card_bit100(card);if(!bit||!maintenance100(card))return;
 if(success)__atomic_fetch_or(&rescan_cards100,bit,__ATOMIC_RELEASE);
 if(__atomic_load_n(&frozen_card100,__ATOMIC_ACQUIRE)==card){
  /* Publish no owner before reopening active. Otherwise another card's
   * formatter could acquire active==3 and have its new owner overwritten. */
  __atomic_store_n(&frozen_card100,0,__ATOMIC_RELEASE);
  uint32_t ours=3;if(!__atomic_compare_exchange_n(&active,&ours,0,0,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE)){
   __atomic_store_n(&held,1,__ATOMIC_RELEASE);return;
  }
 }
 __atomic_fetch_and(&maintenance_cards100,~bit,__ATOMIC_RELEASE);
}
extern "C" int iq4_stock_card_worker_safe_100(void){
 const uint64_t worker=__atomic_load_n(&gallery_worker100,__ATOMIC_ACQUIRE);
 return worker&&worker==iq4_native_current_tid_01()&&!__atomic_load_n(&held,__ATOMIC_ACQUIRE)&&
  __atomic_load_n(&bound,__ATOMIC_ACQUIRE)&&!__atomic_load_n(&active,__ATOMIC_ACQUIRE)&&
  !__atomic_load_n(&gallery_lease.state,__ATOMIC_ACQUIRE);
}
static void maintenance_rescan100(){
 const uint32_t pending=__atomic_load_n(&rescan_cards100,__ATOMIC_ACQUIRE)&
                        ~__atomic_load_n(&maintenance_cards100,__ATOMIC_ACQUIRE);
 if(!pending||!iq4_stock_card_worker_safe_100())return;
 for(unsigned i=0;i<2;++i)if(pending&(1u<<i)){
  const int reset=iq4_stock_jpeg_gallery_cold_reset_100(10u+i);
  if(reset<0){__atomic_store_n(&held,1,__ATOMIC_RELEASE);return;}
  if(reset==1){__atomic_store_n(&catalog_epoch,0,__ATOMIC_RELEASE);
   __atomic_fetch_and(&rescan_cards100,~(1u<<i),__ATOMIC_RELEASE);}
 }
}
extern "C" uintptr_t iq4_stock_jpeg_pending_clear_guard_55(uintptr_t cat,uint32_t index,uint32_t mask){
 if(__atomic_load_n(&pending_scope.active,__ATOMIC_ACQUIRE)==2&&pending_scope.tid==iq4_native_current_tid_01()){
  uintptr_t map,entry,node;if(cat!=pending_scope.catalog||mask!=256||index!=pending_scope.index||!word(cat+0x1b0,&map))return 0;
  entry=call(0x48f4f0,map,index);if(!entry||!word(entry+0x20,&node)||node!=pending_scope.node)return 0;
  char base[33]{};
  if(!catalog_basename157(node,base)||strcmp(base,job_base157)||
     iq4_new_raw_owner_current_157(node,index,&job_owner157)!=1)return 0;
  pending_scope.applied=1;
 }
 return call(0x48793c,cat,index,mask);
}
static int failed_pending_retire(){
 if(!own_job()||held||!job_node||!leases_clear())return 0;
 int owner=iq4_new_raw_owner_current_157(job_node,job_index,&job_owner157);
 if(failure_pending157)derived_failed157(owner);
 if(owner!=1)return owner;
 uintptr_t node,cat;char base[33]={};
 if(!selected_catalog(&cat)||!catalog_photo((int)job_index,&node,base))return -1;
 if(node!=job_node||strcmp(base,job_base157))return 0;
 uint32_t zero=0;if(!__atomic_compare_exchange_n(&pending_scope.active,&zero,1,0,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE))return -1;
 pending_scope.node=job_node;pending_scope.catalog=cat;pending_scope.index=job_index;pending_scope.applied=0;pending_scope.tid=iq4_native_current_tid_01();
 int ok=0;try{if(pending_scope.tid){__atomic_store_n(&pending_scope.active,2,__ATOMIC_RELEASE);
  call(0x8e25b0,binding.ifm,job_index);__atomic_store_n(&pending_scope.active,1,__ATOMIC_RELEASE);ok=pending_scope.applied;
 }}catch(...){__atomic_store_n(&held,1,__ATOMIC_RELEASE);}
 __atomic_store_n(&pending_scope.active,0,__ATOMIC_RELEASE);
 // The guard never called the native clear if its read was inconclusive.
 // Retry only this final metadata operation, never the render or publication.
 return ok?1:held?0:-1;
}
static int receipt_read(void*ctx,uintptr_t p,void*out,size_t n){return ctx==&binding&&rd(p,out,n);}
static int policy_snapshot113(void*ctx,Iq4NewRawPolicy55*out,bool resolve_follow){
 if(ctx!=&binding||!out||!bound||held||!viewmodel_shape())return 0;
 const uint32_t mode=(uint32_t)call(0x495448,binding.viewmodel+0x1d8);
 const uint32_t format=capture_format157(resolve_follow);
 const uint32_t size=__atomic_load_n(&size_choice,__ATOMIC_ACQUIRE);
 uint32_t crop=__atomic_load_n(&crop_choice,__ATOMIC_ACQUIRE);
 if(mode>5||format>2||crop>=IQ4_JPEG_CROP_CHOICES112||(size!=0&&size!=2))return 0;
 /* The UI's single atomic mode contains both enable and ratio: 0 is Off,
  * 1..8 are the shared ratio IDs. Resolve exactly once at admission, then
  * retain only concrete geometry in the card/tether capture snapshot.
  * The remembered ratio and opacity are not output-crop settings. */
 if(crop==IQ4_JPEG_CROP_FOLLOW_MASK112){
  /* A manual/uncaptured render has no immutable admission record. Do not
   * silently use a newer LV mask after a missing receipt or lock contention. */
  if(!resolve_follow){failure(IQ4_JPEG_FAILURE_CROP112,2);return 0;}
  crop=iq4_f1_mode_get_01();
  if(crop>IQ4_JPEG_CROP_MODE_17_6_112)return 0;
 }
 *out={format,size,mode,0,0,__atomic_load_n(&policy_generation,__ATOMIC_ACQUIRE),crop,0,0,0};return 1;
}
static int receipt_policy(void*ctx,Iq4NewRawPolicy55*out){return policy_snapshot113(ctx,out,true);}
/* The serial JPEG worker retains these exact successful publications even
 * across deferred retirement. A path or a presence bit alone cannot prove
 * which album, mounted card, directory and JPEG were actually written. */
static Iq4JpegMirror157 retirement_files157;
static uint64_t retirement_serial157;
static bool published_current157(uintptr_t cat,uintptr_t node,uint32_t index,const char*base){
 if(!raw_ticket.serial||retirement_serial157!=raw_ticket.serial||node!=job_node||index!=job_index||
    !jpeg_published_mask||jpeg_published_mask!=job_plan.jpeg_mask||!leases_clear())return false;
 for(unsigned i=0;i<2;++i)if(jpeg_published_mask&(1u<<i)){
  const uint32_t card=10+i;
  const int verified=iq4_stock_jpeg_gallery_published_157(cat,node,card,base,
     retirement_files157.relative[i],&retirement_files157.file[i],card==job_destination?gallery_reservation157:0);
  if(verified<0)__atomic_store_n(&held,1,__ATOMIC_RELEASE);
  if(verified!=1||!leases_clear())return false;
 }
 return true;
}
static int receipt_catalog(void*ctx,uintptr_t node,uint32_t index,const char*base,uint32_t raw_mask,int after_cleanup){
 if(ctx!=&binding||!node||!base||(raw_mask&~6u)||!iq4_stock_jpeg_bound_01())return 0;
 uintptr_t observed;char name[33]={};if(!catalog_photo((int)index,&observed,name)||observed!=node||strcmp(name,base))return 0;
 const uint32_t flags=(uint32_t)call(0x496df4,binding.ifm,index);if((flags&raw_mask)!=raw_mask)return 0;
 if(after_cleanup==IQ4_NEW_RAW_CATALOG_CHECK157)return 1;
 if(!own_job())return 0;
 if(after_cleanup==IQ4_NEW_RAW_CATALOG_RECHECK157){
  if(!gallery_reservation157||gallery_reservation157!=raw_ticket.serial)return 0;
  uintptr_t cat=0;
  return selected_catalog(&cat)&&published_current157(cat,node,index,base);
 }
 if(after_cleanup!=IQ4_NEW_RAW_CATALOG_PREPARE157)return 0;
 /* Until the exact original asynchronous Archive consumer has retired,
  * source/output token cleanup alone cannot permit source RAW removal. */
 if(!leases_clear()||
    (job_policy.sd_mode==4&&receipt_backup_quiet(ctx,binding.ifm,node,index)!=1))return 0;
 if(job_policy.format!=1)return 1;uintptr_t cat;if(!selected_catalog(&cat))return 0;
 if(gallery_reservation157||!published_current157(cat,node,index,base))return 0;
 const int prepare=iq4_stock_jpeg_gallery_prepare_retire_55(cat,node,index,job_destination,raw_ticket.serial);
 if(prepare==1)gallery_reservation157=raw_ticket.serial;
 if(prepare<0)__atomic_store_n(&held,1,__ATOMIC_RELEASE);return prepare==1;
}
extern "C" int iq4_stock_delete_lookup_guard_55(uintptr_t entry,uint32_t index){
 /* Original 496e90 already holds catalog+1c0. A refusal replays its current
  * entry+e byte instead of clearing a possibly different photo's RAW flag. */
 if(__atomic_load_n(&deleting.active,__ATOMIC_ACQUIRE)!=2||
    deleting.tid!=iq4_native_current_tid_01())return 1;
 uintptr_t node;if(index!=deleting.index||!word(entry+0x20,&node)||node!=deleting.node)return 0;
 deleting.applied=1;return 1;
}
static int receipt_removed(void*ctx,uintptr_t node,uint32_t index,uint32_t raw_mask){
 if(ctx!=&binding||!node||!raw_mask||(raw_mask&~6u)||!leases_clear())return 0;
 uintptr_t actual;char base[33]={};if(!catalog_photo((int)index,&actual,base)||actual!=node)return 0;
 uint32_t zero=0;if(!__atomic_compare_exchange_n(&deleting.active,&zero,1,0,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE))return 0;
 int ok=0;try{const uint32_t before=(uint32_t)call(0x496df4,binding.ifm,index);
  deleting.node=node;deleting.index=index;deleting.applied=0;deleting.tid=iq4_native_current_tid_01();
  if(deleting.tid){__atomic_store_n(&deleting.active,2,__ATOMIC_RELEASE);
   call(0x496e90,binding.ifm,index,raw_mask);
   __atomic_store_n(&deleting.active,1,__ATOMIC_RELEASE);
   ok=deleting.applied&&catalog_photo((int)index,&actual,base)&&actual==node&&
       (uint32_t)call(0x496df4,binding.ifm,index)==(before&~raw_mask);
   if(ok&&!(before&~raw_mask&6u)){uintptr_t cat;if(!selected_catalog(&cat))ok=0;
    else{const int committed=iq4_stock_jpeg_gallery_commit_retire_55(cat,node,index,job_destination,raw_ticket.serial);
     if(committed==1)gallery_reservation157=0;
     ok=committed==1;if(committed<0)__atomic_store_n(&held,1,__ATOMIC_RELEASE);}
   }
  }
 }catch(...){__atomic_store_n(&held,1,__ATOMIC_RELEASE);}
 __atomic_store_n(&deleting.active,0,__ATOMIC_RELEASE);return ok;
}
static int receipt_backup_quiet(void*ctx,uintptr_t ifm,uintptr_t node,uint32_t index){
 if(ctx!=&binding||ifm!=binding.ifm||!node||!iq4_stock_jpeg_bound_01())return 0;
 uintptr_t backup_vt,getter;
 if(!word(binding.group[0]+0x1c8,&backup_vt)||backup_vt!=0xbca8c8||
  !word(backup_vt+0x40,&getter)||getter!=0x5e7fb8||call(getter,binding.group[0]+0x1c8)>1)return 0;
 /* Original named client quiescence is checked again before every delete. */
 if(!backup_clients_quiet())return 0;
 uintptr_t cat,map,entry,actual;uint32_t count;uint8_t flags;uint16_t pending;
 if(!selected_catalog(&cat))return 0;CatalogLock lock(cat+0x1c0);
 if(!scalar(cat+0x1b8,&count)||index>=count||!word(cat+0x1b0,&map))return 0;
 entry=call(0x48f4f0,map,index);
 return entry&&word(entry+0x20,&actual)&&actual==node&&rd(entry+0xe,&flags,1)&&
  (flags&6u)==2u&&rd(entry+0x10,&pending,2)&&!(pending&0x80u);
}
static int bind_receipt(){Iq4NewRawOps55 ops={&binding,receipt_read,receipt_policy,receipt_catalog,receipt_removed,binding.fs[1],binding.fs[0],receipt_backup_quiet};return iq4_new_raw_bind_55(&ops)==1;}
static void dvfs_task_ready117(uintptr_t task,uintptr_t sd,uintptr_t ifm,
                               uintptr_t sd_power,uintptr_t xqd_power){
 uintptr_t value;uint32_t kind;
 if(!task||(task&7)||!pins()||!word(task,&value)||value!=0xdbce40||
    !scalar(task+0x1b8,&kind)||kind!=16||!word(task+0x1c8,&value)||value!=sd||
    !word(task+0x1d0,&value)||value!=ifm||!word(task+0x1d8,&value)||value!=sd_power||
    !word(task+0x1e0,&value)||value!=xqd_power)return;
 uintptr_t none=0;
 (void)__atomic_compare_exchange_n(&dvfs_task117,&none,task,0,__ATOMIC_RELEASE,__ATOMIC_RELAXED);
}
static void dvfs_worker_start117(uintptr_t task){
 if(__atomic_load_n(&dvfs_startup_dispatched117,__ATOMIC_ACQUIRE)||
    !task||task!=__atomic_load_n(&dvfs_task117,__ATOMIC_ACQUIRE))return;
 uintptr_t value,current;
 /* This avoids performing configuration/sysfs I/O on a menu/constructor
  * thread even if a foreign caller supplies the real task pointer. */
 if(!word(task,&value)||value!=0xdbce40||!iq4_native_current_tid_01()||
    !iq4_f4_native_current_02(&current)||current!=task)return;
 if(!__atomic_exchange_n(&dvfs_startup_dispatched117,1u,__ATOMIC_ACQ_REL))
  iq4_dvfs_startup_117();
}
extern "C" void iq4_stock_jpeg_ctor_01(uintptr_t task,uintptr_t sd,uintptr_t ifm,uintptr_t sd_power,uintptr_t xqd_power,uintptr_t sd_fs,uintptr_t main_sp){
 /* Preserve the original constructor, including native unwind, first. */
 call(0x8e0928,task,sd,ifm,sd_power,xqd_power,sd_fs);
 dvfs_task_ready117(task,sd,ifm,sd_power,xqd_power);
 try{uintptr_t registry,array,xqd,vt;uint32_t a,b;Binding candidate={};
  if(bound||!main_sp||!pins()||!word(main_sp+0x460,&registry)||!word(main_sp+0x1b00,&array)||!word(array+8,&xqd)||!group_shape(sd,4)||!group_shape(xqd,2)||!word(task,&vt)||vt!=0xdbce40||!scalar(task+0x1e8,&a)||!scalar(task+0x1ec,&b)||a>=32||b>=32)return;
  candidate.task=task;candidate.group[0]=sd;candidate.group[1]=xqd;candidate.ifm=ifm;candidate.power[0]=sd_power;candidate.power[1]=xqd_power;candidate.fs[0]=sd_fs;candidate.fs[1]=call(0x74e454,registry,11,1);candidate.native_out=a;candidate.source=b;if(!word(main_sp+0x1af0,&candidate.viewmodel)||!word(main_sp+0x1c88,&native_sequence))return;
  if(!fs_shape(0,sd_fs)||!fs_shape(1,candidate.fs[1]))return;binding=candidate;if(!viewmodel_shape())return;
  if(!power_shape(0,a,(const char*)0xdbc878,0)||!power_shape(1,b,(const char*)0xdbc878,0))return;
  /* One independent output client on the existing shared XQDWrite owner. */
  binding.extra_out=(uint32_t)call(0x8ca3ec,xqd_power,(uintptr_t)client_name);
  if(binding.extra_out==binding.source||!power_shape(1,binding.extra_out,client_name,0))return;
  binding.sd_source=(uint32_t)call(0x8ca3ec,sd_power,(uintptr_t)sd_source_name);
  if(binding.sd_source==binding.native_out||!power_shape(0,binding.sd_source,sd_source_name,0))return;
  Iq4Storage55Settings cfg={0,65,1};int state=iq4_storage55_settings_load_01(&cfg);
  if(state==IQ4_STORAGE55_SETTINGS_ABSENT){uint32_t original=(uint32_t)call(0x5e8c20,sd+0xe8);if(original>2)return;cfg.mode=original?2:0;}
  else if(state==IQ4_STORAGE55_SETTINGS_UNCERTAIN157){
   cfg.mode=0;
   __atomic_store_n(&format_uncertain157,1u,__ATOMIC_RELEASE);
  }else if(state!=IQ4_STORAGE55_SETTINGS_OK)return;
  /* A missing/corrupt size record retains working 4K. Foreign records are
   * never overwritten by the checked size setter. No retired Half settings
   * are read, migrated or used as an input to the RAW pipeline. */
  Iq4Jpeg8k80Settings size_setting={0};
  if(iq4_jpeg8k80_settings_load_80(&size_setting)==IQ4_JPEG8K80_SETTINGS_OK)
   size_choice=size_setting.choice==2?2u:0u;
  else size_choice=0;
  uint32_t crop_setting=0;
  crop_choice=iq4_jpeg_crop_settings_load_112(&crop_setting)==IQ4_JPEG_CROP_SETTINGS_OK112?crop_setting:0u;
  iq4_grain_restore_143();
  /* Cold JPEG-only can bind its true gallery only after our actual card
   * clients and receipt provider exist. Keep factory RAW storage available
   * while that finite bind runs; never rewrite the saved format on refusal. */
  format_choice=cfg.mode==1?0u:cfg.mode;call(0x5e7384,binding.group[0]+0x2a8,1);route(11);source_route(11);
  call(0x5e8c54,sd+0xe8,format_choice?1:0);if(call(0x5e8c20,sd+0xe8)!=(format_choice?1u:0u))return;
  __atomic_store_n(&destination,11,__ATOMIC_RELEASE);__atomic_store_n(&bound,1,__ATOMIC_RELEASE);
  if(!capture_idle()||!bind_receipt()){__atomic_store_n(&bound,0,__ATOMIC_RELEASE);return;}receipt_bound=1;
  uintptr_t cat;const int gallery_ready=selected_catalog(&cat)?iq4_stock_jpeg_gallery_bind_55(cat):0;
  if(cfg.mode==1){if(gallery_ready!=1||!iq4_stock_jpeg_only_gallery_bound_55()){
    failure(IQ4_JPEG_FAILURE_HOLD55,1);__atomic_store_n(&held,1,__ATOMIC_RELEASE);return;}
   /* An Archive/All refusal leaves the effective format at IIQ Only.
    * Keep the saved preference intact. Only expose JPEG Only after the
    * stock producer has acknowledged New, as on explicit menu selection. */
   if(!archive_allows_only()){
    failure(IQ4_JPEG_FAILURE_ARCHIVE55,2);return;}call(0x5e8c54,sd+0xe8,1);
   if(call(0x5e8c20,sd+0xe8)!=1){failure(IQ4_JPEG_FAILURE_HOLD55,2);__atomic_store_n(&held,1,__ATOMIC_RELEASE);return;}
   __atomic_store_n(&format_choice,1,__ATOMIC_RELEASE);
  }
 }catch(...){/* Binding never owns a request. Stock constructor remains usable. */__atomic_store_n(&bound,0,__ATOMIC_RELEASE);}
}
/* active==4 retains one exact receipt operation while its metadata lock is
 * contended. Unrendered tickets return to the native pending queue; finished
 * renders only finalize. The serial worker must not confuse these actions. */
enum DeferredReceipt154 { NoDeferred154, FinalizeDeferred154, RetryUnrendered155, ClearPending157,
                          MountPhoto157, MountThumbnail157 };
static DeferredReceipt154 deferred_receipt154;
static int retirement_result154;
class Job {bool installed,returned,deferred,mount_timeout;public:
 Job():installed(false),returned(false),deferred(false),mount_timeout(false){}
 bool retry()const{return deferred;}
 bool timed_out()const{return mount_timeout;}
 int abandon()const{return job_owner157.serial?iq4_new_raw_abandon_157(&job_owner157,mount_timeout):1;}
 bool start(uintptr_t task,int index,uintptr_t original_pc){
  if(task!=binding.task||!iq4_stock_jpeg_bound_01())return false;
  uint32_t zero=0;if(!__atomic_compare_exchange_n(&active,&zero,1,0,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE)){
   deferred=zero==2||zero==3||zero==4;return false;
  }
  __atomic_store_n(&last_failure,UINT64_C(0),__ATOMIC_RELEASE);job_node=0;
  job_thread=iq4_native_current_tid_01();if(!job_thread){__atomic_store_n(&active,0,__ATOMIC_RELEASE);return false;}installed=true;
  derived74={};job_snapshot={};job_rgb_seen=0;job_owner157={};job_base157[0]=0;
  retirement_serial157=0;retirement_files157={};failure_pending157=false;
  uintptr_t photo;char base[33]={};if(!catalog_photo(index,&photo,base))return false;job_node=photo;job_index=(uint32_t)index;
  memcpy(job_base157,base,sizeof base);
  const int snapshot=iq4_new_raw_policy_owner_157(photo,(uint32_t)index,&job_policy,&job_owner157);
  if(snapshot<0){deferred=true;return false;}
  const bool captured=snapshot==1;
  if(!captured&&!policy_snapshot113(&binding,&job_policy,false))return false;
  const uint32_t format=job_policy.format;if(!format||job_policy.crop>8||(job_policy.size!=0&&job_policy.size!=2))return false;
  if(format==1&&!archive_allows_only()){failure(IQ4_JPEG_FAILURE_ARCHIVE55,2);return false;}
  const uint32_t sd_mode=job_policy.sd_mode;
  uint32_t present=0;for(unsigned i=0;i<2;++i){uintptr_t flag=call(0x41497c,binding.group[i]+0x468);if(flag>1)return false;present|=(uint32_t)flag<<i;}
  const uint32_t raw_flags=(uint32_t)call(0x496df4,binding.ifm,(uint32_t)index);
  if(!iq4_storage_plan_55(format,sd_mode,present,raw_flags,&job_plan)||!job_plan.jpeg_mask)return false;
  if(!prepare_route(job_plan.primary_card,job_plan.source_card,mount_timeout))return false;
  job_destination=job_plan.primary_card;publishing_card=jpeg_published_mask=0;raw_ticket={};
  if(captured){const uint32_t native_jpeg_mask=((job_plan.jpeg_mask&1)?4u:0u)|((job_plan.jpeg_mask&2)?2u:0u);
   const int acquired=iq4_new_raw_acquire_owner_157(photo,(uint32_t)index,&job_policy,
       job_plan.raw_flags,native_jpeg_mask,&raw_ticket,&job_snapshot,&job_owner157);
   if(acquired<0){deferred=true;return false;}
   // Every admitted ordinary JPEG, including Both, needs its exact snapshot.
   // A missing ticket must never silently turn PC into an uncorrected export.
   if(acquired!=1)return false;
   /* Only this positively owned NEW ordinary capture may feed the pair.
    * Manual All/replay fallback and unacquired Both jobs remain stock-only. */
   if(original_pc==0x8e17c8&&acquired==1&&raw_ticket.serial){
    derived74={};derived74.capture.node=photo;derived74.capture.index=(uint32_t)index;
    derived74.capture.ticket=raw_ticket.serial;derived74.capture.format=format;
    derived74.capture.jpeg_mask=job_plan.jpeg_mask;derived74.capture.generation=job_policy.generation;
    memcpy(derived74.capture.base,base,sizeof base);
    /* Replay uses the same native IFM render buffer. A busy render has not
     * supplied RGB and must not begin/end (cancel) a two-shot observation. */
    derived74.ready=1;
   }
   const auto&pose=job_snapshot.perspective;
   if(job_snapshot.status_id)iq4_pc_photo_begin_114(job_snapshot.status_id,pose.pitch,
      pose.enabled&&pose.error!=PC91_METADATA&&__builtin_isfinite(pose.pitch));
  }else if(format==1)return false;
  return true;
 }
 void finish(){returned=true;}
 ~Job(){if(installed){if(!returned)__atomic_store_n(&held,1,__ATOMIC_RELEASE);if(!deferred_receipt154)derived_finish74(0);job_thread=0;__atomic_store_n(&active,deferred_receipt154?4u:0u,__ATOMIC_RELEASE);}}
};
static int retire_raw_ticket(int result,int allow_delete){
 if(!raw_ticket.serial)return result;
 const uint32_t mask=((jpeg_published_mask&1)?4u:0u)|((jpeg_published_mask&2)?2u:0u);
 const int published=iq4_new_raw_publication_55(raw_ticket,mask);
 if(published==IQ4_NEW_RAW_BUSY154)return IQ4_NEW_RAW_BUSY154;
 const bool cleanup=leases_clear();
 const int ended=iq4_new_raw_end_55(raw_ticket,allow_delete&&result==0&&published==1&&cleanup&&
                  (job_policy.format!=1||iq4_stock_jpeg_only_gallery_bound_55()));
 if(ended==IQ4_NEW_RAW_BUSY154)return IQ4_NEW_RAW_BUSY154;
 if(gallery_reservation157&&ended>0){
  /* After preparation an owner can be invalidated or a RAW can change.
   * Free only our provisional catalog slot after a definite refusal. */
  if(ended!=IQ4_NEW_RAW_KEPT55||gallery_reservation157!=raw_ticket.serial||
     iq4_stock_jpeg_gallery_abandon_retire_157(job_node,job_destination,raw_ticket.serial)!=1){
   __atomic_store_n(&held,1,__ATOMIC_RELEASE);return 5;
  }
  gallery_reservation157=0;
 }
 /* Zero means the exact receipt is missing or invalid.
  * Keep the ticket and stop further jobs instead of losing its owners. */
 if(ended<=0){__atomic_store_n(&held,1,__ATOMIC_RELEASE);return 5;}
 raw_ticket={};if(job_policy.format==1&&ended!=IQ4_NEW_RAW_OK55)return 5;
 return result;
}
static int finish_result154(int r){
 r=retire_raw_ticket(r,1);if(r==IQ4_NEW_RAW_BUSY154)return r;if(r>=2){if(held)failure(IQ4_JPEG_FAILURE_HOLD55,0);
   else{
   if(derived74.ready){derived74.ready=0;derived_failed157();}
   const int cleared=failed_pending_retire();
   if(cleared<0)deferred_receipt154=ClearPending157;
   else if(!cleared)failure(IQ4_JPEG_FAILURE_PENDING55,0);
   /* Stock keeps 7 after encode_write rejects pixels, even after it releases
    * its card clients. RGB has already been consumed: this is not the
    * pre-render busy case above. Once exact pending retirement is proven,
    * return terminal failure rather than telling the dispatcher to retry it.
    * Uncertain ownership/pending is never converted into a fake completion. */
   else if(r==7&&job_rgb_seen)r=5;
   }}
  if(r!=0)pc_job_report114(PC91_SAVE_FAILED);
  derived_finish74(r==0&&!held&&!raw_ticket.serial&&leases_clear());
 return r;
}
static void drain_retirement154(uintptr_t task){
 if(task!=binding.task||__atomic_load_n(&active,__ATOMIC_ACQUIRE)!=4||held)return;
 uintptr_t current=0;const uint64_t here=iq4_native_current_tid_01();
 if(!here||!iq4_f4_native_current_02(&current)||current!=task||!deferred_receipt154)return;
 uint32_t state=4;if(!__atomic_compare_exchange_n(&active,&state,1u,0,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE))return;
 job_thread=here;
#if !defined(IQ4_STOCK_JPEG_TEST) || defined(IQ4_DVFS_TEST117)
 Iq4DvfsWork117 performance;
#endif
 try{
  if(deferred_receipt154==MountPhoto157||deferred_receipt154==MountThumbnail157){
   // Account for this exact timeout before another card request. Receipt
   // contention must never grant an additional mount attempt.
   const int done=iq4_new_raw_abandon_157(&job_owner157,1);
   if(done==IQ4_NEW_RAW_MOUNT_RETRY157)deferred_receipt154=NoDeferred154;
   else if(done==1){
    if(deferred_receipt154==MountPhoto157)derived_failed157();
    deferred_receipt154=ClearPending157;
   }else if(done!=IQ4_NEW_RAW_BUSY154){
    __atomic_store_n(&held,1u,__ATOMIC_RELEASE);deferred_receipt154=NoDeferred154;
   }
  }
  if(deferred_receipt154==RetryUnrendered155){
   int retried=0;uintptr_t actual;char base[33]={};
   if(!job_rgb_seen&&!derived74.observed&&!derived74.active&&!jpeg_published_mask&&
      raw_ticket.serial&&leases_clear()&&catalog_photo((int)job_index,&actual,base)&&
      actual==job_node&&!strcmp(base,derived74.capture.base))
    retried=iq4_new_raw_retry_55(raw_ticket);
   if(retried==1){raw_ticket={};derived74={};deferred_receipt154=NoDeferred154;}
   else if(retried!=IQ4_NEW_RAW_BUSY154){
    // A definite rejection still follows the existing RAW-preserving failure
    // path; a temporary metadata lock must never enter this finalization.
    deferred_receipt154=FinalizeDeferred154;retirement_result154=7;
   }
  }
  if(deferred_receipt154==ClearPending157){
   const int cleared=failed_pending_retire();
   if(!cleared)failure(IQ4_JPEG_FAILURE_PENDING55,0);
   if(cleared>=0)deferred_receipt154=NoDeferred154;
  }else if(deferred_receipt154==FinalizeDeferred154&&
     finish_result154(retirement_result154)!=IQ4_NEW_RAW_BUSY154&&
     deferred_receipt154==FinalizeDeferred154)deferred_receipt154=NoDeferred154;
 }
 catch(...){__atomic_store_n(&held,1u,__ATOMIC_RELEASE);deferred_receipt154=NoDeferred154;derived_finish74(0);}
 job_thread=0;__atomic_store_n(&active,deferred_receipt154?4u:0u,__ATOMIC_RELEASE);
}
static int job(uintptr_t pc,uintptr_t task,int index){
#if !defined(IQ4_STOCK_JPEG_TEST) || defined(IQ4_DVFS_TEST117)
 /* Enter before route/source preparation, native render or the unbound
  * fallback. This scope includes DE mixing, encoding and card retirement. */
 Iq4DvfsWork117 performance;
#endif
 /* The stock dispatcher explicitly retries 7 and retains pending256 (the
  * pinned 8e0fbc/8e0fc0 branch and 600ms timer). This path acquires no node,
  * card, RGB or receipt, so it must never use terminal-failure retirement. */
 const unsigned actor154=__atomic_load_n(&active,__ATOMIC_ACQUIRE);
 if(actor154==3||actor154==4)return 7;
 if(!__atomic_load_n(&bound,__ATOMIC_ACQUIRE))return (int)call(pc,task,(uintptr_t)index);
 Job scope;if(!scope.start(task,index,pc)){
  if(scope.retry()){scope.finish();return 7;}
  if(own_job()&&job_node&&!held){
   const int released=scope.abandon();
   if(released==IQ4_NEW_RAW_MOUNT_RETRY157){scope.finish();return 7;}
   if(released==IQ4_NEW_RAW_BUSY154){
    if(scope.timed_out())deferred_receipt154=pc==0x8e17c8?MountPhoto157:MountThumbnail157;
    scope.finish();return 7;
   }
   if(released==1){
    if(pc==0x8e17c8)derived_failed157();
    if(failed_pending_retire()<0)deferred_receipt154=ClearPending157;
   }
  }
  scope.finish();return 3;
 }
 bool rendering24=false,timing4k=false;
 try{int r;
  {ReplaySaveScope120 replay_save(pc==0x8e17c8&&raw_ticket.serial?binding.ifm:0);
  if(job_policy.size==2){
   r=pc==0x8e17c8?(int)iq4_jpeg8k_begin_mode_80(task,binding.ifm,(uint32_t)index,job_node,job_policy.size):IQ4_JPEG_FAILURE_8K_SOURCE55;
   if(!r){rendering24=true;r=(int)call(pc,task,(uintptr_t)index);
    r=(int)iq4_jpeg8k_end_80((uint32_t)r);rendering24=false;}
   if(r>=IQ4_JPEG_FAILURE_8K_SOURCE55&&r<=IQ4_JPEG_FAILURE_8K_RENDER55)
    failure((uint32_t)r,r==IQ4_JPEG_FAILURE_8K_SOURCE55?
      (pc==0x8e17c8?iq4_jpeg8k_detail_80():IQ4_JPEG8K_DETAIL_INTERFACE80):0);
  }else {
   if(pc==0x8e17c8&&raw_ticket.serial){iq4_jpeg_timing_81_begin(0,binding.ifm,(uint32_t)index,job_node);timing4k=true;}
   r=(int)call(pc,task,(uintptr_t)index);
   if(timing4k){iq4_jpeg_timing_81_end(r);timing4k=false;}
  }
  }
  /* The native success path deliberately keeps card clients for the next
   * pending photo. This worker is serial and its native render has returned;
   * release only the exact clients already proven by the job binding before
   * finalizing its immutable publication receipt. A failed release remains
   * a failure with RAW retained, never a deferred deletion without identity. */
  if(r==0&&!retry_clients_clear120()){
   __atomic_store_n(&held,1,__ATOMIC_RELEASE);r=5;
  }
  /* 8e1940/8e1954: native IFM try-lock/render wait can return7 before
   * encode_write. Preserve its pending256 work and admitted RAW receipt:
   * the original dispatcher retries, then its 600ms timer wraps to index0.
   * Never retry partial publication, borrowed RGB or uncertain cleanup. */
  if(pc==0x8e17c8&&r==7&&!held&&!job_rgb_seen&&!derived74.observed&&!derived74.active&&
     !jpeg_published_mask&&retry_clients_clear120()){
   uintptr_t actual;char base[33]={};
   if(catalog_photo(index,&actual,base)&&actual==job_node&&
      !strcmp(base,job_base157)){
    /* A manual Both export can also wait on the shared replay buffer.
     * Retain native pending without granting any capture or RAW rights. */
    if(!raw_ticket.serial&&!job_owner157.serial&&job_policy.format==2&&
       iq4_new_raw_owner_current_157(actual,job_index,&job_owner157)==1){
     scope.finish();return 7;
    }
    if(raw_ticket.serial&&!strcmp(base,derived74.capture.base)){
     const int retried=iq4_new_raw_retry_55(raw_ticket);
     if(retried==1){raw_ticket={};derived74={};scope.finish();return 7;}
     if(retried==IQ4_NEW_RAW_BUSY154){deferred_receipt154=RetryUnrendered155;scope.finish();return 7;}
    }
   }
  }
  const int finished=finish_result154(r);
  if(finished==IQ4_NEW_RAW_BUSY154){deferred_receipt154=FinalizeDeferred154;retirement_result154=r;}
  scope.finish();return finished==IQ4_NEW_RAW_BUSY154?r:finished;}
 catch(...){try{if(rendering24){(void)iq4_jpeg8k_end_80(8);failure(IQ4_JPEG_FAILURE_8K_RENDER55,0);}
  if(timing4k){iq4_jpeg_timing_81_end(8);timing4k=false;}
  (void)retire_raw_ticket(5,0);}catch(...){__atomic_store_n(&held,1,__ATOMIC_RELEASE);}
  pc_job_report114(PC91_SAVE_FAILED);throw;}
}
extern "C" int iq4_stock_jpeg_thumbnail_01(uintptr_t task,int index){return job(0x8e1264,task,index);}
extern "C" int iq4_stock_jpeg_4k_01(uintptr_t task,int index){return job(0x8e17c8,task,index);}
static int own_job(){return active==1&&job_thread&&job_thread==iq4_native_current_tid_01();}
/* These are adapter wall durations, not CPU time or physical card speed.
 * The encoder's own setjmp returns inside its public native wrapper; this
 * outer scope also records native failures and C++ exception unwind. */
class JpegTiming80 {
 uint32_t phase;uint64_t started;
public:
 explicit JpegTiming80(uint32_t p):phase(p),started(own_job()?iq4_jpeg8k_clock_80():0){}
 ~JpegTiming80(){if(started){const uint64_t ended=iq4_jpeg8k_clock_80();
  if(ended>started)iq4_jpeg8k_timing_add_80(phase,ended-started);}}
};
extern "C" uint32_t iq4_stock_jpeg_presence_01(uintptr_t original){uintptr_t event=original;if(own_job()&&job_destination==11&&original==binding.group[0]+0x468)event=binding.group[1]+0x468;return(uint32_t)call(0x41497c,event);}
extern "C" uint64_t iq4_stock_jpeg_free_space_01(uintptr_t original){uintptr_t event=original;if(own_job()&&job_destination==11&&original==binding.group[0]+0xdc8)event=binding.group[1]+0xdc8;return(uint64_t)call(0x525034,event);}
static int write_guard(){try{unsigned i=(publishing_card?publishing_card:job_destination)==11?1:0;uintptr_t p;uint32_t c;return own_job()&&!held&&identities()&&word(binding.task+0x1b0,&p)&&p==binding.fs[i]&&word(binding.task+0x1d8,&p)&&p==binding.power[i]&&scalar(binding.task+0x1e8,&c)&&c==(i?binding.extra_out:binding.native_out)&&power_shape(source_card==11,source_card==11?binding.source:binding.sd_source,source_card==11?(const char*)0xdbc878:sd_source_name,1)&&power_shape(i,c,i?client_name:(const char*)0xdbc878,1)&&call(0x41497c,binding.group[i]+0x468)==1;}catch(...){__atomic_store_n(&held,1,__ATOMIC_RELEASE);return 0;}}
static int derived_guard74(){
 /* Same real card/identity predicates, with independent exception state.
  * It never invokes the original guard's native-held mutation. */
 try{const unsigned i=(publishing_card?publishing_card:job_destination)==11;
  uintptr_t p;uint32_t c;
  return derived74.active&&!__atomic_load_n(&derived_hold74,__ATOMIC_ACQUIRE)&&
   own_job()&&!held&&identities()&&word(binding.task+0x1b0,&p)&&p==binding.fs[i]&&
   word(binding.task+0x1d8,&p)&&p==binding.power[i]&&scalar(binding.task+0x1e8,&c)&&
   c==(i?binding.extra_out:binding.native_out)&&
   power_shape(source_card==11,source_card==11?binding.source:binding.sd_source,
               source_card==11?(const char*)0xdbc878:sd_source_name,1)&&
   power_shape(i,c,i?client_name:(const char*)0xdbc878,1)&&
   call(0x41497c,binding.group[i]+0x468)==1;
 }catch(...){derived74.outcome.unknown=1;__atomic_store_n(&derived_hold74,1,__ATOMIC_RELEASE);return 0;}
}
static int derived_request_valid74(const Iq4DeDerived74&d,const void*original,
 uint32_t original_w,uint32_t original_h,uint32_t w,uint32_t h){
 if(!d.rgb||d.rgb==original||!w||!h||w>IQ4_DOUBLE_MIX_MAX_EDGE_74||h>IQ4_DOUBLE_MIX_MAX_EDGE_74||
    (uint64_t)w*h>IQ4_DOUBLE_MIX_MAX_PIXELS_74||d.width!=w||d.height!=h||
    d.stride!=w*3||d.bytes!=(size_t)d.stride*h||d.base[0]!='D'||d.base[1]!='E'||d.base[8])return 0;
 for(unsigned n=2;n<8;++n)if(!((d.base[n]>='0'&&d.base[n]<='9')||
    (d.base[n]>='A'&&d.base[n]<='Z')))return 0;
 const uintptr_t p=(uintptr_t)d.rgb,q=(uintptr_t)original;const size_t n=d.bytes;
 const uint64_t original_bytes=(uint64_t)original_w*original_h*3;
 if(p>UINTPTR_MAX-n||q>UINTPTR_MAX-original_bytes||
    (p<q+original_bytes&&q<p+n)||
    !strcmp(d.base,derived74.capture.base))return 0;
 return 1;
}
/* Crop owns only a compact private RGB24 copy. Native RGB, RAW and the
 * two-shot reference stay full frame; all dimensions passed onward are real. */
struct JpegCropPixels112 {
 uint8_t *owned=nullptr;const void *pixels=nullptr;uint32_t width=0,height=0;
 ~JpegCropPixels112(){free(owned);}
 int color(uint64_t key,int(*guard)(void)){
  if(!key)return 1;
  if(!pixels||!width||!height||width>5660||height>5660||(uint64_t)width*height>24026700u)return 0;
  if(!owned){
#ifdef IQ4_STOCK_JPEG_TEST
   extern void *iq4_jpeg_crop_test_allocate_112(size_t);
   owned=(uint8_t*)iq4_jpeg_crop_test_allocate_112((size_t)width*height*3);
#else
   owned=(uint8_t*)malloc((size_t)width*height*3);
#endif
   if(!owned)return 0;
  }
  if(!iq4_lut_rgb_133(key,(const uint8_t*)pixels,owned,width,height,guard))return 0;
  pixels=owned;return 1;
 }
 int prepare(const void*rgb,uint32_t w,uint32_t h,uint32_t choice,int(*guard)(void)){
  pixels=rgb;width=w;height=h;
  if(!rgb||!w||!h||w>5660||h>5660||(uint64_t)w*h>24026700u||choice>8)return 0;
  if(!choice)return !guard||guard();
  Iq4JpegCrop112 plan{};size_t source_bytes=0;
  if(!iq4_jpeg_crop_plan_112(w,h,choice,&plan)||
     !iq4_jpeg_crop_bytes_112(w,h,&source_bytes)||!plan.bytes||
     (guard&&!guard()))return 0;
#ifdef IQ4_STOCK_JPEG_TEST
  extern void *iq4_jpeg_crop_test_allocate_112(size_t);
  owned=(uint8_t*)iq4_jpeg_crop_test_allocate_112(plan.bytes);
#else
  owned=(uint8_t*)malloc(plan.bytes);
#endif
  if(!owned)return 0;
  Iq4JpegCrop112 actual{};
  if(!iq4_jpeg_crop_rgb24_112((const uint8_t*)rgb,source_bytes,w,h,choice,owned,plan.bytes,&actual)||
     (guard&&!guard()))return 0;
  pixels=owned;width=actual.width;height=actual.height;return 1;
 }
};
static void derived_prepare74(uintptr_t encoder,uintptr_t fn,const void*rgb,uint32_t w,uint32_t h){
 if(!derived74.active||derived74.observed)return;derived74.observed=1;
 /* Use the same native 4K/24MP RGB dimensions as the admitted ordinary job.
  * No thumbnail/downscale/upscale. The core owns the first copy, borrows the
  * second only for this call and returns its independent in-place result. */
 try{Iq4DeDerived74 request={};
  if(!w||!h||w>IQ4_DOUBLE_MIX_MAX_EDGE_74||h>IQ4_DOUBLE_MIX_MAX_EDGE_74||
     (uint64_t)w*h>IQ4_DOUBLE_MIX_MAX_PIXELS_74||
     (job_policy.size==2?(w>h?w:h)!=5660u:(w>3840u||h>3840u)))return;
  const int requested=iq4_de_capture_rgb_worker_74(&derived74.capture,rgb,w,h,&request);
  if(requested!=1)return;derived74.outcome.requested=1;
  if(__atomic_load_n(&derived_hold74,__ATOMIC_ACQUIRE)){derived74.outcome.unknown=1;return;}
  if(!derived_request_valid74(request,rgb,w,h,w,h)||!derived_guard74())return;
  /* The exact native encoder accepts a caller output/capacity. Keep the
   * ordinary task+1f8 JPEG intact while encoding one optional second output. */
  derived74.jpeg=(uint8_t*)derived_allocate74(104857600u);if(!derived74.jpeg)return;
  JpegCropPixels112 cropped;
  if(!cropped.prepare(request.rgb,w,h,job_policy.crop,derived_guard74)||!cropped.color(job_policy.lut,derived_guard74))return;
  Iq4GlowPixels142 glow;
  if(!glow.prepare(job_policy.glow,(const uint8_t*)cropped.pixels,cropped.width,cropped.height,derived_guard74,cropped.owned))return;
  Iq4GrainPixels143 grain;
  if(!grain.prepare(job_policy.grain,glow.pixels,cropped.width,cropped.height,derived_guard74,glow.owned?glow.owned:cropped.owned))return;
  const int count=(int)call(fn,encoder,(uintptr_t)grain.pixels,cropped.width,cropped.height,100,
                            (uintptr_t)derived74.jpeg,104857600u);
  if(count<4||count>104857600||derived74.jpeg[0]!=0xff||derived74.jpeg[1]!=0xd8||
     derived74.jpeg[count-2]!=0xff||derived74.jpeg[count-1]!=0xd9)return;
  derived74.bytes=(uint32_t)count;memcpy(derived74.base,request.base,sizeof derived74.base);
  derived74.outcome.encoded=1;
 }catch(...){derived74.outcome.unknown=1;__atomic_store_n(&derived_hold74,1,__ATOMIC_RELEASE);}
}
static void derived_publish74(const char*root,const char*ordinary_relative,uint32_t card){
 if(!derived74.active||!derived74.outcome.encoded||!derived74.jpeg||
    !derived74.bytes||(card!=10&&card!=11)||
    !(derived74.capture.jpeg_mask&(1u<<(card-10)))||
    (derived74.outcome.published_mask&(1u<<(card-10)))||
    __atomic_load_n(&derived_hold74,__ATOMIC_ACQUIRE))return;
 try{const size_t length=strnlen(ordinary_relative,256);
  if(length<18||length>=256||memcmp(ordinary_relative,"DCIM/",5)||ordinary_relative[13]!='/')return;
  char relative[27];memcpy(relative,ordinary_relative,14);memcpy(relative+14,derived74.base,8);
  memcpy(relative+22,".JPG",5);
  if(!strcmp(relative,ordinary_relative))return;
  const int result=iq4_stock_jpeg_publish_01(root,relative,derived74.jpeg,derived74.bytes,derived_guard74);
  if(result==1){derived74.outcome.published_mask|=1u<<(card-10);
   /* Copy only. The caller 8e0f58 still uses its old index after our return.
    * Archive mirrors never create a second replay record. */
   uintptr_t cat;if(card==job_destination&&selected_catalog(&cat))
    (void)iq4_de_gallery_offer_77(cat,card,derived74.base,relative);
  }
  if(result<0){derived74.outcome.unknown=1;__atomic_store_n(&derived_hold74,1,__ATOMIC_RELEASE);}
  derived74.outcome.published=derived74.outcome.published_mask==derived74.capture.jpeg_mask;
 }catch(...){derived74.outcome.unknown=1;__atomic_store_n(&derived_hold74,1,__ATOMIC_RELEASE);}
}
static int publish_card(uintptr_t task,const char*base,uint32_t count,uint32_t card,Iq4JpegMirror157*pair){
 const unsigned i=card==11;const uint32_t token=i?binding.extra_out:binding.native_out;
 const bool mirror=card!=job_destination;int result=0;bool requested=false;
 try{
  if(mirror){if(!write_guard())return 0;uint32_t mask;
   if(!scalar(binding.power[i]+0x17c,&mask)||(mask&(1u<<token)))return 0;
   /* Request sets this previously clear, worker-owned client bit before it
    * waits. Timeout or an exception can still own it, so every result must
    * reach the exact release below. No foreign client bit is cleared. */
   requested=true;
   if(call(0x8ca888,binding.power[i],token,6000)==0){route(card);publishing_card=card;}
  }
  if((!mirror||publishing_card==card)&&write_guard()&&(call(0x8e1f7c,task,(uintptr_t)base)&255)&&write_guard()){
   char relative[256],root[256],resolved[256];
   if(rd(task+0x64001f8,relative,sizeof relative)&&memchr(relative,0,sizeof relative)&&
      rd(binding.fs[i]+0x15,root,sizeof root)&&memchr(root,0,sizeof root)&&
      (call(0x827348,binding.fs[i],(uintptr_t)relative,(uintptr_t)resolved)&255)&&memchr(resolved,0,sizeof resolved)){
    const size_t prefix=strlen(root);if(strlen(resolved)>=prefix&&!memcmp(resolved,root,prefix)){
     {JpegTiming80 timing(IQ4_JPEG8K_WRITE80);
      const char*name=resolved+prefix;
      if(pair&&strlen(name)<sizeof pair->relative[i]){
       result=iq4_stock_jpeg_publish_identified_157(root,name,(const void*)(task+0x1f8),count,write_guard,&pair->file[i]);
       if(result==1)memcpy(pair->relative[i],name,strlen(name)+1);
      }else result=iq4_stock_jpeg_publish_01(root,name,(const void*)(task+0x1f8),count,write_guard);}
     /* Ordinary success is immutable here. The extra output uses this same
      * existing lease and its own independent status/name/data. */
     if(result==1)derived_publish74(root,resolved+prefix,card);
    }
   }
  }
 }catch(...){__atomic_store_n(&held,1,__ATOMIC_RELEASE);result=-1;}
 if(mirror){
  /* The original call's output fields and requester are restored before its
   * own cleanup. The independent mirror lease never adopts its client bit. */
  route(job_destination);publishing_card=0;
  if(requested)try{if(!release_probe(i,token)){__atomic_store_n(&held,1,__ATOMIC_RELEASE);result=-1;}}
   catch(...){__atomic_store_n(&held,1,__ATOMIC_RELEASE);result=-1;}
 }
 if(result<0)__atomic_store_n(&held,1,__ATOMIC_RELEASE);
 if(result!=1)failure(IQ4_JPEG_FAILURE_CARD55,(uint32_t)(result<0?2:card));
 if(result==1)jpeg_published_mask|=1u<<i;return result==1;
}
static int publish_buffer(uintptr_t task,const char*base,uint32_t count){
 const uintptr_t pixels=task+0x1f8;unsigned char marker[2];
 if(count<4||count>104857600||!rd(pixels,marker,2)||marker[0]!=0xff||marker[1]!=0xd8||
  !rd(pixels+count-2,marker,2)||marker[0]!=0xff||marker[1]!=0xd9){
  failure(IQ4_JPEG_FAILURE_ENCODE157,1);return 0;
 }
 if(!write_guard())return 0;
 /* The independent native SD JPEG delete branch exists only in mode 2.
  * Only new Both captures can prove this relationship, never a manual
  * render, a cold basename match, or a JPEG-only RAW retirement. */
 Iq4JpegMirror157 proof{};
 Iq4JpegMirror157*pair=job_policy.format==2&&job_policy.sd_mode==2&&
  job_destination==11&&job_plan.jpeg_mask==3&&job_plan.raw_flags==2&&raw_ticket.serial?&proof:nullptr;
 const bool only=job_policy.format==1&&raw_ticket.serial;
 Iq4JpegMirror157*files=only?&proof:pair;
 if(!publish_card(task,base,count,job_destination,files))return 0;
 const uint32_t peer=job_destination==11?10:11;
 if((job_plan.jpeg_mask&(1u<<(peer-10)))&&!publish_card(task,base,count,peer,files))return 0;
 const int complete=jpeg_published_mask==job_plan.jpeg_mask;
 if(complete&&only){retirement_files157=proof;retirement_serial157=raw_ticket.serial;}
 if(complete&&pair&&pair->file[0].bytes&&pair->file[1].bytes){
  uintptr_t cat=0;
  if(selected_catalog(&cat))iq4_jpeg_pair_record_157(cat,job_node,raw_ticket.serial,pair);
 }
 if(complete)iq4_capacity_observe_jpeg_70(count);
 return complete;
}
/* This buffer belongs only to the ordinary JPEG encoder call. Neither
 * native RGB nor RAW is modified. All return/exception paths release it. */
struct PerspectivePixels91 {
 uint8_t *owned=nullptr;const void *pixels=nullptr;unsigned enabled=0,success_status=PC91_SAVED;
 Iq4JpegCrop112 cut{};
 ~PerspectivePixels91(){free(owned);}
 int output(JpegCropPixels112 &out,uint32_t w,uint32_t h){
  if(!owned)return out.prepare(pixels,w,h,job_policy.crop,write_guard);
  // The projected pixels already have the frozen crop. Hand ownership to
  // the effect chain and release it before preparing the paired image.
  if(!write_guard())return 0;
  out.width=cut.width;out.height=cut.height;out.pixels=out.owned=owned;
  owned=nullptr;pixels=nullptr;
  return !job_policy.crop||write_guard();
 }
 int reject(unsigned why){pc_job_report114(why);failure(IQ4_JPEG_FAILURE_PERSPECTIVE91,why);return 0;}
 int uncorrected(){success_status=PC104_UNCORRECTED_SAVED;return 1;}
 int prepare(const void*rgb,uint32_t w,uint32_t h){
  pixels=rgb;if(!raw_ticket.serial)return 1; // Historical/manual export has no capture pose/status token.
  // Copied atomically with the ticket before native rendering starts. No
  // receipt lock or mutable PC configuration is consulted in the RGB path.
  const Iq4PcCapture91 shot=job_snapshot.perspective;
  if(!shot.enabled){pc_job_report114(PC92_DISABLED);return 1;}
  enabled=1;if(shot.error&&shot.error!=PC91_RANGE)return reject(shot.error);
  uint32_t sw=0,sh=0;int32_t rotation=-1,canonical=-1;
  if(!scalar(job_node+0x38,&sw)||!scalar(job_node+0x3c,&sh)||!rd(job_node+0x70,&rotation,4)||
     sw!=14204||sh!=10652||!pc90_rotation_101(rotation,&canonical)||canonical!=shot.rotation)
   return reject(PC91_SOURCE);
  if(!iq4_pc_valid_pitch157(shot.pitch))return reject(PC91_METADATA);
  if(shot.focal<20||shot.focal>250)return reject(PC91_LENS);
  if(w<2||h<2||w>5660||h>5660||(uint64_t)w*h>24026700u)return reject(PC91_SOURCE);
  // Verified source + a finite captured angle outside the correction domain:
  // encode the original RGB normally. This is not a corrected-success claim.
  if(shot.error==PC91_RANGE||!(shot.pitch>=-35&&shot.pitch<=35))return uncorrected();
  pc_job_report114(PC91_WORKING);
  if(shot.pitch==0){success_status=PC92_LEVEL_SAVED;return 1;} // Do not label unmodified pixels as corrected.
  Pc90Plan plan;
  if(!pc90_plan_oriented(shot.rotation,shot.pitch,(float)shot.focal,53.4f,40.0f,&plan))return uncorrected();
  if(!iq4_jpeg_crop_plan_112(w,h,job_policy.crop,&cut)){
   failure(IQ4_JPEG_FAILURE_CROP112,1);return 0;
  }
#ifdef IQ4_STOCK_JPEG_TEST
  extern void *iq4_pc_test_allocate_91(size_t);
  owned=(uint8_t*)iq4_pc_test_allocate_91(cut.bytes);
#else
  owned=(uint8_t*)malloc(cut.bytes);
#endif
  if(!owned)return reject(PC91_MEMORY);
  if(!pc91_resample_crop157((const uint8_t*)rgb,owned,w,h,&plan,write_guard,cut))return reject(PC91_CANCELLED);
  pixels=owned;return 1;
 }
};
extern "C" int iq4_stock_jpeg_encode_write_01(uintptr_t task,const char*base,const void*rgb,uint32_t w,uint32_t h){
 if(!__atomic_load_n(&bound,__ATOMIC_ACQUIRE))return(int)call(0x8e1d70,task,(uintptr_t)base,(uintptr_t)rgb,w,h);
 if(own_job())job_rgb_seen=1;
 if(task!=binding.task||!base||!rgb||!w||!h||!write_guard())return 0;
 /* The frozen mode supplies its own native render. A stock 4K fallback or
  * a differently sized result relabelled as 24MP is never published. */
 const uint32_t target=job_policy.size==2?5660u:0u;
 if(target&&(w>h?w:h)!=target){failure(IQ4_JPEG_FAILURE_8K_RENDER55,0);return 0;}
 if(w>5660||h>5660)return 0;
 if(derived74.ready){derived74.ready=0;
  try{derived74.active=iq4_de_capture_begin_worker_74(&derived74.capture)==1;}
  catch(...){__atomic_store_n(&derived_hold74,1,__ATOMIC_RELEASE);}
 }
 PerspectivePixels91 corrected;
 try{if(!corrected.prepare(rgb,w,h))return 0;
  uintptr_t encoder,vt,fn;if(!word(task+0x1f0,&encoder)||!word(encoder,&vt)||vt!=0xdce100||!word(vt+0x20,&fn)||fn!=0x98d8a8)return 0;
  const uintptr_t pixels=task+0x1f8;int count;uint32_t output_width=w,output_height=h;
  {JpegCropPixels112 cropped;
   if(!corrected.output(cropped,w,h)){
    failure(IQ4_JPEG_FAILURE_CROP112,1);return 0;
   }
   if(!cropped.color(job_policy.lut,write_guard)){
    failure(IQ4_JPEG_FAILURE_LUT157,1);return 0;
   }
   output_width=cropped.width;output_height=cropped.height;
   Iq4GlowPixels142 glow;
   if(!glow.prepare(job_policy.glow,(const uint8_t*)cropped.pixels,output_width,output_height,write_guard,cropped.owned))return 0;
   Iq4GrainPixels143 grain;
   if(!grain.prepare(job_policy.grain,glow.pixels,output_width,output_height,write_guard,glow.owned?glow.owned:cropped.owned))return 0;
   JpegTiming80 timing(IQ4_JPEG8K_ENCODE80);
   try{count=(int)call(fn,encoder,(uintptr_t)grain.pixels,output_width,output_height,100,pixels,104857600u);}
   catch(...){failure(IQ4_JPEG_FAILURE_ENCODE157,2);throw;}
  }
  unsigned char marker[2];
  if(count>=4&&count<=104857600&&rd(pixels,marker,2)&&marker[0]==0xff&&marker[1]==0xd8&&
     rd(pixels+(uint32_t)count-2,marker,2)&&marker[0]==0xff&&marker[1]==0xd9){
   if(raw_ticket.serial&&write_guard())iq4_tether_jpeg_offer_146(job_node,&job_policy,&job_snapshot,
    (const uint8_t*)pixels,(uint32_t)count,output_width,output_height,corrected.success_status);
   derived_prepare74(encoder,fn,rgb,w,h);
  }
  // Ordinary 4K/24MP only. The receipt freezes this photograph's native
  // timestamp before queueing; missing metadata never drops valid JPEG bytes.
  // Keep the derived/composite JPEG's existing APP1/thumbnail contract intact.
  if(count>0&&raw_ticket.serial&&job_snapshot.capture_seconds)
   count=(int)iq4_jpeg_metadata_add_97((uint8_t*)pixels,(uint32_t)count,104857600u,job_snapshot.capture_seconds,output_width,output_height);
  if(count<=0)failure(IQ4_JPEG_FAILURE_ENCODE157,0);
  const int result=count>0?publish_buffer(task,base,(uint32_t)count):0;
  if(corrected.enabled)pc_job_report114(result?corrected.success_status:PC91_SAVE_FAILED);
  return result;
 }catch(...){pc_job_report114(PC91_SAVE_FAILED);__atomic_store_n(&held,1,__ATOMIC_RELEASE);return 0;}
}

#ifndef IQ4_STOCK_JPEG_TEST
extern "C" unsigned iq4_f4_mode_enabled_62(void);
#else
extern "C" unsigned iq4_de_replay_test_video_77(void);
#endif
static int replay_pins77(){
 unsigned char data[64];for(const auto&p:DeReplayPins77)for(size_t off=0;off<p.bytes;off+=sizeof data){
  size_t n=p.bytes-off;if(n>sizeof data)n=sizeof data;
  if(!rd(p.va+off,data,n)||memcmp(data,p.data+off,n))return 0;
 }
#ifndef IQ4_STOCK_JPEG_TEST
 uint32_t opcode;const int64_t delta=(int64_t)(uintptr_t)iq4_de_replay_wait_77-INT64_C(0x8e0c30);
 if((delta&3)||delta<-(INT64_C(1)<<27)||delta>=(INT64_C(1)<<27)||!scalar(0x8e0c30,&opcode)||
  opcode!=(UINT32_C(0x94000000)|((uint32_t)(delta>>2)&0x3ffffff)))return 0;
#endif
 return 1;
}
extern "C" uintptr_t iq4_de_replay_wait_77(uintptr_t task,uint32_t timeout){
 /* A card notification can arrive AFTER this worker begins waiting with no
  * pending work. It only marks our atomic request; it does not enqueue an
  * event on this JPEG task. Never fall back to an infinite wait on a valid
  * worker merely because the request was clear at entry. */
 for(;;){
  dvfs_worker_start117(task);
  uint32_t wait_ms=600;
  const bool ready=__atomic_load_n(&bound,__ATOMIC_ACQUIRE)!=0;
  if(ready){
   if(task!=binding.task||__atomic_load_n(&held,__ATOMIC_ACQUIRE))
    return call(0x71384c,task,timeout);
   uint64_t no_worker=0;
   const uint64_t here=iq4_native_current_tid_01();
   if(here)(void)__atomic_compare_exchange_n(&gallery_worker100,&no_worker,here,0,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE);
   drain_retirement154(task);
   iq4_new_raw_sd_pending_118(binding.ifm);
   maintenance_rescan100();
  }else{
   /* The original constructor may start its thread before our binding is
    * published. Do no card work then, but allow binding to become visible. */
   uintptr_t vt;if(!word(task,&vt)||vt!=0xdbce40)return call(0x71384c,task,timeout);
  }
  const bool pending=iq4_de_gallery_pending_77()||iq4_stock_jpeg_gallery_cold_pending_55()||iq4_lut_import_pending_133();
  /* A different client can release its power lease between our two
   * identity reads. Skip I/O for this turn but still use the bounded
   * wait below: an outstanding gallery/LUT request has no native event. */
  if(ready&&pending&&__atomic_load_n(&held,__ATOMIC_ACQUIRE))return call(0x71384c,task,timeout);
  if(ready&&pending&&iq4_stock_jpeg_bound_01()){
#ifdef IQ4_STOCK_JPEG_TEST
   const unsigned video=iq4_de_replay_test_video_77();
#else
   const unsigned video=iq4_f4_mode_enabled_62();
#endif
   if(!video&&iq4_stock_storage_normalize_idle_55()){
    int drained=0;
    {
#if !defined(IQ4_STOCK_JPEG_TEST) || defined(IQ4_DVFS_TEST117)
     Iq4DvfsWork117 performance; /* Finite gallery work only, never the wait. */
#endif
     static bool give_cold_turn157=false; // Only the registered serial JPEG worker.
     if(iq4_lut_import_pending_133())drained=iq4_lut_import_drain_133();
     else if(iq4_de_gallery_pending_77()&&
             !(give_cold_turn157&&iq4_stock_jpeg_gallery_cold_pending_55())){
      drained=iq4_de_gallery_drain_77();give_cold_turn157=drained==3;
     }else if(iq4_stock_jpeg_gallery_cold_pending_55()){
      unsigned advanced=0;
      give_cold_turn157=false;drained=iq4_stock_jpeg_gallery_cold_batch_157(&advanced);
      // A busy/removing card also returns 3. Accelerate only real progress
      // through an idle batch, never empty retries or interrupted probes.
      if(drained==3&&advanced)wait_ms=100;
     }
    }
    if(drained<0)return call(0x71384c,task,timeout);
   }
  }
  /* Preserve every real event and consume only timeout NULL internally:
   * the native caller immediately dereferences event->name. No new thread,
   * synthetic event or card lease is needed while no work is pending. */
  const uintptr_t event=call(0x71384c,task,timeout&&timeout<wait_ms?timeout:wait_ms);
  if(event)return event;
 }
}
