#include "selection.h"
#include "../f4_native_source_02/entry.h"
#include "../f4_native_source_02/source.h"
#include "../f4_native_source_02/native_calls.h"
#include "../f4_native_source_02/session.h"
#include "../f4_native_source_02/movie_binding.h"
#include "../f4_native_menu_03/native_calls.h"
#include "../native_runtime_01/self_read.h"
#include <string.h>
#include "../f4_resolution_66/resolution.h"
#include "../f4_native_diagnostics_04/diagnostics.h"
#include "../native_activity_01/activity.h"
#include "../f4_control_62/control.h"
#include "../f4_native_stop_06/liveness.h"
#include "../f4_quick_control_62/ui.h"
#if !defined(IQ4_F4_CONTROL_HOST77) || defined(IQ4_DVFS_TEST117)
#include "../power_policy_117/runtime.h"
static void performance_enter117(void){iq4_dvfs_enter_117();}
static void performance_leave117(void){iq4_dvfs_leave_117();}
#else
static void performance_enter117(void){}
static void performance_leave117(void){}
#endif
/* Process-lifetime native ownership. Never initialise UI in a constructor,
 * overwrite a vptr on the old page or free an unknown observer/worker. */
static void*source,*session;static unsigned char*arena,*packet,*hash;
static Iq4F4MovieBinding02*movie;static uint32_t destination=11,ready,failed,building;
static Iq4F4UiView03 observed_view;
static Iq4F4DiagUnit04 diagnostic;
static void diagnose(uint32_t stage,uint32_t error,uint32_t detail){
 __atomic_store_n(&diagnostic.stage,stage,__ATOMIC_RELEASE);if(error){uint32_t z=0;if(__atomic_compare_exchange_n(&diagnostic.error,&z,error,0,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE))__atomic_store_n(&diagnostic.detail,detail,__ATOMIC_RELEASE);}}

/* Original entry ABI02 is preserved. All lease fields are owned by the actual
 * UI thread; the session/worker never resets or borrows them. */
