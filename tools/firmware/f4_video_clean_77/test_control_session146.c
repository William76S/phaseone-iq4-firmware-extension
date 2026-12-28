/* Real UI controller + separately linked real recording session. Native
 * frames/card/codec are synthetic, but no caller drives control_tick manually:
 * progress must come from the worker's actual queued control notifications. */
#include <assert.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#define IQ4_F4_CONTROL_HOST77 1
#include "control.c"
#include "../f4_native_source_02/thread_calls.h"

static pthread_t h_ui,h_worker;
static pthread_mutex_t h_mutex=PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t h_cond=PTHREAD_COND_INITIALIZER;
static Iq4F4OwnedControl02 h_control;
static void *h_context,*h_source;
static uint32_t h_pending,h_idle_waits,h_timed_waits,h_wakes,h_posts;
static uint32_t h_slow_card,h_jump,h_block_completion,h_worker_paused,h_stream,h_packets,h_file_error;
static unsigned h_attached,h_accepting,h_lv=1,h_safe=1,h_actual_high=1;
static unsigned h_requested_high,h_requests,h_fence_pending,h_leases,h_cancels;
static unsigned h_prepares,h_finalizes,h_releases,h_cleanups,h_joined;
static struct Iq4Mkv h_mux;
static uint32_t h_get(const uint32_t*p){return __atomic_load_n(p,__ATOMIC_ACQUIRE);}
static void h_set(uint32_t*p,uint32_t v){__atomic_store_n(p,v,__ATOMIC_RELEASE);}
static void h_pause(void){struct timespec t={0,1000000};nanosleep(&t,0);}
static int h_on_ui(void){return pthread_equal(pthread_self(),h_ui);}
static void h_events(void){if(__atomic_exchange_n(&h_pending,0,__ATOMIC_ACQ_REL))h_control(h_context);}
static void h_run_ms(unsigned n){for(unsigned i=0;i<n;++i){h_events();h_pause();}}
static int h_phase(unsigned expected){Iq4F4UiView03 v;return iq4_f4_view_on_ui_62(&v)&&v.phase==expected;}
static void h_await_phase(unsigned expected){for(unsigned i=0;i<1500;++i){h_events();if(h_phase(expected))return;h_pause();}assert(!"phase progress timed out");}
static void h_await_admission(unsigned expected){for(unsigned i=0;i<1500;++i){h_events();if(__atomic_load_n(&admitted,__ATOMIC_ACQUIRE)==expected)return;h_pause();}assert(!"admission progress timed out");}
static void h_await_quiescent(void){
 for(unsigned i=0;i<1500;++i){h_events();if(!resolution_stage&&!iq4_f4_mode_enabled_62()&&h_get(&h_idle_waits)){
   unsigned waits=h_get(&h_idle_waits),timed=h_get(&h_timed_waits),posts=h_get(&h_posts);
   h_run_ms(40);if(waits==h_get(&h_idle_waits)&&timed==h_get(&h_timed_waits)&&posts==h_get(&h_posts))return;
  }h_pause();}assert(!"idle worker did not sleep");
}

