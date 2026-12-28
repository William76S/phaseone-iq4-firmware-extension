#include "../cube_lut_133/lut.h"
#include "../halation_142/glow.h"
#include "../film_grain_143/grain.h"
#include "../cube_lut_133/test_support.h"
#include "../perspective_90/capture.h"
/* Actual production runtime; native camera, codec, cards and pairing core are
 * explicit host fixtures. This never accesses a camera or real card path. */
#include "../f3_stock_jpeg_xqd_01/stock.h"
#include "../jpeg_pair_delete_61/pair.h"
#include "../stock_storage_router_55/settings.h"
#include "../stock_storage_router_55/status.h"
#include "../stock_storage_router_55/router.h"
#include "../stock_new_raw_receipt_55/receipt.h"
#include "../tether_jpeg_97/share146.h"
#include "../double_exposure_74/core.h"
#include "../double_exposure_gallery_77/gallery.h"
#include "../stock_storage_router_55/gallery_lease.h"
#include "../jpeg_8k_80/size_settings.h"
#include "../jpeg_crop_112/settings.h"
#include "../jpeg_crop_112/crop.h"
#include "../perspective_90/resample.h"
#include "../jpeg_8k_80/render.h"
#include "../jpeg_4k_rollback_61/size.h"
extern "C" void iq4_jpeg_replay_cancel_120(uintptr_t);
extern "C" uintptr_t iq4_de_replay_wait_77(uintptr_t,uint32_t);
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <vector>
#include <string>
#include <stdexcept>
struct Range{uintptr_t a;size_t n;};struct Seg{uintptr_t va;size_t n,off;};
static std::vector<Range> ranges;static std::vector<Seg> segments;static std::vector<unsigned char> image;
static uintptr_t task,group[2],power[2],fs[2],ifm,encoder,sp,array,catalog,node,map_entry,viewmodel,sequence_group;
static unsigned present[2]={0,1},catalog_flags=2,sd_mode,backup_mode=1,mode=1,size_mode=1,pending;
static unsigned ordinary_encodes,derived_encodes,ordinary_publishes,derived_publishes,requests,releases,pending_clears;
static unsigned native_cancel120;
static unsigned replay_pending,replay_offers,replay_drains,wait_calls,video_mode,selfreads;
static unsigned cold_pending,cold_drains,cold_dirty_calls;
static unsigned power_reads157;
static unsigned dvfs_startups117;
static uint64_t host_tid117=77;
static uintptr_t host_current117;
static bool native_ctor_inflight117;
static std::string idle_work_order;
static unsigned receipt_active,receipt_retired,reported_mask,ended_ok,cleanup_done,receipt_state,receipt_retries,native_attempts;
static unsigned begin_calls,rgb_calls,end_calls,end_ok,encoded_at_end,published_at_end,unknown_at_end,mask_at_end;
static unsigned rejected_before_rgb157;
extern "C" void iq4_de_capture_failed_157(uintptr_t n,uint32_t i,uint32_t){
 assert(n==node&&i==1);++rejected_before_rgb157;
}
static Iq4Storage55Settings format_saved={2,65,1};static Iq4DeCapture74 current_capture;
static uint8_t source_rgb[8*6*3],extra_rgb[8*6*3];
static uint8_t *rgb24,*extra24;
static const char*scenario;static unsigned cycle=1;
static unsigned publication_busy154,end_busy154,tail_busy154,retirement_io154;
static bool retire_case154(){return strstr(scenario,"retire154")!=nullptr;}
static unsigned retry_busy155,retry_attempts155;
static bool retry_case155(){return !strncmp(scenario,"replay_retry_busy_",18);}
static uint32_t review_w,review_h,review_crop;static int32_t review_rotation;static float review_pitch;
static unsigned acquire_calls114,pc_legacy_reads114;
static unsigned format_allowed_calls,raw_dialog_active,capture_busy;
static unsigned available100[2]={1,1},cold_resets100;
static bool maintenance_cas100;
static uint32_t extension_size,render_begin_calls,render_end_calls;
static uint32_t crop_saved,crop_frozen,crop_allocations;
static uint64_t lut_test_key133;
static uint32_t glow_test_cfg142;
static uint64_t grain_test_cfg143;
static uint32_t mask_mode113,mask_reads113;
static uint32_t crop_policy_reads113;
static Iq4NewRawOps55 receipt_ops113;
static unsigned admit_while_enabling157;
static void concurrent_policy157(unsigned at){
 if(at!=admit_while_enabling157)return;
 admit_while_enabling157=0;
 uint32_t visible=99;Iq4NewRawPolicy55 snapshot{};
 assert(iq4_stock_storage_capture_format_55(&visible)&&!visible);
 assert(receipt_ops113.policy(receipt_ops113.context,&snapshot)==1&&!snapshot.format);
}
extern "C" void iq4_tether_jpeg_offer_146(uintptr_t n,const Iq4NewRawPolicy55*p,const Iq4NewRawSnapshot114*s,const uint8_t*b,uint32_t count,uint32_t w,uint32_t h,unsigned status){
 assert(n==node&&p&&s&&b&&count>=4&&w&&h&&b[0]==255&&b[1]==216&&b[count-2]==255&&b[count-1]==217);
 assert(status==PC91_SAVED||status==PC92_LEVEL_SAVED||status==PC104_UNCORRECTED_SAVED);
}
extern "C" unsigned iq4_f1_mode_get_01(){++mask_reads113;return mask_mode113;}
static std::vector<uint8_t> crop_source_before;
static uint64_t timing_now=10000,timing_ns[3];
static unsigned timing_clock_calls,timing_add_calls,timing_active,timing4k_begin_calls,timing4k_end_calls;
static int timing4k_result;
static bool is(const char*s){return !strcmp(scenario,s)||(!strcmp(scenario,"repeat_unknown")&&!strcmp(s,"derived_unknown"));}
static bool startup_case117(){return !strncmp(scenario,"startup_",8);}
static bool timing_case(){return !strncmp(scenario,"timing_4k_",10);}
static bool crop_case(){return !strncmp(scenario,"crop_",5)||is("grain4k_effects");}
static bool follow_case113(){return strstr(scenario,"follow")!=nullptr;}
static bool crop_portrait(){return crop_case()&&strstr(scenario,"portrait");}
static bool zoom_case120(){return !strncmp(scenario,"zoom_save_",10);}
static bool lease_case121(){return !strncmp(scenario,"lease_",6);}
static bool mirror_case121(){return !strncmp(scenario,"lease_mirror_",13);}
static bool native24_case(){if(review_w)return (review_w>review_h?review_w:review_h)==5660;return ((zoom_case120()||lease_case121())&&strstr(scenario,"24mp"))||!strncmp(scenario,"native24_",9)||!strncmp(scenario,"crop_24",7);}
static bool source24_case(){return is("native24_source")||is("native24_source_only");}
static bool pc_case(){return !strncmp(scenario,"pitch_",6)||is("crop_pitch")||is("grain4k_effects");}
static bool pc_native7_case(){return !strncmp(scenario,"pitch_native7_",14);}
static bool pc_plain(){return is("pitch_outside")||is("pitch_outside_write_fail")||is("pitch_portrait90_outside_24mp")||is("pitch_portrait90_plan_range");}
static bool pc_24_case(){return is("pitch_portrait90_24mp")||is("pitch_portrait90_outside_24mp");}
static float capture_pitch(){if(review_w)return review_pitch;return pc_plain()?(is("pitch_portrait90_plan_range")?35.f:is("pitch_portrait90_outside_24mp")?-45.f:45.f):12.f;}
static int32_t pc_rotation(){
 if(review_w)return review_rotation;
 if(!strncmp(scenario,"pitch_portrait90",16))return 90;
 if(is("pitch_portrait270"))return 270;
 if(is("pitch_inverted180"))return 180;
 if(is("pitch_rotated"))return 45; /* Unsupported metadata remains a real failure. */
 return 0;
}
static bool pc_zero(){return is("pitch_zero")||is("pitch_portrait90_zero");}
static uint32_t pixel_width(){
 if(review_w)return review_w;
 if(crop_case()){
  if(native24_case())return crop_portrait()?4245u:5660u;
  if(!strncmp(scenario,"crop_4k",7))return crop_portrait()?2880u:3840u;
  return crop_portrait()?6u:8u;
 }
 if(native24_case())return 5660;
 if(pc_24_case())return 4245;
 if(is("pitch_portrait90_4k"))return 2880;
 if(timing_case())return 3840;
 return pc_case()&&(pc_rotation()==90||pc_rotation()==270)?6:8;
}
static uint32_t pixel_height(){
 if(review_h)return review_h;
 if(crop_case()){
  if(native24_case())return crop_portrait()?5660u:4245u;
  if(!strncmp(scenario,"crop_4k",7))return crop_portrait()?3840u:2880u;
  return crop_portrait()?8u:6u;
 }
 if(native24_case())return 4245;
 if(pc_24_case())return 5660;
 if(is("pitch_portrait90_4k"))return 3840;
 if(timing_case())return 2880;
 return pc_case()&&(pc_rotation()==90||pc_rotation()==270)?8:6;
}
static unsigned pc_status,pc_allocations;static uint64_t pc_token114,pc_next114;
static float pc_pitch;static unsigned pc_valid;
extern "C" void iq4_pc_photo_report_91(unsigned value){pc_status=value;}
extern "C" void iq4_pc_photo_start_92(float pitch,unsigned valid){pc_pitch=pitch;pc_valid=valid;pc_status=PC91_NONE;}
extern "C" uint64_t iq4_pc_photo_admit_114(){return ++pc_next114;}
extern "C" void iq4_pc_photo_begin_114(uint64_t token,float pitch,unsigned valid){
 if(!token||token<=pc_token114)return;pc_token114=token;pc_pitch=pitch;pc_valid=valid;pc_status=PC91_NONE;
}
extern "C" void iq4_pc_photo_report_114(uint64_t token,unsigned value){
 if(!token||token!=pc_token114)return;
 if(pc_status>=PC91_METADATA&&pc_status<=PC91_SAVE_FAILED)return;
 if(value==PC91_WORKING&&pc_status!=PC91_NONE)return;pc_status=value;
}
static size_t pc_bytes157;
void *iq4_pc_test_allocate_91(size_t bytes){++pc_allocations;pc_bytes157=bytes;return is("pitch_memory")?nullptr:malloc(bytes);}
#ifndef IQ4_JOINED_RECEIPT157
static int capture_pose114(uint64_t serial,uintptr_t n,uint32_t index,Iq4PcCapture91*out){
 assert(serial==8+cycle&&n==node&&index==1&&receipt_state==2);
 *out={pc_case()?1u:0u,is("pitch_portrait90_plan_range")?20u:105u,0,pc_zero()?0.f:capture_pitch(),pc_rotation()};
 if(pc_plain()&&!is("pitch_portrait90_plan_range"))out->error=PC91_RANGE;
 if(is("pitch_metadata")||pc_native7_case())out->error=PC91_METADATA;
 return !is("pitch_identity");
}
extern "C" int iq4_new_raw_perspective_91(uint64_t serial,uintptr_t n,uint32_t index,Iq4PcCapture91*out){
 ++pc_legacy_reads114;if(is("pitch_snapshot_no_read"))return 0;
 return capture_pose114(serial,n,index,out);
}
extern "C" int iq4_new_raw_capture_seconds_97(uint64_t serial,uintptr_t n,uint32_t index,uint32_t*out){
 assert(serial==8+cycle&&n==node&&index==1&&receipt_state==2);
 // Legacy tiny encoder fixture is intentionally not a complete JPEG header;
 // metadata validation must preserve it instead of changing worker outcomes.
 *out=951827696;return !is("ordinary_write_fail");
}
#endif
static uintptr_t ordinary_pixels(){return rgb24?(uintptr_t)rgb24:(uintptr_t)source_rgb;}
static uintptr_t alloc(size_t n){void*p=calloc(1,n);assert(p);ranges.push_back({(uintptr_t)p,n});return(uintptr_t)p;}
static void put(uintptr_t p,uintptr_t v,size_t n=8){memcpy((void*)p,&v,n);}static uintptr_t get(uintptr_t p,size_t n=8){uintptr_t v=0;memcpy(&v,(void*)p,n);return v;}
extern "C" int iq4_native_self_read_01(void*,uintptr_t p,void*out,size_t n){++selfreads;
 if(power_reads157&&p==power[1]+0x17c&&n==4&&!--power_reads157){
  assert(get(p,n)==0x80);put(p,0,4);
 }
#ifdef IQ4_JOINED_RECEIPT157
 if(fail_idx&&p==node+0xd8&&n==4){fail_idx=false;++fail_counter;return 0;}
#endif

 if(maintenance_cas100&&p==task+0x1b8){maintenance_cas100=false;
  assert(iq4_stock_card_maintenance_commit_100(11)==1);}
 for(auto s:segments)if(p>=s.va&&n<=s.n&&p-s.va<=s.n-n){memcpy(out,image.data()+s.off+p-s.va,n);if(p==0xf55e18&&n==32)memcpy((char*)out+16,fs,8);if(p==0xf55e38&&n==32)memcpy((char*)out+16,fs+1,8);return 1;}
 for(auto r:ranges)if(p>=r.a&&n<=r.n&&p-r.a<=r.n-n){memcpy(out,(void*)p,n);return 1;}return 0;
}
extern "C" uint64_t iq4_native_current_tid_01(void){return host_tid117;}
extern "C" int iq4_f4_native_current_02(uintptr_t*out){*out=host_current117;return 1;}
extern "C" void iq4_dvfs_startup_117(){
 assert(!native_ctor_inflight117&&host_current117==task&&host_tid117==77);
 ++dvfs_startups117;
}
void *iq4_jpeg_crop_test_allocate_112(size_t n){++crop_allocations;
 if(is("crop_memory")||is("lut4k_memory"))return nullptr;
 if(is("crop_throw"))throw std::runtime_error("crop allocation fixture");
 return malloc(n);
}
extern "C" void*iq4_de_test_allocate_74(size_t n){assert(n==104857600u);return is("allocation_fail")?nullptr:malloc(n);}
extern "C" int iq4_stock_jpeg_probe_mount_01(const char*,int(*guard)(void)){return guard();}
extern "C" int iq4_stock_jpeg_publish_01(const char*root,const char*name,const void*p,uint32_t n,int(*guard)(void)){
 assert(!strcmp(root,"/run/media/xqdcard/")||!strcmp(root,"/run/media/sdcard/"));assert(n==24&&guard()==1);
 const unsigned char*bytes=(const unsigned char*)p;assert(bytes[0]==255&&bytes[1]==216&&bytes[22]==255&&bytes[23]==217);
 if(!strcmp(name,"DCIM/100PHASE/IMG0001.JPG")){assert(p==(void*)(task+0x1f8)&&bytes[2]==0x41);++ordinary_publishes;timing_now+=300;
#ifdef IQ4_JOINED_RECEIPT157
  if(fail_write)return 0;
#endif
  if(is("timing_4k_write_throw"))throw std::runtime_error("ordinary publisher fixture");
  if(is("crop_write_fail")||is("ordinary_write_fail")||is("timing_4k_write_fail")||is("native24_write_fail")||is("native24_only_write_fail")||is("timing_4k_only_write_fail")||is("pitch_write_fail")||is("pitch_outside_write_fail"))return 0;return 1;}
 assert(!strcmp(name,"DCIM/100PHASE/DE000001.JPG")&&p!=(void*)(task+0x1f8)&&bytes[2]==0x42);++derived_publishes;
 assert(ordinary_publishes==derived_publishes); /* Additional file follows its ordinary file on each card. */
 if(is("derived_write_fail")||is("collision"))return 0;
 if(is("derived_unknown")||is("archive_derived_unknown"))return -1;
 if(is("derived_write_throw"))throw std::runtime_error("derived publisher fixture");return 1;
}
static unsigned paired_receipts157;
extern "C" int iq4_stock_jpeg_publish_identified_157(const char*root,const char*name,const void*p,uint32_t n,int(*guard)(void),Iq4JpegFileId157*out){
 const int result=iq4_stock_jpeg_publish_01(root,name,p,n,guard);
 const uint64_t card=strstr(root,"xqdcard")?11:10;
 if(card==10&&is("pair157_sd_fail"))return 0;
 if(result==1)*out={card,card,10,2,n,1,0};
 return result;
}
extern "C" void iq4_jpeg_pair_record_157(uintptr_t cat,uintptr_t photo,uint64_t ticket,const Iq4JpegMirror157*m){
 assert(cat==catalog&&photo==node&&ticket&&m&&sd_mode==2&&format_saved.mode==2);
 for(unsigned i=0;i<2;++i)
  assert(m->file[i].mount==10+i&&m->file[i].bytes==24&&!strcmp(m->relative[i],"DCIM/100PHASE/IMG0001.JPG"));
 ++paired_receipts157;
}
extern "C" Iq4Storage55SettingsResult iq4_storage55_settings_load_01(Iq4Storage55Settings*out){*out=format_saved;return is("startup_bind_failure")?IQ4_STORAGE55_SETTINGS_IO:IQ4_STORAGE55_SETTINGS_OK;}
extern "C" Iq4Storage55SettingsResult iq4_storage55_settings_save_01(const Iq4Storage55Settings*in){
 format_saved=*in;if(in->mode==2)concurrent_policy157(1);return IQ4_STORAGE55_SETTINGS_OK;
}
extern "C" Iq4Jpeg8k80SettingsResult iq4_jpeg8k80_settings_load_80(Iq4Jpeg8k80Settings*out){out->choice=extension_size;return IQ4_JPEG8K80_SETTINGS_OK;}
extern "C" Iq4Jpeg8k80SettingsResult iq4_jpeg8k80_settings_save_80(const Iq4Jpeg8k80Settings*value){if(is("size_save_fail"))return IQ4_JPEG8K80_SETTINGS_IO;extension_size=value->choice;return IQ4_JPEG8K80_SETTINGS_OK;}
extern "C" int iq4_jpeg_crop_settings_load_112(uint32_t*out){*out=crop_saved;return IQ4_JPEG_CROP_SETTINGS_OK112;}
extern "C" int iq4_jpeg_crop_settings_save_112(uint32_t value){
 if(is("crop_settings_fail"))return IQ4_JPEG_CROP_SETTINGS_IO112;
 crop_saved=value;return IQ4_JPEG_CROP_SETTINGS_OK112;
}
extern "C" int iq4_jpeg8k_normalize_pins_80(uintptr_t,void*,size_t){return 1;}
extern "C" uint32_t iq4_jpeg8k_begin_mode_80(uintptr_t t,uintptr_t i,uint32_t index,uintptr_t n,uint32_t choice){assert(choice==2);assert(t==task&&i==ifm&&index==1&&n==node&&choice==extension_size);++render_begin_calls;
 assert(!get(power[0]+0x17c,4)&&!get(power[1]+0x17c,4));
 if((native24_case()&&!source24_case())||pc_24_case()){assert(!timing_active);timing_active=1;return 0;}
 cleanup_done=1;return IQ4_JPEG_FAILURE_8K_SOURCE55;}