static struct Iq4ActivityLease01 movie_activity;
static uint32_t activity_live;
static void activity_hold(void){if(activity_live)iq4_activity_hold_01(&movie_activity);failed=1;}
static int ended_activity(const Iq4F4UiView03*v){
 if(!activity_live)return 1;
 if(v->phase==IQ4_F4_UI_HOLD){activity_hold();return 0;}
 if(!iq4_f4_session_released_on_ui_62(session))return 1;
 /* These completion fields are published only after actual original card
  * release; the actual owned-source fence is independently required here. */
 if(iq4_f4_source_fence_02(source)!=IQ4_F4_SRC_OK||
  iq4_activity_release_01(&movie_activity)!=IQ4_ACTIVITY_OK01){activity_hold();return 0;}
 memset(&movie_activity,0,sizeof movie_activity);activity_live=0;
 performance_leave117();return 1;
}
static int acquire_activity(void){
 if(activity_live){if(iq4_activity_valid_01(&movie_activity)==IQ4_ACTIVITY_OK01)return 1;activity_hold();return 0;}
 /* This owner spans preparation, recording, finalize and the actual source
  * fence. HOLD keeps it alive, even after the start/stop call has returned. */
 performance_enter117();
 struct Iq4ActivityLease01 a={0};int r=iq4_activity_try_01(IQ4_ACTIVITY_MOVIE01,&movie_activity,&a);
 if(r!=IQ4_ACTIVITY_OK01){performance_leave117();return 0;}movie_activity=a;activity_live=1;return 1;
}
static int lazy_view(void*ctx,Iq4F4UiView03*out){(void)ctx;if(!out)return 0;
 if(failed){
  /* Scalar snapshot only: no action, detach, cleanup or ownership repair. */
  if(ready){Iq4F4MenuPorts03 p=iq4_f4_session_menu_ports_02(session);Iq4F4UiView03 v;
   if(p.view_on_ui(p.context,&v)==1){if(v.destination_fs_id==10||v.destination_fs_id==11)destination=v.destination_fs_id;observed_view=v;}}
  *out=observed_view;out->phase=IQ4_F4_UI_HOLD;out->destination_fs_id=destination;
  if(!out->error)out->error=__atomic_load_n(&diagnostic.error,__ATOMIC_ACQUIRE);return 1;}
 if(ready){Iq4F4MenuPorts03 p=iq4_f4_session_menu_ports_02(session);int r=p.view_on_ui(p.context,out);
  if(!r){diagnose(110,110,1);if(activity_live)activity_hold();return 0;}
  if(out->destination_fs_id==10||out->destination_fs_id==11)destination=out->destination_fs_id;
  else out->destination_fs_id=destination;observed_view=*out;
  if(!ended_activity(out))out->phase=IQ4_F4_UI_HOLD;return r;}
 memset(out,0,sizeof*out);out->phase=failed?IQ4_F4_UI_HOLD:IQ4_F4_UI_UNAVAILABLE;out->destination_fs_id=destination;return 1;
}
static int allocate(size_t n,void**out){if(!iq4_f4_menu_new_03(n,out)||!*out||((uintptr_t)*out&15)!=0)return 0;memset(*out,0,n);return 1;}
static int initialise(void){if(ready)return 1;if(failed||building)return 0;building=1;
 performance_enter117(); /* Mode selection may initialise before START. */
 /* 2*8MiB owned RGB slots: actual higher modes are rejected, never rescaled.
  * 16MiB bounded H264 packet and independent64KiB whole-file hash scratch. Native
  * allocators are called before any source Lock; failure retains partials. */
 const uint32_t cap=8u*1024u*1024u,packet_cap=16u*1024u*1024u;
 diagnose(101,0,0);if(!allocate(iq4_f4_source_storage_bytes_02(),&source))goto fail;
 diagnose(102,0,0);if(!allocate(iq4_f4_session_storage_bytes_02(),&session))goto fail;
 diagnose(103,0,0);if(!allocate(2u*cap,(void**)&arena))goto fail;
 diagnose(104,0,0);if(!allocate(packet_cap,(void**)&packet))goto fail;
 diagnose(105,0,0);if(!allocate(65536,(void**)&hash))goto fail;
 diagnose(106,0,0);if(!allocate(sizeof*movie,(void**)&movie))goto fail;
 diagnose(107,0,0);
 if(iq4_f4_source_init_02(source,iq4_f4_source_storage_bytes_02(),iq4_native_self_read_01,0,arena,2u*cap,2,cap)!=IQ4_F4_SRC_OK)goto fail;
 diagnose(108,0,0);if(!iq4_f4_movie_binding_init_on_ui_02(movie,source,iq4_native_self_read_01,0,destination,hash,65536,packet,packet_cap,UINT64_C(4294967295),1000000))goto fail;
 Iq4F4MoviePorts02 m=iq4_f4_movie_binding_ports_02(movie);diagnose(109,0,0);
 if(iq4_f4_session_init_on_ui_02(session,iq4_f4_session_storage_bytes_02(),source,iq4_native_self_read_01,0,packet,packet_cap,100,&m)!=IQ4_F4_UI_COMPLETE)goto fail;
 diagnose(110,0,0);if(iq4_f4_source_bind_page_guard_on_ui_02(source,iq4_f4_lv_guard_on_ui_62,0)!=IQ4_F4_SRC_OK)goto fail;
 ready=1;building=0;diagnose(111,0,0);performance_leave117();return 1;
 fail:{uint32_t step=__atomic_load_n(&diagnostic.stage,__ATOMIC_ACQUIRE);diagnose(step,step,1);activity_hold();performance_leave117();return 0;}
}
static int lazy_action(void*ctx,uint32_t action){(void)ctx;
 if(failed)return IQ4_F4_UI_UNKNOWN;
 if(ready){Iq4F4UiView03 v;if(!lazy_view(0,&v)||failed)return IQ4_F4_UI_UNKNOWN;}
 /* Try before source initialization or real card request. A JPEG actor's
  * refusal does not initialize the source, consume a mode or steal its lease. */
 if(action==IQ4_F4_UI_START&&!acquire_activity())return failed?IQ4_F4_UI_UNKNOWN:IQ4_F4_UI_REJECTED;
 if(!ready&&action==IQ4_F4_UI_CARD_NEXT){destination=destination==10?11:10;return IQ4_F4_UI_COMPLETE;}
 if(!ready){if(action!=IQ4_F4_UI_START)return IQ4_F4_UI_REJECTED;if(!initialise())return IQ4_F4_UI_UNKNOWN;}
 Iq4F4MenuPorts03 p=iq4_f4_session_menu_ports_02(session);int r=p.control_on_ui(p.context,action);
 if(r==IQ4_F4_UI_UNKNOWN){diagnose(112,112,1);activity_hold();return r;}
 Iq4F4UiView03 v;if(!p.view_on_ui(p.context,&v)){diagnose(112,112,2);activity_hold();return IQ4_F4_UI_UNKNOWN;}
 if(v.destination_fs_id==10||v.destination_fs_id==11)destination=v.destination_fs_id;else v.destination_fs_id=destination;observed_view=v;
 if(!ended_activity(&v))return IQ4_F4_UI_UNKNOWN;
 return r;
}