void*iq4_f4_current_lv_on_ui_62(void){assert(h_on_ui());return h_lv?(void*)0x2000:0;}
void*iq4_f4_current_manager_on_ui_62(void){assert(h_on_ui());return h_lv?(void*)0x3000:0;}
int iq4_f4_native_current_02(uintptr_t*out){assert(h_on_ui());*out=0x4000;return 1;}
int iq4_native_self_read_01(void*c,uintptr_t a,void*b,size_t n){(void)c;assert(h_on_ui()&&a==0x3008&&n==8);uintptr_t q=0x4000;memcpy(b,&q,8);return 1;}
int iq4_f4_shutter_admissible_on_ui_62(void){assert(h_on_ui());return h_safe;}
void iq4_f4_ui_refresh_on_ui_62(void){assert(h_on_ui());}
int iq4_f4_menu_new_03(size_t n,void**out){assert(h_on_ui());*out=calloc(1,n);return *out!=0;}
size_t iq4_f4_source_storage_bytes_02(void){return 64;}
int iq4_f4_source_init_02(void*p,size_t n,Iq4F4SelfRead02 r,void*c,unsigned char*a,size_t z,uint32_t slots,uint32_t cap){assert(h_on_ui()&&p&&n==64&&r&&!c&&a&&z==2*cap&&slots==2);h_source=p;return IQ4_F4_SRC_OK;}
int iq4_f4_source_is_ui_02(void*p){assert(p==h_source);return h_on_ui();}
int iq4_f4_source_native_owned_on_ui_06(void*p){assert(p==h_source&&h_on_ui());return h_lv;}
int iq4_f4_source_attach_on_ui_02(void*p){assert(p==h_source&&h_on_ui());h_set(&h_attached,1);return IQ4_F4_SRC_OK;}
int iq4_f4_source_stop_on_ui_02(void*p){assert(p==h_source&&h_on_ui());h_set(&h_accepting,0);h_set(&h_attached,0);return h_fence_pending?IQ4_F4_SRC_PENDING:IQ4_F4_SRC_OK;}
int iq4_f4_source_fence_02(void*p){assert(p==h_source);return h_get(&h_attached)||h_get(&h_accepting)||h_get(&h_fence_pending)?IQ4_F4_SRC_PENDING:IQ4_F4_SRC_OK;}
int iq4_f4_source_post_control_02(void*p){
 assert(p==h_source);__atomic_fetch_add(&h_posts,1,__ATOMIC_RELEASE);h_set(&h_pending,1);
 if(!h_on_ui()&&h_get(&h_block_completion)==2){
  h_set(&h_worker_paused,1);while(h_get(&h_block_completion))h_pause();
 }
 return IQ4_F4_SRC_PENDING;
}
int iq4_f4_source_request_stop_02(void*p){assert(p==h_source);h_set(&h_accepting,0);return iq4_f4_source_post_control_02(p);}
int iq4_f4_source_bind_handoff_on_ui_02(void*p,Iq4F4OwnedWake02 w,Iq4F4OwnedControl02 c,void*ctx){assert(p==h_source&&h_on_ui()&&w&&c);h_control=c;h_context=ctx;return IQ4_F4_SRC_OK;}
int iq4_f4_source_bind_page_guard_on_ui_02(void*p,Iq4F4PageGuard02 g,void*c){assert(p==h_source&&h_on_ui()&&g==iq4_f4_lv_guard_on_ui_62&&!c);return IQ4_F4_SRC_OK;}
int iq4_f4_source_measure_on_ui_02(void*p,Iq4F4FrameMetadata02*out){
 assert(p==h_source&&h_on_ui());unsigned w=h_actual_high?1024:640,h=h_actual_high?768:480;
 *out=(Iq4F4FrameMetadata02){.width=w,.height=h,.stride=w*3,.bytes=w*h*3,.channels=3,
  .configuration_width=w,.configuration_height=h,.configuration_bytes=w*h*3,.component_map={0,1,2,255}};
 return IQ4_F4_SRC_OK;
}
int iq4_f4_source_start_on_ui_02(void*p,const Iq4F4FrameMetadata02*m){assert(p==h_source&&h_on_ui()&&m&&h_get(&h_attached));h_set(&h_accepting,1);return IQ4_F4_SRC_OK;}
Iq4F4SourceStatus02 iq4_f4_source_status_on_ui_02(void*p){assert(p==h_source&&h_on_ui());return(Iq4F4SourceStatus02){.attached=h_get(&h_attached),.accepting=h_get(&h_accepting)};}
int iq4_f4_source_worker_claim_02(void*p,Iq4F4OwnedFrame02*f){(void)f;assert(p==h_source&&!h_on_ui());return IQ4_F4_SRC_EMPTY;}
int iq4_f4_source_worker_release_02(void*p,const Iq4F4OwnedFrame02*f){(void)p;(void)f;assert(!"no synthetic frame should need release");return IQ4_F4_SRC_HOLD;}
int iq4_f4_resolution_request_on_ui_66(void*p,unsigned high){assert(p==h_source&&h_on_ui()&&!h_leases&&!h_fence_pending);h_requested_high=high;++h_requests;return IQ4_F4_SRC_OK;}
void iq4_f4_resolution_forget_on_ui_66(void){assert(h_on_ui());}
unsigned iq4_f4_resolution_requested_66(void){return h_requested_high;}
int iq4_activity_try_01(uint32_t actor,const void*p,struct Iq4ActivityLease01*out){assert(h_on_ui()&&actor==4&&p&&!h_leases);*out=(struct Iq4ActivityLease01){1,(uintptr_t)p};h_leases=1;return IQ4_ACTIVITY_OK01;}
int iq4_activity_valid_01(const struct Iq4ActivityLease01*p){assert(h_on_ui()&&p);return h_leases?IQ4_ACTIVITY_OK01:2;}
int iq4_activity_release_01(const struct Iq4ActivityLease01*p){assert(h_on_ui()&&p&&h_leases&&!h_fence_pending);h_leases=0;return IQ4_ACTIVITY_OK01;}
int iq4_activity_hold_01(const struct Iq4ActivityLease01*p){(void)p;assert(!"unexpected ownership failure");return 2;}