extern "C" uint32_t iq4_jpeg8k_end_80(uint32_t result){++render_end_calls;if(native24_case()||pc_24_case()){assert(timing_active);timing_active=0;}return result;}
extern "C" uint32_t iq4_jpeg8k_failure_80(void){return 0;}
extern "C" uint32_t iq4_jpeg8k_detail_80(void){return IQ4_JPEG8K_DETAIL_METADATA80;}
extern "C" void iq4_jpeg_timing_81_begin(uint32_t choice,uintptr_t i,uint32_t index,uintptr_t n){
 assert(choice==0&&i==ifm&&index==1&&n==node&&!timing_active);
 ++timing4k_begin_calls;timing_active=1;
}
extern "C" void iq4_jpeg_timing_81_end(int result){
 assert(timing_active);++timing4k_end_calls;timing4k_result=result;timing_active=0;
}
extern "C" uint64_t iq4_jpeg8k_clock_80(void){
 if(!timing_case()&&!native24_case()&&!pc_24_case())return 0;
 assert(timing_active);++timing_clock_calls;
 if(is("timing_4k_clock_zero"))return 0;
 if(is("timing_4k_clock_backwards"))return timing_clock_calls&1?20000:19999;
 return timing_now;
}
extern "C" void iq4_jpeg8k_timing_add_80(uint32_t phase,uint64_t ns){
 assert((timing_case()||native24_case()||pc_24_case())&&timing_active&&iq4_native_current_tid_01()==77);
 assert(phase==IQ4_JPEG8K_ENCODE80||phase==IQ4_JPEG8K_WRITE80);
 assert(ns==(phase==IQ4_JPEG8K_ENCODE80?100u:300u));
 timing_ns[phase]+=ns;++timing_add_calls;
}
static int pending_normalization157;
extern "C" int iq4_stock_storage_normalize_sd_55(uintptr_t,uintptr_t,uintptr_t){return !pending_normalization157;}
extern "C" int iq4_capture_format_allowed_79(uint32_t format){++format_allowed_calls;return format!=1||!raw_dialog_active;}
extern "C" void iq4_capacity_observe_jpeg_70(uint32_t bytes){assert(bytes==24&&ordinary_publishes);}
extern "C" void iq4_capacity_ui_refresh_70(void){}
extern "C" unsigned iq4_de_replay_test_video_77(){return video_mode;}
extern "C" unsigned iq4_de_gallery_pending_77(){return replay_pending;}
extern "C" unsigned iq4_stock_jpeg_gallery_cold_pending_55(){return cold_pending;}
extern "C" void iq4_stock_jpeg_gallery_cold_dirty_55(uintptr_t cat){assert(cat==catalog);++cold_dirty_calls;if(!strncmp(scenario,"cold_",5))cold_pending=1;}
extern "C" int iq4_stock_jpeg_gallery_cold_reset_100(uint32_t card){
 assert((card==10||card==11)&&iq4_stock_card_worker_safe_100());++cold_resets100;
 iq4_stock_jpeg_gallery_cold_dirty_55(catalog);return 1;
}
static bool full_batch157(){return is("cold_batch")||is("cold_long_timeout")||
 is("cold_batch_short157")||is("cold_batch_event157");}
extern "C" int iq4_stock_jpeg_gallery_cold_batch_157(unsigned *advanced){
 *advanced=0;
 assert(!video_mode&&!pending&&!receipt_active&&!get(power[0]+0x17c,4)&&!get(power[1]+0x17c,4));
 ++cold_drains;idle_work_order+='C';
 if((is("cold_busy")||full_batch157())&&cold_drains==1){*advanced=full_batch157();return 3;}
 cold_pending=0;return 0;
}
extern "C" int iq4_de_gallery_offer_77(uintptr_t cat,uint32_t card,const char*base,const char*relative){
 assert(cat==catalog&&card==iq4_stock_jpeg_destination_get_01()&&!cleanup_done&&receipt_active);
 assert(!strcmp(base,"DE000001")&&!strcmp(relative,"DCIM/100PHASE/DE000001.JPG"));++replay_offers;replay_pending=1;return 1;
}
extern "C" int iq4_de_gallery_drain_77(){
 assert(cleanup_done&&!receipt_active&&!pending&&!get(power[0]+0x17c,4)&&!get(power[1]+0x17c,4)&&!video_mode);
 ++replay_drains;idle_work_order+='D';if(is("wait_card")&&replay_drains==1)return 3;replay_pending=0;return 2;
}
extern "C" int iq4_stock_jpeg_gallery_bind_55(uintptr_t cat){assert(cat==catalog);return !is("startup_held")&&!is("startup_no_card_only");}
extern "C" int iq4_stock_jpeg_gallery_published_157(uintptr_t cat,uintptr_t photo,uint32_t card,const char*base,const char*relative,const Iq4JpegFileId157*file,uint64_t){
 assert(cat==catalog&&photo==node&&file&&file->mount==card&&file->bytes==24);
 return !strcmp(base,"IMG0001")&&!strcmp(relative,"DCIM/100PHASE/IMG0001.JPG");
}
extern "C" int iq4_stock_jpeg_gallery_prepare_retire_55(uintptr_t,uintptr_t,uint32_t,uint32_t,uint64_t serial){assert(serial);return 1;}
extern "C" int iq4_stock_jpeg_gallery_commit_retire_55(uintptr_t,uintptr_t,uint32_t,uint32_t,uint64_t serial){assert(serial);return 1;}
extern "C" int iq4_stock_jpeg_gallery_abandon_retire_157(uintptr_t,uint32_t,uint64_t serial){assert(serial);return 1;}
extern "C" int iq4_stock_jpeg_only_gallery_bound_55(){return 1;}
#ifndef IQ4_JOINED_RECEIPT157
extern "C" void iq4_new_raw_sd_pending_118(uintptr_t owner){assert(owner==ifm);}
extern "C" int iq4_new_raw_bind_55(const Iq4NewRawOps55*p){assert(p->xqd_fs==fs[1]&&p->sd_fs==fs[0]&&p->read&&p->policy&&p->catalog&&p->removed);receipt_ops113=*p;return 1;}
extern "C" int iq4_new_raw_settings_enter_55(){return !receipt_active;}
extern "C" void iq4_new_raw_settings_leave_55(){}
extern "C" int iq4_new_raw_backup_suppressed_55(uintptr_t,uint32_t){return 1;}
extern "C" uint32_t iq4_new_raw_active_55(){return receipt_active;}
extern "C" int iq4_new_raw_policy_55(uintptr_t n,uint32_t index,Iq4NewRawPolicy55*out){assert(n==node&&index==1);++crop_policy_reads113;if(is("crop_follow_missing"))return 0;if(is("crop_follow_busy")&&crop_policy_reads113==1)return -1;*out={format_saved.mode,extension_size==1?0u:extension_size,sd_mode,0,0,1,crop_frozen,0,0,0};out->lut=lut_test_key133;out->glow=glow_test_cfg142;out->grain=grain_test_cfg143;return !is("manual_all");}
extern "C" int iq4_new_raw_policy_owner_157(uintptr_t n,uint32_t index,Iq4NewRawPolicy55*out,Iq4NewRawOwner157*owner){
 const int result=iq4_new_raw_policy_55(n,index,out);
 *owner={};if(result==1)owner->serial=8+cycle;return result;
}
extern "C" int iq4_new_raw_owner_current_157(uintptr_t n,uint32_t index,const Iq4NewRawOwner157*owner){
 return n==node&&index==1&&(!owner->serial||owner->serial==8+cycle);
}
extern "C" int iq4_new_raw_abandon_157(const Iq4NewRawOwner157*owner,int timeout){
 assert(owner->serial==8+cycle&&!timeout&&receipt_state!=2);
 receipt_active=receipt_state=0;return 1;
}
extern "C" int iq4_new_raw_acquire_55(uintptr_t n,uint32_t index,const Iq4NewRawPolicy55*p,uint32_t raw,uint32_t jpeg,Iq4NewRawTicket55*t){assert(n==node&&index==1&&raw==catalog_flags&&p->format==format_saved.mode&&(jpeg&6)&&receipt_state!=2);if(is("unacquired")||is("unacquired_only"))return 0;t->serial=8+cycle;receipt_active=1;receipt_state=2;return 1;}
extern "C" int iq4_new_raw_acquire_snapshot_114(uintptr_t n,uint32_t index,const Iq4NewRawPolicy55*p,uint32_t raw,uint32_t jpeg,Iq4NewRawTicket55*t,Iq4NewRawSnapshot114*out){
 ++acquire_calls114;*t={};*out={};
 if(!strncmp(scenario,"pitch_acquire_busy_",19)&&acquire_calls114==1)return -1;
 if(!iq4_new_raw_acquire_55(n,index,p,raw,jpeg,t))return 0;
 if(!capture_pose114(t->serial,n,index,&out->perspective))out->perspective={1,105,PC91_METADATA,0.f,0};
 out->capture_seconds=is("ordinary_write_fail")?0u:951827696u;out->status_id=t->serial;return 1;
}