/* Only this controller mutates UI/session state. Human physical key threads
 * publish bounded requests and notify the existing owned UI ControlEvent. */
static uint32_t mode_enabled,admitted,pending,async_fault;
/* One word binds a burst of at most eight presses to its first intended
 * action. Only the UI changes the action/epoch. The key thread increments
 * the count only while that exact admission is still current. */
enum { COUNT157=15u, START157=16u, STOP157=32u, INTENT157=48u, EPOCH157=64u };
static void admit_action157(uint32_t intent){
 uint32_t current=__atomic_load_n(&pending,__ATOMIC_ACQUIRE);
 if((current&INTENT157)!=intent)
  __atomic_store_n(&pending,((current&~(EPOCH157-1u))+EPOCH157)|intent,__ATOMIC_RELEASE);
 __atomic_store_n(&admitted,intent!=0,__ATOMIC_RELEASE);
}
/* UI-only resolution transaction. 1=need detached request, 2=wait actual
 * high-resolution frame; never reconfigure while movie ownership is live. */
static unsigned resolution_stage,resolution_target,resolution_high_ready;
static unsigned resolution_busy,resolution_error;
static uint32_t selected_size77=1; /* high=1024 request; low=original640 */
static uint32_t resolution_width,resolution_height;
/* Only the UI reads the controller's transaction fields. Publish one atomic
 * activity flag to the session, including an unfinished mode-off restore.
 * The setter wakes only on transitions, never for every periodic tick. */
