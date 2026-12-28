#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <pthread.h>
#define IQ4_F4_CONTROL_HOST77 1
#include "control.c"
#ifdef IQ4_DVFS_TEST117
static unsigned performance_leases117,performance_enters117,performance_leaves117;
void iq4_dvfs_enter_117(void){++performance_leases117;++performance_enters117;}
void iq4_dvfs_leave_117(void){assert(performance_leases117);--performance_leases117;++performance_leaves117;}
void iq4_dvfs_boost_117(void){}
#endif
static int lv=1,ui_thread=1,safe=1,starts,stops,posts,refreshes,fence_ok=1,released=1;
static int start_unknown,cancel_sync;
static unsigned control_active146,control_transitions146;
int iq4_f4_session_control_active_on_ui_146(void*s,unsigned active){
 assert(s&&ui_thread&&active<=1);
 if(control_active146!=active){control_active146=active;++control_transitions146;}
 return 1;
}
static unsigned native_high,request_calls,measured_high=1,request_result=IQ4_F4_SRC_OK;
static int initialise_count,leases,holds,release_count;
static Iq4F4UiView03 v={.phase=IQ4_F4_UI_IDLE,.destination_fs_id=11};
void*iq4_f4_current_lv_on_ui_62(void){return lv?(void*)0x2000:0;}
void*iq4_f4_current_manager_on_ui_62(void){return lv?(void*)0x3000:0;}
int iq4_f4_native_current_02(uintptr_t*out){*out=ui_thread?0x4000:0x5000;return 1;}
int iq4_native_self_read_01(void*c,uintptr_t a,void*b,size_t n){(void)c;assert(a==0x3008&&n==8);uintptr_t q=0x4000;memcpy(b,&q,8);return 1;}
int iq4_f4_shutter_admissible_on_ui_62(void){assert(ui_thread);return safe;}
void iq4_f4_ui_refresh_on_ui_62(void){assert(ui_thread);++refreshes;}
int iq4_f4_menu_new_03(size_t n,void**out){
#ifdef IQ4_DVFS_TEST117
 assert(performance_leases117); // Mode initialisation restores before its first allocation.
#endif
 *out=calloc(1,n);return *out!=0;
}
size_t iq4_f4_source_storage_bytes_02(void){return 64;}
size_t iq4_f4_session_storage_bytes_02(void){return 64;}
int iq4_f4_source_init_02(void*p,size_t n,Iq4F4SelfRead02 r,void*c,unsigned char*a,size_t z,uint32_t slots,uint32_t cap){assert(p&&n==64&&r&&!c&&a&&z==2*cap&&slots==2);return IQ4_F4_SRC_OK;}
int iq4_f4_movie_binding_init_on_ui_02(Iq4F4MovieBinding02*b,void*s,Iq4F4SelfRead02 r,void*c,uint32_t d,unsigned char*h,size_t hn,unsigned char*pk,uint32_t pn,uint64_t max,uint32_t frames){assert(b&&s&&r&&!c&&d==11&&h&&hn==65536&&pk&&pn==16777216&&max==4294967295ULL&&frames);return 1;}
Iq4F4MoviePorts02 iq4_f4_movie_binding_ports_02(Iq4F4MovieBinding02*b){(void)b;return(Iq4F4MoviePorts02){0};}
int iq4_f4_session_init_on_ui_02(void*p,size_t n,void*s,Iq4F4SelfRead02 r,void*c,unsigned char*pk,uint32_t cap,int q,const Iq4F4MoviePorts02*m){assert(p&&n==64&&s&&r&&!c&&pk&&cap&&q==100&&m);++initialise_count;return IQ4_F4_UI_COMPLETE;}
int iq4_f4_source_bind_page_guard_on_ui_02(void*s,Iq4F4PageGuard02 g,void*c){assert(s&&g==iq4_f4_lv_guard_on_ui_62&&!c);return 0;}
int iq4_f4_source_native_owned_on_ui_06(void*s){assert(s&&ui_thread);return lv?1:0;}
int iq4_f4_source_is_ui_02(void*s){assert(s);return ui_thread;}
int iq4_f4_source_stop_on_ui_02(void*s){assert(s&&ui_thread);return fence_ok?IQ4_F4_SRC_OK:IQ4_F4_SRC_PENDING;}
int iq4_f4_source_fence_02(void*s){assert(s);return fence_ok?IQ4_F4_SRC_OK:IQ4_F4_SRC_PENDING;}
int iq4_f4_source_post_control_02(void*s){assert(s);++posts;return IQ4_F4_SRC_PENDING;}
int iq4_f4_session_released_on_ui_62(void*s){assert(s);return released;}
int iq4_f4_session_error_idle_157(void*s){assert(s);return released&&v.phase==IQ4_F4_UI_ERROR;}
int iq4_f4_source_diagnostics_04(void*s,Iq4F4DiagUnit04*d){(void)s;memset(d,0,sizeof*d);return 1;}
int iq4_f4_session_diagnostics_04(void*s,Iq4F4DiagUnit04*d){(void)s;memset(d,0,sizeof*d);return 1;}
static int action(void*c,uint32_t a){assert(c&&ui_thread);if(a==IQ4_F4_UI_START){++starts;if(start_unknown){v.phase=IQ4_F4_UI_HOLD;return IQ4_F4_UI_UNKNOWN;}v.phase=IQ4_F4_UI_PREPARING;v.card_request_held=1;released=0;return IQ4_F4_UI_PENDING;}if(a==IQ4_F4_UI_STOP){++stops;if(cancel_sync&&v.phase==IQ4_F4_UI_PREPARING){v.phase=IQ4_F4_UI_IDLE;v.card_request_held=0;released=1;return IQ4_F4_UI_COMPLETE;}if(v.phase==IQ4_F4_UI_RECORDING||v.phase==IQ4_F4_UI_PREPARING)v.phase=IQ4_F4_UI_FINALIZING;return IQ4_F4_UI_PENDING;}if(a==IQ4_F4_UI_CARD_NEXT){v.destination_fs_id=v.destination_fs_id==10?11:10;return IQ4_F4_UI_COMPLETE;}assert(0);return 0;}
static int view(void*c,Iq4F4UiView03*out){assert(c&&ui_thread);*out=v;return 1;}
Iq4F4MenuPorts03 iq4_f4_session_menu_ports_02(void*s){return(Iq4F4MenuPorts03){s,action,view};}
int iq4_activity_try_01(uint32_t actor,const void*c,struct Iq4ActivityLease01*out){assert(actor==4&&c&&!leases);*out=(struct Iq4ActivityLease01){1,(uintptr_t)c};leases=1;return 0;}
int iq4_activity_valid_01(const struct Iq4ActivityLease01*l){assert(l);return leases?0:2;}
int iq4_activity_release_01(const struct Iq4ActivityLease01*l){assert(l&&leases&&released&&fence_ok);leases=0;++release_count;return 0;}
int iq4_activity_hold_01(const struct Iq4ActivityLease01*l){assert(l&&leases);++holds;return 0;}
int iq4_f4_resolution_request_on_ui_66(void*s,unsigned high){assert(s&&ui_thread&&fence_ok&&!leases);++request_calls;assert(resolution_busy);iq4_f4_control_tick_on_ui_62();assert(iq4_f4_mode_toggle_on_ui_62()==0);if(request_result==IQ4_F4_SRC_OK)native_high=high;return request_result;}
void iq4_f4_resolution_forget_on_ui_66(void){native_high=0;}
unsigned iq4_f4_resolution_requested_66(void){return native_high;}
int iq4_f4_source_attach_on_ui_02(void*s){assert(s&&ui_thread);return IQ4_F4_SRC_OK;}
int iq4_f4_source_measure_on_ui_02(void*s,Iq4F4FrameMetadata02*m){assert(s&&ui_thread&&m);memset(m,0,sizeof*m);m->width=measured_high?1024:640;m->height=measured_high?(measured_high==2?764:768):480;return IQ4_F4_SRC_OK;}
int main(void){
 assert(!iq4_f4_mode_enabled_62()&&!iq4_f4_shutter_request_62(1));
 assert(iq4_f4_mode_toggle_on_ui_62()==1&&initialise_count==1&&starts==0&&!leases);
 assert(control_active146==1&&control_transitions146==1);
#ifdef IQ4_DVFS_TEST117
 assert(!performance_leases117&&performance_enters117==performance_leaves117);
#endif
 assert(iq4_f4_mode_enabled_62()&&!iq4_f4_recording_active_on_ui_62());
 Iq4F4UiView03 recovered157;
 v.phase=IQ4_F4_UI_UNAVAILABLE;
 assert(iq4_f4_view_on_ui_62(&recovered157)&&recovered157.phase==IQ4_F4_UI_IDLE);
 assert(v.phase==IQ4_F4_UI_UNAVAILABLE); /* Presentation only. */
 safe=0;publish_admission();
 assert(iq4_f4_view_on_ui_62(&recovered157)&&recovered157.phase==IQ4_F4_UI_UNAVAILABLE);
 safe=1;publish_admission();v.phase=IQ4_F4_UI_IDLE;
 assert(iq4_f4_shutter_request_62(1)==1&&starts==0&&posts==1);
 iq4_f4_control_tick_on_ui_62();assert(starts==1&&leases&&v.phase==IQ4_F4_UI_PREPARING&&!iq4_f4_recording_active_on_ui_62());
#ifdef IQ4_DVFS_TEST117
 assert(performance_leases117==1); // Asynchronous preparation outlives START.
#endif
 v.phase=IQ4_F4_UI_RECORDING;assert(iq4_f4_recording_active_on_ui_62());
 safe=0;ui_thread=0;assert(iq4_f4_shutter_request_62(2)==1&&stops==0);ui_thread=1;
 iq4_f4_control_tick_on_ui_62();assert(stops==1&&v.phase==IQ4_F4_UI_FINALIZING&&iq4_f4_mode_enabled_62()&&!iq4_f4_recording_active_on_ui_62());safe=1;
#ifdef IQ4_DVFS_TEST117
 assert(performance_leases117==1); // STOP is not the source/card release fence.
#endif
 v.phase=IQ4_F4_UI_ERROR;v.error=4;v.card_request_held=0;released=1;
 iq4_f4_control_tick_on_ui_62();assert(!leases&&release_count==1); /* finite clean error releases project activity */
 released=0;assert(iq4_f4_set_card_next_on_ui_62()==IQ4_F4_UI_REJECTED&&!iq4_f4_size_set_on_ui_77(0));
 released=1;assert(iq4_f4_set_card_next_on_ui_62()==IQ4_F4_UI_COMPLETE&&v.destination_fs_id==10);
 assert(iq4_f4_set_card_next_on_ui_62()==IQ4_F4_UI_COMPLETE&&v.destination_fs_id==11);
 assert(iq4_f4_size_set_on_ui_77(iq4_f4_size_choice_on_ui_77()));
#ifdef IQ4_DVFS_TEST117
 assert(!performance_leases117&&performance_enters117==performance_leaves117);
#endif
 safe=0;iq4_f4_control_tick_on_ui_62();int prior_posts=posts;assert(iq4_f4_shutter_request_62(2)==1&&posts==prior_posts);
 safe=1;iq4_f4_control_tick_on_ui_62();assert(iq4_f4_shutter_request_62(1));
 safe=0;iq4_f4_control_tick_on_ui_62();assert(starts==1); /* queued event rechecks tool/LV on UI */
 safe=1;assert(iq4_f4_mode_toggle_on_ui_62()==1&&!iq4_f4_mode_enabled_62());
 assert(iq4_f4_mode_toggle_on_ui_62()==1&&initialise_count==1&&iq4_f4_mode_enabled_62());
 iq4_f4_lv_leaving_on_ui_62();lv=0;assert(!iq4_f4_mode_enabled_62()&&!iq4_f4_shutter_request_62(1));
 assert(!control_active146);
 assert(!iq4_f4_mode_toggle_on_ui_62()&&!holds);
 /* Two queued edges may cross a synchronous cancel into idle. Stopping
  * remains allowed when photo readiness is false; a new start does not. */
 lv=1;v.phase=IQ4_F4_UI_IDLE;assert(iq4_f4_mode_toggle_on_ui_62()==1);
 assert(iq4_f4_shutter_request_62(1)==1);iq4_f4_control_tick_on_ui_62();
 int before_cancel_starts=starts;cancel_sync=1;safe=0;
 assert(iq4_f4_shutter_request_62(1)==1&&iq4_f4_shutter_request_62(1)==1);
 iq4_f4_control_tick_on_ui_62();assert(v.phase==IQ4_F4_UI_IDLE&&starts==before_cancel_starts&&!leases);
 cancel_sync=0;safe=1;assert(iq4_f4_mode_toggle_on_ui_62()==1&&!iq4_f4_mode_enabled_62());
 /* New mode transition must not admit a stale640 frame; waits without
  * starting, then the real768 sample admits the existing shutter path. */
 measured_high=0;unsigned rq=request_calls;
 assert(iq4_f4_mode_toggle_on_ui_62()==1&&native_high&&request_calls==rq+1);
 int was_starts=starts,was_posts=posts;
 assert(iq4_f4_shutter_request_62(1)==1&&posts==was_posts);
 iq4_f4_control_tick_on_ui_62();assert(starts==was_starts&&resolution_stage==2);assert(iq4_f4_set_card_next_on_ui_62()==IQ4_F4_UI_REJECTED);
 Iq4F4UiView03 rv;assert(iq4_f4_view_on_ui_62(&rv)&&rv.phase==IQ4_F4_UI_PREPARING);
 measured_high=1;iq4_f4_control_tick_on_ui_62();assert(resolution_high_ready&&!resolution_stage);assert(iq4_f4_view_on_ui_62(&rv)&&rv.width==1024&&rv.height==768);
 assert(iq4_f4_shutter_request_62(1));iq4_f4_control_tick_on_ui_62();
 v.phase=IQ4_F4_UI_RECORDING;rq=request_calls;
 assert(iq4_f4_mode_toggle_on_ui_62()==1&&!iq4_f4_mode_enabled_62());
 assert(request_calls==rq&&resolution_stage==1); /* No native switch while drain/card live. */
 assert(control_active146); /* Mode off still has an unfinished restore. */
 v.phase=IQ4_F4_UI_IDLE;v.card_request_held=0;released=1;
 iq4_f4_control_tick_on_ui_62();assert(request_calls==rq+1&&!native_high&&!resolution_stage&&!leases);
 assert(!control_active146);
 /*77 two choices: no switch while Preparing/Recording/Finalizing/Hold or card retained. */
 v.phase=IQ4_F4_UI_IDLE;assert(iq4_f4_size_choice_on_ui_77()==1);
 assert(!iq4_f4_size_set_on_ui_77(2));assert(iq4_f4_size_set_on_ui_77(0));measured_high=0;
 assert(iq4_f4_mode_toggle_on_ui_62()==1&&!native_high&&resolution_high_ready);
 assert(iq4_f4_view_on_ui_62(&rv)&&rv.width==640&&rv.height==480);
 assert(iq4_f4_shutter_request_62(1));iq4_f4_control_tick_on_ui_62();assert(!iq4_f4_size_set_on_ui_77(1));
 v.phase=IQ4_F4_UI_RECORDING;assert(!iq4_f4_size_set_on_ui_77(1));
 assert(iq4_f4_shutter_request_62(2));iq4_f4_control_tick_on_ui_62();assert(!iq4_f4_size_set_on_ui_77(1));
 v.phase=IQ4_F4_UI_IDLE;v.card_request_held=0;released=1;iq4_f4_control_tick_on_ui_62();
 measured_high=2;assert(iq4_f4_size_set_on_ui_77(1)&&native_high&&resolution_high_ready);
 assert(iq4_f4_size_choice_on_ui_77()==1);v.card_request_held=1;assert(!iq4_f4_size_set_on_ui_77(0));v.card_request_held=0;
 assert(iq4_f4_mode_toggle_on_ui_62()==1&&!iq4_f4_mode_enabled_62());
 /* Reproduce the exact controller state after session acquire UNKNOWN:
  * the old request returned0 here and the native wrapper shot a still. */
 lv=1;v.phase=IQ4_F4_UI_IDLE;assert(iq4_f4_mode_toggle_on_ui_62()==1);
 start_unknown=1;assert(iq4_f4_shutter_request_62(1)==1);iq4_f4_control_tick_on_ui_62();
 assert(failed&&holds&&iq4_f4_mode_enabled_62());prior_posts=posts;int prior_starts=starts;
 assert(iq4_f4_shutter_request_62(1)==1&&iq4_f4_shutter_request_62(2)==1);
 iq4_f4_control_tick_on_ui_62();assert(posts==prior_posts&&starts==prior_starts&&failed);
 assert(iq4_f4_mode_toggle_on_ui_62()==1&&!iq4_f4_mode_enabled_62());
 assert(!iq4_f4_shutter_request_62(1)&&!iq4_f4_shutter_request_62(2));
#ifdef IQ4_DVFS_TEST117
 assert(performance_leases117==1&&performance_enters117==performance_leaves117+1); // HOLD is retained.
#endif
 puts("mode/deferred start/stop/cleanup plus Hold consumes human shutter without enqueue or factory fallback; modeOff routes factory PASS (synthetic native ports)");
 return 0;
}