extern "C" int iq4_new_raw_acquire_owner_157(uintptr_t n,uint32_t index,const Iq4NewRawPolicy55*p,uint32_t raw,uint32_t jpeg,Iq4NewRawTicket55*t,Iq4NewRawSnapshot114*out,const Iq4NewRawOwner157*owner){
 assert(owner->serial==8+cycle);return iq4_new_raw_acquire_snapshot_114(n,index,p,raw,jpeg,t,out);
}
extern "C" int iq4_new_raw_retry_55(Iq4NewRawTicket55 t){
 assert(t.serial==8+cycle&&receipt_active&&cleanup_done&&!reported_mask&&!ordinary_encodes&&!begin_calls&&!end_calls);
 if(retry_case155()){
  ++retry_attempts155;
  if(retry_busy155){--retry_busy155;return IQ4_NEW_RAW_BUSY154;}
  if(is("replay_retry_busy_rejected"))return 0;
 }
 if(is("replay_retry_refused"))return 0;
 ++receipt_retries;receipt_state=1;return 1;
}
extern "C" int iq4_new_raw_publication_55(Iq4NewRawTicket55 t,uint32_t mask){assert(t.serial==8+cycle&&(receipt_state==2||receipt_state==3));if(publication_busy154){--publication_busy154;return IQ4_NEW_RAW_BUSY154;}if(receipt_state==3)return 0;reported_mask=mask;return 1;}
extern "C" int iq4_new_raw_end_55(Iq4NewRawTicket55 t,int ok){assert(t.serial==8+cycle&&cleanup_done&&(receipt_state==2||receipt_state==3));
 if(end_busy154){--end_busy154;return IQ4_NEW_RAW_BUSY154;}
 if(retire_case154()&&strstr(scenario,"unknown"))return IQ4_NEW_RAW_UNKNOWN55;
 if(receipt_state==2){ended_ok=(unsigned)ok;++retirement_io154;}
 if(tail_busy154){--tail_busy154;receipt_state=3;return IQ4_NEW_RAW_BUSY154;}
 ++receipt_retired;receipt_active=receipt_state=0;return ended_ok&&format_saved.mode==1?IQ4_NEW_RAW_OK55:IQ4_NEW_RAW_KEPT55;}