static unsigned h_acquisitions157,h_cancel_at_poll157;
static void*h_cancel_key157(void*p){(void)p;assert(iq4_f4_shutter_request_62(2));return NULL;}
static int h_acquire(void*p){assert(p==movie&&h_on_ui());++h_acquisitions157;return h_slow_card?IQ4_F4_MOVIE_PENDING:IQ4_F4_MOVIE_READY;}
static int h_poll(void*p){
 assert(p==movie&&h_on_ui());
 if(h_cancel_at_poll157&&!--h_cancel_at_poll157){
  pthread_t key;assert(pthread_create(&key,0,h_cancel_key157,0)==0);
  assert(pthread_join(key,0)==0);h_slow_card=0;
  return IQ4_F4_MOVIE_FAIL;
 }
 return h_slow_card?IQ4_F4_MOVIE_PENDING:IQ4_F4_MOVIE_READY;
}
static int h_prepare(void*p,uint32_t w,uint32_t h,struct Iq4Mkv**out){assert(p==movie&&!h_on_ui());++h_prepares;h_mux=(struct Iq4Mkv){.state=IQ4_MKV_WRITING,.width=w,.height=h,.max_packet_bytes=4096};*out=&h_mux;return IQ4_F4_MOVIE_READY;}
static int h_finalize(void*p,struct Iq4Mkv*m,int complete,uint32_t*published){
 assert(p==movie&&!h_on_ui()&&m==&h_mux);++h_finalizes;
 *published=complete&&!h_get(&h_file_error);
 if(h_get(&h_block_completion))h_set(&h_block_completion,2);
 return h_get(&h_file_error)?IQ4_F4_MOVIE_FAIL:IQ4_F4_MOVIE_READY;
}
static int h_release(void*p){assert(p==movie&&h_on_ui());++h_releases;return IQ4_F4_MOVIE_READY;}
static int h_cancel(void*p){assert(p==movie&&h_on_ui());++h_cancels;return IQ4_F4_MOVIE_READY;}
static int h_set_destination(void*p,uint32_t d){assert(p==movie&&h_on_ui()&&(d==10||d==11));destination=d;return IQ4_F4_MOVIE_READY;}
static uint32_t h_destination(void*p){assert(p==movie&&h_on_ui());return destination;}
int iq4_f4_movie_binding_init_on_ui_02(Iq4F4MovieBinding02*b,void*s,Iq4F4SelfRead02 r,void*c,uint32_t d,unsigned char*h,size_t hn,unsigned char*pk,uint32_t pn,uint64_t max,uint32_t frames){assert(h_on_ui()&&b&&s==h_source&&r&&!c&&d==11&&h&&hn==65536&&pk&&pn==16777216&&max==4294967295ULL&&frames);return 1;}
Iq4F4MoviePorts02 iq4_f4_movie_binding_ports_02(Iq4F4MovieBinding02*b){return(Iq4F4MoviePorts02){b,h_acquire,h_poll,h_prepare,h_finalize,h_release,h_cancel,h_set_destination,h_destination};}
int iq4_f4_worker_init_02(Iq4F4Worker02*w,void*p,struct Iq4Mkv*m,unsigned char*b,uint32_t n,int q,Iq4F4SelfRead02 r,void*c){assert(!h_on_ui()&&p==h_source&&m==&h_mux&&b==packet&&n==16777216&&q==100&&r&&!c);memset(w,0,sizeof*w);w->ready=1;return IQ4_F4_WORKER_PACKET;}
int iq4_f4_worker_pump_one_02(Iq4F4Worker02*w){
 assert(!h_on_ui()&&w->ready);
 if(h_get(&h_stream)&&h_get(&h_accepting)){
  if(h_get(&h_stream)==2&&w->encoded==2)return IQ4_F4_WORKER_LIMIT157;
  struct timespec delay={0,10000000};nanosleep(&delay,0);++w->encoded;
  __atomic_fetch_add(&h_packets,1,__ATOMIC_RELEASE);return IQ4_F4_WORKER_PACKET;
 }
 return IQ4_F4_WORKER_EMPTY;
}
int iq4_f4_worker_cleanup_67(Iq4F4Worker02*w){assert(!h_on_ui()&&w&&!h_get(&h_attached)&&!h_get(&h_accepting));++h_cleanups;return IQ4_F4_WORKER_PACKET;}
uint64_t iq4_f4_native_clock_02(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return(uint64_t)t.tv_sec*1000000000+t.tv_nsec+(h_on_ui()&&h_jump?UINT64_C(7000000000):0);}
int iq4_f4_thread_pins_02(Iq4F4SelfRead02 read,void*ctx){assert(h_on_ui()&&read&&!ctx);return 1;}
int iq4_f4_thread_create_02(uint64_t*out,void*(*entry)(void*),void*p,int*rc){assert(h_on_ui());*rc=pthread_create(&h_worker,0,entry,p);*out=(uintptr_t)h_worker;return 1;}
int iq4_f4_thread_join_02(uint64_t id,void**v,int*rc){assert(!h_on_ui()&&id==(uintptr_t)h_worker);*rc=pthread_join(h_worker,v);++h_joined;return 1;}
void iq4_f4_thread_wake_02(uint32_t*p){pthread_mutex_lock(&h_mutex);__atomic_fetch_add(p,1,__ATOMIC_RELEASE);__atomic_fetch_add(&h_wakes,1,__ATOMIC_RELEASE);pthread_cond_broadcast(&h_cond);pthread_mutex_unlock(&h_mutex);}
int iq4_f4_thread_wait_idle_146(uint32_t*p,uint32_t mark){pthread_mutex_lock(&h_mutex);__atomic_fetch_add(&h_idle_waits,1,__ATOMIC_RELEASE);while(h_get(p)==mark)pthread_cond_wait(&h_cond,&h_mutex);pthread_mutex_unlock(&h_mutex);return 1;}
void iq4_f4_thread_wait_02(uint32_t*p,uint32_t mark){
 pthread_mutex_lock(&h_mutex);__atomic_fetch_add(&h_timed_waits,1,__ATOMIC_RELEASE);
 if(h_get(p)==mark){struct timespec until;clock_gettime(CLOCK_REALTIME,&until);until.tv_nsec+=100000000;
  if(until.tv_nsec>=1000000000){++until.tv_sec;until.tv_nsec-=1000000000;}pthread_cond_timedwait(&h_cond,&h_mutex,&until);}
 pthread_mutex_unlock(&h_mutex);
}
static void*h_reap(void*p){for(unsigned i=0;i<1500;++i){int r=iq4_f4_session_join_returned_not_ui_02(p);if(r==IQ4_F4_UI_COMPLETE)return 0;assert(r==IQ4_F4_UI_REJECTED);h_pause();}assert(!"shutdown did not wake worker");return 0;}