static void publish_control_activity(void){
 if(ready&&!iq4_f4_session_control_active_on_ui_146(session,
    !failed&&(__atomic_load_n(&mode_enabled,__ATOMIC_ACQUIRE)||resolution_stage)))activity_hold();
}
static int ui_valid(void){
 uintptr_t q=0,m=(uintptr_t)iq4_f4_current_manager_on_ui_62(),owner=0;
 if(!m||!iq4_f4_current_lv_on_ui_62()||!iq4_f4_native_current_02(&q)||!q||
    !iq4_native_self_read_01(0,m+8,&owner,sizeof owner)||owner!=q)return 0;
 return !ready||iq4_f4_source_is_ui_02(source);
}
unsigned iq4_f4_mode_enabled_62(void){return __atomic_load_n(&mode_enabled,__ATOMIC_ACQUIRE);}
int iq4_f4_lv_guard_on_ui_62(void*unused){(void)unused;
 if(!iq4_f4_mode_enabled_62()||!iq4_f4_current_lv_on_ui_62())return 0;
 return ui_valid()?1:-1;
}
static void resolution_tick(void){
 if(!ready||!resolution_stage||resolution_busy||failed||!ui_valid())return;
 if(!iq4_f4_current_lv_on_ui_62())return;
 resolution_busy=1;
 Iq4F4UiView03 v;
 if(!lazy_view(0,&v)||failed)goto done;
 if(activity_live||v.card_request_held||v.phase==IQ4_F4_UI_PREPARING||
    v.phase==IQ4_F4_UI_RECORDING||v.phase==IQ4_F4_UI_FINALIZING||v.phase==IQ4_F4_UI_HOLD)goto done;
 if(resolution_stage==1){
  int r=iq4_f4_source_stop_on_ui_02(source);
  if(r==IQ4_F4_SRC_PENDING)goto done;
  if(r!=IQ4_F4_SRC_OK){resolution_error=1;goto refused;}
  r=iq4_f4_resolution_request_on_ui_66(source,resolution_target);
  if(r==IQ4_F4_SRC_PENDING)goto done;
  if(r==IQ4_F4_SRC_HOLD){diagnose(115,115,2);activity_hold();goto done;}
  if(r!=IQ4_F4_SRC_OK){resolution_error=3;goto refused;}
  if(!iq4_f4_mode_enabled_62()){resolution_stage=0;resolution_high_ready=0;goto done;}
  r=iq4_f4_source_attach_on_ui_02(source);
  if(r!=IQ4_F4_SRC_OK){diagnose(115,115,4);activity_hold();goto done;}
  resolution_stage=2;
 }
 if(resolution_stage==2){
  Iq4F4FrameMetadata02 actual;
  int r=iq4_f4_source_measure_on_ui_02(source,&actual);
  if(r==IQ4_F4_SRC_HOLD){diagnose(115,115,5);activity_hold();goto done;}
  if(r==IQ4_F4_SRC_OK&&iq4_f4_size_matches_157(resolution_target,actual.width,actual.height)){
   resolution_width=actual.width;resolution_height=actual.height;
   resolution_high_ready=1;resolution_stage=0;resolution_error=0;
  }
 }
 done:resolution_busy=0;return;
 refused:resolution_stage=0;resolution_high_ready=0;resolution_busy=0;
}
static void publish_admission(void){
 resolution_tick();
 unsigned intent=0;
 if(iq4_f4_mode_enabled_62()&&!failed&&ready&&resolution_high_ready&&ui_valid()){
  Iq4F4UiView03 v;
  if(lazy_view(0,&v)&&!failed){
   /* Stop/cancel must remain usable if still-photo readiness drops during
    * card preparation or recording. Only a new start uses photo/tool guards. */
   if(v.phase==IQ4_F4_UI_PREPARING||v.phase==IQ4_F4_UI_RECORDING)intent=STOP157;
   else if(v.phase==IQ4_F4_UI_IDLE||v.phase==IQ4_F4_UI_UNAVAILABLE||v.phase==IQ4_F4_UI_ERROR)
    intent=iq4_f4_shutter_admissible_on_ui_62()==1?START157:0;
  }
 }
 admit_action157(intent);
 publish_control_activity();
}
int iq4_f4_mode_toggle_on_ui_62(void){
 if(resolution_busy||!ui_valid())return 0;
 if(iq4_f4_mode_enabled_62()){
  __atomic_store_n(&mode_enabled,0,__ATOMIC_RELEASE);
  admit_action157(0);
  iq4_f4_resolution_forget_on_ui_66();resolution_target=0;resolution_stage=1;resolution_high_ready=0;resolution_error=0;
  if(ready){(void)lazy_action(0,IQ4_F4_UI_STOP);(void)iq4_f4_source_stop_on_ui_02(source);resolution_tick();}
 }else{
  if(failed||!initialise())return 0;
  Iq4F4UiView03 v;if(!lazy_view(0,&v)||v.phase==IQ4_F4_UI_HOLD||v.phase==IQ4_F4_UI_FINALIZING)return 0;
  resolution_target=__atomic_load_n(&selected_size77,__ATOMIC_ACQUIRE);resolution_stage=1;resolution_high_ready=0;resolution_error=0;
  __atomic_store_n(&mode_enabled,1,__ATOMIC_RELEASE);publish_admission();
 }
 publish_control_activity();iq4_f4_ui_refresh_on_ui_62();return 1;
}
int iq4_f4_view_on_ui_62(Iq4F4UiView03*out){
 if(!out||!ui_valid()||!lazy_view(0,out))return 0;
 if(resolution_high_ready&&!out->encoded){out->width=resolution_width;out->height=resolution_height;}
 if(!failed&&resolution_error){out->phase=IQ4_F4_UI_ERROR;out->error=115;}
 else if(!failed&&resolution_stage&&iq4_f4_mode_enabled_62()&&
  (out->phase==IQ4_F4_UI_IDLE||out->phase==IQ4_F4_UI_UNAVAILABLE))out->phase=IQ4_F4_UI_PREPARING;
 /* Session initialization may have sampled a busy frame. The subsequent
  * measurement and shutter admission supersede that initial idle sample. */
 else if(out->phase==IQ4_F4_UI_UNAVAILABLE&&resolution_high_ready&&
         iq4_f4_mode_enabled_62()&&__atomic_load_n(&admitted,__ATOMIC_ACQUIRE))
  out->phase=IQ4_F4_UI_IDLE;
 return 1;
}
int iq4_f4_recording_active_on_ui_62(void){Iq4F4UiView03 v;
 return ready&&ui_valid()&&lazy_view(0,&v)==1&&v.phase==IQ4_F4_UI_RECORDING;
}
static int settings_available157(const Iq4F4UiView03*v){
 if(failed||activity_live||v->card_request_held)return 0;
 return v->phase==IQ4_F4_UI_IDLE||v->phase==IQ4_F4_UI_UNAVAILABLE||
   (ready&&v->phase==IQ4_F4_UI_ERROR&&iq4_f4_session_error_idle_157(session));
}
int iq4_f4_set_card_next_on_ui_62(void){
 if(resolution_busy||resolution_stage||failed||activity_live||!ui_valid())return IQ4_F4_UI_REJECTED;
 Iq4F4UiView03 v;if(!lazy_view(0,&v)||!settings_available157(&v))return IQ4_F4_UI_REJECTED;
 return lazy_action(0,IQ4_F4_UI_CARD_NEXT);
}
int iq4_f4_shutter_request_62(uint32_t origin){
 if((origin!=1&&origin!=2)||!iq4_f4_mode_enabled_62())return 0;
 /* The blue video mode owns this recognized human key even after a failed
  * recording attempt. Admission permits a new recording action, not a switch
  * back to still capture. Keep errors/owners intact and consume without queueing
  * while blocked; factory photo routing resumes only when mode is turned off. */
 uint32_t n=__atomic_load_n(&pending,__ATOMIC_ACQUIRE);
 const uint32_t admission=n&~COUNT157;
 if(!(admission&INTENT157))return 1;
 do{
  if((n&~COUNT157)!=admission||(n&COUNT157)>=8)return 1;
 }while(!__atomic_compare_exchange_n(&pending,&n,n+1,0,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE));
 if(iq4_f4_source_post_control_02(source)!=IQ4_F4_SRC_PENDING)
  __atomic_store_n(&async_fault,1,__ATOMIC_RELEASE);
 return 1;
}
void iq4_f4_control_tick_on_ui_62(void){
 if(resolution_busy)return; /* Native reconfiguration may notify synchronously. */
 if(!ready||!iq4_f4_source_is_ui_02(source))return;
 if(__atomic_load_n(&async_fault,__ATOMIC_ACQUIRE)){diagnose(113,113,1);activity_hold();}
 if(iq4_f4_mode_enabled_62()&&iq4_f4_source_native_owned_on_ui_06(source)==0)iq4_f4_lv_leaving_on_ui_62();
 const uint32_t queued=__atomic_fetch_and(&pending,~COUNT157,__ATOMIC_ACQ_REL);
 uint32_t intent=queued&INTENT157;
 /* While waiting for the requested frame, sample after lazy_view on each
  * pass. A queued shutter command still needs fresh admission before use. */
 if((queued&COUNT157)||resolution_stage!=2)publish_admission();
 for(uint32_t i=0;i<(queued&COUNT157);++i){
  const uint32_t current=__atomic_load_n(&pending,__ATOMIC_ACQUIRE);
  if((!i&&((current^queued)&~COUNT157))||(current&INTENT157)!=intent||!intent)break;
  Iq4F4UiView03 v;if(!lazy_view(0,&v)||failed)break;
  if(intent==STOP157&&(v.phase==IQ4_F4_UI_RECORDING||v.phase==IQ4_F4_UI_PREPARING))
   (void)lazy_action(0,IQ4_F4_UI_STOP);
  else if(intent==START157&&(v.phase==IQ4_F4_UI_IDLE||v.phase==IQ4_F4_UI_UNAVAILABLE||v.phase==IQ4_F4_UI_ERROR))
   (void)lazy_action(0,IQ4_F4_UI_START);
  else break;
  /* Preserve a quick start/cancel pair without converting an expired
   * cancellation or a rejected start into an automatic new recording. */
  intent=intent==STOP157?START157:STOP157;
  publish_admission();
 }
 Iq4F4UiView03 v;(void)lazy_view(0,&v);publish_admission();
}
void iq4_f4_lv_leaving_on_ui_62(void){
 iq4_f4_resolution_forget_on_ui_66();resolution_stage=0;resolution_target=0;resolution_high_ready=0;resolution_error=0;
 __atomic_store_n(&mode_enabled,0,__ATOMIC_RELEASE);admit_action157(0);
 if(ready&&iq4_f4_source_is_ui_02(source)){
  (void)lazy_action(0,IQ4_F4_UI_STOP);(void)iq4_f4_source_stop_on_ui_02(source);
 }
 publish_control_activity();
}


unsigned iq4_f4_size_choice_on_ui_77(void){return __atomic_load_n(&selected_size77,__ATOMIC_ACQUIRE);}
int iq4_f4_size_set_on_ui_77(unsigned high){
 if(high>1||resolution_busy||resolution_stage||failed||!ui_valid())return 0;
 Iq4F4UiView03 v;if(!lazy_view(0,&v)||!settings_available157(&v))return 0;
 if(high==__atomic_load_n(&selected_size77,__ATOMIC_ACQUIRE))return 1;
 __atomic_store_n(&selected_size77,high,__ATOMIC_RELEASE);
 if(iq4_f4_mode_enabled_62()){
  admit_action157(0);
  resolution_target=high;resolution_stage=1;resolution_high_ready=0;resolution_error=0;publish_admission();
 }
 iq4_f4_ui_refresh_on_ui_62();return 1;
}