#endif
#ifdef IQ4_JOINED_RECEIPT157
extern "C" int iq4_de_capture_begin_worker_74(const Iq4DeCapture74*c){
 assert(c&&c->node==node&&c->index==1&&c->ticket&&c->format==format_saved.mode);
 ++begin_calls;return 0; /* No composite in a receipt handoff test. */
}
#else
extern "C" int iq4_de_capture_begin_worker_74(const Iq4DeCapture74*c){++begin_calls;assert(c&&c->node==node&&c->index==1&&c->ticket==8+cycle&&c->format==format_saved.mode&&c->generation==1&&!strcmp(c->base,"IMG0001"));current_capture=*c;if(is("begin_throw"))throw std::runtime_error("begin fixture");return !retire_case154()&&!is("inactive")&&!timing_case()&&(!pc_case()||is("grain4k_effects"));}
#endif
extern "C" int iq4_de_capture_rgb_worker_74(const Iq4DeCapture74*c,const void*rgb,uint32_t w,uint32_t h,Iq4DeDerived74*out){++rgb_calls;assert(!memcmp(c,&current_capture,sizeof*c)&&!cleanup_done);
 if(crop_case()){assert(rgb==(const void*)ordinary_pixels()&&w==pixel_width()&&h==pixel_height());}
 else if(native24_case()){assert(w==5660&&h==4245&&rgb==rgb24&&rgb!=extra24);
  const uint8_t *p=(const uint8_t*)rgb;if(!glow_test_cfg142&&!grain_test_cfg143)assert(p[0]==7&&p[(size_t)w*h*3-1]==7);}
 else assert(rgb==source_rgb&&w==8&&h==6);
 if(is("rgb_throw"))throw std::runtime_error("RGB fixture");if(is("first_reference"))return 0;
 *out={(native24_case()||(crop_case()&&rgb24))?extra24:extra_rgb,(size_t)w*h*3,w,h,w*3,{0}};memcpy(out->base,"DE000001",9);
 if(is("bad_stride"))++out->stride;if(is("bad_size"))--out->bytes;if(is("bad_geometry"))++out->width;
 if(is("borrowed_derived"))out->rgb=source_rgb;if(is("bad_name"))out->base[7]='.';if(is("unterminated"))out->base[8]='X';
 if(is("same_name")){memcpy(out->base,"IMG0001",8);out->base[8]=0;}return 1;
}
extern "C" void iq4_de_capture_end_worker_74(const Iq4DeCapture74*c,int ok,const Iq4DeOutcome74*out){
 ++end_calls;assert(!memcmp(c,&current_capture,sizeof*c)&&cleanup_done&&receipt_retired==cycle&&!receipt_active);
 if(!is("lease_mirror_release_fail")&&!is("lease_pending_release_fail"))assert(!(get(power[0]+0x17c,4)&3)&&!(get(power[1]+0x17c,4)&3));end_ok=(unsigned)ok;encoded_at_end=out->encoded;published_at_end=out->published;unknown_at_end=out->unknown;mask_at_end=out->published_mask;
 if(is("end_throw"))throw std::runtime_error("end fixture");
}
extern "C" uintptr_t iq4_stock_jpeg_test_call(uintptr_t pc,uintptr_t a,uintptr_t b,uintptr_t c,uintptr_t d,uintptr_t e,uintptr_t f,uintptr_t g){
 if(pc==0x71384c){++wait_calls;assert(a==task||is("wait_wrong")||is("cold_wrong")||startup_case117());
  if(startup_case117())return 0x12345678;
  if(!strncmp(scenario,"cold_",5)){
   if(is("cold_wrong")){assert(b==0);return 0x12345678;}
   if(is("cold_late_request")||is("cold_late_request_short")){
    assert(b==(is("cold_late_request_short")?200u:600u));
    if(wait_calls==1){assert(!cold_pending&&!cold_drains);cold_pending=1;return 0;}
    assert(cold_drains==1&&!cold_pending);return 0x12345678;
   }
   if(cold_pending){assert(b==(is("cold_batch_short157")?12u:full_batch157()?100u:600u));
    if(is("cold_batch_event157"))return 0x12345678;
    if(is("cold_event")){assert(video_mode&&!cold_drains);return 0x12345678;}
    if(wait_calls==1){video_mode=0;pending=0;return 0;}
    assert(!"unexpected pending cold wait");
   }
   assert(b==(is("cold_batch_short157")?12u:600u));return 0x12345678;
  }
  if((is("wait_timeout")||is("wait_pending")||is("wait_card"))&&wait_calls==1){assert(b==600&&replay_pending);video_mode=0;pending=0;return 0;}
  if(is("wait_event")&&wait_calls==1)assert(b==600&&replay_pending&&video_mode);
  else assert(b==(is("wait_wrong")?0u:600u));
  return 0x12345678;
 }
 if(pc==0x8e0928){native_ctor_inflight117=true;assert(a==task&&b==group[0]&&c==ifm&&d==power[0]&&e==power[1]&&f==fs[0]);put(task,0xdbce40);put(task+0x1b0,fs[0]);put(task+0x1b8,16,4);put(task+0x1c8,b);put(task+0x1d0,c);put(task+0x1d8,d);put(task+0x1e0,e);put(task+0x1e8,0,4);put(task+0x1ec,0,4);put(task+0x1f0,encoder);put(power[0]+0x70,0xdbc878);put(power[1]+0x70,0xdbc878);
  if(is("startup_constructor_pending")){
   assert(iq4_de_replay_wait_77(task,0)==0x12345678&&!dvfs_startups117);
  }
  if(is("startup_constructor_throw")){native_ctor_inflight117=false;throw std::runtime_error("native ctor failure fixture");}
  if(is("startup_constructor_shape"))put(task,0);
  native_ctor_inflight117=false;return 0;}
 if(pc==0x74e454){assert(b==11&&c==1);return fs[1];}
 if(pc==0x8ca3ec){assert((a==power[1]||a==power[0])&&get(a+0x78)==0);put(a+0x78,b);return 1;}
 if(pc==0x8ca888){unsigned i=a==power[1];assert(a==power[i]&&b<2&&c==6000);++requests;put(a+0x17c,get(a+0x17c,4)|(1u<<b),4);put(a+0x320,1,4);
#ifdef IQ4_JOINED_RECEIPT157
  if(audit_timeout)return 1;
#endif
  if(mirror_case121()&&i==0&&cycle==1){
   if(is("lease_mirror_throw"))throw std::runtime_error("request after acquisition");
   return 1; /* Actual native timeout keeps this client bit. */
  }
  if(is("maintenance_inflight")){assert(iq4_stock_card_maintenance_begin_100(11)==1);assert(iq4_stock_card_maintenance_ready_100(11)==0);}return 0;}
 if(pc==0x4969d4){++native_cancel120;return 0;}
 if(pc==0x8ca708){assert(a==power[0]||a==power[1]);++releases;
#ifdef IQ4_JOINED_RECEIPT157
  if(timeout_pause157&&audit_timeout)receipt_lock157();
#endif
  if((is("lease_mirror_release_fail")&&a==power[0])||(is("lease_pending_release_fail")&&cleanup_done))return 0;
  put(a+0x17c,get(a+0x17c,4)&~(1u<<b),4);return 1;}
 if(pc==0x411bc0){assert(b==catalog+0x1c0);return 0;}if(pc==0x411bf4)return 0;
 if(pc==0x493994){assert(a==catalog&&b==16);catalog_flags&=~16u;return 0;}
 if(pc==0x493598){assert(a==catalog&&b==0xb7e920&&c==1024&&d==16);return 0;}
 if(pc==0x5e8c20){assert(a==group[0]+0xe8);return mode;}if(pc==0x5e8c54){
  assert(a==group[0]+0xe8&&b<=2);mode=(unsigned)b;if(b==1)concurrent_policy157(2);return 0;
 }
 if(pc==0x5e7350){assert(a==group[0]+0x2a8);return size_mode;}if(pc==0x5e7384){assert(a==group[0]+0x2a8&&b<=1);size_mode=(unsigned)b;return 0;}
 if(pc==0x41497c){if(a==sequence_group+0x298)return capture_busy;
  if(a==group[0]+0x540||a==group[1]+0x540)return available100[a==group[1]+0x540];
  assert(a==group[0]+0x468||a==group[1]+0x468);return present[a==group[1]+0x468];}
 if(pc==0x495448){assert(a==viewmodel+0x1d8);return sd_mode;}
 if(pc==0x5e7fb8){assert(a==group[0]+0x1c8);return backup_mode;}
 if(pc==0x5e7fec){assert(a==group[0]+0x1c8&&b<=2);backup_mode=(unsigned)b;return 0;}
 if(pc==0x8e3d38){assert(a==ifm);return 0;}
 if(pc==0x8e2590){assert(a==ifm);return pending;}
 if(pc==0x4979d0){assert(a==ifm);if(get(ifm+0xfb8,4))return 0;put(ifm+0xfb8,2,4);return node;}
 if(pc==0x8e25b0){
#ifdef IQ4_JOINED_RECEIPT157
  if(guard_read_fail){fail_idx=true;guard_read_fail=false;}
  if(guard_replace){guard_replace=false;replace_guard();}
#endif
  assert(a==ifm&&b==1);return iq4_stock_jpeg_pending_clear_guard_55(catalog,(uint32_t)b,256);}
 if(pc==0x48793c){assert(a==catalog&&b==1&&c==256);++pending_clears;pending=0;return 0;}
 if(pc==0x496df4){
#ifdef IQ4_JOINED_RECEIPT157
  if(busy_abandon){busy_abandon=false;receipt_lock157();}
#endif
  assert(a==ifm&&b==1);return catalog_flags;}
 if(pc==0x525034){assert(a==group[1]+0xdc8||a==group[0]+0xdc8);return 1024*1024*1024;}
 if(pc==0x48f4f0){assert(a==catalog+0x100&&b==1);return map_entry;}
 if(pc==0x98d8a8){assert(a==encoder&&b&&e==100&&g==104857600);const bool extra=f!=task+0x1f8;
  if(grain_test_cfg143){
   const uint8_t*original=extra?(extra24?extra24:extra_rgb):(const uint8_t*)ordinary_pixels();
   std::vector<uint8_t> expected(original,original+(size_t)pixel_width()*pixel_height()*3);
   if(pc_case()&&!extra){Pc90Plan plan{};assert(pc90_plan_oriented(pc_rotation(),capture_pitch(),105.f,53.4f,40.f,&plan));auto in=expected;assert(pc91_resample(in.data(),expected.data(),pixel_width(),pixel_height(),&plan,+[](){return 1;}));}
   Iq4JpegCrop112 crop{};assert(iq4_jpeg_crop_plan_112(pixel_width(),pixel_height(),crop_frozen,&crop));
   auto in=expected;expected.resize(crop.bytes);assert(iq4_jpeg_crop_rgb24_112(in.data(),in.size(),pixel_width(),pixel_height(),crop_frozen,expected.data(),expected.size(),&crop));
   assert(c==crop.width&&d==crop.height);
   if(lut_test_key133)for(auto&v:expected)v=255-v;
   if(glow_test_cfg142)assert(iq4_glow_rgb_142(glow_test_cfg142,expected.data(),expected.size(),c*3,expected.data(),expected.size(),c*3,c,d,3,nullptr)==1);
   assert(iq4_grain_rgb_143(grain_test_cfg143,expected.data(),expected.size(),c*3,expected.data(),expected.size(),c*3,c,d,nullptr)==1);
   assert(!memcmp((const void*)b,expected.data(),expected.size()));
  }else if(crop_case()){
   Iq4JpegCrop112 plan{};assert(iq4_jpeg_crop_plan_112(pixel_width(),pixel_height(),crop_frozen,&plan));
   assert(c==plan.width&&d==plan.height);
   const uint8_t*src=extra?(extra24?extra24:extra_rgb):(const uint8_t*)ordinary_pixels();
   const uint8_t*out=(const uint8_t*)b;
   const bool perspective_copy=pc_case()&&!extra&&capture_pitch()!=0&&capture_pitch()>=-35&&capture_pitch()<=35;
   assert(crop_frozen||perspective_copy?b!=(uintptr_t)src:b==(uintptr_t)src);
   std::vector<uint8_t> corrected_reference;
   if(perspective_copy){
    assert(pc_allocations==1&&pc_bytes157==plan.bytes&&!crop_allocations);
    Pc90Plan pcplan{};assert(pc90_plan_oriented(pc_rotation(),capture_pitch(),105.f,53.4f,40.f,&pcplan));
    corrected_reference.resize((size_t)pixel_width()*pixel_height()*3);
    assert(pc91_resample(src,corrected_reference.data(),pixel_width(),pixel_height(),&pcplan,+[](){return 1;}));
    src=corrected_reference.data();
   }
   for(uint32_t y=0;y<plan.height;++y)
    assert(!memcmp(out+(size_t)y*plan.width*3,src+((size_t)(y+plan.y)*pixel_width()+plan.x)*3,(size_t)plan.width*3));
  }else assert(c==pixel_width()&&d==pixel_height());
  if(glow_test_cfg142&&!grain_test_cfg143){
   const uint8_t*original=extra?(extra24?extra24:extra_rgb):(const uint8_t*)ordinary_pixels();
   const size_t bytes=(size_t)c*d*3;std::vector<uint8_t> expected(original,original+bytes);
   assert(iq4_glow_rgb_142(glow_test_cfg142,original,bytes,c*3,expected.data(),bytes,c*3,c,d,3,nullptr)==1);
   assert((const uint8_t*)b!=original&&!memcmp((const void*)b,expected.data(),bytes));
  }
  if(lut_test_key133&&!grain_test_cfg143){const uint8_t*original=extra?(extra24?extra24:extra_rgb):(const uint8_t*)ordinary_pixels();const uint8_t*colored=(const uint8_t*)b;assert(colored!=original);for(size_t i=0;i<(size_t)c*d*3;++i)assert(colored[i]==255-original[i]);}
  if(extra){if(!crop_case()&&!lut_test_key133&&!glow_test_cfg142&&!grain_test_cfg143)assert(b==(uintptr_t)(native24_case()?extra24:extra_rgb));++derived_encodes;timing_now+=700;if(is("derived_encode_fail"))return 0;if(is("derived_encode_throw"))throw std::runtime_error("extra codec fixture");}
  else{if(!crop_case()&&!lut_test_key133&&!glow_test_cfg142&&!grain_test_cfg143){if(pc_case()&&!pc_zero()&&!pc_plain())assert(b!=ordinary_pixels());else assert(b==ordinary_pixels());}++ordinary_encodes;timing_now+=100;
   if(is("timing_4k_encode_throw"))throw std::runtime_error("ordinary codec fixture");
   if(is("crop_encode_fail")||is("ordinary_encode_fail")||is("replay_after_rgb_fail7")||is("timing_4k_encode_fail")||is("native24_encode_fail")||is("pitch_encode_fail"))return 0;}
  unsigned char*p=(unsigned char*)f;memset(p,0,24);p[0]=255;p[1]=216;p[2]=extra?0x42:0x41;p[22]=255;p[23]=217;
  if(extra&&is("derived_bad_jpeg"))p[23]=0;return 24;
 }
 if(pc==0x827348){assert(a==fs[1]||a==fs[0]);strcpy((char*)c,(char*)(a+0x15));strcat((char*)c,(char*)b);return 1;}
 if(pc==0x8e1f7c){assert(a==task&&!strcmp((char*)b,"IMG0001"));timing_now+=500;
  strcpy((char*)(task+0x64001f8),"DCIM/100PHASE/IMG0001.JPG");return 1;}
 if(pc==0x8e17c8||pc==0x8e1264){++native_attempts;const unsigned out=get(task+0x1d8)==power[1],source=get(task+0x1e0)==power[1];assert(a==task&&b==1&&get(task+0x1b0)==fs[out]&&get(task+0x1e8,4)==(out?1u:0u));
  if(zoom_case120()){
   /* Replay is a different UI thread. Two UI cancel calls target this IFM;
    * a foreign IFM must still reach the untouched native method. */
   host_tid117=88;const unsigned before=native_cancel120;
   iq4_jpeg_replay_cancel_120(ifm);iq4_jpeg_replay_cancel_120(ifm);
   const bool cancelled=native_cancel120!=before;
   iq4_jpeg_replay_cancel_120(ifm+8);assert(native_cancel120==before+(cancelled?3u:1u));
   host_tid117=77;
   if(cancelled){cleanup_done=1;return 8;}
   if(is("zoom_save_throw")){cleanup_done=1;throw std::runtime_error("render cancelled elsewhere");}
  }
  if(is("maintenance_write")){assert(iq4_stock_card_maintenance_begin_100(11)==1);available100[1]=0;assert(iq4_stock_card_maintenance_ready_100(11)==0);}
  assert(iq4_stock_jpeg_presence_01(group[0]+0x468)==1&&iq4_stock_jpeg_free_space_01(group[0]+0xdc8)>1048575);
  put(power[out]+0x17c,get(power[out]+0x17c,4)|(1u<<(out?1u:0u)),4);put(power[source]+0x17c,get(power[source]+0x17c,4)|(1u<<(source?0u:1u)),4);put(power[out]+0x320,1,4);put(power[source]+0x320,1,4);
  if(is("lease_pending_foreign")){put(power[0]+0x17c,get(power[0]+0x17c,4)|0x80u,4);put(power[1]+0x17c,get(power[1]+0x17c,4)|0x80u,4);}
  /* Actual stock 4979d0 returns NULL while Replay owns IFM+fb8; the 4K
   * owner returns7 before encode. It does not release clients retained from
   * an earlier job; exercise those real native residuals as well. */
  if((!strncmp(scenario,"replay_busy_",12)||retry_case155())&&
     !iq4_stock_jpeg_test_call(0x4979d0,ifm,0,0,0,0,0,0)){
   if(!is("replay_busy_retained"))for(unsigned i=0;i<2;++i)put(power[i]+0x17c,0,4);
   cleanup_done=1;
#ifdef IQ4_JOINED_RECEIPT157
   if(audit_busy)receipt_lock157();
#endif
   return 7;
  }
  if(is("replay_retry_refused")||is("replay_identity_changed")||is("replay_cleanup_busy")||is("replay_native8")){
   for(unsigned i=0;i<2;++i)put(power[i]+0x17c,0,4);
   if(is("replay_identity_changed"))strcpy((char*)(node+0x25),"OTHER.IIQ");
   if(is("replay_cleanup_busy")){put(power[out]+0x17c,1u<<(out?1u:0u),4);put(task+0x1e8,31,4);}
   cleanup_done=1;return is("replay_native8")?8:7;
  }
  if(is("native_exception")||is("timing_4k_native_throw")){for(unsigned i=0;i<2;++i)put(power[i]+0x17c,0,4);cleanup_done=1;throw std::runtime_error("native unwind fixture");}
  if(native24_case())assert(!iq4_stock_jpeg_extended_size_set_02(1));
  /* Timing cases use a no-pixel-read codec double and disable the optional
   * composite. Geometry alone admits the unmodified native 4K adapter boundary. */
  char base[33]="IMG0001";int result=iq4_stock_jpeg_encode_write_01(task,base,(const void*)ordinary_pixels(),
   is("native24_wrong_size")?7680:pixel_width(),
   is("native24_wrong_size")?5760:pixel_height());
  /* Model the real native success contract: retain own clients while the
   * next photo is pending; otherwise release only source and output. */
  if(!lease_case121()||mirror_case121()){
   put(power[out]+0x17c,get(power[out]+0x17c,4)&~(1u<<(out?1u:0u)),4);
   put(power[source]+0x17c,get(power[source]+0x17c,4)&~(1u<<(source?0u:1u)),4);
  }
  cleanup_done=1;
  if(is("pitch_native7_cleanup_busy"))put(power[out]+0x17c,1u<<(out?1u:0u),4);
  if(!strncmp(scenario,"replay_busy_",12)||retry_case155()){assert(get(ifm+0xfb8,4)==2);put(ifm+0xfb8,0,4);}
  if(is("replay_after_rgb7")||is("replay_after_rgb_fail7")||pc_native7_case())return 7;
#ifdef IQ4_JOINED_RECEIPT157
  if(result)pending=0;
#endif
  return result?0:5;
 }
 assert(!"unexpected native fixture call");return 0;
}
static void setup(){
 FILE*f=fopen("analysis/firmware/extracted/P1Linux_6.03.21.bin","rb");assert(f);fseek(f,0,SEEK_END);long n=ftell(f);rewind(f);image.resize((size_t)n);assert(fread(image.data(),1,image.size(),f)==image.size());fclose(f);
 uint64_t phoff;uint16_t esz,count;memcpy(&phoff,image.data()+32,8);memcpy(&esz,image.data()+54,2);memcpy(&count,image.data()+56,2);for(unsigned i=0;i<count;++i){const unsigned char*p=image.data()+phoff+i*esz;uint32_t type;uint64_t off,va,bytes;memcpy(&type,p,4);memcpy(&off,p+8,8);memcpy(&va,p+16,8);memcpy(&bytes,p+32,8);if(type==1)segments.push_back({(uintptr_t)va,(size_t)bytes,(size_t)off});}
 task=alloc(0x64003f0);host_current117=task;ifm=alloc(0x1000);catalog=alloc(0x800);put(ifm,0xb7f960);put(ifm+0xfa8,catalog);put(catalog,0xb7ece0);put(catalog+0x328,ifm);node=alloc(0x100);strcpy((char*)(node+0x25),"IMG0001.IIQ");map_entry=alloc(40);put(map_entry+0x20,node);put(catalog+0x1b8,2,4);put(catalog+0x1b0,catalog+0x100);encoder=alloc(0x480);put(encoder,0xdce100);sp=alloc(0x2100);viewmodel=alloc(0x400);put(viewmodel,0xbbd068);put(sp+0x1af0,viewmodel);sequence_group=alloc(0x500);put(sequence_group,0xbd0a38);put(sequence_group+0x298,0x9f18e0);put(sp+0x1c88,sequence_group);array=alloc(24);put(sp+0x460,0x1234);put(sp+0x1b00,array);
 for(unsigned i=0;i<2;++i){group[i]=alloc(0x1400);put(group[i],0xbca228);put(group[i]+0x13f3,i?2:4,1);put(group[i]+0x468,0x9f18e0);put(group[i]+0x540,0x9f18e0);if(i==0)put(group[i]+0x1c8,0xbca8c8);power[i]=alloc(0x400);put(power[i],0xdb6628);put(power[i]+0x80,0xdbcf98);put(power[i]+0x68,i?0x9f3fe8:0x9f4000);fs[i]=alloc(0x218);put(fs[i],0xd91450);strcpy((char*)(fs[i]+0x15),i?"/run/media/xqdcard/":"/run/media/sdcard/");}put(array+8,group[1]);put(array+16,group[0]);put(catalog+0x7a0,fs[0]);put(catalog+0x7d0,fs[1]);
 put(viewmodel+0x1c8,group[0]+8);put(viewmodel+0x2b8,group[0]+0xe8);put(viewmodel+0x2c8,group[0]+0x1c8);
 if(is("sd_only")||is("replay_busy_sd_only")||is("glow4k_sd")||is("grain4k_sd")||is("native24_grain_sd")){present[0]=1;present[1]=0;catalog_flags=4;sd_mode=5;}
 if(retry_case155()&&strstr(scenario,"_sd_")){present[0]=1;present[1]=0;catalog_flags=4;sd_mode=5;}
 if(is("lease_pending_sd_only")){present[0]=1;present[1]=0;catalog_flags=4;sd_mode=5;}
 if(is("archive")||is("glow4k_archive")||is("grain4k_archive")||is("archive_derived_unknown")||is("replay_busy_archive")||is("timing_4k_archive")||is("native24_archive")){present[0]=present[1]=1;catalog_flags=6;sd_mode=4;}
 if(mirror_case121()){present[0]=present[1]=1;catalog_flags=6;sd_mode=4;}
 if(is("pair157")||is("pair157_sd_fail")){present[0]=present[1]=1;catalog_flags=2;sd_mode=2;}
 if(is("archive_boot157")){present[0]=present[1]=1;catalog_flags=6;sd_mode=4;backup_mode=2;format_saved.mode=1;}
 if(lease_case121()&&!is("lease_pending_both"))format_saved.mode=1;
 if(is("retired_size_only")||is("jpeg_only")||is("replay_busy_only")||is("replay_retry_refused")||is("replay_identity_changed")||is("replay_cleanup_busy")||is("replay_native8")||is("timing_4k_only_write_fail"))format_saved.mode=1;
 if(retry_case155()&&(strstr(scenario,"_only")||is("replay_retry_busy_rejected")))format_saved.mode=1;
 if(is("maintenance_pending_only")||is("unacquired_only")||is("glow4k_only")||is("grain4k_only"))format_saved.mode=1;
 if(is("retired_size_only")||is("retired_size_both"))extension_size=1;
 if(zoom_case120()&&strstr(scenario,"only"))format_saved.mode=1;
 if(native24_case())extension_size=2;
 if(is("native24_retire154_only")||is("native24_only")||is("native24_only_write_fail")||is("native24_source_only"))format_saved.mode=1;
 if(native24_case()&&!source24_case()&&!is("native24_thumbnail")&&!is("native24_size_set")){
  rgb24=(uint8_t*)alloc((size_t)5660*4245*3);memset(rgb24,7,(size_t)5660*4245*3);
  extra24=(uint8_t*)alloc((size_t)5660*4245*3);
 }
 if(pc_case()){
  format_saved.mode=1;
  if(is("pitch_portrait90_both")||is("pitch_native7_both")||is("pitch_acquire_busy_both"))format_saved.mode=2;
  if(pc_24_case())extension_size=2;
  put(node+0x38,14204,4);put(node+0x3c,10652,4);put(node+0x70,(uintptr_t)pc_rotation(),4);
  for(unsigned i=0;i<sizeof source_rgb;++i)source_rgb[i]=(uint8_t)i;
  if(pc_24_case()||is("pitch_portrait90_4k")){
   rgb24=(uint8_t*)alloc((size_t)pixel_width()*pixel_height()*3);
   for(size_t i=0;i<(size_t)pixel_width()*pixel_height()*3;++i)rgb24[i]=(uint8_t)i;
  }
 }
 if(crop_case()){
  crop_saved=crop_frozen=review_w?review_crop:is("crop_square")?4u:1u;
  if(follow_case113()){
   crop_saved=IQ4_JPEG_CROP_FOLLOW_MASK112;
   mask_mode113=is("crop_follow_off")?0u:is("crop_24_follow_portrait")?8u:1u;
   if(is("crop_follow_manual"))crop_saved=3;
  }
  if(!strncmp(scenario,"crop_settings",13))crop_saved=crop_frozen=0;
  if(is("crop_only"))format_saved.mode=1;
  if(is("crop_archive")){present[0]=present[1]=1;catalog_flags=6;sd_mode=4;}
  if(!rgb24&&pixel_width()*pixel_height()>48){
   rgb24=(uint8_t*)alloc((size_t)pixel_width()*pixel_height()*3);
   extra24=(uint8_t*)alloc((size_t)pixel_width()*pixel_height()*3);
  }
  uint8_t*ordinary=(uint8_t*)ordinary_pixels();uint8_t*extra=extra24?extra24:extra_rgb;
  const size_t bytes=(size_t)pixel_width()*pixel_height()*3;
  for(size_t i=0;i<bytes;++i){ordinary[i]=(uint8_t)(i%251);extra[i]=(uint8_t)((i+53)%251);}
  crop_source_before.assign(ordinary,ordinary+bytes);
 }
 if(is("native24_size_set"))extension_size=0;
 if(is("startup_no_card")||is("startup_no_card_only"))present[0]=present[1]=0;
 if(is("startup_held")||is("startup_no_card_only"))format_saved.mode=1;
 if(!present[0])put(power[0]+0x178,1,1);
 if(is("startup_preconstructor")){
  assert(iq4_de_replay_wait_77(task,0)==0x12345678&&!dvfs_startups117);
 }
 try{iq4_stock_jpeg_ctor_01(task,group[0],ifm,power[0],power[1],fs[0],sp);}
 catch(const std::runtime_error&){assert(is("startup_constructor_throw"));}
 assert(!dvfs_startups117); /* Never from the constructing/UI thread. */
 if(is("startup_bind_failure")||is("startup_held")||is("startup_no_card_only")||is("startup_constructor_throw")||is("startup_constructor_shape"))
  assert(!iq4_stock_jpeg_bound_01());
 else assert(iq4_stock_jpeg_bound_01());
}
int main(int argc,char**argv){assert(argc==2||argc==7);scenario=argv[1];if(argc==7){review_w=(uint32_t)strtoul(argv[2],0,10);review_h=(uint32_t)strtoul(argv[3],0,10);review_rotation=(int32_t)strtol(argv[4],0,10);review_crop=(uint32_t)strtoul(argv[5],0,10);review_pitch=strtof(argv[6],0);}setup();
 if(retry_case155()){
  pending=1;retry_busy155=3;put(ifm+0xfb8,1,4);
  assert(iq4_stock_jpeg_4k_01(task,1)==7);
  assert(pending==1&&!pending_clears&&receipt_active&&receipt_state==2&&retry_attempts155==1);
  assert(!ordinary_encodes&&!ordinary_publishes&&!receipt_retired&&iq4_stock_jpeg_bound_01());
  host_current117=ifm;assert(iq4_de_replay_wait_77(task,0)==0x12345678);
  assert(retry_attempts155==1&&receipt_state==2);host_current117=task;
  for(unsigned i=0;i<2;++i){
   // A different native request cannot replace the deferred receipt's identity.
   assert(iq4_stock_jpeg_4k_01(task,2)==7&&native_attempts==1);
   assert(iq4_de_replay_wait_77(task,0)==0x12345678);
   assert(retry_attempts155==i+2&&pending==1&&!pending_clears&&receipt_state==2);
   assert(!ordinary_encodes&&!ordinary_publishes&&!receipt_retired);
  }
  if(is("replay_retry_busy_rejected"))end_busy154=2;
  assert(iq4_de_replay_wait_77(task,0)==0x12345678&&retry_attempts155==4);
  if(is("replay_retry_busy_rejected")){
   // Definite refusal transitions to failure finalization, which can itself
   // need retry. It must never begin a render or authorize RAW deletion.
   for(unsigned i=0;i<2;++i)assert(iq4_de_replay_wait_77(task,0)==0x12345678);
   assert(!receipt_active&&receipt_retired==1&&!ended_ok&&!pending);
   assert(pending_clears==1&&!ordinary_encodes&&!ordinary_publishes&&retry_attempts155==4);
  }else{
   assert(receipt_state==1&&receipt_active&&receipt_retries==1&&pending==1&&!pending_clears);
   put(ifm+0xfb8,0,4);cleanup_done=0;
   assert(iq4_stock_jpeg_4k_01(task,1)==0);
   assert(native_attempts==2&&ordinary_encodes==1&&ordinary_publishes==1);
   assert(receipt_retired==1&&!receipt_active&&ended_ok&&!pending_clears);
  }
  assert(iq4_stock_jpeg_bound_01()&&requests==releases);
  printf("PASS retry155 %s: transient lock retains unrendered receipt; exact requeue or RAW-preserving rejection\n",scenario);
  for(auto r:ranges)free((void*)r.a);return 0;
 }
 if(retire_case154()){
  unsigned error=0;auto*m=iq4_cube_parse_133(lut_invert133,sizeof lut_invert133-1,&error);assert(m&&!error&&iq4_lut_install_133(m));
  Iq4LutLease133 lease;lease.key=iq4_lut_capture_133();lut_test_key133=lease.key;glow_test_cfg142=0x55;grain_test_cfg143=(UINT64_C(0x153113)<<32)|2;
  for(unsigned n=0;n<8;++n){
   cycle=n+1;cleanup_done=0;reported_mask=0;ended_ok=0;
   publication_busy154=n%3==0?3:0;end_busy154=n%3==1?3:0;tail_busy154=n%3==2?3:0;
   if(strstr(scenario,"unknown")){publication_busy154=0;end_busy154=3;tail_busy154=0;}
   const unsigned encoded=ordinary_encodes,written=ordinary_publishes,retired=receipt_retired,io=retirement_io154;
   pending=1;assert(iq4_stock_jpeg_4k_01(task,1)==0);
   assert(iq4_stock_jpeg_bound_01()&&receipt_active&&receipt_retired==retired);
   assert(ordinary_encodes==encoded+1&&ordinary_publishes==written+1&&!derived_encodes);
   if(!n){host_current117=ifm;assert(iq4_de_replay_wait_77(task,0)==0x12345678&&receipt_active);host_current117=task;}
   for(unsigned retry=0;retry<2;++retry){
    assert(iq4_stock_jpeg_4k_01(task,1)==7); // A later pending job cannot overwrite the old context.
    assert(iq4_de_replay_wait_77(task,0)==0x12345678&&receipt_active);
    assert(iq4_stock_jpeg_bound_01()&&ordinary_encodes==encoded+1&&ordinary_publishes==written+1);
   }
   assert(iq4_de_replay_wait_77(task,0)==0x12345678);
   if(strstr(scenario,"unknown")){
    assert(!iq4_stock_jpeg_bound_01()&&receipt_active&&receipt_retired==retired);
    assert(iq4_stock_jpeg_4k_01(task,1)==3&&ordinary_publishes==written+1);
    puts("PASS retirement154: true unknown cleanup still holds, never fabricated completion or extra writes");
    for(auto r:ranges)free((void*)r.a);return 0;
   }
   assert(!receipt_active&&receipt_retired==retired+1&&retirement_io154==io+1&&ended_ok);
   assert(iq4_stock_jpeg_bound_01()&&requests==releases);
  }
  assert(ordinary_encodes==8&&ordinary_publishes==8&&!derived_publishes);
  puts("PASS retirement154: eight sequential saves with LUT/glow/grain, contention before publication/end and after cleanup; one encode/publication/retirement per capture, no permanent Hold");
  for(auto r:ranges)free((void*)r.a);return 0;
 }
 if(!strncmp(scenario,"grain4k",7)||!strncmp(scenario,"native24_grain",14)){
  grain_test_cfg143=(uint64_t(0x153113)<<32)|2;
  Iq4LutLease133 lease;
  if(is("grain4k_effects")){unsigned error=0;auto*m=iq4_cube_parse_133(lut_invert133,sizeof lut_invert133-1,&error);assert(m&&!error&&iq4_lut_install_133(m));lease.key=iq4_lut_capture_133();lut_test_key133=lease.key;glow_test_cfg142=0x55;}
  const size_t bytes=(size_t)pixel_width()*pixel_height()*3;
  auto*original=(uint8_t*)ordinary_pixels();auto*extra=extra24?extra24:extra_rgb;
  for(size_t i=0;i<bytes;++i){original[i]=(uint8_t)(is("grain4k_effects")?i%40:32+i%180);extra[i]=(uint8_t)(is("grain4k_effects")?i%50:60+i%150);}
  const std::vector<uint8_t>before(original,original+bytes),other(extra,extra+bytes);
  assert(iq4_grain_set_143(0,3)); // Frozen Medium persists for the queued job.
  assert(iq4_stock_jpeg_4k_01(task,1)==0);
  const unsigned outputs=is("grain4k_archive")?2u:1u;
  assert(ordinary_encodes==1&&derived_encodes==1&&ordinary_publishes==outputs&&derived_publishes==outputs);
  assert(!memcmp(original,before.data(),bytes)&&!memcmp(extra,other.data(),bytes));
  assert(cleanup_done&&requests==releases&&ended_ok&&!receipt_active);
  printf("PASS %s: grain/combined effects at ordinary+composite encoder; immutable originals and frozen seed\n",scenario);
  for(auto r:ranges)free((void*)r.a);return 0;
 }
 if(!strncmp(scenario,"glow4k",sizeof("glow4k")-1)||is("native24_glow")){
  glow_test_cfg142=0x55;
  const size_t bytes=(size_t)pixel_width()*pixel_height()*3;
  auto*original=(uint8_t*)ordinary_pixels();auto*extra=extra24?extra24:extra_rgb;
  for(size_t i=0;i<bytes;++i){original[i]=(uint8_t)(200+i%56);extra[i]=(uint8_t)(210+i%46);}
  const std::vector<uint8_t> before(original,original+bytes),extra_before(extra,extra+bytes);
  iq4_glow_set_142(0,2); // Later menu is bloom, frozen job is still red.
  assert(iq4_stock_jpeg_4k_01(task,1)==0);
  assert(ordinary_encodes==1&&derived_encodes==1&&ordinary_publishes==(is("glow4k_archive")?2u:1u)&&derived_publishes==ordinary_publishes);
  assert(!memcmp(original,before.data(),bytes)&&!memcmp(extra,extra_before.data(),bytes));
  assert(cleanup_done&&requests==releases&&ended_ok&&!receipt_active);
  printf("PASS %s: frozen red glow reaches ordinary and composite encoder; private references unchanged\n",scenario);
  for(auto r:ranges)free((void*)r.a);return 0;
 }
 Iq4LutLease133 test_lut;
 if(!strncmp(scenario,"lut4k",5)||is("native24_lut")){unsigned error=0;auto*m=iq4_cube_parse_133(lut_invert133,sizeof lut_invert133-1,&error);assert(m&&!error&&iq4_lut_install_133(m));test_lut.key=iq4_lut_capture_133();lut_test_key133=test_lut.key;iq4_lut_set_mode_133(0);}
 if(is("lut4k_memory")||is("lut4k_key")){
  if(is("lut4k_key"))lut_test_key133^=UINT64_C(0x10000);
  unsigned char original[sizeof source_rgb];memcpy(original,source_rgb,sizeof original);
  assert(iq4_stock_jpeg_4k_01(task,1)==5);
  assert(!ordinary_encodes&&!ordinary_publishes&&!derived_encodes&&!ended_ok);
  uint32_t stage,detail;
  assert(iq4_stock_jpeg_last_failure_55(&stage,&detail)&&stage==IQ4_JPEG_FAILURE_LUT157&&detail==1);
  assert(receipt_retired==1&&!receipt_active&&cleanup_done&&requests==releases);
  assert(!memcmp(original,source_rgb,sizeof original));
  for(auto r:ranges)free((void*)r.a);
  puts("PASS failed LUT transform: no JPEG publication, RAW retained, native clients released, source unchanged");return 0;
 }
 if(startup_case117()){
  if(is("startup_wrong_task")){
   const uintptr_t foreign=alloc(0x200);put(foreign,0xdbce40);
   assert(iq4_de_replay_wait_77(foreign,0)==0x12345678&&!dvfs_startups117);
  }
  if(is("startup_wrong_thread")){
   host_current117=alloc(0x200);put(host_current117,0xb91f48);
   assert(iq4_de_replay_wait_77(task,0)==0x12345678&&!dvfs_startups117);
   host_current117=task;
  }
  if(is("startup_no_tid")){
   host_tid117=0;assert(iq4_de_replay_wait_77(task,0)==0x12345678&&!dvfs_startups117);host_tid117=77;
  }
  if(is("startup_bad_vtable")){
   put(task,0);assert(iq4_de_replay_wait_77(task,0)==0x12345678&&!dvfs_startups117);put(task,0xdbce40);
  }
  const unsigned expected=(is("startup_constructor_throw")||is("startup_constructor_shape"))?0u:1u;
  const unsigned initial_reads=selfreads;
  assert(iq4_de_replay_wait_77(task,0)==0x12345678&&dvfs_startups117==expected);
  assert(iq4_de_replay_wait_77(task,0)==0x12345678&&dvfs_startups117==expected);
  assert(!requests&&!releases&&!native_attempts&&!ordinary_encodes&&!ordinary_publishes);
  printf("PASS %s: correct original worker dispatch=%u, no camera/card/codec work, read delta=%u\n",scenario,dvfs_startups117,selfreads-initial_reads);
  for(auto r:ranges)free((void*)r.a);return 0;
 }
 if(crop_case()){
  uint32_t selected=99,stage=99,detail=99;
  assert(iq4_jpeg_crop_get_112(&selected)&&selected==crop_saved);
  if(follow_case113()){
   Iq4NewRawPolicy55 snapshot{};
   // Exercise the real production admission callback, not a menu/disk copy.
   if(!is("crop_follow_manual")){
    for(uint32_t ratio=0;ratio<=8;++ratio){
     mask_mode113=ratio;const uint32_t reads=mask_reads113;
     assert(receipt_ops113.policy(receipt_ops113.context,&snapshot)==1&&snapshot.crop==ratio);
     assert(mask_reads113==reads+1);
    }
    mask_mode113=9;snapshot.crop=77;
    assert(!receipt_ops113.policy(receipt_ops113.context,&snapshot)&&snapshot.crop==77);
    mask_mode113=is("crop_follow_off")?0u:is("crop_24_follow_portrait")?8u:1u;
   }else mask_mode113=99; // Independent crop must not consult mask state.
   const uint32_t reads=mask_reads113;
   assert(receipt_ops113.policy(receipt_ops113.context,&snapshot)==1);
   crop_frozen=snapshot.crop;
   assert(crop_frozen==(is("crop_follow_off")?0u:is("crop_24_follow_portrait")?8u:is("crop_follow_manual")?3u:1u));
   assert(mask_reads113==reads+(is("crop_follow_manual")?0u:1u));
   mask_mode113=crop_frozen?0u:8u; // UI changes while this photo waits for encoding.
   if(is("crop_follow_missing")){
    const uint32_t reads=mask_reads113;pending=1;
    assert(iq4_stock_jpeg_4k_01(task,1)==3&&mask_reads113==reads);
    assert(!ordinary_encodes&&!ordinary_publishes&&!derived_encodes&&!derived_publishes);
    assert(!receipt_retired&&!receipt_active&&!ended_ok&&catalog_flags==2);
    assert(!requests&&!releases&&pending_clears==1&&!pending&&iq4_stock_jpeg_bound_01());
    assert(iq4_stock_jpeg_last_failure_55(&stage,&detail)&&stage==IQ4_JPEG_FAILURE_CROP112&&detail==2);
    puts("PASS crop_follow_missing: missing snapshot never rereads LV mask; exact pending cleanup, no JPEG publication or RAW retirement");
    for(auto r:ranges)free((void*)r.a);return 0;
   }
   if(is("crop_follow_busy")){
    const uint32_t reads=mask_reads113;pending=1;
    assert(iq4_stock_jpeg_4k_01(task,1)==7&&mask_reads113==reads);
    assert(pending==1&&!pending_clears&&!requests&&!releases&&!ordinary_encodes&&!receipt_retired&&iq4_stock_jpeg_bound_01());
   }
  }
  if(!strncmp(scenario,"crop_settings",13)){
   const bool bad=is("crop_settings_fail");
   pending=1;assert(!iq4_jpeg_crop_set_112(1)&&!crop_saved);pending=0;
   capture_busy=1;assert(!iq4_jpeg_crop_set_112(1)&&!crop_saved);capture_busy=0;
   receipt_active=1;assert(!iq4_jpeg_crop_set_112(1)&&!crop_saved);receipt_active=0;
   assert(iq4_jpeg_crop_set_112(8)==!bad);
   assert(iq4_jpeg_crop_get_112(&selected)&&selected==(bad?0u:8u));
   assert(iq4_jpeg_crop_set_112(IQ4_JPEG_CROP_FOLLOW_MASK112)==!bad);
   assert(iq4_jpeg_crop_get_112(&selected)&&selected==(bad?0u:IQ4_JPEG_CROP_FOLLOW_MASK112));
   assert(!iq4_jpeg_crop_set_112(10)&&!ordinary_encodes&&!pending_clears);
  }else{
   pending=1;const int result=iq4_stock_jpeg_4k_01(task,1);
   const bool fail=is("crop_memory")||is("crop_throw")||is("crop_encode_fail")||is("crop_write_fail");
   assert(result==(fail?5:0));
   assert(iq4_stock_jpeg_last_failure_55(&stage,&detail));
   if(is("crop_memory"))assert(stage==IQ4_JPEG_FAILURE_CROP112);
   assert(!memcmp((const void*)ordinary_pixels(),crop_source_before.data(),crop_source_before.size()));
   assert(!receipt_active&&receipt_retired==1&&ended_ok==!fail);
   assert(ordinary_encodes==(is("crop_memory")||is("crop_throw")?0u:1u));
   assert(ordinary_publishes==(is("crop_memory")||is("crop_throw")||is("crop_encode_fail")?0u:is("crop_archive")?2u:1u));
   assert(requests==releases&&!get(power[0]+0x17c,4)&&!get(power[1]+0x17c,4));
   if(!fail&&!pc_case())assert(derived_encodes==1&&derived_publishes==ordinary_publishes);
   if(follow_case113()){
    // The encoder used the admitted crop despite the UI change; subsequent
    // admission resolves the new active mode, leaving the completed one intact.
    Iq4NewRawPolicy55 next{};assert(receipt_ops113.policy(receipt_ops113.context,&next)==1);
    assert(next.crop==(is("crop_follow_manual")?3u:mask_mode113));
    if(is("crop_follow_off"))assert(!crop_allocations);
   }
  }
  printf("PASS %s: frozen crop geometry, native RGB unchanged, card publication and RAW/lease cleanup\n",scenario);
  for(auto r:ranges)free((void*)r.a);return 0;
 }
 if(!strncmp(scenario,"maintenance_",12)){
  const unsigned before=requests;
  if(is("maintenance_preflight")){
   put(power[1]+0x178,1,1);assert(!iq4_stock_jpeg_gallery_card_enter_55(11)&&requests==before);
   put(power[1]+0x178,0,1);available100[1]=0;assert(!iq4_stock_jpeg_gallery_card_enter_55(11)&&requests==before);
   available100[1]=1;present[1]=0;assert(!iq4_stock_jpeg_gallery_card_enter_55(11)&&requests==before);
   present[1]=1;put(group[1]+0x540,0);assert(!iq4_stock_jpeg_gallery_card_enter_55(11)&&requests==before);
   put(group[1]+0x540,0x9f18e0);assert(iq4_stock_jpeg_gallery_card_enter_55(11)==1);
   assert(iq4_stock_jpeg_gallery_card_leave_55(11)==1&&requests==releases);
  }else if(is("maintenance_lease")||is("maintenance_inflight")){
   const bool race=is("maintenance_inflight");
   assert(iq4_stock_jpeg_gallery_card_enter_55(11)==(race?0:1));
   if(!race){assert(iq4_stock_card_maintenance_begin_100(11)==1);
    assert(iq4_stock_card_maintenance_ready_100(11)==0&&!iq4_stock_jpeg_gallery_card_guard_55(11));
    assert(iq4_stock_jpeg_gallery_card_leave_55(11)==1);}
   assert(requests==releases&&requests==before+1&&iq4_stock_card_maintenance_ready_100(11)==1);
   assert(!iq4_stock_jpeg_gallery_card_enter_55(11)&&requests==before+1);
   iq4_stock_card_maintenance_end_100(11,0);
  }else if(is("maintenance_write")||is("maintenance_pending")||is("maintenance_pending_only")){
   const bool already=!is("maintenance_write");
   if(already){pending=1;receipt_active=receipt_state=1;assert(iq4_stock_card_maintenance_begin_100(11)==1);available100[1]=0;
    assert(iq4_stock_card_maintenance_ready_100(11)==0&&iq4_stock_card_maintenance_commit_100(11)==0&&!pending_clears);}
   assert(iq4_stock_jpeg_4k_01(task,1)==0&&ordinary_publishes==1&&receipt_retired==1&&ended_ok);
   assert(!receipt_active&&requests==releases&&!pending_clears);
   if(already){assert(pending==1&&iq4_stock_card_maintenance_ready_100(11)==0);pending=0;}
   assert(iq4_stock_card_maintenance_ready_100(11)==1);
   assert(iq4_stock_card_maintenance_commit_100(11)==1);
   const unsigned dirty=cold_dirty_calls;assert(!cold_resets100);
   iq4_stock_card_maintenance_end_100(11,1);
   assert(cold_dirty_calls==dirty&&!cold_resets100); /* foreign end never rescans */
   available100[1]=1;
   assert(iq4_de_replay_wait_77(task,0)==0x12345678&&cold_resets100==1&&cold_dirty_calls==dirty+1);
  }else if(is("maintenance_freeze")||is("maintenance_cas_race")){
   const bool cas=is("maintenance_cas_race");
   assert(iq4_stock_card_maintenance_begin_100(11)==1&&iq4_stock_card_maintenance_ready_100(11)==1);
   if(cas){maintenance_cas100=true;assert(iq4_stock_jpeg_4k_01(task,1)==7&&!maintenance_cas100);}
   else{
    assert(iq4_stock_card_maintenance_commit_100(11)==1);
    assert(iq4_stock_card_maintenance_commit_100(11)==1); /* same owned fence */
   }
   pending=1;receipt_active=receipt_state=1;available100[1]=0;
   for(unsigned i=0;i<20;++i){
    assert(iq4_stock_jpeg_4k_01(task,1)==7&&iq4_stock_jpeg_thumbnail_01(task,1)==7);
    assert(pending==1&&receipt_active==1&&receipt_state==1&&!pending_clears&&!receipt_retired);
   }
   assert(requests==before&&!native_attempts&&!ordinary_encodes&&!ordinary_publishes&&!cold_resets100);
   assert(!iq4_stock_jpeg_gallery_card_enter_55(11)&&requests==before);
   iq4_stock_card_maintenance_end_100(11,0);available100[1]=1;
   assert(iq4_stock_jpeg_4k_01(task,1)==0&&ordinary_publishes==1&&receipt_retired==1&&ended_ok);
   assert(!receipt_active&&requests==releases&&!pending_clears);
  }else{
   assert(is("maintenance_idle"));assert(!iq4_stock_card_maintenance_begin_100(12));
   assert(iq4_stock_card_maintenance_begin_100(11)==1&&!iq4_stock_card_maintenance_begin_100(11));
   assert(iq4_stock_card_maintenance_ready_100(11)==1&&!iq4_stock_jpeg_gallery_card_enter_55(11)&&requests==before);
   receipt_active=1;assert(iq4_stock_card_maintenance_ready_100(11)==0);receipt_active=0;
   pending=1;assert(iq4_stock_card_maintenance_ready_100(11)==0&&pending==1&&!pending_clears);pending=0;
   put(power[1]+0x17c,2,4);assert(iq4_stock_card_maintenance_ready_100(11)==0&&get(power[1]+0x17c,4)==2);
   put(power[1]+0x17c,0,4);assert(iq4_stock_card_maintenance_ready_100(11)==1);
   iq4_stock_card_maintenance_end_100(11,0);assert(iq4_stock_card_maintenance_ready_100(11)==-1);
   assert(iq4_de_replay_wait_77(task,0)==0x12345678&&!cold_resets100);
  }
  printf("PASS %s: maintenance admission, scoped borrower cleanup, pending-photo preservation and deferred worker reset\n",scenario);
  for(auto r:ranges)free((void*)r.a);return 0;
 }
 if(pc_case()){
  if(!strncmp(scenario,"pitch_acquire_busy_",19)){
   pending=1;const unsigned request_before=requests;
   assert(iq4_stock_jpeg_4k_01(task,1)==7&&pending==1&&!pending_clears&&!native_attempts&&!ordinary_encodes);
   /* Initial routing may take one finite probe before the receipt lock.
    * A busy handoff must retain no probe, photo ticket or pixel ownership. */
   assert(!receipt_state&&!receipt_active&&requests==request_before+1&&requests==releases&&iq4_stock_jpeg_bound_01());
   assert(!get(power[0]+0x17c,4)&&!get(power[1]+0x17c,4)&&!receipt_retired);
  }
  unsigned char before[sizeof source_rgb];memcpy(before,source_rgb,sizeof before);
  const bool good=is("pitch_ok")||is("pitch_snapshot_no_read")||!strncmp(scenario,"pitch_acquire_busy_",19)||pc_zero()||!strncmp(scenario,"pitch_portrait",14)||is("pitch_inverted180")||is("pitch_outside");
  const bool encoded=good||is("pitch_encode_fail")||is("pitch_write_fail")||is("pitch_outside_write_fail");
  pending=1;const int result=iq4_stock_jpeg_4k_01(task,1);
  assert(result==(good?0:5)&&ended_ok==(unsigned)good&&receipt_retired==1&&!receipt_active);
  assert(!memcmp(source_rgb,before,sizeof before)&&cleanup_done&&requests==releases);
  const bool unknown_cleanup=is("pitch_native7_cleanup_busy");
  if(!unknown_cleanup)assert(!get(power[0]+0x17c,4)&&!get(power[1]+0x17c,4)&&iq4_stock_jpeg_bound_01());
  else assert(get(power[1]+0x17c,4)==2&&pending==1&&!pending_clears);
  assert(!pc_legacy_reads114);
  assert(ordinary_encodes==(unsigned)encoded&&pc_status==(good?(pc_plain()?PC104_UNCORRECTED_SAVED:pc_zero()?PC92_LEVEL_SAVED:PC91_SAVED):
    is("pitch_metadata")||is("pitch_identity")||pc_native7_case()?PC91_METADATA:is("pitch_memory")?PC91_MEMORY:
    is("pitch_rotated")?PC91_SOURCE:PC91_SAVE_FAILED));
  assert(pc_allocations==(encoded&&!pc_zero()&&!pc_plain()||is("pitch_memory")?1u:0u));
  assert(pc_valid==!(is("pitch_metadata")||is("pitch_identity")||pc_native7_case()));
  if(pc_valid)assert(pc_pitch==(pc_zero()?0.f:capture_pitch()));
  assert(reported_mask==(good?2u:0u)&&pending_clears==(good||unknown_cleanup?0u:1u)&&!receipt_retries);
  if(pc_24_case())assert(render_begin_calls==1&&render_end_calls==1&&!timing_active);
  if(rgb24)for(size_t i=0;i<(size_t)pixel_width()*pixel_height()*3;++i)assert(rgb24[i]==(uint8_t)i);
  printf("PASS %s: ordinary JPEG correction, RAW retention on failure, no input mutation or leaked card ownership\n",scenario);
  for(auto r:ranges)free((void*)r.a);return 0;
 }
 if(zoom_case120()){
  const unsigned before=native_cancel120;
  iq4_jpeg_replay_cancel_120(ifm);assert(native_cancel120==before+1);
  pending=1;
  if(is("zoom_save_throw")){
   bool caught=false;try{(void)iq4_stock_jpeg_4k_01(task,1);}catch(const std::runtime_error&){caught=true;}
   assert(caught&&!ordinary_encodes&&!ordinary_publishes&&!ended_ok);
  }else{
   assert(iq4_stock_jpeg_4k_01(task,1)==0);
   assert(ordinary_encodes==1&&ordinary_publishes==1&&ended_ok==1&&receipt_retired==1);
   assert(!receipt_active&&cleanup_done);
  }
  const unsigned after=native_cancel120;
  iq4_jpeg_replay_cancel_120(ifm);assert(native_cancel120==after+1);
  assert(after==before+2); /* Before-render and foreign IFM only. */
  printf("PASS %s: UI cancellation isolated, native cancellation restored after render/exception\n",scenario);
  for(auto r:ranges)free((void*)r.a);return 0;
 }
 if(lease_case121()){
  pending=1;int r=iq4_stock_jpeg_4k_01(task,1);
  const bool failed=mirror_case121()||is("lease_pending_release_fail");
  const bool held_case=is("lease_mirror_throw")||is("lease_mirror_release_fail")||is("lease_pending_release_fail");
  assert(r==(failed?5:0)&&ordinary_encodes==1&&ordinary_publishes==1);
  assert(ended_ok==!failed&&receipt_retired==1&&!receipt_active&&end_ok==!failed);
  assert(reported_mask==(present[1]?2u:4u));
  if(!is("lease_mirror_release_fail")&&!is("lease_pending_release_fail")){
   assert(!(get(power[0]+0x17c,4)&3)&&!(get(power[1]+0x17c,4)&3));
  }
  if(is("lease_pending_foreign"))assert(get(power[0]+0x17c,4)==0x80&&get(power[1]+0x17c,4)==0x80);
  assert(iq4_stock_jpeg_bound_01()==!held_case);
  if(is("lease_mirror_timeout")||is("lease_pending_repeat")){
   cycle=2;cleanup_done=0;pending=1;
   assert(iq4_stock_jpeg_4k_01(task,1)==0&&ended_ok&&end_ok&&receipt_retired==2);
   assert(ordinary_publishes==(mirror_case121()?3u:2u));
   assert(!get(power[0]+0x17c,4)&&!get(power[1]+0x17c,4));
  }
  printf("PASS %s: exact native client lifecycle, receipt success=%u, no foreign cleanup\n",scenario,ended_ok);
  for(auto r:ranges)free((void*)r.a);return 0;
 }
 if(native24_case()){
  uint32_t selected=99,stage=99,detail=99,failure_mode=99;
  if(is("native24_size_set")){
   assert(iq4_stock_jpeg_extended_size_get_02(&selected)&&selected==0);
   assert(iq4_stock_jpeg_extended_size_set_02(2)&&extension_size==2&&size_mode==1);
   assert(iq4_stock_jpeg_extended_size_get_02(&selected)&&selected==2);
   assert(!iq4_stock_jpeg_extended_size_set_02(1)&&extension_size==2);
   assert(!iq4_stock_jpeg_extended_size_set_02(3)&&extension_size==2);
   pending=1;assert(!iq4_stock_jpeg_extended_size_set_02(1)&&extension_size==2);
   assert(!pending_clears&&!render_begin_calls&&!ordinary_encodes);
  }else{
   assert(iq4_stock_jpeg_extended_size_get_02(&selected)&&selected==2);
   const bool thumbnail=is("native24_thumbnail"),source=source24_case();
   const bool wrong=is("native24_wrong_size"),encode_fail=is("native24_encode_fail");
   const bool write_fail=is("native24_write_fail")||is("native24_only_write_fail");
   if(thumbnail)cleanup_done=1; /* Rejected before native ownership is acquired. */
   pending=1;const int result=thumbnail?iq4_stock_jpeg_thumbnail_01(task,1):iq4_stock_jpeg_4k_01(task,1);
   assert(iq4_stock_jpeg_last_failure_mode_80(&stage,&detail,&failure_mode));
   uint32_t legacy_stage=99,legacy_detail=99;
   assert(iq4_stock_jpeg_last_failure_55(&legacy_stage,&legacy_detail)&&legacy_stage==stage&&legacy_detail==detail);
   if(source||thumbnail){
    assert(rejected_before_rgb157==(source?1u:0u));
    assert(result!=0&&stage==IQ4_JPEG_FAILURE_8K_SOURCE55&&failure_mode==2);
    assert(detail==(thumbnail?IQ4_JPEG8K_DETAIL_INTERFACE80:IQ4_JPEG8K_DETAIL_METADATA80));
    assert(render_begin_calls==(thumbnail?0u:1u)&&!render_end_calls&&!timing_active);
    assert(!ordinary_encodes&&!ordinary_publishes&&!derived_encodes&&!derived_publishes&&!begin_calls&&!end_calls);
    assert(!ended_ok&&receipt_retired==1&&!receipt_active&&pending_clears==1&&!pending);
    /* The error describes the captured policy even after the idle menu
     * changes. The thumbnail rejection happens before renderer begin. */
    assert(iq4_stock_jpeg_extended_size_set_02(0)&&extension_size==0);
    assert(iq4_stock_jpeg_last_failure_mode_80(&stage,&detail,&failure_mode)&&failure_mode==2);
   }else{
    const bool failed=wrong||encode_fail||write_fail;
    const unsigned writes=wrong||encode_fail?0u:is("native24_archive")?2u:1u;
    assert(result==(failed?5:0)&&render_begin_calls==1&&render_end_calls==1&&!timing_active);
    assert(ordinary_encodes==(wrong?0u:1u)&&ordinary_publishes==writes);
    assert(begin_calls==(wrong?0u:1u)&&end_calls==(wrong?0u:1u));
    assert(rgb_calls==(wrong||encode_fail?0u:1u)&&derived_encodes==(wrong||encode_fail?0u:1u));
    assert(derived_publishes==(failed?0u:writes));
    assert(reported_mask==(failed?0u:is("native24_archive")?6u:2u));
    assert(receipt_retired==1&&!receipt_active&&ended_ok==!failed);
    assert(pending_clears==(failed?1u:0u));
    assert(timing_ns[IQ4_JPEG8K_ENCODE80]==(wrong?0u:100u)&&timing_ns[IQ4_JPEG8K_WRITE80]==300u*writes);
    assert(timing_add_calls==(wrong?0u:1u+writes));
    assert(!end_calls||end_ok==!failed);
    assert(!end_calls||encoded_at_end==(encode_fail?0u:1u));
    assert(!end_calls||published_at_end==!failed);
    if(wrong)assert(stage==IQ4_JPEG_FAILURE_8K_RENDER55&&failure_mode==2);
    else if(encode_fail)assert(stage==IQ4_JPEG_FAILURE_ENCODE157&&!detail&&!failure_mode);
    else if(write_fail)assert(stage==IQ4_JPEG_FAILURE_CARD55&&failure_mode==0);
    else assert(stage==0&&detail==0&&failure_mode==0);
    assert(extension_size==2); /* Active job refused a conflicting setting. */
   }
   assert(cleanup_done&&iq4_stock_jpeg_bound_01()&&requests==releases);
   assert(!get(power[0]+0x17c,4)&&!get(power[1]+0x17c,4));
  }
  printf("PASS %s: native 5660x4245 input, independent owned 3840x2880 composite, receipt/mode/timing cleanup\n",scenario);
  for(auto r:ranges)free((void*)r.a);return 0;
 }
 if(timing_case()){
  const bool encode_fail=is("timing_4k_encode_fail")||is("timing_4k_encode_throw");
  const bool write_fail=is("timing_4k_write_fail")||is("timing_4k_write_throw")||is("timing_4k_only_write_fail");
  const bool native_throw=is("timing_4k_native_throw");
  const bool clock_fail=is("timing_4k_clock_zero")||is("timing_4k_clock_backwards");
  const unsigned writes=encode_fail?0:is("timing_4k_archive")?2:1;
  pending=1;int result=8;bool thrown=false;
  try{result=iq4_stock_jpeg_4k_01(task,1);}catch(const std::runtime_error&){thrown=true;}
  if(native_throw){
   assert(thrown&&!timing_active&&timing4k_begin_calls==1&&timing4k_end_calls==1&&timing4k_result==8);
   assert(!ordinary_encodes&&!ordinary_publishes&&!ended_ok&&receipt_retired==1&&!receipt_active);
   puts("PASS native4K unwind closes timing and retains RAW");for(auto r:ranges)free((void*)r.a);return 0;
  }
  assert(!thrown&&result==(encode_fail||write_fail?5:0));
  assert(!render_begin_calls&&!render_end_calls&&!timing_active&&timing4k_begin_calls==1&&timing4k_end_calls==1&&timing4k_result==result);
  assert(ordinary_encodes==1&&ordinary_publishes==writes&&!derived_encodes&&!derived_publishes);
  assert(timing_ns[IQ4_JPEG8K_ENCODE80]==(clock_fail?0u:100u));
  assert(timing_ns[IQ4_JPEG8K_WRITE80]==(clock_fail?0u:300u*writes));
  assert(timing_add_calls==(clock_fail?0u:1u+writes));
  assert(timing_clock_calls==(is("timing_4k_clock_zero")?1u+writes:2u*(1u+writes)));
  assert(cleanup_done&&!receipt_active&&receipt_retired==1);
  assert(ended_ok==!(encode_fail||write_fail));
  if(encode_fail){
   uint32_t why=0,info=0,extension=0;
   assert(iq4_stock_jpeg_last_failure_mode_80(&why,&info,&extension));
   assert(why==IQ4_JPEG_FAILURE_ENCODE157&&info==(is("timing_4k_encode_throw")?2u:0u)&&!extension);
  }
  assert(reported_mask==(encode_fail||write_fail?0u:is("timing_4k_archive")?6u:2u));
  assert(!get(power[0]+0x17c,4)&&!get(power[1]+0x17c,4));
  printf("PASS %s encode_ns=%llu write_ns=%llu: separate ordinary synchronous adapters, failure/unwind cleanup\n",
   scenario,(unsigned long long)timing_ns[1],(unsigned long long)timing_ns[2]);
  for(auto r:ranges)free((void*)r.a);return 0;
 }
 if(is("retired_size_only")||is("retired_size_both")){
  uint32_t selected=99;assert(iq4_stock_jpeg_extended_size_get_02(&selected)&&selected==0);
  assert(!iq4_stock_jpeg_extended_size_set_02(1));
  pending=1;const int result=iq4_stock_jpeg_4k_01(task,1);
  assert(result==0&&!render_begin_calls&&!render_end_calls);
  assert(ordinary_encodes==1&&ordinary_publishes==1&&!receipt_retries);
  assert(ended_ok&&receipt_retired==1&&!receipt_active&&iq4_stock_jpeg_bound_01());
  assert(timing4k_begin_calls==1&&timing4k_end_calls==1&&!timing_active);
  puts("PASS retired8K stored choice safely becomes active4K; old mode cannot be selected or invoke tile render");
  for(auto r:ranges)free((void*)r.a);return 0;
 }
 if(is("size_save_fail")||is("size_busy")){
  uint32_t selected=99;assert(iq4_stock_jpeg_extended_size_get_02(&selected)&&selected==0);
  if(is("size_busy"))pending=1;
  assert(!iq4_stock_jpeg_extended_size_set_02(2));
  assert(iq4_stock_jpeg_extended_size_get_02(&selected)&&selected==0&&extension_size==0&&size_mode==1);
  assert(!pending_clears&&!render_begin_calls&&!ordinary_encodes);
  puts("PASS size change refused under pending capture or save failure; current 4K and native enum retained");
  for(auto r:ranges)free((void*)r.a);return 0;
 }
 if(is("archive_boot157")){
  uint32_t effective=99;
  assert(!mode&&format_saved.mode==1&&backup_mode==2);
  assert(iq4_stock_xqd_format_get_55(&effective)&&effective==0);
  backup_mode=1;
  assert(iq4_stock_xqd_format_get_55(&effective)&&effective==0&&!mode);
  assert(iq4_stock_xqd_format_set_55(1)&&mode==1);
  assert(iq4_stock_xqd_format_get_55(&effective)&&effective==1);
  mode=0;assert(!iq4_stock_xqd_format_get_55(&effective));
  puts("PASS refused Archive/All boot leaves IIQ live until JPEG Only is applied and verified");
  for(auto r:ranges)free((void*)r.a);return 0;
 }
 if(is("legacy_mode_gate")){
  const unsigned req=requests,rel=releases;
  assert(!iq4_stock_jpeg_mode_set_01(0)&&mode==1&&format_saved.mode==2);
  pending=1;assert(!iq4_stock_jpeg_mode_set_01(2)&&pending==1&&mode==1&&!pending_clears);
  pending=0;receipt_active=1;assert(!iq4_stock_jpeg_mode_set_01(2)&&mode==1);receipt_active=0;
  capture_busy=1;assert(!iq4_stock_jpeg_mode_set_01(2)&&mode==1);capture_busy=0;
  assert(iq4_stock_jpeg_mode_set_01(2)&&mode==2&&format_saved.mode==2);
  assert(iq4_stock_xqd_format_set_55(0)&&mode==0&&format_saved.mode==0);
  assert(iq4_stock_jpeg_mode_set_01(0)&&mode==0);
  assert(iq4_stock_xqd_format_set_55(1)&&mode==1&&format_saved.mode==1);
  assert(!iq4_stock_jpeg_mode_set_01(0)&&mode==1&&format_saved.mode==1);
  assert(req==requests&&rel==releases&&!pending_clears);puts("PASS legacy JPEG mode cannot bypass shared JPEG format or discard pending capture work");
  for(auto r:ranges)free((void*)r.a);return 0;
 }
 if(is("format_dialog_gate")){
  const unsigned req=requests,rel=releases;raw_dialog_active=1;
  assert(!iq4_stock_xqd_format_set_55(1)&&format_saved.mode==2&&mode==1&&format_allowed_calls==1);
  assert(iq4_stock_xqd_format_set_55(0)&&format_saved.mode==0&&mode==0);
  for(unsigned point:{1u,2u}){
   admit_while_enabling157=point;
   assert(!iq4_stock_xqd_format_set_55(2)&&!admit_while_enabling157&&format_saved.mode==0&&!mode);
  }
  assert(iq4_stock_xqd_format_set_55(2)&&format_saved.mode==2&&mode==1);
  raw_dialog_active=0;pending_normalization157=1;
  assert(!iq4_stock_xqd_format_set_55(1)&&format_saved.mode==2&&mode==1);
  uint32_t why=0,detail157=0;
  assert(iq4_stock_jpeg_last_failure_55(&why,&detail157)&&why!=IQ4_JPEG_FAILURE_ARCHIVE55);
  pending_normalization157=0;
  assert(iq4_stock_xqd_format_set_55(1)&&format_saved.mode==1&&mode==1);
  assert(req==requests&&rel==releases);puts("PASS RAW capture dialog gates JPEG Only before storage mutation; RAW/Both unaffected");
  for(auto r:ranges)free((void*)r.a);return 0;
 }
 if(!strncmp(scenario,"replay_",7)){
  pending=1;
  if(!strncmp(scenario,"replay_busy_",12)){
   put(ifm+0xfb8,1,4); /* Six-grid Replay owns the shared render buffer. */
   for(unsigned attempt=0;attempt<20;++attempt){cleanup_done=0;
    assert(iq4_stock_jpeg_4k_01(task,1)==7&&pending==1&&!pending_clears&&receipt_active&&receipt_state==1);
    assert(receipt_retries==attempt+1&&!receipt_retired&&!ordinary_encodes&&!ordinary_publishes&&!begin_calls&&!end_calls);
    assert(!get(power[0]+0x17c,4)&&!get(power[1]+0x17c,4)&&iq4_stock_jpeg_bound_01());
   }
   put(ifm+0xfb8,0,4); /* Replay releases it; stock JPEG retry can render. */
   cleanup_done=0;assert(iq4_stock_jpeg_4k_01(task,1)==0);
   assert(native_attempts==21&&receipt_retries==20&&receipt_retired==1&&!receipt_active&&ended_ok==1);
   assert(begin_calls==1&&rgb_calls==1&&end_calls==1&&ordinary_encodes==1&&derived_encodes==1);
   assert(ordinary_publishes==(present[0]&&present[1]?2u:1u)&&!pending_clears);
  }else{
   const int result=iq4_stock_jpeg_4k_01(task,1);
   assert(result==5&&!receipt_retries&&receipt_retired==1&&!receipt_active&&!ended_ok);
   if(is("replay_identity_changed"))assert(pending==1&&!pending_clears);
   if(is("replay_after_rgb7"))assert(ordinary_encodes==1&&ordinary_publishes==1&&begin_calls==1&&end_calls==1);
   else if(is("replay_after_rgb_fail7"))assert(ordinary_encodes==1&&!ordinary_publishes&&begin_calls==1&&end_calls==1);
   else assert(!ordinary_encodes&&!ordinary_publishes&&!begin_calls&&!end_calls);
  }
  printf("PASS immediate Replay %s native_attempts=%u unpublished_retries=%u JPEG=%u receipt_end=%u pending_clear=%u\n",scenario,native_attempts,receipt_retries,ordinary_publishes,receipt_retired,pending_clears);
  for(auto r:ranges)free((void*)r.a);return 0;
 }
 if(!strncmp(scenario,"cold_",5)){
  const unsigned requests_before=requests,releases_before=releases;
  assert(iq4_stock_jpeg_gallery_card_present_55(10)==0&&iq4_stock_jpeg_gallery_card_present_55(11)==1&&
         requests==requests_before&&releases==releases_before);
  if(is("cold_route_dirty")||is("cold_de_priority")){
   assert(iq4_stock_jpeg_4k_01(task,1)==0&&cold_dirty_calls==1&&cold_pending&&cleanup_done&&!receipt_active);
   if(is("cold_route_dirty"))replay_pending=0;
  }else cold_pending=(is("cold_late_request")||is("cold_late_request_short"))?0u:1u;
  if(is("cold_video")||is("cold_event"))video_mode=1;
  if(is("cold_native_pending"))pending=1;
  if(is("cold_power_change157")){put(power[1]+0x17c,0x80,4);power_reads157=2;}
  if(is("cold_wrong")){
   assert(iq4_de_replay_wait_77(task+8,0)==0x12345678&&cold_pending&&!cold_drains);
  }else{
   assert(iq4_de_replay_wait_77(task,is("cold_long_timeout")?9000:is("cold_late_request_short")?200:is("cold_batch_short157")?12:0)==0x12345678);
   if(is("cold_batch_event157")){
    assert(cold_pending&&cold_drains==1&&wait_calls==1);
    assert(iq4_de_replay_wait_77(task,0)==0x12345678);
   }
   if(is("cold_event")){
    assert(cold_pending&&!cold_drains);video_mode=0;assert(iq4_de_replay_wait_77(task,0)==0x12345678);
   }
   assert(!cold_pending&&cold_drains==((is("cold_busy")||full_batch157())?2u:1u));
   if(is("cold_de_priority"))assert(idle_work_order=="DC");
   if(is("cold_power_change157"))assert(wait_calls==2&&!power_reads157&&!get(power[1]+0x17c,4));
  }
  for(auto r:ranges)free((void*)r.a);
  printf("PASS cold worker %s dirty=%u drain=%u waits=%u order=%s; idle/card/native-event fixtures\n",scenario,cold_dirty_calls,cold_drains,wait_calls,idle_work_order.c_str());return 0;
 }
 if(is("wait_inactive")){unsigned reads=selfreads;assert(iq4_de_replay_wait_77(task,0)==0x12345678&&wait_calls==1&&selfreads>reads&&dvfs_startups117==1&&!replay_drains);for(auto r:ranges)free((void*)r.a);printf("PASS wait77 %s offers=%u drain=%u waits=%u\n",scenario,replay_offers,replay_drains,wait_calls);return 0;}
 if(!strncmp(scenario,"wait_",5)){
  assert(iq4_stock_jpeg_4k_01(task,1)==0&&replay_offers==1&&replay_pending==1&&cleanup_done&&!receipt_active);
  if(is("wait_timeout")||is("wait_event"))video_mode=1;
  if(is("wait_pending"))pending=1;
  if(is("wait_wrong")){assert(iq4_de_replay_wait_77(task+8,0)==0x12345678&&replay_pending==1&&!replay_drains);}
  else {assert(iq4_de_replay_wait_77(task,0)==0x12345678);
   if(is("wait_event")){assert(replay_pending==1&&!replay_drains);video_mode=0;assert(iq4_de_replay_wait_77(task,0)==0x12345678);}
   assert(!replay_pending&&replay_drains==(is("wait_card")?2u:1u));}
  for(auto r:ranges)free((void*)r.a);printf("PASS wait77 %s offers=%u drain=%u waits=%u\n",scenario,replay_offers,replay_drains,wait_calls);return 0;
 }

#ifndef IQ4_DE_BASELINE74
 assert(iq4_de_storage_eligible_on_ui_74()==1);
 if(is("eligibility")){unsigned req=requests,rel=releases;mode=0;assert(iq4_de_storage_eligible_on_ui_74()==0);mode=1;size_mode=0;assert(iq4_de_storage_eligible_on_ui_74()==-1);size_mode=1;present[0]=present[1]=0;assert(iq4_de_storage_eligible_on_ui_74()==-1);present[1]=2;assert(iq4_de_storage_eligible_on_ui_74()==-1);present[1]=1;assert(iq4_stock_xqd_format_set_55(0));assert(iq4_de_storage_eligible_on_ui_74()==0);assert(req==requests&&rel==releases);puts("PASS eligibility explicit presence/4K/no storage side effects");for(auto r:ranges)free((void*)r.a);return 0;}
#endif
 if(is("unacquired")||is("unacquired_only")){
  pending=1;assert(iq4_stock_jpeg_4k_01(task,1)==3);
  assert(!pending&&pending_clears==1&&!receipt_active&&!receipt_retired&&!reported_mask);
  assert(!native_attempts&&!ordinary_encodes&&!ordinary_publishes&&!derived_encodes&&!derived_publishes);
  assert(!begin_calls&&!end_calls&&catalog_flags==2&&requests==releases);
  assert(!get(power[0]+0x17c,4)&&!get(power[1]+0x17c,4)&&iq4_stock_jpeg_bound_01());
  puts("PASS missing acquired snapshot: reject Both/Only without rendering or RAW retirement; exact pending cleanup");
  for(auto r:ranges)free((void*)r.a);return 0;
 }
 int result=0;try{result=is("thumbnail")?iq4_stock_jpeg_thumbnail_01(task,1):iq4_stock_jpeg_4k_01(task,1);}catch(const std::runtime_error&){assert(is("native_exception"));result=-9;}
 if(is("pair157")||is("pair157_sd_fail")){
  const bool ok=is("pair157");
  assert((result==0)==ok&&paired_receipts157==(unsigned)ok&&ordinary_publishes==2);
  assert(requests==releases&&!receipt_active&&receipt_retired==1&&ended_ok==(unsigned)ok);
  assert(reported_mask==(ok?6u:2u));
  puts("PASS mode 2 publishes a mirror identity only after both card writes");return 0;
 }
 assert(!paired_receipts157);
 const bool nativefail=is("native_exception"),ordinaryfail=is("ordinary_encode_fail")||is("ordinary_write_fail");
 assert(result==(nativefail?-9:ordinaryfail?5:0));
 assert(reported_mask==(nativefail||ordinaryfail?0u:present[0]&&present[1]?6u:present[1]?2u:4u)||is("manual_all")||is("unacquired"));
 assert(!receipt_active&&receipt_retired==(is("manual_all")||is("unacquired")?0u:1u));
 assert(!get(power[0]+0x17c,4)&&!get(power[1]+0x17c,4));
 assert(requests==releases&&requests==(present[0]&&present[1]?2u:1u));
 assert(pending_clears==(ordinaryfail?1u:0u));
#ifndef IQ4_DE_BASELINE74
 const bool no_begin=is("thumbnail")||is("manual_all")||is("unacquired")||nativefail;
 assert(begin_calls==(no_begin?0u:1u));assert(end_calls==(no_begin||is("inactive")||is("begin_throw")?0u:1u));
 assert(!end_calls||end_ok==(unsigned)(!nativefail&&!ordinaryfail));
 const bool invalid=is("bad_stride")||is("bad_size")||is("bad_geometry")||is("borrowed_derived")||is("bad_name")||is("unterminated")||is("same_name");
 const bool observed=!no_begin&&!is("inactive")&&!is("begin_throw")&&!nativefail&&!is("ordinary_encode_fail");
 assert(rgb_calls==(observed?1u:0u));
 const bool encode=observed&&!is("first_reference")&&!is("rgb_throw")&&!invalid&&!is("allocation_fail");
 assert(derived_encodes==(encode?1u:0u));
 const bool encoded=encode&&!is("derived_encode_fail")&&!is("derived_encode_throw")&&!is("derived_bad_jpeg");
 assert(encoded_at_end==(encoded?1u:0u));
 const unsigned want=encoded&&!ordinaryfail?(present[0]&&present[1]&&!is("archive_derived_unknown")?2u:1u):0u;
 assert(derived_publishes==want);
 const bool uncertain=is("rgb_throw")||is("derived_encode_throw")||is("derived_unknown")||is("archive_derived_unknown")||is("derived_write_throw");
 assert(unknown_at_end==(uncertain?1u:0u));
 if(uncertain||is("end_throw")||is("begin_throw"))assert(iq4_de_storage_eligible_on_ui_74()==-1);
 if(!nativefail){assert(iq4_stock_jpeg_bound_01());uint32_t stage,detail;assert(iq4_stock_jpeg_last_failure_55(&stage,&detail));if(!ordinaryfail)assert(stage==0&&detail==0);}
 const bool saved=want&&!uncertain&&!is("derived_write_fail")&&!is("collision");assert(published_at_end==(saved?1u:0u));
 if(saved)assert(mask_at_end==(present[0]&&present[1]?3u:present[1]?2u:1u));
#endif
 if(is("repeat")||is("repeat_unknown")){cycle=2;cleanup_done=0;
  assert(iq4_stock_jpeg_4k_01(task,1)==0&&receipt_retired==2&&!receipt_active&&
    ordinary_encodes==2&&ordinary_publishes==2&&requests==1&&releases==1&&
    !pending_clears&&iq4_stock_jpeg_bound_01());
#ifndef IQ4_DE_BASELINE74
  assert(begin_calls==2&&rgb_calls==2&&end_calls==2&&end_ok==1);
  assert(derived_encodes==(is("repeat_unknown")?1u:2u)&&derived_publishes==(is("repeat_unknown")?1u:2u));
  assert(encoded_at_end==(is("repeat_unknown")?0u:1u)&&unknown_at_end==(is("repeat_unknown")?1u:0u));
#endif
 }
 printf("{\"case\":\"%s\",\"ordinary_result\":%d,\"ordinary_encodes\":%u,\"ordinary_publishes\":%u,\"receipt_mask\":%u,\"receipt_retired\":%u,\"receipt_success\":%u,\"pending_clears\":%u,\"requests\":%u,\"releases\":%u,\"ordinary_bound\":%d}\n",scenario,result,ordinary_encodes,ordinary_publishes,reported_mask,receipt_retired,ended_ok,pending_clears,requests,releases,iq4_stock_jpeg_bound_01());
 for(auto r:ranges)free((void*)r.a);
 return 0;
}