int main(void){
 h_ui=pthread_self();assert(iq4_f4_mode_toggle_on_ui_62());assert(admitted);
 assert(iq4_f4_mode_toggle_on_ui_62());h_await_quiescent();
 /* Re-enable after actual indefinite sleep. New frames arrive later, without
  * an explicit controller tick or a recording-start command to wake it. */
 h_actual_high=0;unsigned before_posts=h_get(&h_posts);
 assert(iq4_f4_mode_toggle_on_ui_62());assert(resolution_stage==2&&!admitted);
 h_run_ms(250);assert(h_get(&h_posts)>before_posts&&h_phase(IQ4_F4_UI_PREPARING));
 assert(iq4_f4_shutter_request_62(1)&&!h_prepares);
 h_actual_high=1;h_await_admission(1);assert(!resolution_stage);
 assert(iq4_f4_shutter_request_62(1));h_await_phase(IQ4_F4_UI_RECORDING);
 assert(h_leases&&h_get(&h_accepting));
 assert(iq4_f4_shutter_request_62(2));h_await_phase(IQ4_F4_UI_IDLE);
 assert(!h_leases&&h_prepares==1&&h_finalizes==1&&h_releases==1&&h_cleanups==1);
 /* A stale 480p frame can arrive after high resolution was confirmed. */
 h_actual_high=0;assert(iq4_f4_shutter_request_62(1));h_await_phase(IQ4_F4_UI_ERROR);
 assert(h_acquisitions157==1&&!h_leases&&h_prepares==1&&!h_get(&h_accepting));
 h_actual_high=1;h_await_admission(1);
 /* The XT cancel arrives from a separate thread during a failing poll.
  * It must not become a new start after the finite error. */
 h_slow_card=1;h_cancel_at_poll157=2;
 assert(iq4_f4_shutter_request_62(1));h_run_ms(300);
 assert(!h_cancel_at_poll157&&h_phase(IQ4_F4_UI_ERROR)&&h_acquisitions157==2&&!h_leases&&h_prepares==1);
 h_await_admission(1);
 /* Recoverable card failure permits changing the destination, after release. */
 h_slow_card=1;assert(iq4_f4_shutter_request_62(1));h_await_phase(IQ4_F4_UI_PREPARING);
 h_jump=1;h_await_phase(IQ4_F4_UI_ERROR);h_jump=h_slow_card=0;
 assert(!h_leases&&h_cancels==1&&iq4_f4_set_card_next_on_ui_62()==IQ4_F4_UI_COMPLETE&&destination==10);
 assert(iq4_f4_set_card_next_on_ui_62()==IQ4_F4_UI_COMPLETE&&destination==11);
 for(unsigned error=0;error<=1;++error){
  h_set(&h_file_error,error);h_set(&h_stream,1);h_set(&h_block_completion,1);h_set(&h_worker_paused,0);
  assert(iq4_f4_shutter_request_62(1));h_await_phase(IQ4_F4_UI_RECORDING);
  unsigned posts=h_get(&h_posts),packets=h_get(&h_packets);h_run_ms(470);
  assert(h_get(&h_packets)>packets&&h_get(&h_posts)>posts);
  assert(iq4_f4_shutter_request_62(2));
  for(unsigned i=0;i<1500&&(!h_get(&h_worker_paused)||h_leases);++i){h_events();h_pause();}
  assert(h_get(&h_worker_paused)&&!h_leases&&h_releases==2+error);
  assert(h_phase(IQ4_F4_UI_FINALIZING)&&!h_get(&admitted));
  if(error)assert(iq4_f4_mode_toggle_on_ui_62());
  h_set(&h_block_completion,0);h_set(&h_stream,0);
  h_await_phase(error?IQ4_F4_UI_ERROR:IQ4_F4_UI_IDLE);
  if(error){h_await_quiescent();assert(iq4_f4_mode_toggle_on_ui_62());}
  h_await_admission(1);
 }
 h_set(&h_file_error,0);
 h_set(&h_stream,2);assert(iq4_f4_shutter_request_62(1));
 h_await_phase(IQ4_F4_UI_RECORDING);h_await_phase(IQ4_F4_UI_IDLE);h_set(&h_stream,0);
 Iq4F4UiView03 limited;
 assert(iq4_f4_view_on_ui_62(&limited)&&limited.encoded==2&&limited.published_and_owners_released);
 assert(!h_leases&&h_releases==4&&h_finalizes==4&&h_cleanups==4);
 /* Busy -> ready must recover solely through periodic controller events. */
 h_safe=0;h_await_admission(0);h_safe=1;h_await_admission(1);
 /* Steady-state heartbeats must not feed back into extra worker wake calls. */
 unsigned wakes=h_get(&h_wakes);h_run_ms(450);assert(h_get(&h_wakes)==wakes);
 assert(iq4_f4_size_set_on_ui_77(0)&&resolution_stage==2&&!admitted);
 h_actual_high=0;h_await_admission(1);assert(!resolution_stage&&!h_requested_high);
 /* Mode off can still need an asynchronous restore after its source fence. */
 h_set(&h_fence_pending,1);unsigned requests=h_requests;
 assert(iq4_f4_mode_toggle_on_ui_62());assert(resolution_stage==1&&!iq4_f4_mode_enabled_62());
 h_run_ms(250);assert(h_requests==requests&&resolution_stage==1);
 h_set(&h_fence_pending,0);h_await_quiescent();assert(h_requests==requests+1);
 /* LV departure also clears the timer demand, then shutdown wakes it. */
 assert(iq4_f4_mode_toggle_on_ui_62());h_await_admission(1);
 iq4_f4_lv_leaving_on_ui_62();h_await_quiescent();
 assert(iq4_f4_session_request_shutdown_on_ui_02(session)==IQ4_F4_UI_PENDING);
 pthread_t reaper;assert(!pthread_create(&reaper,0,h_reap,session));assert(!pthread_join(reaper,0));assert(h_joined==1);
 free(source);free(session);free(arena);free(packet);free(hash);free(movie);
 puts("real controller/session: sleeping enable, delayed size frame, readiness recovery, empty recording cleanup, pending off restore, quiescent sleep and shutdown PASS");return 0;
}
