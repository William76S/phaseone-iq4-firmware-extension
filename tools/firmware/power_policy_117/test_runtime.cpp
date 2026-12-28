#define IQ4_DVFS_HOST117
#include "runtime.cpp"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <atomic>
#include <thread>
#include <stdexcept>
static bool native_idle=true,known=true,extension_busy=false,check_ok=true,restore_ok=true,prepare_ok=true,launch_ok=true,level_ok=true;
static unsigned prepares,low_writes,restores,joins,launches,checks;
static uint64_t clock_ns=UINT64_C(1000000000);
static std::atomic<bool> pause_low(false),low_entered(false),release_low(false);
static std::atomic<bool> pause_prepare(false),prepare_entered(false),release_prepare(false);
static std::atomic<unsigned> io_wakes(0),stop_wakes(0),restore_calls(0);
static bool sample_shutdown,save_shutdown;
static uint32_t saved_preference;
static int load_result=IQ4_DVFS_SETTINGS_ABSENT117,save_result=IQ4_DVFS_SETTINGS_OK117;
static unsigned preference_reads,preference_writes;
extern "C" int iq4_dvfs_settings_load_117(uint32_t *v){++preference_reads;*v=saved_preference;return load_result;}
extern "C" int iq4_dvfs_settings_save_117(uint32_t v){++preference_writes;if(!save_result){saved_preference=v;load_result=IQ4_DVFS_SETTINGS_OK117;}if(save_shutdown)iq4_dvfs_shutdown_117();return save_result;}
static void *(*entry)(void*);
extern "C" uint64_t iq4_standby_trace_clock_99(){return clock_ns;}
extern "C" int dvfs117_host_pins(){return 1;}
extern "C" int dvfs117_host_launch(uint64_t *t,void *(*f)(void*),void*){++launches;*t=1;entry=f;return launch_ok;}
extern "C" int dvfs117_host_join(uint64_t){++joins;assert(done&&!live);return 1;}
extern "C" void dvfs117_host_wait(uint32_t*,uint32_t,int timed){if(timed)iq4_dvfs_disable_117();else std::this_thread::yield();}
extern "C" void dvfs117_host_wake(uint32_t *p){if(p==&io)++io_wakes;else if(p==&stop)++stop_wakes;else assert(false);}
extern "C" int iq4_dvfs_native_idle_117(){return native_idle;}
extern "C" unsigned iq4_dvfs_native_bound_117(){return native_idle?7:3;}
static unsigned stop_at_check157;
static std::atomic<bool> checking157,continue_check157;
extern "C" int iq4_power_activity_observe_116(Iq4PowerActivity116 *a){
 if(stop_at_check157&&!--stop_at_check157){
  checking157=true;
  while(!continue_check157)std::this_thread::yield();
 }
 *a={};a->valid=known?63:31;a->busy=extension_busy?1:0;return 1;
}
extern "C" void iq4_power_telemetry_reset_116(Iq4PowerTelemetryState116 *s){*s={};}
extern "C" void iq4_power_cpu_sample_116(Iq4PowerTelemetryState116*,Iq4PowerTelemetry116 *s){*s={};s->cpu_busy_permille=10;if(sample_shutdown)iq4_dvfs_shutdown_117();}
extern "C" void iq4_power_backend_init_117(Iq4PowerBackend117 *b){assert(!b->restore_needed);*b={};b->active_level=UINT32_MAX;}
extern "C" int iq4_power_backend_prepare_117(Iq4PowerBackend117 *b){
 if(pause_prepare){prepare_entered=true;while(!release_prepare)std::this_thread::yield();}
 ++prepares;b->original.visible_khz=1066000;b->original.frequency_count=4;
 b->original.frequencies_khz[0]=300000;b->original.frequencies_khz[1]=400000;b->original.frequencies_khz[2]=600000;b->original.frequencies_khz[3]=1200000;
 b->last_visible_khz=b->last_policy_khz=b->last_hardware_khz=1066000;
 b->observed=b->original;b->observed_valid=1;
 if(!prepare_ok){b->original={};b->error=IQ4_POWER_BACKEND_UNSUPPORTED117;b->disabled=1;return 0;}
 b->snapshot_valid=1;b->low_request_khz=600000;b->status=IQ4_POWER_BACKEND_READY117;
 b->level_count=3;b->level_request_khz[0]=600000;b->level_request_khz[1]=400000;b->level_request_khz[2]=300000;return 1;
}
extern "C" int iq4_power_backend_check_117(Iq4PowerBackend117 *b){++checks;if(!check_ok){b->disabled=1;b->status=IQ4_POWER_BACKEND_EXTERNAL117;b->error=IQ4_POWER_BACKEND_CHANGED117;}return check_ok;}
extern "C" int iq4_power_backend_set_level_117(Iq4PowerBackend117 *b,unsigned level){
 assert(get(&io)&&!get(&refs));++low_writes;
 if(pause_low){low_entered=true;while(!release_low)std::this_thread::yield();}
 assert(level<b->level_count);b->restore_needed=1;
 if(!level_ok){b->disabled=1;b->error=IQ4_POWER_BACKEND_WRITE117;b->status=IQ4_POWER_BACKEND_DISABLED117;return 0;}
 b->active_level=level;b->status=IQ4_POWER_BACKEND_LOW117;
 b->last_visible_khz=b->last_policy_khz=b->last_hardware_khz=b->level_request_khz[level];return 1;
}
extern "C" int iq4_power_backend_set_low_117(Iq4PowerBackend117 *b){return iq4_power_backend_set_level_117(b,0);}
extern "C" int iq4_power_backend_restore_117(Iq4PowerBackend117 *b){
 ++restore_calls;assert(get(&io));if(b->restore_attempted||b->status==IQ4_POWER_BACKEND_EXTERNAL117)return 0;
 ++restores;b->restore_attempted=1;
 if(!restore_ok){b->disabled=1;b->error=IQ4_POWER_BACKEND_RESTORE117;b->status=IQ4_POWER_BACKEND_RESTORE_FAILED117;return 0;}
 b->restore_attempted=0;b->restore_needed=0;b->status=IQ4_POWER_BACKEND_READY117;b->active_level=UINT32_MAX;
 b->last_visible_khz=b->last_policy_khz=b->last_hardware_khz=1066000;return 1;
}
static Iq4PowerTelemetry116 sample(){Iq4PowerTelemetry116 s{};s.cpu_busy_permille=10;return s;}
static void reset(){
 assert(!io&&!io_waiters&&!refs);control=requested=closed=gate_needed=sequence=live=done=created=stop=reason=down_count=boost_count=0;
 thread=quiet_since=last_tick_ns=seen_sequence=cpu=settle_sample=0;backend={};baseline={};
 preference_control=preference_loaded=desired=saved_preference=preference_reads=preference_writes=0;
 load_result=IQ4_DVFS_SETTINGS_ABSENT117;save_result=IQ4_DVFS_SETTINGS_OK117;
 native_idle=known=check_ok=restore_ok=prepare_ok=launch_ok=level_ok=true;extension_busy=false;
 prepares=low_writes=restores=joins=launches=checks=0;pause_low=low_entered=release_low=false;clock_ns=UINT64_C(1000000000);
 pause_prepare=prepare_entered=release_prepare=false;io_wakes=stop_wakes=restore_calls=0;sample_shutdown=save_shutdown=false;
}
static void advance_to(unsigned seconds,const Iq4PowerTelemetry116 &s=sample()){
 const uint64_t end=(uint64_t)seconds*UINT64_C(1000000000);
 for(uint64_t at=last_tick_ns+UINT64_C(1000000000);at<=end;at+=UINT64_C(1000000000))tick(at,s);
}
static void idle(){advance_to(11);}
int main(){
 for(bool shutdown:{false,true})for(unsigned level:{1u,2u}){
  reset();assert(iq4_dvfs_enable_117());const unsigned t=11+level*21;
  advance_to(t);assert(backend.active_level==level);
  const auto previous=low_writes;auto s=sample();s.cpu_busy_permille=300;
  stop_at_check157=1;checking157=continue_check157=false;
  std::thread sampler([&]{tick((t+1)*UINT64_C(1000000000),s);});
  while(!checking157)std::this_thread::yield();
  std::thread closer([&]{if(shutdown)iq4_dvfs_shutdown_117();else iq4_dvfs_disable_117();});
  while(!get(&stop)||!get(&io_waiters))std::this_thread::yield();
  continue_check157=true;sampler.join();closer.join();
  assert(!requested&&!backend.restore_needed&&low_writes==previous&&restores==1);
  entry(nullptr);
 }
 for(unsigned stage:{1u,2u})for(bool shutdown:{false,true}){
  reset();assert(iq4_dvfs_enable_117());advance_to(10);assert(!low_writes);
  stop_at_check157=stage;checking157=continue_check157=false;
  std::thread sampler([]{tick(UINT64_C(11000000000),sample());});
  while(!checking157)std::this_thread::yield();
  std::thread closer([&]{if(shutdown)iq4_dvfs_shutdown_117();else iq4_dvfs_disable_117();});
  while(!get(&stop)||!get(&io_waiters))std::this_thread::yield();
  continue_check157=true;sampler.join();closer.join();
  assert(!requested&&!backend.restore_needed&&!low_writes&&!restores);entry(nullptr);
 }
 reset();assert(!iq4_dvfs_enabled_117());{Iq4DvfsWork117 w;assert(refs==1);}assert(!refs&&!prepares);
 assert(iq4_dvfs_enable_117()&&prepares==1&&launches==1&&!low_writes);idle();assert(low_writes==1&&backend.restore_needed&&reason==LOW);
 {Iq4DvfsWork117 w;assert(refs==1&&restores==1&&!backend.restore_needed);tick(UINT64_C(30000000000),sample());assert(low_writes==1);}
 assert(!refs);advance_to(42);assert(low_writes==2);
 iq4_dvfs_disable_117();assert(!requested&&restores==2&&!backend.restore_needed);entry(nullptr);assert(done&&!live);
 assert(iq4_dvfs_enable_117()&&joins==1);iq4_dvfs_shutdown_117();entry(nullptr);assert(!iq4_dvfs_enable_117()&&closed);
 // Enabling while a job already owns a lease cannot hide the job.
 reset();iq4_dvfs_enter_117();assert(iq4_dvfs_enable_117());idle();assert(!low_writes);iq4_dvfs_leave_117();
 advance_to(24);assert(low_writes==1);
 // Native RAW/Black Ref/LV resources, unknown extension state, CPU work and
 // missing samples each veto low admission and restore a previous low state.
 for(unsigned level=0;level<3;++level)for(unsigned which=0;which<7;++which){
  reset();assert(iq4_dvfs_enable_117());advance_to(11+21*level);assert(backend.active_level==level);
  const unsigned writes=low_writes;
  auto s=sample();switch(which){case 0:native_idle=false;break;case 1:known=false;break;case 2:extension_busy=true;break;case 3:s.cpu_busy_permille=501;break;case 4:s.cpu_interval.status=1;break;case 5:s.cpu_iowait_permille=11;break;case 6:s.cpu_busy_permille=1001;break;}
  advance_to(12+21*level,s);assert(!backend.restore_needed&&restores==1&&low_writes==writes);
  advance_to(30+21*level,s);assert(low_writes==writes);
 }
 // Three real allowed levels, separate settling sample, 20 s quiet between
 // reductions, intermediate CPU hold and asymmetric upward thresholds.
 reset();assert(iq4_dvfs_enable_117());advance_to(10);assert(!low_writes);
 advance_to(11);assert(backend.active_level==0&&down_count==1&&reason==LOW);
 advance_to(31);assert(backend.active_level==0&&down_count==1);
 advance_to(32);assert(backend.active_level==1&&down_count==2);
 advance_to(52);assert(backend.active_level==1&&down_count==2);
 advance_to(53);assert(backend.active_level==2&&down_count==3);
 auto busy=sample();busy.cpu_busy_permille=51;advance_to(54,busy);assert(backend.active_level==2&&!quiet_since);
 busy.cpu_busy_permille=250;advance_to(55,busy);assert(backend.active_level==2&&!boost_count);
 busy.cpu_busy_permille=251;advance_to(56,busy);assert(backend.active_level==1&&boost_count==1&&!quiet_since);
 advance_to(76);assert(backend.active_level==1&&down_count==3);
 advance_to(77);assert(backend.active_level==2&&down_count==4);
 busy.cpu_busy_permille=501;advance_to(78,busy);assert(backend.active_level==UINT32_MAX&&boost_count==2&&restores==1);
 advance_to(87);assert(backend.active_level==UINT32_MAX);advance_to(89);assert(backend.active_level==0);
 // >25% steps back up one level per normal worker sample, including the first
 // interval across a previous transition; >50% restores all the way at once.
 reset();assert(iq4_dvfs_enable_117());advance_to(53);busy.cpu_busy_permille=500;
 advance_to(54,busy);assert(backend.active_level==1&&boost_count==1);
 advance_to(55,busy);assert(backend.active_level==0&&boost_count==2);
 advance_to(56,busy);assert(backend.active_level==UINT32_MAX&&boost_count==3);
 // A long-window low CPU average cannot prove continuous idleness. Large
 // sampling gaps restart dwell rather than skipping or catching up levels.
 reset();assert(iq4_dvfs_enable_117());advance_to(10);tick(UINT64_C(100000000000),sample());assert(!low_writes);
 advance_to(109);assert(!low_writes);advance_to(110);assert(backend.active_level==0&&low_writes==1);
 tick(UINT64_C(200000000000),sample());assert(backend.active_level==0&&low_writes==1);
 advance_to(219);assert(backend.active_level==0);advance_to(220);assert(backend.active_level==1&&low_writes==2);
 // Unknown original policy tables with just one eligible low level stop there.
 reset();assert(iq4_dvfs_enable_117());backend.level_count=1;advance_to(80);assert(low_writes==1&&backend.active_level==0);
 // RAII releases on the original callback's exception, without hiding it.
 reset();assert(iq4_dvfs_enable_117());idle();bool caught=false;
 try{Iq4DvfsWork117 w;assert(!backend.restore_needed);throw std::runtime_error("native");}catch(...){caught=true;}
 assert(caught&&!refs&&restores==1);
 // Deterministic real-thread lower/request race. The producer enters during
 // low sysfs I/O but its original callback cannot run until restore completes.
 for(unsigned level=0;level<3;++level){
  reset();assert(iq4_dvfs_enable_117());advance_to(10+21*level);pause_low=true;
  std::thread lower_thread([=]{tick((uint64_t)(11+21*level)*UINT64_C(1000000000),sample());});
  while(!low_entered)std::this_thread::yield();std::atomic<bool> callback(false);
  std::thread producer([&]{Iq4DvfsWork117 w;assert(!backend.restore_needed&&backend.last_hardware_khz==1066000);callback=true;});
  while(!get(&refs))std::this_thread::yield();assert(!callback);release_low=true;
  lower_thread.join();producer.join();assert(callback&&restores==1&&!refs);
 }
 // Off during enable's same-request admission must remain Off when enable
 // releases the gate. In particular, it must never clear gate_needed while
 // leaving requested set and a background worker admitted.
 reset();pause_prepare=true;std::thread enabling([]{assert(iq4_dvfs_enable_117());});
 while(!prepare_entered)std::this_thread::yield();
 std::thread disabling([]{iq4_dvfs_disable_117();});
 while(!get(&stop)||!get(&io_waiters))std::this_thread::yield();release_prepare=true;
 enabling.join();disabling.join();assert(!requested&&stop&&!gate_needed&&!backend.restore_needed);
 idle();assert(!low_writes);entry(nullptr);assert(done&&!live);
 // Shutdown during admission cannot launch a worker; shutdown during a
 // telemetry read must prevent the following tick from lowering.
 reset();pause_prepare=true;std::thread shutdown_enabling([]{assert(!iq4_dvfs_enable_117());});
 while(!prepare_entered)std::this_thread::yield();
 std::thread shutting_down([]{iq4_dvfs_shutdown_117();});
 while(!get(&closed)||!get(&io_waiters))std::this_thread::yield();release_prepare=true;
 shutdown_enabling.join();shutting_down.join();assert(closed&&!requested&&!live&&!launches&&!low_writes);
 reset();assert(iq4_dvfs_enable_117());sample_shutdown=true;entry(nullptr);assert(closed&&done&&!live&&!requested&&!low_writes);
 // A bad clock invalidates an active low state instead of presenting a new
 // dwell while leaving the original low request in place.
 reset();assert(iq4_dvfs_enable_117());idle();tick(1,sample());
 assert(!backend.restore_needed&&restores==1&&reason==UNKNOWN);
 // Failed intermediate transactions stop the policy and keep the original
 // restoration obligation. A failed restore is latched even from deep idle.
 reset();assert(iq4_dvfs_enable_117());advance_to(31);level_ok=false;advance_to(32);
 assert(!requested&&reason==FAULT&&restores==1&&!backend.restore_needed&&down_count==1);
 reset();assert(iq4_dvfs_enable_117());advance_to(53);restore_ok=false;iq4_dvfs_disable_117();
 assert(!requested&&backend.restore_needed&&restores==1&&reason==FAULT);iq4_dvfs_boost_117();assert(restores==1);
 // External changes are yielded to; restore failure latches, with no repeated
 // attempts on subsequent captures/stop and no lost original RAM snapshot.
 reset();assert(iq4_dvfs_enable_117());idle();check_ok=false;tick(UINT64_C(13000000000),sample());assert(!requested&&reason==FAULT&&restores==0);
 reset();assert(iq4_dvfs_enable_117());idle();restore_ok=false;iq4_dvfs_boost_117();assert(!requested&&reason==FAULT&&restores==1&&restore_calls==1&&backend.restore_needed);
 iq4_dvfs_boost_117();iq4_dvfs_disable_117();assert(restores==1);entry(nullptr);assert(!iq4_dvfs_enable_117());
 reset();prepare_ok=false;assert(!iq4_dvfs_enable_117()&&!launches&&!low_writes&&reason==FAULT);
 reset();launch_ok=false;assert(!iq4_dvfs_enable_117()&&!requested&&!live&&!low_writes);
 // Worker stops on explicit disable (host timed wait), not a spin timer.
 reset();assert(iq4_dvfs_enable_117());entry(nullptr);assert(done&&!live&&!requested);
 // Uncontended polling/values do not make pointless futex wake syscalls.
 reset();assert(iq4_dvfs_enable_117());idle();assert(!io_wakes&&!stop_wakes);
 // Long exposure is waiting, not idleness: from EACH low tier, the full
 // capture-plan lease must restore first and then veto all lowering for ten
 // minutes even with reported CPU=0%, I/O=0 and native/extension-idle stubs.
 // Nested frame work and appended Black Ref must not shorten the outer plan.
 for(unsigned tier=0;tier<3;++tier){
  reset();assert(iq4_dvfs_enable_117());advance_to(11+21*tier);
  const unsigned writes_before=low_writes;auto zero_cpu=sample();zero_cpu.cpu_busy_permille=0;
  unsigned at=11+21*tier;
  {
   Iq4DvfsWork117 capture_plan;assert(refs==1&&!backend.restore_needed&&backend.last_hardware_khz==1066000);
   at+=600;advance_to(at,zero_cpu);
   assert(refs==1&&low_writes==writes_before&&backend.active_level==UINT32_MAX);
   for(unsigned frame=0;frame<8;++frame){
    {Iq4DvfsWork117 averaging_frame;assert(refs==2);at+=30;advance_to(at,zero_cpu);}
    assert(refs==1&&low_writes==writes_before&&!backend.restore_needed);
   }
   {Iq4DvfsWork117 appended_black_reference;assert(refs==2);at+=600;advance_to(at,zero_cpu);}
   assert(refs==1&&low_writes==writes_before&&backend.active_level==UINT32_MAX);
   // An inner native exception releases only its own scope, not the plan.
   try{Iq4DvfsWork117 frame;throw std::runtime_error("frame");}catch(const std::runtime_error&){}
   at+=60;advance_to(at,zero_cpu);assert(refs==1&&low_writes==writes_before);
  }
  assert(!refs&&!backend.restore_needed);
  // Pending native resource ownership after the CPU scope is still a veto.
  native_idle=false;at+=120;advance_to(at,zero_cpu);assert(low_writes==writes_before);
  native_idle=true;advance_to(at+10,zero_cpu);assert(low_writes==writes_before);
  advance_to(at+11,zero_cpu);assert(low_writes==writes_before+1&&backend.active_level==0);
 }
 // A restore I/O failure cannot prove physical high-frequency. It must stop
 // the policy, retain its outstanding restore obligation and make NO further
 // downshift for the entire waiting capture/Black Ref; native work is not
 // canceled or forged to hide this fault.
 reset();assert(iq4_dvfs_enable_117());advance_to(53);const unsigned failed_writes=low_writes;
 restore_ok=false;
 {Iq4DvfsWork117 capture_plan;assert(!requested&&reason==FAULT&&gate_needed&&backend.restore_needed&&restores==1);
  auto zero_cpu=sample();zero_cpu.cpu_busy_permille=0;advance_to(653,zero_cpu);
  {Iq4DvfsWork117 black_reference;advance_to(1253,zero_cpu);assert(refs==2);}
  assert(refs==1&&low_writes==failed_writes&&restores==1&&!requested);
 }
 assert(!refs&&gate_needed&&backend.restore_needed&&low_writes==failed_writes);
 // Sustained native/extension work at the original work tier performs no
 // redundant full sysfs scan. First idle evaluation still detects and yields
 // an external policy change before any lowering is allowed.
 reset();assert(iq4_dvfs_enable_117());native_idle=false;advance_to(40);assert(!checks&&!low_writes);
 native_idle=true;check_ok=false;advance_to(41);assert(checks==1&&!requested&&!low_writes);
 // Fresh boot has no write and no startup worker when absent/corrupt/Off.
 for(int status:{IQ4_DVFS_SETTINGS_ABSENT117,IQ4_DVFS_SETTINGS_INVALID117,IQ4_DVFS_SETTINGS_IO117}){
  reset();saved_preference=1;load_result=status;iq4_dvfs_startup_117();iq4_dvfs_startup_117();
  assert(!desired&&!requested&&!preference_writes&&!prepares&&preference_reads==1);
  assert(iq4_dvfs_preference_known_157()==(status==IQ4_DVFS_SETTINGS_ABSENT117));
  assert(iq4_dvfs_set_desired_117(0)&&iq4_dvfs_preference_known_157()&&!iq4_dvfs_desired_117());
 }
 reset();load_result=IQ4_DVFS_SETTINGS_OK117;iq4_dvfs_startup_117();
 assert(!desired&&!requested&&!preference_writes&&preference_reads==1);
 // On is a persisted desire; boot loads it once and samples THIS boot, never
 // persisting/adopting the previous session's lowered-frequency snapshot.
 reset();saved_preference=1;load_result=IQ4_DVFS_SETTINGS_OK117;iq4_dvfs_startup_117();
 assert(desired&&requested&&preference_reads==1&&!preference_writes&&prepares==1&&!low_writes);
 iq4_dvfs_startup_117();assert(prepares==1&&preference_reads==1);advance_to(53);
 iq4_dvfs_shutdown_117();entry(nullptr);assert(desired&&saved_preference&&!requested&&!backend.restore_needed&&!preference_writes);
 iq4_dvfs_startup_117();assert(prepares==1&&!iq4_dvfs_set_desired_117(0)&&!preference_writes);
 // Unsupported per-boot policy is never written or enabled. Saved user intent
 // is retained so a transient backend fault does not silently erase settings.
 reset();saved_preference=1;load_result=IQ4_DVFS_SETTINGS_OK117;prepare_ok=false;iq4_dvfs_startup_117();
 assert(desired&&!requested&&!low_writes&&!preference_writes&&prepares==1);iq4_dvfs_startup_117();assert(prepares==1);
 // First-use menu On performs admission before atomic publication; failed
 // admission or failed save never leaves an unacknowledged running policy.
 reset();assert(iq4_dvfs_set_desired_117(1)&&desired&&requested&&saved_preference&&preference_writes==1);
 idle();assert(iq4_dvfs_set_desired_117(0)&&!desired&&!requested&&!saved_preference&&!backend.restore_needed);
 entry(nullptr);assert(iq4_dvfs_set_desired_117(1)&&prepares==2&&saved_preference);iq4_dvfs_startup_117();assert(prepares==2);
 reset();prepare_ok=false;assert(!iq4_dvfs_set_desired_117(1)&&!desired&&!requested&&!preference_writes);
 reset();save_result=IQ4_DVFS_SETTINGS_IO117;assert(!iq4_dvfs_set_desired_117(1)&&!desired&&!requested&&preference_writes==1);entry(nullptr);
 reset();assert(iq4_dvfs_set_desired_117(1));idle();save_result=IQ4_DVFS_SETTINGS_IO117;
 assert(!iq4_dvfs_set_desired_117(1)&&requested&&desired&&saved_preference&&backend.restore_needed);
 assert(preference_writes==2&&prepares==1);
 assert(!iq4_dvfs_set_desired_117(0)&&desired&&!requested&&!backend.restore_needed);entry(nullptr);
 save_result=IQ4_DVFS_SETTINGS_OK117;assert(iq4_dvfs_set_desired_117(0)&&!desired&&!saved_preference);
 // Off cannot report success while a failed restore still owns a low request.
 reset();assert(iq4_dvfs_set_desired_117(1));idle();restore_ok=false;
 assert(!iq4_dvfs_set_desired_117(0)&&desired&&backend.restore_needed&&gate_needed&&preference_writes==1);
 // A completed save racing shutdown is still the next-boot preference, but
 // setter cannot promise runtime activation after shutdown has revoked it.
 reset();save_shutdown=true;assert(!iq4_dvfs_set_desired_117(1));
 assert(closed&&desired&&saved_preference&&!requested&&preference_writes==1);entry(nullptr);
 // Concurrent startup/menu never load twice, launch twice, or change saved
 // intent after shutdown. Preference writes do not hold the work-frequency gate.
 reset();saved_preference=1;load_result=IQ4_DVFS_SETTINGS_OK117;pause_prepare=true;
 std::thread starting([]{iq4_dvfs_startup_117();});while(!prepare_entered)std::this_thread::yield();
 iq4_dvfs_startup_117();assert(!iq4_dvfs_set_desired_117(0));release_prepare=true;starting.join();
 assert(preference_reads==1&&prepares==1&&requested&&!preference_writes);
 reset();saved_preference=1;load_result=IQ4_DVFS_SETTINGS_OK117;pause_prepare=true;
 std::thread late_start([]{iq4_dvfs_startup_117();});while(!prepare_entered)std::this_thread::yield();
 std::thread boot_shutdown([]{iq4_dvfs_shutdown_117();});while(!get(&closed))std::this_thread::yield();
 release_prepare=true;late_start.join();boot_shutdown.join();assert(closed&&!requested&&!launches&&!preference_writes&&saved_preference);
 puts("DVFS runtime: long-exposure/FA/Black Ref zero-CPU hold at all tiers, nested scopes, fault retention, three-tier hysteresis, persistence, startup/shutdown and real-thread races pass");
}
