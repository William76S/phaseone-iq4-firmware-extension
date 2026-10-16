#define IQ4_DVFS_HOST117
#include "runtime.cpp"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <atomic>
#include <thread>
#include <stdexcept>
static bool native_idle=true,known=true,extension_busy=false,check_ok=true,restore_ok=true,prepare_ok=true,launch_ok=true;
static unsigned prepares,low_writes,restores,joins,launches;
static uint64_t clock_ns=UINT64_C(1000000000);
static std::atomic<bool> pause_low(false),low_entered(false),release_low(false);
static std::atomic<bool> pause_prepare(false),prepare_entered(false),release_prepare(false);
static std::atomic<unsigned> io_wakes(0),stop_wakes(0),restore_calls(0);
static bool sample_shutdown;
static void *(*entry)(void*);
extern "C" uint64_t iq4_standby_trace_clock_99(){return clock_ns;}
extern "C" int dvfs117_host_pins(){return 1;}
extern "C" int dvfs117_host_launch(uint64_t *t,void *(*f)(void*),void*){++launches;*t=1;entry=f;return launch_ok;}
extern "C" int dvfs117_host_join(uint64_t){++joins;assert(done&&!live);return 1;}
extern "C" void dvfs117_host_wait(uint32_t*,uint32_t,int timed){if(timed)iq4_dvfs_disable_117();else std::this_thread::yield();}
extern "C" void dvfs117_host_wake(uint32_t *p){if(p==&io)++io_wakes;else if(p==&stop)++stop_wakes;else assert(false);}
extern "C" int iq4_dvfs_native_idle_117(){return native_idle;}
extern "C" unsigned iq4_dvfs_native_bound_117(){return native_idle?7:3;}
extern "C" int iq4_power_activity_observe_116(Iq4PowerActivity116 *a){*a={};a->valid=known?63:31;a->busy=extension_busy?1:0;return 1;}
extern "C" void iq4_power_telemetry_reset_116(Iq4PowerTelemetryState116 *s){*s={};}
extern "C" void iq4_power_telemetry_sample_116(Iq4PowerTelemetryState116*,Iq4PowerTelemetry116 *s){*s={};s->cpu_busy_permille=10;if(sample_shutdown)iq4_dvfs_shutdown_117();}
extern "C" char *iq4_l10n_copy_70(char *b,int32_t n,const char *s){if(n>0)snprintf(b,(size_t)n,"%s",s);return b;}
extern "C" void iq4_power_backend_init_117(Iq4PowerBackend117 *b){assert(!b->restore_needed);*b={};}
extern "C" int iq4_power_backend_prepare_117(Iq4PowerBackend117 *b){
 if(pause_prepare){prepare_entered=true;while(!release_prepare)std::this_thread::yield();}
 ++prepares;b->original.visible_khz=1066000;b->original.frequency_count=3;
 b->original.frequencies_khz[0]=300000;b->original.frequencies_khz[1]=600000;b->original.frequencies_khz[2]=1200000;
 b->last_visible_khz=b->last_policy_khz=b->last_hardware_khz=1066000;
 b->observed=b->original;b->observed_valid=1;
 if(!prepare_ok){b->original={};b->error=IQ4_POWER_BACKEND_UNSUPPORTED117;b->disabled=1;return 0;}
 b->snapshot_valid=1;b->low_request_khz=600000;b->status=IQ4_POWER_BACKEND_READY117;return 1;
}
extern "C" int iq4_power_backend_check_117(Iq4PowerBackend117 *b){if(!check_ok){b->disabled=1;b->status=IQ4_POWER_BACKEND_EXTERNAL117;b->error=IQ4_POWER_BACKEND_CHANGED117;}return check_ok;}
extern "C" int iq4_power_backend_set_low_117(Iq4PowerBackend117 *b){
 assert(get(&io)&&!get(&refs));++low_writes;
 if(pause_low){low_entered=true;while(!release_low)std::this_thread::yield();}
 b->restore_needed=1;b->status=IQ4_POWER_BACKEND_LOW117;b->last_policy_khz=b->last_hardware_khz=600000;return 1;
}
extern "C" int iq4_power_backend_restore_117(Iq4PowerBackend117 *b){
 ++restore_calls;assert(get(&io));if(b->restore_attempted||b->status==IQ4_POWER_BACKEND_EXTERNAL117)return 0;
 ++restores;b->restore_attempted=1;
 if(!restore_ok){b->disabled=1;b->error=IQ4_POWER_BACKEND_RESTORE117;b->status=IQ4_POWER_BACKEND_RESTORE_FAILED117;return 0;}
 b->restore_attempted=0;b->restore_needed=0;b->status=IQ4_POWER_BACKEND_READY117;
 b->last_policy_khz=b->last_hardware_khz=1066000;return 1;
}
static Iq4PowerTelemetry116 sample(){Iq4PowerTelemetry116 s{};s.cpu_busy_permille=10;return s;}
static void reset(){
 assert(!io&&!io_waiters&&!refs);control=requested=closed=gate_needed=sequence=live=done=created=stop=reason=down_count=boost_count=0;
 thread=quiet_since=seen_sequence=cpu=0;backend={};baseline={};
 native_idle=known=check_ok=restore_ok=prepare_ok=launch_ok=true;extension_busy=false;
 prepares=low_writes=restores=joins=launches=0;pause_low=low_entered=release_low=false;clock_ns=UINT64_C(1000000000);
 pause_prepare=prepare_entered=release_prepare=false;io_wakes=stop_wakes=restore_calls=0;sample_shutdown=false;
}
static void idle(){tick(UINT64_C(1000000000),sample());tick(UINT64_C(12000000000),sample());}
int main(){
 reset();assert(!iq4_dvfs_enabled_117());{Iq4DvfsWork117 w;assert(refs==1);}assert(!refs&&!prepares);
 assert(iq4_dvfs_enable_117()&&prepares==1&&launches==1&&!low_writes);idle();assert(low_writes==1&&backend.restore_needed&&reason==LOW);
 {Iq4DvfsWork117 w;assert(refs==1&&restores==1&&!backend.restore_needed);tick(UINT64_C(30000000000),sample());assert(low_writes==1);}
 assert(!refs);tick(UINT64_C(31000000000),sample());tick(UINT64_C(42000000000),sample());assert(low_writes==2);
 iq4_dvfs_disable_117();assert(!requested&&restores==2&&!backend.restore_needed);entry(nullptr);assert(done&&!live);
 assert(iq4_dvfs_enable_117()&&joins==1);iq4_dvfs_shutdown_117();entry(nullptr);assert(!iq4_dvfs_enable_117()&&closed);
 // Enabling while a job already owns a lease cannot hide the job.
 reset();iq4_dvfs_enter_117();assert(iq4_dvfs_enable_117());idle();assert(!low_writes);iq4_dvfs_leave_117();
 tick(UINT64_C(13000000000),sample());tick(UINT64_C(24000000000),sample());assert(low_writes==1);
 // Native RAW/Black Ref/LV resources, unknown extension state, CPU work and
 // missing samples each veto low admission and restore a previous low state.
 for(unsigned which=0;which<5;++which){reset();assert(iq4_dvfs_enable_117());idle();assert(low_writes==1);
  auto s=sample();switch(which){case 0:native_idle=false;break;case 1:known=false;break;case 2:extension_busy=true;break;case 3:s.cpu_busy_permille=51;break;case 4:s.cpu_interval.status=1;break;}
  tick(UINT64_C(13000000000),s);assert(!backend.restore_needed&&restores==1&&low_writes==1);
  tick(UINT64_C(30000000000),s);assert(low_writes==1);
 }
 // RAII releases on the original callback's exception, without hiding it.
 reset();assert(iq4_dvfs_enable_117());idle();bool caught=false;
 try{Iq4DvfsWork117 w;assert(!backend.restore_needed);throw std::runtime_error("native");}catch(...){caught=true;}
 assert(caught&&!refs&&restores==1);
 // Deterministic real-thread lower/request race. The producer enters during
 // low sysfs I/O but its original callback cannot run until restore completes.
 reset();assert(iq4_dvfs_enable_117());tick(UINT64_C(1000000000),sample());pause_low=true;
 std::thread lower_thread([]{tick(UINT64_C(12000000000),sample());});
 while(!low_entered)std::this_thread::yield();std::atomic<bool> callback(false);
 std::thread producer([&]{Iq4DvfsWork117 w;assert(!backend.restore_needed&&backend.last_hardware_khz==1066000);callback=true;});
 while(!get(&refs))std::this_thread::yield();assert(!callback);release_low=true;
 lower_thread.join();producer.join();assert(callback&&restores==1&&!refs);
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
 // External changes are yielded to; restore failure latches, with no repeated
 // attempts on subsequent captures/stop and no lost original RAM snapshot.
 reset();assert(iq4_dvfs_enable_117());idle();check_ok=false;tick(UINT64_C(13000000000),sample());assert(!requested&&reason==FAULT&&restores==0);
 reset();assert(iq4_dvfs_enable_117());idle();restore_ok=false;iq4_dvfs_boost_117();assert(!requested&&reason==FAULT&&restores==1&&restore_calls==1&&backend.restore_needed);
 iq4_dvfs_boost_117();iq4_dvfs_disable_117();assert(restores==1);entry(nullptr);assert(!iq4_dvfs_enable_117());
 reset();prepare_ok=false;assert(!iq4_dvfs_enable_117()&&!launches&&!low_writes&&reason==FAULT);
 {char values[96];assert(!backend.snapshot_valid&&backend.observed_valid);
  assert(strstr(iq4_dvfs_value_117(2,values,96),"300000 / 600000 / 1200000"));
  assert(!strcmp(iq4_dvfs_value_117(3,values,96),"1066 / - MHz"));
  assert(!strcmp(iq4_dvfs_value_117(4,values,96),"1066 / 1066 / 1066 MHz"));}
 reset();launch_ok=false;assert(!iq4_dvfs_enable_117()&&!requested&&!live&&!low_writes);
 // Worker stops on explicit disable (host timed wait), not a spin timer.
 reset();assert(iq4_dvfs_enable_117());entry(nullptr);assert(done&&!live&&!requested);
 char b[96];assert(!strcmp(iq4_dvfs_value_117(0,b,96),"Off"));
 assert(strstr(iq4_dvfs_value_117(2,b,96),"600000"));
 // Uncontended polling/values do not make pointless futex wake syscalls.
 reset();assert(iq4_dvfs_enable_117());idle();assert(!io_wakes&&!stop_wakes);
 puts("DVFS runtime: idle dwell, pre-work restore, lower/enter and enable/Off races, shutdown during admission/sampling, unknown/clock vetoes and fault latching pass");
}
